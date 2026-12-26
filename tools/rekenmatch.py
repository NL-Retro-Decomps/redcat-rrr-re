#!/usr/bin/env python3
"""rekenmatch.py: how much of REKEN.EXE our src/ already rebuilds.

usage: rekenmatch.py [-v]      (after src/check.sh and src/reken/check.sh, whose objects it reads)

REKEN.EXE's debug info names every public function and the code range of every module, so this list is
the program's own, not a scan. Each function is compared with the functions of our objects at its
address: bytes with the fixup bytes masked, and the 32-bit absolute fixups at the same places as the
game's LE fixups. A function of the same name is tried first, then any of the same length from 20 bytes
(shorter ones agree by accident: a 6-byte setter is any 6-byte setter). Where a fixup points is not
checked here. A static
function has no name in the debug info: its bytes count with the public one before it. Bytes ahead of a
module's first public (invoer.c's string initialisers) are left out.

As a module: main() prints one line per module; functions() gives [(address, size, module, name, by)]
with by = 'OBJECT:function' that has the same bytes, or None.
"""
import glob
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, 'wc'))
import leparse              # noqa: E402
import libmatch as L        # noqa: E402
import objmatch as M        # noqa: E402
import wdbg                 # noqa: E402
import io                   # noqa: E402
import contextlib           # noqa: E402

ROOT = os.path.dirname(os.path.dirname(HERE))
EXE = os.path.join(ROOT, '.work', 'iso', 'REKEN.EXE')


def debug_lines(what):
    out, argv = io.StringIO(), sys.argv
    sys.argv = ['wdbg.py', EXE, what]
    try:
        with contextlib.redirect_stdout(out):
            wdbg.main()
    finally:
        sys.argv = argv
    return [l.split('\t') for l in out.getvalue().splitlines() if not l.startswith('#')]


def owner(module):
    if module.upper().startswith('C:\\WORK'):
        return 'game'
    if module.upper().startswith('C:\\PROTMOD') or module in ('doscalls.asm', 'cpy.asm'):
        return 'davilex'
    return 'other'                   # Watcom's libraries and Fastgraph: linked, not rewritten


def functions():
    le = leparse.LE(open(EXE, 'rb').read())
    o = le.objects[0]
    code, base = le.object_image(o), o['base']
    sites = {base + k * le.page_size + so for k in range(o['page_count'])
             for st, so, _, _ in le.fixups(o['page_index'] + k)}
    ranges = {}
    for _, at, size, mod, name in debug_lines('addrs'):
        if at.startswith('1:') and int(size, 16):
            a = int(at[2:], 16)
            ranges.setdefault(int(mod), []).append((a, a + int(size, 16), name))
    pubs = {}
    for _, at, mod, _, name in debug_lines('globals'):
        if at.startswith('1:'):
            pubs.setdefault(int(mod), {}).setdefault(int(at[2:], 16), name)

    ours, bylen = {}, {}
    paths = sorted(glob.glob(os.path.join(ROOT, '.work', 'src', '*.OBJ')))
    latest = os.path.join(ROOT, '.work', 'reken', 'latest')
    if os.path.exists(latest):
        paths = sorted(glob.glob(os.path.join(ROOT, open(latest).read().strip(), '*.OBJ'))) + paths
    for path in paths:
        (_, recs), = list(L.modules(open(path, 'rb').read()))
        segs = L.code_of(recs)
        fix = {(f[0], f[1]) for f in L.fixups_of(recs) if f[2] == 9 and not f[3]}
        ps = sorted(p for p in M.publics(recs) if p[0] in segs)
        for seg, off, name in ps:
            buf, mask = segs[seg]
            end = min([p[1] for p in ps if p[0] == seg and p[1] > off] + [len(buf)])
            f = ('%s:%s' % (os.path.basename(path)[:-4], M.plain(name)), bytes(buf[off:end]),
                 bytes(mask[off:end]), {a - off for s, a in fix if s == seg and off <= a < end})
            ours.setdefault(name.strip('_').lower(), []).append(f)
            bylen.setdefault(end - off, []).append(f)

    def same(f, a, size):
        _, buf, mask, fx = f
        return (len(buf) == size and all(m or x == y for x, y, m in zip(buf, code[a:a + size], mask))
                and fx == {s - base - a for s in range(base + a, base + a + size) if s in sites})
    out = []
    for mod, rs in sorted(ranges.items()):
        for lo, hi, name in rs:
            starts = sorted(a for a in pubs.get(mod, {}) if lo <= a < hi) or [lo]
            for a, b in zip(starts, starts[1:] + [hi]):
                fn = pubs.get(mod, {}).get(a, '?')
                cand = ours.get(fn.strip('_').lower(), []) + (bylen.get(b - a, []) if b - a >= 20 else [])
                by = next((f[0] for f in cand if same(f, a, b - a)), None)
                out.append((base + a, b - a, name, fn, by))
    return sorted(out)


def main():
    fs = functions()
    for own, title in (('game', "the game's own modules"), ('davilex', "Davilex's libraries")):
        rows = [f for f in fs if owner(f[2]) == own]
        hit = [f for f in rows if f[4]]
        print('%s: %d of %d functions, %d of %d bytes' % (title, len(hit), len(rows),
                                                          sum(f[1] for f in hit), sum(f[1] for f in rows)))
        mods = []
        for f in rows:
            if f[2] not in mods:
                mods.append(f[2])
        for m in mods:
            r = [f for f in rows if f[2] == m]
            h = [f for f in r if f[4]]
            print('  %#x  %-46s %3d of %3d functions  %6d of %6d bytes' % (
                r[0][0], m, len(h), len(r), sum(f[1] for f in h), sum(f[1] for f in r)))
            if '-v' in sys.argv:
                for a, n, _, name, by in r:
                    print('      %#x %5d  %-32s %s' % (a, n, name, by or '-'))
    print('Watcom and Fastgraph: %d bytes, linked from their libraries' % sum(f[1] for f in fs if owner(f[2]) == 'other'))


if __name__ == '__main__':
    main()
