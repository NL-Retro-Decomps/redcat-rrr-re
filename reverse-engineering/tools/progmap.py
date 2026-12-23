#!/usr/bin/env python3
"""progmap.py: how much of a program's code do we already have? One owner for every byte of PROG's code object.

usage: progmap.py PROG [--tsv OUT]      PROG: rrrmenu or intro (.work/iso/PROG.EXE, .work/le/PROG.*)

Exact: a function of RRR, REKEN, RKLEUR or topo (cut at its names and debug publics) or a module of the Watcom 10.6 and
Fastgraph libraries, found byte for byte with fixups masked (modmatch.py's find, which also wants the same fixup sites).
Near: what is left, per function start (analysis/PROG_funcs.tsv and call targets), is compared with every function of
RRR and REKEN as instructions without addresses: the best ratio and its name. Only a guide, not evidence of identity.
Control: `progmap.py reken` must leave next to nothing as new.
Classes: rrr, reken (the games' own code, source in src/), davilex (WINLIB, SOUNDLIB, smacker.c: source in src/lib/),
sibling (only in RKLEUR or topo, no source here), clib math emu startup fastgraph smacker (bought libraries), new.
"""
import collections
import difflib
import os
import re
import subprocess
import sys
from multiprocessing import Pool

import capstone

import libmap
import modmatch
import wdbg

ROOT = libmap.ROOT
AN = os.path.join(ROOT, 'reverse-engineering', 'analysis')
MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
exe = lambda p: os.path.join(ROOT, '.work/iso/%s.EXE' % p.upper())
RANK = ['rrr', 'reken', 'davilex', 'startup', 'clib', 'math', 'emu', 'fastgraph', 'smacker', 'sibling']


def rrr_pieces():
    """[(start, end, class, name)] of RRR.EXE: its named functions, then the library map's rows"""
    names = {}
    for l in open(os.path.join(AN, 'rrr_names.txt')):
        m = re.match(r'0x([0-9a-f]+)\s+(\S+)', l)
        if m and 0x10000 <= int(m[1], 16) < libmap.CODE_END:
            names.setdefault(int(m[1], 16), m[2])
    rows = [l.rstrip('\n').split('\t') for l in open(os.path.join(AN, 'rrr_libmap.tsv')) if not l.startswith('#')]
    cls = {}
    for s, e, n, c, v, name in rows:
        c = {'winlib': 'davilex', 'soundlib': 'davilex', 'davilex-diff': 'davilex', 'davilex-asm': 'davilex', 'unknown': 'davilex'}.get(c, c)
        cls[int(s, 16)] = (int(e, 16), c, name)
    cuts = sorted(set(names) | set(cls) | {libmap.CODE_END})
    out, own = [], None
    for a, b in zip(cuts, cuts[1:]):
        if a >= libmap.LIB_START:
            own = cls.get(a, own)
        c = 'rrr' if a < libmap.LIB_START else own[1]
        out.append((a, b, c, names.get(a) or (own[2] if own else '')))
    return out


def debug_pieces(path, tag):
    secs = wdbg.decode(path)[2]
    mods, gbls = secs[0][1], sorted({off: n for seg, off, m, k, n in secs[0][2] if seg == 1}.items())
    out = []
    for seg, off, size, m in secs[0][3]:
        if seg != 1:
            continue
        cuts = [off] + [o for o, _ in gbls if off < o < off + size] + [off + size]
        c = libmap.klass(mods[m][1])
        own = 'PROG' in mods[m][1].upper().split('\\')
        c = tag if own else 'davilex' if c in ('winlib', 'soundlib', 'davilex-asm') else c
        if tag not in ('reken',) and c in (tag, 'davilex'):
            c = 'sibling'
        for a, b in zip(cuts, cuts[1:]):
            out.append((a, b, c, mods[m][1].split('\\')[-1] + ' ' + dict(gbls).get(a, '')))
    return out


def tokens(base, img, a, b):
    out = []
    for i in MD.disasm(img[a - base:b - base], a):
        if i.mnemonic[0] == 'j' or i.mnemonic == 'call':
            out.append(i.mnemonic if i.op_str.startswith('0x') else i.mnemonic + ' ' + re.sub('0x[0-9a-f]{5,}', 'A', i.op_str))
        else:
            out.append(i.mnemonic + ' ' + re.sub('0x[0-9a-f]{5,}', 'A', i.op_str))
    return out


def split(base, img, a, b):
    """function starts in a..b: a, and what follows a ret when no branch of the range lands there"""
    ins = list(MD.disasm(img[a - base:b - base], a))
    to = {int(i.op_str, 16) for i in ins if i.mnemonic[0] == 'j' and i.op_str.startswith('0x')}
    return [a] + [i.address + i.size for i in ins if i.mnemonic == 'ret' and a < i.address + i.size < b
                  and i.address + i.size not in to]


def best(job):
    a, t = job
    r, name = 0, ''
    ct = collections.Counter(t)
    for u, cu, n in _known:
        if not len(t) / 2 <= len(u) <= len(t) * 2:
            continue
        up = 2 * sum((ct & cu).values()) / (len(t) + len(u))
        if up <= r:
            continue
        q = difflib.SequenceMatcher(None, t, u, autojunk=False).ratio()
        if q > r:
            r, name = q, n
    return a, r, name


def _init(known):
    global _known
    _known = known


def main():
    prog = sys.argv[1].lower()
    dbase, dimg, dsites = modmatch.load(exe(prog))
    end = dbase + len(dimg)
    srcs = [('rrr', exe('rrr'), rrr_pieces())]
    for tag, p in [('reken', exe('reken'))] + [(t, os.path.join(ROOT, p)) for t, p in libmap.SIBLINGS]:
        srcs.append((tag, p, debug_pieces(p, tag)))
    spans, known, multi = [], [], 0
    for tag, p, pieces in srcs:
        base, img, sites = modmatch.load(p)
        off = 0 if tag == 'rrr' else base          # wdbg gives offsets in the code object
        for a, b, c, n in pieces:
            a, b = a + off, b + off
            if tag in ('rrr', 'reken') and b - a >= 16:
                known.append((tag, c, n, tokens(base, img, a, b)))
            if b - a < 12:
                continue
            by, mask, fix = modmatch.pattern(base, img, sites, a, b - a)
            if sum(mask) < 10:
                continue
            hits = modmatch.find(by, mask, fix, dbase, dimg, dsites)
            multi += len(hits) > 1
            for h in hits:
                spans.append((h, h + b - a, c, n.strip(), tag))
    for c, lib in libmap.LIBS:
        out = subprocess.run([libmap.PY, os.path.join(libmap.TOOLS, 'wc', 'libmatch.py'), '-l', prog, lib], capture_output=True, text=True).stdout
        for l in out.splitlines():
            m = re.match(r'\s+0x([0-9a-f]+)\s+(\d+)\s+(\S+)$', l)
            # 10.6's cstrt386 is not the games' and is nearly all masked: its hit lies over the program's own first functions
            if m and int(m[2]) >= 12 and m[3] != 'cstrt386':
                spans.append((int(m[1], 16), int(m[1], 16) + int(m[2]), libmap.klass(m[3], c), m[3], 'lib'))
    owner = [None] * len(dimg)
    # longest first: a chance hit of a short piece must not block the function around it
    for s, e, c, n, v in sorted(spans, key=lambda t: (t[0] - t[1], RANK.index(t[2]))):
        if all(owner[x - dbase] is None for x in range(s, e)):
            for x in range(s, e):
                owner[x - dbase] = (c, n, v)
    # function starts in what is left
    starts = {int(l.split('\t')[0], 16) for l in open(os.path.join(AN, prog + '_funcs.tsv')) if l.startswith('0x')}
    x = 0
    while x < len(dimg):                           # a gap starts after an owned run
        if owner[x] is None and (x == 0 or owner[x - 1] is not None):
            starts.add(dbase + x)
        x += 1
    starts = sorted(s for s in starts if dbase <= s < end)
    gaps = []
    for s, e in zip(starts, starts[1:] + [end]):
        if owner[s - dbase] is None:
            b = s
            while b < e and owner[b - dbase] is None:
                b += 1
            if any(dimg[s - dbase:b - dbase]):
                cuts = split(dbase, dimg, s, b)
                gaps += zip(cuts, cuts[1:] + [b])
            else:
                for y in range(s, b):
                    owner[y - dbase] = ('padding', '', '-')
    ks = [(t, collections.Counter(t), '%s:%s:%s' % (tag, c, n)) for tag, c, n, t in known]
    with Pool(6, _init, (ks,)) as p:
        near = {a: (r, n) for a, r, n in p.map(best, [(s, tokens(dbase, dimg, s, e)) for s, e in gaps], chunksize=4)}
    rows = []
    for s, e in gaps:
        r, n = near[s]
        rows.append((s, e, 'near' if r >= .8 and e - s >= 16 else 'new', '%.2f %s' % (r, n), '-'))
    a = 0
    while a < len(owner):
        b = a
        while b < len(owner) and owner[b] == owner[a]:
            b += 1
        if owner[a]:
            rows.append((dbase + a, dbase + b) + owner[a])
        a = b
    rows.sort()
    if '--tsv' in sys.argv:
        with open(sys.argv[sys.argv.index('--tsv') + 1], 'w') as f:
            f.write('# start\tend\tbytes\tclass\tfound in\tname, or best ratio and its name   (tools/progmap.py %s)\n' % prog)
            for s, e, c, n, v in rows:
                f.write('%#07x\t%#07x\t%d\t%s\t%s\t%s\n' % (s, e, e - s, c, v, n))
    tot, cnt = collections.Counter(), collections.Counter()
    for s, e, c, n, v in rows:
        tot[c] += e - s
        cnt[c] += 1
    print('%s: %d code bytes, %d pieces with several equal hits' % (prog, len(dimg), multi))
    for c, n in tot.most_common():
        print('  %-10s %7d bytes %5.1f%%  %4d pieces' % (c, n, 100 * n / len(dimg), cnt[c]))


if __name__ == '__main__':
    main()
