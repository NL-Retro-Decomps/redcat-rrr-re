#!/usr/bin/env python3
"""modcarve.py: carve an LE program with Watcom debug info into one OMF object per original module.

usage: modcarve.py EXE OUTDIR [--obj FILE.OBJ=MODULE ...] [--try FILE.OBJ=MODULE ...] [--lib LIB ...]

blob.py cuts a program where our objects happen to lie. A program linked with `debug all` (REKEN.EXE)
says more: its debug info has every module's name in link order, the code and data range each one
gave, and its publics in the order of its PUBDEFs (statics too). So each module becomes an object of
its own: that name, one segment per range, those publics, and the game's bytes and fixups in the order
WLINK got them. OUTDIR/FILES.LNK lists them in link order.

`--obj FILE.OBJ=MODULE` puts a real object in a module's place. MODULE is the end of its name in the
debug info (`main.c`, or `mod\\fileio.c` where two have the same end) or its number. Its THEADR name
becomes the original's, because the debug info holds the source path; externals the program knows
under another name are renamed to that. Its other bytes are not touched, so its sizes, symbols and
their order all have to be right for the linked file to be the game's. misfit() compares them first
and stops with the reason. `--try` is the same, but an object that does not fit is left out, with the
reason printed. `--lib LIB` offers every module of a library to the program's module of that name.

The data runs come from the debug info's address table, which lists them one after the other with the
modules in link order inside each: _NULL, CONST, CONST2, _DATA, XI, YI, _BSS, STACK.
"""
import os
import struct
import sys
from bisect import bisect_right

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.dirname(HERE), os.path.join(os.path.dirname(HERE), 'wc')]
import leparse                                   # noqa: E402
import libmatch as L                             # noqa: E402
import wdbg                                      # noqa: E402
from blob import Obj, input_order, name, rec     # noqa: E402
from libobj import info, raw_modules                          # noqa: E402

RUNS = ['_NULL', 'CONST', 'CONST2', '_DATA', 'XI', 'YI', '_BSS', 'STACK']
CLASS = {'_NULL': 'BEGDATA', '_BSS': 'BSS', 'STACK': 'STACK', 'BEGTEXT': 'CODE', '_TEXT': 'CODE'}


class Program:
    def __init__(self, exe):
        self.le = leparse.LE(open(exe, 'rb').read())
        _, _, ((_, mods, self.pubs, addrs),) = wdbg.decode(exe)
        self.names = [n for _, n in mods]
        self.base = [o['base'] for o in self.le.objects]
        self.img = [bytes(self.le.object_image(o)) for o in self.le.objects]
        self.fix, self.order = {}, []
        for o in self.le.objects:
            for k in range(o['page_count']):
                for st, so, tobj, toff in self.le.fixups(o['page_index'] + k):
                    if st != 7:
                        raise SystemExit('fixup type %#x not handled' % st)
                    self.fix[o['base'] + k * self.le.page_size + so] = self.base[tobj - 1] + toff
            self.order += [s for _, p in sorted(input_order(self.le, o).items()) for s in p]
        # the ranges per module: [(segment name, address, size)]
        self.ranges = [[] for _ in mods]
        run, last = 0, None
        for obj, off, size, mod in addrs:
            if obj == 1:
                seg = '_TEXT' if off >= 0x10 else 'BEGTEXT'
            else:
                if last is not None and mod <= last:
                    run += 1
                last, seg = mod, RUNS[run]
            self.ranges[mod].append((seg, self.base[obj - 1] + off, size))
        if run != len(RUNS) - 1:
            raise SystemExit('%d data runs, want %d' % (run + 1, len(RUNS)))
        # what another module can name: public, and one name for one address
        at, clash = {}, set()
        for obj, off, mod, kind, nm in self.pubs:
            if not kind & 1:
                if nm in at:
                    clash.add(nm)
                at[nm] = self.base[obj - 1] + off
        self.pubat = {n: a for n, a in at.items() if n not in clash}
        self.byaddr = [sorted((a, n) for n, a in self.pubat.items()
                              if b <= a <= b + o['vsize']) for b, o in zip(self.base, self.le.objects)]

    def nearest(self, t):
        """the public nearest to address t in t's own object: (address, name)"""
        i = max(k for k, b in enumerate(self.base) if b <= t)
        k = bisect_right(self.byaddr[i], (t, '\xff'))
        return min(self.byaddr[i][max(k - 1, 0):k + 1], key=lambda q: abs(q[0] - t))

    def module(self, what):
        if what.isdigit():
            return int(what)
        hit = [i for i, n in enumerate(self.names) if n.lower() == what.lower()] or \
              [i for i, n in enumerate(self.names) if n.lower().endswith('\\' + what.lower())]
        if len(hit) != 1:
            raise SystemExit('%s: %d modules of that name' % (what, len(hit)))
        return hit[0]


def carve(p, m, short):
    """module m as an object made of the game's own bytes. short: {address: padding} where a real object
    ends before the range it fills; the segment that comes next has the alignment that padded it."""
    def align(n, a):
        pad = short.get(a, 0)
        if pad:
            return 2 if pad == 1 else 5 if pad < 4 else 3    # word, dword, paragraph
        return 5 if CLASS.get(n) != 'CODE' and n not in ('XI', 'YI') and a % 4 == 0 else 1

    ob = Obj(p.names[m])
    ob.out.append(rec(0x88, b'\x80\x9e'))                    # DOSSEG: code, data, BSS, STACK in that order
    if not m:                                                # the run order is the order WLINK hears
        lead = [ob.segdef(n, 'DATA', 0) for n in RUNS[1:4]]
        ob.grpdef('DGROUP', lead)
    # (a data segment on a multiple of 4 is dword-aligned: the module before it can end off one)
    segs = [(ob.segdef(n, CLASS.get(n, 'DATA'), size, combine=5 if n == 'STACK' else 2,
                       align=align(n, a)), n, a, a + size)
            for n, a, size in p.ranges[m]]
    if not segs:                                             # seg386: WLINK only lists a module with a segment
        ob.segdef('_TEXT', 'CODE', 0)
    dg = [s[0] for s in segs if CLASS.get(s[1]) != 'CODE']
    if dg:
        ob.grpdef('DGROUP', dg)
    flat = ob.grpdef('FLAT', [])

    def where(t):
        return next((s for s in segs if s[2] <= t < s[3]), None)
    for obj, off, mod, kind, nm in p.pubs:                   # one record each: their order is the program's
        if mod != m:
            continue
        a = p.base[obj - 1] + off
        s = where(a) or next((s for s in segs if s[3] == a), None)
        if s:
            ob.out.append(rec(0xB7 if kind & 1 else 0x91,
                              bytes([0, s[0]]) + name(nm) + struct.pack('<I', a - s[2]) + b'\0'))
        elif nm:
            raise SystemExit('%s: public %s at %#x is outside its ranges' % (p.names[m], nm, a))
    sites = [s for s in p.order if where(s)]
    exts, tgt = [], {}
    for s in sites:
        t = p.fix[s]
        w = where(t)
        if w:
            tgt[s] = (w[0], t - w[2])
        else:
            a, nm = p.nearest(t)
            if nm not in exts:
                exts.append(nm)
            tgt[s] = (('ext', exts.index(nm) + 1), t - a)
    if exts:
        ob.extdef(exts)
    for si, n, lo, hi in segs:
        if CLASS.get(n) in ('BSS', 'STACK'):
            continue
        i = 0 if CLASS.get(n) == 'CODE' else 1
        a, cut = lo, sorted(s for s in sites if lo <= s < hi)
        for s in cut + [hi]:
            while a < s:
                e = min(s, a + 1024)
                ob.ledata(si, a - lo, p.img[i][a - p.base[i]:e - p.base[i]], [], flat)
                a = e
            a = max(a, s + 4)
    for s in dict.fromkeys(sites):
        si, _, lo, _ = where(s)
        to, add = tgt[s]
        ob.ledata(si, s - lo, struct.pack('<I', add & 0xFFFFFFFF), [(0, to)], flat)
    ep = where(p.base[0] + p.le.eip)
    ob.modend((flat, ep[0], p.base[0] + p.le.eip - ep[2]) if ep else None)
    return b''.join(ob.out)


def records(raw):
    q = 0
    while q < len(raw):
        n = struct.unpack_from('<H', raw, q + 1)[0]
        yield raw[q], raw[q + 3:q + 2 + n]
        if raw[q] in (0x8A, 0x8B):
            return
        q += 3 + n


def misfit(p, m, path):
    """why the object at path cannot be module m, or None: sizes, bytes, fixup sites and publics"""
    raw = open(path, 'rb').read()
    segs, _, _ = info(path)
    (_, recs), = list(L.modules(raw))
    bufs = L.code_of(recs, only_code=False)
    want = {n: (a, size) for n, a, size in p.ranges[m]}
    text = [n for n, c, z in segs if c.upper() == 'CODE' and z]
    if len([n for n in text if n != 'BEGTEXT']) > 1:
        return 'two code segments'
    prog = lambda n: '_TEXT' if n in text and n != 'BEGTEXT' else n    # the program's name for a segment
    seen = set()
    for n, c, z in segs:
        if not z:
            continue
        g = prog(n)
        if g not in want:
            return 'the module has no %s' % n
        a, size = want[g]
        i = 0 if n in text else 1
        q = a - p.base[i]
        # (a range counts the padding up to the next module, zeros)
        if not (z == size or z < size < z + 16 and not any(p.img[i][q + z:q + size])):
            return '%s is %d bytes, want %d' % (n, z, size)
        seen.add(g)
        if c.upper() in ('BSS', 'STACK') or n not in bufs:
            continue
        buf, mask = bufs[n]
        d = [k for k in range(len(buf)) if not mask[k] and buf[k] != p.img[i][q + k]]
        if d:
            return '%s: %d bytes differ, first at %#x' % (n, len(d), a + d[0])
        ours = {a + off for seg, off, loc, selfrel, *_ in L.fixups_of(recs, only_code=False)
                if seg == n and loc == 9 and not selfrel}
        if ours != {x for x in p.fix if a <= x < a + size}:
            return '%s: fixup sites differ' % n
    if set(want) - seen:
        return 'it has no %s' % ' '.join(sorted(set(want) - seen))
    ours = [(nm, off, t in (0xB6, 0xB7), names) for t, names, nm, off in publics(raw, segs)]
    game = [(nm, p.base[o - 1] + off, bool(k & 1)) for o, off, mod, k, nm in p.pubs if mod == m]
    mine = [(nm, want[prog(sg)][0] + off, loc) for nm, off, loc, sg in ours if prog(sg) in want]
    if mine != game:
        x = next(((u, g) for u, g in zip(mine, game) if u != g), (mine[len(game):][:1], game[len(mine):][:1]))
        return 'publics: %d, want %d; first difference %s' % (len(mine), len(game), x)
    return None


def publics(raw, segs):
    """[(record type, segment name, public, offset)] in the order of the records"""
    out = []
    for t, b in records(raw):
        if t not in (0x90, 0x91, 0xB6, 0xB7):
            continue
        q = 4 if b[0] == 0 and b[1] == 0 else 2
        for w in ((4, 2) if t & 1 else (2, 4)):
            r, items = q, []
            while r < len(b):
                n = b[r]
                if r + 1 + n + w + 1 > len(b):
                    break
                items.append((t, segs[b[1] - 1][0] if b[1] else None, b[r + 1:r + 1 + n].decode('latin1'),
                              int.from_bytes(b[r + 1 + n:r + 1 + n + w], 'little')))
                r += n + w + 2
            if r == len(b):
                out += items
                break
    return out


def adopt(p, m, path):
    """a real object under the module's own name, its externals under the program's names"""
    segs, pubs, _ = info(path)
    raw = open(path, 'rb').read()
    (_, recs), = list(L.modules(raw))
    bufs = L.code_of(recs, only_code=False)
    text = [s[0] for s in segs if s[1].upper() == 'CODE' and s[2]]
    own = {n for _, _, n in pubs} | set(info.local)
    at = {n: a for n, a, _ in p.ranges[m]}
    want = {}
    for seg, off, loc, selfrel, kind, nm, disp in L.fixups_of(recs, only_code=False):
        if kind != 'ext' or loc != 9 or nm in own or seg not in at:
            continue
        i = 0 if seg in text else 1
        g = at[seg] + off
        if selfrel:
            t = g + 4 + struct.unpack_from('<I', p.img[i], g - p.base[i])[0] - disp
        elif g in p.fix:
            t = p.fix[g] - struct.unpack_from('<i', bytes(bufs[seg][0]), off)[0] - disp
        else:
            raise SystemExit('%s: %s at %#x: the program has no fixup there' % (path, nm, g))
        want.setdefault(nm, set()).add(t & 0xFFFFFFFF)
    ren = {}
    for nm, ts in want.items():
        if len(ts) != 1:
            raise SystemExit('%s: %s is at %s' % (path, nm, ' '.join('%#x' % t for t in sorted(ts))))
        t, = ts
        if p.pubat.get(nm) == t:
            continue
        there = [n for n, a in p.pubat.items() if a == t]
        if not there:
            raise SystemExit('%s: %s is at %#x, where the program has no public' % (path, nm, t))
        ren[nm] = there[0]
    out = []
    for t, body in records(raw):
        if t == 0x80:
            body = name(p.names[m])
        elif t == 0x8C and ren:
            q, b = 0, b''
            while q < len(body):
                n = body[q + 1:q + 1 + body[q]].decode('latin1')
                q += 1 + body[q]
                b += name(ren.get(n, n)) + body[q:q + 1]     # a type index of 0
                q += 1
            body = b
        out.append(rec(t, body))
    return b''.join(out), ren


def unusable(p, m, path):
    why = misfit(p, m, path)
    if not why:
        try:
            adopt(p, m, path)
        except SystemExit as e:                      # (cstrt386 names _end, which only WLINK defines)
            why = str(e)
    return why


def main():
    p, out, real, bad = Program(sys.argv[1]), sys.argv[2], {}, []
    os.makedirs(out, exist_ok=True)
    for i, a in enumerate(sys.argv):
        if a == '--obj':
            f, what = sys.argv[i + 1].split('=', 1)
            real[p.module(what)] = f
            why = misfit(p, p.module(what), f)
            if why:
                bad.append('%s cannot be %s: %s' % (f, what, why))
        elif a == '--try':                           # like --obj, but left out when it does not fit
            f, what = sys.argv[i + 1].split('=', 1)
            why = unusable(p, p.module(what), f)
            if why:
                print('%s: left to the game\'s bytes: %s' % (what, why))
            else:
                real[p.module(what)] = f
        elif a == '--lib':                           # library modules go in by name, when they fit
            for nm, raw in raw_modules(open(sys.argv[i + 1], 'rb').read()):
                hit = [k for k, n in enumerate(p.names) if nm and n.lower() == nm.lower() and k not in real]
                if not hit:
                    continue
                f = os.path.join(out, 'L%03d.OBJ' % hit[0])
                open(f, 'wb').write(raw)
                try:
                    why = unusable(p, hit[0], f)
                except (IndexError, KeyError, struct.error) as e:
                    why = 'not understood (%r)' % e
                if not why:
                    real[hit[0]] = f
                else:
                    print('%s: left to the game\'s bytes: %s' % (nm, why))
    if bad:
        raise SystemExit('\n'.join(bad))
    short = {}
    for m, f in real.items():
        size = {}
        for n, c, z in info(f)[0]:
            size['_TEXT' if c.upper() == 'CODE' and n != 'BEGTEXT' else n] = z
        short.update((a + n, n - size.get(sg, n)) for sg, a, n in p.ranges[m])
    files = []
    for m, nm in enumerate(p.names):
        raw, ren = adopt(p, m, real[m]) if m in real else (carve(p, m, short), {})
        if ren:
            print('%s: externals renamed: %s' % (nm.split('\\')[-1], ', '.join('%s -> %s' % q for q in sorted(ren.items()))))
        files.append('%c%03d.OBJ' % ('R' if m in real else 'C', m))
        open(os.path.join(out, files[-1]), 'wb').write(raw)
    open(os.path.join(out, 'FILES.LNK'), 'w').write(''.join('file %s\n' % f for f in files))
    n = sum(size for m in real for s, a, size in p.ranges[m] if CLASS.get(s) == 'CODE')
    print('%d modules, %d of them real objects (%d of %d code bytes)' % (len(files), len(real), n, len(p.img[0])))


if __name__ == '__main__':
    main()
