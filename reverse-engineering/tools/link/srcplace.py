#!/usr/bin/env python3
"""srcplace.py: which src/ objects can be linked as themselves, and their blob.py --obj arguments.

usage: srcplace.py FILE.OBJ ...     (check.sh leaves them in .work/src)

An object can take the place of the game's bytes when its whole _TEXT, fixup bytes masked, is in the
game's code object at one address, the game's LE fixups there are exactly its own (32-bit offsets
only: a call is self-relative and has no LE record), and dataplace.py finds one address for every
data segment. stdout gets the arguments, stderr one line per object with the reason when it cannot.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import dataplace as D                    # noqa: E402  (sets the path to tools/ and tools/wc)
from dataobj import game_image           # noqa: E402
L = D.L


# Segments that no fixup reaches. TRACKER's _BSS is the unused `error`; the modules around it in the link order
# leave exactly its 4 bytes free: hook387's _BSS ends at 0x84ec8, inirmsel's starts at 0x84ecc. In INTRO.EXE and RRRMENU.EXE it is
# where read.c's fixups for `error` go.
UNREACHED = {'RRR': {'TRACKER.OBJ': {'_BSS': 0x84ec8}},
             'INTRO': {'TRACKER.OBJ': {'_BSS': 0x5f890}},
             'RRRMENU': {'TRACKER.OBJ': {'_BSS': 0x624b0}}}.get(D.PROG, {})


def text_of(path):
    segs, _, _ = D.info(path)
    (_, recs), = list(L.modules(open(path, 'rb').read()))
    nm = [n for n, c, s in segs if c.upper() == 'CODE'][0]
    buf, mask = L.code_of(recs, only_code=False)[nm]
    abs_ = {at for seg, at, loc, selfrel, *_ in L.fixups_of(recs, only_code=False)
            if seg == nm and loc == 9 and not selfrel}
    return bytes(buf), bytes(mask), abs_


def best_run(buf, omask, img, near):
    """the first differing offset at the base most of the object agrees with (why it is refused)"""
    diff = [i for i in range(len(buf)) if not omask[i] and buf[i] != img[near + i]]
    return diff


def main():
    tgt = D.le_targets()
    dbase, dimg, dmask = game_image(2)
    cbase, cimg, cmask = game_image(1)
    out = []
    for path in sys.argv[1:]:
        nm = os.path.basename(path)
        buf, omask, sites = text_of(path)
        hits = [cbase + h for h in D.search(cimg, bytes(len(cimg)), buf, omask)]
        if len(hits) != 1:
            print('%-14s NO    %d places hold its %d code bytes' % (nm, len(hits), len(buf)), file=sys.stderr)
            continue
        at = hits[0]
        game = {s - at for s in tgt if at <= s < at + len(buf)}
        if game != sites:
            print('%-14s NO    fixup sites differ at %#x: ours only %s, game only %s'
                  % (nm, at, [hex(at + s) for s in sorted(sites - game)][:4],
                     [hex(at + s) for s in sorted(game - sites)][:4]), file=sys.stderr)
            continue
        try:
            addrs, how, want, _ = D.place(path, at, tgt, dimg, dmask, dbase)
        except SystemExit as e:
            print('%-14s NO    %#x: %s' % (nm, at, e), file=sys.stderr)
            continue
        for n, v in UNREACHED.get(nm, {}).items():
            if n in want:
                addrs.setdefault(n, v)
        if len(addrs) != len(want):
            print('%-14s NO    %#x: no address for %s' % (nm, at, ', '.join(
                '%s (%s)' % (n, how[n]) for n in want if n not in addrs)), file=sys.stderr)
            continue
        print('%-14s yes   %#x-%#x %s' % (nm, at, at + len(buf), ' '.join(
            '%s=%#x' % (n, addrs[n]) for n in want)), file=sys.stderr)
        out.append('--obj %s@%x%s' % (path, at, ''.join(',%s=%x' % (n, addrs[n]) for n in want)))
    print('\n'.join(out))


if __name__ == '__main__':
    main()
