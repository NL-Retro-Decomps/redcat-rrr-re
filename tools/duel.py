#!/usr/bin/env python3
"""Play an original program in DOSBox-X and its port (port/orig/) with the same keys, and compare the screens.

usage: duel.py [options] <port program> <new out dir> 'RRRMENU /DAVILEX /1' step ...
  step: keys:seconds:name   press the keys (QEMU qcodes, joined by commas; none is fine), wait, and
                            compare the screens as <name>.png / .ppm; name - compares nothing
  --n N        which of several to run side by side (0-49: its ports and display)
  --with DIR   files both sides start with (RRRIO.INF, *.SMD, RRRHIGH.DAT)
  --seed N     the port's random seed; without it the first screen picks one of 0-59 (REKEN's are the
               seconds of the clock)
  --boot S     seconds until the program is up (default 6)
  --keep       DOSBox-X's copy of the game stays (40 MB)

The original runs in a copy of .work/dos/C made for the run, so its saved files are left alone. The port's
script takes the times of the keys from the emulated clock (0x46c), not from the wall. Prints, per screen,
how many pixels differ at 6 bits a colour and the box they are in, then the files that were saved.
"""
import argparse
import os
import shutil
import struct
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SAVED = ('.INF', '.SMD', '.DAT')
SCAN = {**{str(i): i + 1 for i in range(1, 10)}, '0': 11, 'esc': 1, 'minus': 12, 'equal': 13, 'backspace': 14,
        'tab': 15, 'ret': 28, 'spc': 57, 'kp_multiply': 55, 'kp_subtract': 74, 'kp_add': 78, 'kp_divide': 53,
        'up': 72, 'down': 80, 'left': 75, 'right': 77, 'home': 71, 'end': 79, 'delete': 83, 'insert': 82,
        **{c: 16 + i for i, c in enumerate('qwertyuiop')}, **{c: 30 + i for i, c in enumerate('asdfghjkl')},
        **{c: 44 + i for i, c in enumerate('zxcvbnm')}}


def pixels(path):
    from PIL import Image
    im = Image.open(path).convert('RGB')
    return im.size, bytes(v >> 2 for v in im.tobytes())


def diff(a, b):
    (sa, pa), (sb, pb) = pixels(a), pixels(b)
    if sa != sb:
        return -1, 'sizes %s %s' % (sa, sb)
    if pa == pb:
        return 0, ''
    w = sa[0]
    off = [i for i in range(len(pa) // 3) if pa[3 * i:3 * i + 3] != pb[3 * i:3 * i + 3]]
    xs, ys = [i % w for i in off], [i // w for i in off]
    return len(off), 'in (%d,%d)-(%d,%d)' % (min(xs), min(ys), max(xs), max(ys))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--n', type=int, default=0)
    ap.add_argument('--with', dest='files', type=Path)
    ap.add_argument('--seed', type=int)
    ap.add_argument('--boot', type=float, default=6)
    ap.add_argument('--keep', action='store_true')
    ap.add_argument('port', type=Path)
    ap.add_argument('out', type=Path)
    ap.add_argument('command')
    ap.add_argument('steps', nargs='+')
    a = ap.parse_args()
    out = a.out.resolve()
    out.mkdir(parents=True)
    dos = out / 'dos'
    game = dos / 'C/DAVILEX/RCREKEN'
    save = out / 'save'
    for d in (game, dos / 'capture', save):
        d.mkdir(parents=True)
    for f in (ROOT / '.work/dos/C/DAVILEX/RCREKEN').iterdir():
        if f.is_file() and f.suffix.upper() not in ('.INF', '.SMD', '.INS') and f.name.upper() not in ('DEBUG.TXT', 'RRRHIGH.DAT'):
            shutil.copy(f, game)
    if a.files:
        for f in a.files.iterdir():
            if f.suffix.upper() in SAVED:
                shutil.copy(f, game / f.name.upper())
                shutil.copy(f, save / f.name.upper())
    qmp, gdb = 4500 + a.n, 2200 + a.n
    conf = (ROOT / 'reverse-engineering/dosbox/redcat.conf.in').read_text()
    conf = conf.replace('@CD@', str(ROOT / '.work/iso')).replace('@C@', str(dos / 'C'))
    conf = conf.replace('=4444', '=%d' % qmp).replace('=2159', '=%d' % gdb)
    (dos / 'redcat.conf').write_text('[joystick]\njoysticktype=none\n\n' + conf)
    os.environ.update(RC_DOS=str(dos), RC_QMP_PORT=str(qmp), RC_GDB_PORT=str(gdb), RC_XDISPLAY=':%d' % (110 + a.n))
    sys.path.insert(0, str(Path(__file__).parent))
    import dosrun

    names = [s.split(':')[2] for s in a.steps]
    names = [n for n in names if n != '-']
    script, seen = 'wait:%d ' % (a.boot * 1000), None
    x = subprocess.Popen(['Xvfb', ':%d' % (110 + a.n), '-noreset', '-screen', '0', '1024x768x24'],
                         stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        time.sleep(1)
        dosrun.start(40)
        with dosrun.Dos() as d:
            def tick():
                return struct.unpack('<I', d.mem(0x46c, 4))[0]
            d.type_line(a.command)
            time.sleep(a.boot)
            last = tick()

            def gap():
                nonlocal last
                t, before = tick(), last
                last = t
                return 'wait:%d ' % round((t - before) * 54.9254)
            for step in a.steps:
                keys, secs, name = step.split(':')
                for k in keys.split(','):
                    if k:
                        script += gap() + 'key:%d ' % SCAN[k]
                        d.key(k, 0.1)
                        time.sleep(0.2)
                time.sleep(float(secs or 0))
                script += gap()
                if name != '-':
                    d.shot(out / (name + '.png'))
                    script += 'shot:%s/%s.ppm ' % (out, name)
            time.sleep(1)
    finally:
        dosrun.stop()
        x.terminate()
    script += 'quit'
    (out / 'script').write_text(script)

    def play(seed, text, where):
        cmd = [str(a.port), '--save', str(where), '--seed', str(seed), '--test', text, str(ROOT / '.work/iso')]
        r = subprocess.run(cmd + a.command.split()[2:], capture_output=True, text=True, timeout=100)
        return (r.stdout + r.stderr).strip()
    seed = a.seed
    if seed is None:
        first = '%s/%s.ppm' % (out, names[0])
        text = script[:script.index('shot:' + first)] + 'shot:%s/try.ppm quit' % out
        tries = []
        for s in range(60):
            w = out / 'tries' / str(s)
            w.mkdir(parents=True)
            play(s, text, w)
            tries.append((diff(out / (names[0] + '.png'), out / 'try.ppm')[0] % 10**9, s))
        seed = min(tries)[1]
        print('seed %d' % seed)
    print('port:', play(seed, script, save) or 'still running at the end')
    bad = 0
    for n in names:
        if (out / (n + '.ppm')).exists():
            k, where = diff(out / (n + '.png'), out / (n + '.ppm'))
        else:
            k, where = -1, 'the port had ended'
        bad += k != 0
        print('%-12s %s' % (n, 'same' if k == 0 else '%d pixels differ %s' % (k, where)))
    for f in sorted({f.name.upper() for d in (game, save) for f in d.iterdir() if f.suffix.upper() in SAVED}
                    - {'TRANS.DAT'}):
        x, y = [(d / f).read_bytes() if (d / f).exists() else None for d in (game, save)]
        bad += x != y
        print('%-12s %s' % (f, 'same' if x == y else 'only one side has it' if x is None or y is None else
                            'differs at %s' % [i for i, (p, q) in enumerate(zip(x, y)) if p != q][:12]))
    if not a.keep:
        shutil.rmtree(dos / 'C')            # made above
    return bad != 0


if __name__ == '__main__':
    sys.exit(main())
