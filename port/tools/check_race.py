#!/usr/bin/env python3
"""Race the port against RRR.EXE's own machine code, picture by picture.

usage: check_race.py [options] <race_trace program> <new out dir>
  --map N,N..      tracks 0-22 (default: all)
  --pictures N     stop a race after so many (default 1500)
  --seed N         the game's random seed (default 5); --driver N: the driver's (default 1; plus the track's number)
  --sound          with the calls for sound
  --jobs N         races side by side (default 4)
  --all N          also log every object's record at picture N
  --quit N         press Esc at picture N
  --set K=V,..     other values in RRRIO.INF: damage fuel rockets boosts groep

The port (cmake target race_trace, orig/race_trace.c) drives a race and logs every picture, colour change, sound
and film the game asks for, and at each picture the racers, objects, sprites and drawing order. Then the original
program runs in the Unicorn emulator from its main() on, with the same RRRIO.INF, seed and keys, and has to give the
same log. Only what needs DOS or the PC is replaced there: files, memory, clock, Fastgraph, the sound card, films.

Needs .work/le/rrr and .work/iso (AGENTS.md setup), and unicorn.
"""
import argparse
import os
import struct
import subprocess
import sys
import time
import zlib
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'reverse-engineering/tools'))
ISO = ROOT / '.work/iso'
STAGES = [(1, 2, 0, 3, 0), (4, 0, 5, 6, 0), (7, 8, 9, 10, 0), (11, 12, 0, 13, 14), (15, 0, 16, 17, 18),
          (19, 20, 21, 22, 23)]         # stage_table 0x57b8c

# A FILE here: where to read next, how much is left, the file's start and end, and its number at Watcom's _handle.
# These two run a few 100000 times while a race loads, so they are machine code:
#   fgetc(eax):                     eax = left > 0 ? (left--, *next++) : -1
#   fread(eax, edx, ebx, ecx = f):  n = min(size * count, left); copy; eax = n / size
FGETC = bytes.fromhex('52837804007e0cff48048b10ff000fb6025ac383c8ff5ac32e8db42600000000')
FREAD = bytes.fromhex('565751525389c789d00fafc33b41047e038b41042941048b31010189c1fcf3a431d2f77424045b5a'
                      '595f5ec3')


def rrrio(track, sound, values):
    """RRRIO.INF for a track, otherwise as load_overdracht makes it"""
    world, stage = next((w, s) for w, r in enumerate(STAGES) for s, m in enumerate(r) if m == track + 1)
    v = dict(damage=100, boosts=5, rockets=10, fuel=75, groep=6)
    v.update(values)
    b = struct.pack('<14i', 3, v['damage'], 0, v['boosts'], 0, v['rockets'], 0, 0, v['fuel'], stage, v['groep'], world,
                    3 if sound else 0, 0)
    b += struct.pack('<6i', *[-1] * 6) + struct.pack('<6i', 0x1c, 0x36, 0x4b, 0x4d, 0x48, 0x50)
    b += b'Test'.ljust(400, b'\0') + struct.pack('<4i', 0, 0, 2, 4) + bytes(12 + 12 + 8)
    assert len(b) == 0x228, len(b)
    return b


class Original:
    """RRR.EXE from main() on"""

    def __init__(self, save, seed, keys, limit, sound, all_=-1):
        from lelib import Image
        import unicorn.x86_const as X
        from unicorn import UC_ARCH_X86, UC_HOOK_CODE, UC_HOOK_INSN, UC_HOOK_INTR, UC_MODE_32, Uc
        self.X = X
        self.save, self.seed, self.keys, self.limit, self.sound = save, seed, keys, limit, sound
        self.all = all_
        self.log, self.files, self.pictures, self.busy, self.clock, self.over = [], {}, 0, [0] * 4, 0, None
        self.uc = uc = Uc(UC_ARCH_X86, UC_MODE_32)
        img = Image('rrr')
        for o, (base, b, _) in zip(img.meta['objects'], img.objs):
            uc.mem_map(base, (max(o['vsize'], len(b)) + 0xffff) & ~0xffff)
            uc.mem_write(base, b)
        uc.mem_map(0x400000, 0x100000)                          # stack
        uc.mem_map(0x1000000, 0x4000000)                        # malloc
        self.heap = 0x1000000
        # flat 32-bit segments: the C library's printf saves and reloads ES
        uc.mem_map(0x600000, 0x1000)
        uc.mem_write(0x600000, struct.pack('<3Q', 0, 0x00cf9b000000ffff, 0x00cf93000000ffff))
        uc.reg_write(X.UC_X86_REG_GDTR, (0, 0x600000, 23, 0))
        for name in ('DS', 'ES', 'SS'):
            uc.reg_write(getattr(X, 'UC_X86_REG_' + name), 0x10)
        uc.reg_write(X.UC_X86_REG_CS, 8)
        uc.reg_write(X.UC_X86_REG_FPCW, struct.unpack('<H', uc.mem_read(0x6c368, 2))[0])    # as 0x33769 sets it
        for port in (X.UC_X86_INS_IN, X.UC_X86_INS_OUT):
            uc.hook_add(UC_HOOK_INSN, self.port_io, None, 1, 0, port)
        uc.hook_add(UC_HOOK_INTR, lambda u, n, d: self.stop('interrupt %#x at %#x' % (n, self.r('EIP'))))
        uc.mem_write(0x29d93, FGETC)
        uc.mem_write(0x1c0d1, FREAD)
        for at, f in {
                0x1bb27: self.fopen, 0x1c3ef: self.fwrite, 0x288cb: self.fseek,
                0x1c2ac: self.fclose, 0x31eb4: self.filelength, 0x29fd6: self.ftell, 0x2764c: self.malloc,
                0x2a090: lambda: 0, 0x23227: self.time, 0x20cf1: lambda: self.stop('E exit %d' % self.i('EAX')),
                0x21797: lambda: 0, 0x1bfb2: lambda: 0, 0x32cce: self.clock_, 0x2a7da: lambda: 0,
                0x218e4: self.file_path, 0x21815: lambda: 0, 0x26a38: lambda: 0, 0x26a73: lambda: 0,
                0x26ef4: self.vbpaste, 0x3211f: self.setdacs, 0x368c2: lambda: 0, 0x28ac1: lambda: 0,
                0x31dd9: lambda: 25, 0x2b84f: lambda: 0, 0x2bb5c: lambda: 1, 0x2db23: lambda: 0,
                0x2dcce: lambda: 0, 0x2e688: lambda: 0, 0x2e70e: lambda: 1, 0x2e785: lambda: 0,
                0x33e09: lambda: 2, 0x34c01: lambda: 0, 0x34c8f: lambda: 0, 0x28a88: lambda: 0,
                0x33cdd: lambda: 0, 0x33d82: lambda: 0, 0x2779e: lambda: -1, 0x3215d: lambda: 5500,
                0x321f4: lambda: 0, 0x20d1f: lambda: 0,
                0x1043a: self.sound_init, 0x1ec03: self.play, 0x1cd3f: self.track_busy, 0x1ce02: self.stop_track,
                0x22580: self.film, 0x1be78: self.fatal}.items():
            uc.hook_add(UC_HOOK_CODE, self.instead(f), None, at, at)

    # registers and memory
    def r(self, name):
        return self.uc.reg_read(getattr(self.X, 'UC_X86_REG_' + name))

    def i(self, name):
        return (self.r(name) ^ 0x80000000) - 0x80000000

    def set(self, name, v):
        self.uc.reg_write(getattr(self.X, 'UC_X86_REG_' + name), v & 0xffffffff)

    def mem(self, a, n):
        return bytes(self.uc.mem_read(a, n))

    def ints(self, a, n=1):
        return struct.unpack('<%di' % n, self.mem(a, 4 * n))

    def text(self, a):
        return self.mem(a, 200).split(b'\0')[0].decode('cp437')

    def args(self, n):
        return self.ints(self.r('ESP') + 4, n)

    def instead(self, f):
        """runs f for a function of the original; its own instructions are not reached"""
        def hook(uc, at, size, _):
            v = f()
            if self.over is None:
                esp = self.r('ESP')
                self.set('EAX', v or 0)
                self.set('ESP', esp + 4)
                self.set('EIP', self.ints(esp)[0])
        return hook

    def stop(self, why):
        if self.over is None:
            self.over = why
            self.uc.emu_stop()

    def port_io(self, uc, port, size, *value):
        return 0

    # DOS and the C library; Watcom passes arguments in EAX, EDX, EBX, ECX
    def fopen(self):
        name, mode = self.text(self.r('EAX')).split('\\')[-1].upper(), self.text(self.r('EDX'))
        path = self.save / name
        if 'w' in mode:
            path.write_bytes(b'')
        elif not path.exists():
            path = next((p for p in ISO.iterdir() if p.name.upper() == name), None)
            if path is None or path.is_dir():
                return 0
        h, data = len(self.files) + 5, path.read_bytes()
        self.files[h] = [path, bytearray(data)]
        fp, at = self.alloc(32), self.alloc(len(data))
        self.uc.mem_write(at, data)
        self.uc.mem_write(fp, struct.pack('<8i', at, len(data), at, 0, h, at + len(data), 0, 0))
        return fp

    def fwrite(self):                   # the game only ever writes a file from its start on
        f, size, n = self.files[self.ints(self.r('ECX') + 0x10)[0]], self.r('EDX'), self.r('EBX')
        at = f[2] if len(f) > 2 else 0
        f[1][at:at + size * n] = self.mem(self.r('EAX'), size * n)
        f[2:] = [at + size * n]
        f[0].write_bytes(f[1])
        return n

    def fseek(self):
        fp = self.r('EAX')
        at, _, start, _, _, end = self.ints(fp, 6)
        at = self.i('EDX') + (start, at, end)[self.r('EBX')]
        self.uc.mem_write(fp, struct.pack('<2i', at, end - at))
        return 0

    def ftell(self):
        at, _, start = self.ints(self.r('EAX'), 3)
        return at - start

    def fclose(self):
        return 0

    def filelength(self):
        return len(self.files[self.r('EAX')][1])

    def alloc(self, n):
        p = self.heap
        self.heap += (n + 63) & ~15
        return p

    def malloc(self):
        return self.alloc(self.r('EAX'))

    def time(self):
        if self.r('EAX'):
            self.uc.mem_write(self.r('EAX'), struct.pack('<I', self.seed))
        return self.seed

    def clock_(self):
        self.clock += 1000
        return self.clock

    def file_path(self):
        to = self.r('EAX')
        self.uc.mem_write(to, self.text(self.r('EDX')).encode('cp437') + b'\0')
        return to

    # what the game asks for
    def sound_init(self):
        self.uc.mem_write(0x6c970, struct.pack('<4i', *[-1] * 4))
        self.uc.mem_write(0x55ee1, struct.pack('<i', self.sound))
        self.uc.mem_write(0x5fe67, struct.pack('<i', 4))
        return 0 if self.sound else -1

    def play(self):
        track, sample, vol = self.i('EAX'), self.i('EDX'), self.r('EBX') & 255
        self.log.append('T %d %d %d' % (track, sample, vol))
        self.busy[track] = 40
        return 0

    def track_busy(self):
        t = self.r('EAX')
        if self.busy[t] > 0:
            self.busy[t] -= 1
            return 1
        return 0

    def stop_track(self):
        self.log.append('X %d' % self.i('EAX'))
        self.busy[self.r('EAX')] = 0

    def film(self):
        esp = self.r('ESP')
        a = [self.i('EDX'), self.i('EBX'), self.i('ECX')] + list(self.ints(esp + 4, 5))
        self.log.append('F %d %d %d %d %s %d %d %d' % (*a[:4], self.text(a[4] & 0xffffffff), *a[5:]))
        self.set('ESP', esp + 20)                               # the callee pops its five
        self.uc.mem_write(esp + 20, self.mem(esp, 4))

    def fatal(self):
        a = self.args(8)
        self.stop('fatal_exit: %s %s' % (self.text(a[0] & 0xffffffff), a[1:]))

    def setdacs(self):
        colour, n, rgb = self.args(3)
        self.log.append('C %d %d %08x' % (colour, n, zlib.crc32(self.mem(rgb, n * 3))))

    def vbpaste(self):
        a = self.args(6)
        self.log.append('P %d %d %d %d %d %d %08x' % (*a, zlib.crc32(self.mem(self.ints(0x7f954)[0], 640 * 480))))
        if 480 <= a[1] - a[0] < 639:
            self.state()
            self.pictures += 1
            if self.pictures >= self.limit:
                return self.stop('E limit')
            keys = next(self.keys, None)
            if keys is None:
                return self.stop('the port made no more pictures')
            self.log.append(' '.join(['K'] + [str(k) for k in keys]))
            down = [0] * 256
            for k in keys:
                down[k] = 1
            self.uc.mem_write(0x804c0, struct.pack('<256i', *down))

    def state(self):
        def crc(a, n):
            return zlib.crc32(self.mem(a, n))
        o, s = self.mem(self.ints(0x804b8)[0], 306 * 16), self.mem(self.ints(0x5fec0)[0], 306 * 16)
        g = lambda *a: tuple(self.ints(x)[0] for x in a)        # noqa: E731
        t = ('S %d bodies %08x stats %08x order %08x objects %08x sprites %08x waypoints %d %d %d lap %d %d %d'
             ' scroll %d %d crash %d %d %d') % (
            self.pictures, crc(0x6cbf0, 306 * 40), crc(0x6fbc0, 144), crc(0x6fc6c, 306 * 16),
            zlib.crc32(b''.join(o[i:i + 12] for i in range(0, len(o), 16))),
            zlib.crc32(b''.join(s[i:i + 4] + s[i + 8:i + 14] for i in range(0, len(s), 16))),
            *g(0x71444, 0x71920, 0x71dd8, 0x55fbc, 0x55ff0, 0x56014, 0x7f984, 0x7f980, 0x56078, 0x56080, 0x5607c))
        for i in range(3):
            b, st = self.ints(0x6cbf0 + 80 * i, 7), self.ints(0x6fbc0 + 48 * i, 11)
            t += ' | %d %d %d %d %d %d %d %d' % (b[0], b[1], b[2], b[6], st[1], st[2], st[10], st[7])
        self.log.append(t)
        for i in range(306 if self.pictures == self.all else 0):
            self.log.append('B %d anim %d frame %d: ' % (i, *struct.unpack_from('<2h', o, i * 16 + 8))
                            + ' '.join(map(str, self.ints(0x6cbf0 + 40 * i, 10))))

    def run(self):
        from unicorn import UcError
        argv = self.alloc(64)
        self.uc.mem_write(argv + 16, b'RRR\0/DAVILEX\0')
        self.uc.mem_write(argv, struct.pack('<3i', argv + 16, argv + 20, 0))
        self.set('ESP', 0x4f0000)
        self.set('EAX', 2)
        self.set('EDX', argv)
        try:
            self.uc.emu_start(0x111e8, 0)
        except UcError as e:
            self.over = 'emulator: %s at %#x' % (e, self.r('EIP'))
        self.log.append(self.over or 'main returned')
        if self.over and self.over.startswith('E exit'):
            self.log.append('H %08x %08x' % (zlib.crc32(self.mem(0x75178, 0x228)), zlib.crc32(self.mem(0x753b0, 380))))
        return self.log


def race(a, track):
    t0 = time.time()
    d = a.out / ('map%02d' % track)
    for w in ('port', 'orig'):
        (d / w).mkdir(parents=True)
        (d / w / 'RRRIO.INF').write_bytes(rrrio(track, a.sound, a.values))
    env = dict(os.environ, RACE_TRACE='%d,%d,%d,%d,%d' % (a.pictures, a.driver + track, a.sound, a.all, a.quit))
    r = subprocess.run([a.port, '--save', d / 'port', '--seed', str(a.seed), '--test', 'wait:1', ISO], env=env,
                       capture_output=True, text=True)
    port = r.stdout.splitlines()
    (d / 'port.log').write_text(r.stdout + r.stderr)
    t1 = time.time()
    keys = ([int(k) for k in x.split()[1:]] for x in port if x.startswith('K'))
    orig = Original(d / 'orig', a.seed, keys, a.pictures, int(a.sound), a.all).run()
    (d / 'orig.log').write_text('\n'.join(orig) + '\n')
    saved = [sorted((f.name, f.read_bytes()) for f in (d / w).iterdir() if f.name != 'TRANS.DAT') for w in ('port', 'orig')]
    n = next((i for i, (x, y) in enumerate(zip(port, orig)) if x != y), min(len(port), len(orig)))
    same = port == orig and saved[0] == saved[1] and r.returncode == 0
    last = [x for x in port if x[0] == 'S'][-1:] or ['S - ']
    note = '%s: %s, %d pictures, %d screen copies, %d sounds, waypoints %s, %s (%.0f + %.0f s)' % (
        d.name, 'same' if same else 'DIFFERENT', sum(x[0] == 'S' for x in port), sum(x[0] == 'P' for x in port),
        sum(x[0] == 'T' for x in port), last[0].partition('waypoints ')[2].partition(' scroll')[0],
        next((x for x in port if x[0] == 'E'), 'crashed'), t1 - t0, time.time() - t1)
    if not same:
        note += '\n  line %d after picture %d' % (n + 1, sum(x[0] == 'S' for x in port[:n]))
        for w, x in (('port', port), ('orig', orig)):
            note += '\n  %s: %s' % (w, x[n][:330] if n < len(x) else '-')
        if saved[0] != saved[1]:
            note += '\n  the saved files differ'
    return same, note


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--map', default=','.join(map(str, range(23))))
    ap.add_argument('--pictures', type=int, default=1500)
    ap.add_argument('--seed', type=int, default=5)
    ap.add_argument('--driver', type=int, default=1)
    ap.add_argument('--sound', action='store_true')
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--all', type=int, default=-1)
    ap.add_argument('--quit', type=int, default=-1)
    ap.add_argument('--set', default='')
    ap.add_argument('port', type=Path)
    ap.add_argument('out', type=Path)
    a = ap.parse_args()
    a.port, a.out = a.port.resolve(), a.out.resolve()
    a.values = {k: int(v) for k, v in (x.split('=') for x in a.set.split(',') if x)}
    a.out.mkdir(parents=True)
    bad = 0
    with ProcessPoolExecutor(a.jobs) as pool:
        for f in [pool.submit(race, a, int(m)) for m in a.map.split(',')]:
            same, note = f.result()
            bad += not same
            print(note, flush=True)
    print('%d races differ' % bad if bad else 'all the same')
    return bad != 0


if __name__ == '__main__':
    sys.exit(main())
