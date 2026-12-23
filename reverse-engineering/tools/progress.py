#!/usr/bin/env python3
"""progress.py: writes PROGRESS.md, how much of RRR.EXE is rebuilt from C.

usage: reverse-engineering/tools/progress.py [--out FILE]

Builds src/ with src/check.sh and compares it the same way: a function counts as done only when
our compiled bytes equal the game's (fixup bytes masked, fixup targets checked). Near misses get
their remaining instruction rows from tools/wc/fndiff.py. Functions of the game's own C that src/rrr.c
does not have yet come from tools/funcs.py's list (reverse-engineering/analysis/rrr_funcs.tsv) and the
names file, named from reverse-engineering/analysis/rrr_names.txt. Subsystems come from
reverse-engineering/analysis/rrr_subsystems.txt. The library rows come from tools/libmap.py, which
it reruns to regenerate reverse-engineering/analysis/rrr_libmap.tsv (Watcom 10.6's libraries via
tools/wc/libmatch.py, REKEN's debug-info modules via tools/modmatch.py, the Smacker player).

It also writes docs/RRRPROGRESS.HTML (every function of the game's own C, searchable and filterable,
with its instruction diff against the game; the layout of wacky-re's report, template
tools/progress.html), docs/RRRLIBPROGRESS.HTML (the same for the Davilex library functions) and
docs/RRRPROGRESS.SVG and docs/RRRLIBPROGRESS.SVG (the README's progress badges: the game's own
C, and the Davilex SOUNDLIB/WINLIB functions in src/lib/), and refreshes the summary between the
README's `<!-- progress -->` and `<!-- /progress -->` markers.

REKEN.EXE's own modules (src/reken/) come from src/reken/check.sh and tools/rekenmatch.py, whose list
of functions is the program's debug info: docs/REKENPROGRESS.HTML and .SVG, and a part of PROGRESS.md.
INTRO.EXE and RRRMENU.EXE have no debug info: their list is what src/intro/check.sh and
src/rrrmenu/check.sh compare (docs/INTROPROGRESS.*, docs/RRRMENUPROGRESS.*).
"""
import base64
import difflib
import json
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TOOLS = os.path.join(ROOT, 'reverse-engineering', 'tools')
ANALYSIS = os.path.join(ROOT, 'reverse-engineering', 'analysis')
sys.path.insert(0, os.path.join(TOOLS, 'wc'))
sys.path.insert(0, TOOLS)
from lelib import Image      # noqa: E402
from entries import sweep    # noqa: E402
PY = os.path.join(ROOT, '.work', 'venv', 'bin', 'python')
WLIB = os.path.join(ROOT, '.work', 'watcom', 'dos', 'C', 'WATCOM', 'LIB386')

# RRR.EXE's code object (MATCHING.md, "The target"): BEGTEXT, the game's own modules, then the
# library modules in the order WLINK pulled them in
C_START, LIB_START, CODE_END = 0x10010, 0x1B916, 0x10000 + 0x31430


def run(args, **kw):
    return subprocess.run(args, cwd=ROOT, capture_output=True, text=True, **kw).stdout


def names_file():
    out = {}
    for line in open(os.path.join(ANALYSIS, 'rrr_names.txt')):
        f = line.split('#')[0].split()
        if len(f) >= 2 and f[0].startswith('0x'):
            out.setdefault(int(f[0], 16), f[1])
    return out


def nearmiss_notes():
    """Game address -> the hand-kept status text of its src/nearmiss.txt line (MATCH/SKIP/LAYOUT/ASM)."""
    out, cur = {}, None
    for line in open(os.path.join(ROOT, 'src', 'nearmiss.txt')):
        if line[:1].isspace():                                   # wrapped status text
            if cur is not None and line.strip():
                out[cur] += ' ' + line.strip()
            continue
        f = line.split()
        at = next((i for i in range(min(5, len(f))) if re.fullmatch(r'0x[0-9a-f]+', f[i])), None)
        if at is not None and len(f) > at + 2:
            cur = int(f[at], 16)
            out[cur] = ' '.join(f[at + 2:])
        else:
            cur = None
    return out


def subsystems():
    order, of = [], {}
    cur = None
    for line in open(os.path.join(ANALYSIS, 'rrr_subsystems.txt')):
        line = line.strip()
        if line.startswith('## '):
            cur = line[3:].strip()
            order.append(cur)
            continue
        line = line.split('#')[0].strip()
        if line and cur:
            for n in line.split():
                of[n] = cur
    return order, of


def align_all(near, prog='rrr', objdir=os.path.join(ROOT, '.work', 'src')):
    """For each near miss {addr: name}: our instructions and the game's aligned as fndiff.py does,
    the count of differing rows, the similarity ratio and diff hunks with 3 rows of context."""
    import fndiff as F
    import libmatch as L
    import objmatch as M
    meta = json.load(open(os.path.join(ROOT, '.work', 'le', prog + '.json')))
    code = open(os.path.join(ROOT, '.work', 'le', prog + '.obj1.bin'), 'rb').read()
    cbase = meta['objects'][0]['base']
    import glob
    objs = []
    for path in sorted(glob.glob(os.path.join(objdir, '*.OBJ'))):
        (_, recs), = list(L.modules(open(path, 'rb').read()))
        segs = L.code_of(recs)
        objs.append((segs, sorted(p for p in M.publics(recs) if p[0] in segs)))
    out = {}
    for addr, name in near.items():
        hit = [(segs, pubs, p) for segs, pubs in objs for p in pubs if p[2] == name or M.plain(p[2]) == name]
        if not hit:
            continue
        segs, pubs, (seg, off, _) = hit[0]
        end = next((q[1] for q in pubs if q[0] == seg and q[1] > off), len(segs[seg][0]))
        buf, mask = segs[seg]
        ours = bytes(b if not mask[off + k] else 0x90 for k, b in enumerate(buf[off:end]))
        A = F.dis(ours, addr, addr + len(ours))
        B = F.dis(code[addr - cbase:addr - cbase + len(ours)], addr, addr + len(ours))
        ops = F.align([t[2] for t in B], [t[2] for t in A])
        d = F.rows(ops)
        eq = sum(i2 - i1 for t, i1, i2, j1, j2 in ops if t == 'equal')
        sm = difflib.SequenceMatcher(None, [], [])
        sm.get_opcodes = lambda: ops
        hunks = []
        for grp in sm.get_grouped_opcodes(3):
            h = []
            for t, i1, i2, j1, j2 in grp:
                if t == 'equal':
                    h += [[' ', B[i][0], A[j][0], B[i][2]] for i, j in zip(range(i1, i2), range(j1, j2))]
                else:
                    h += [['-', B[i][0], 0, B[i][2]] for i in range(i1, i2)]
                    h += [['+', 0, A[j][0], A[j][2]] for j in range(j1, j2)]
            hunks.append(h)
        out[addr] = {'d': d, 'i': eq + d, 'r': round(2.0 * eq / (len(A) + len(B)), 4), 'h': hunks}
    return out


def logo_png(name='redcat.png'):
    """A 200x170 transparent RGBA logo from docs/media: RedCat on his rocket kart (redcat.png), or the
    Davilex wordmark (davilex.png, from Davilex's 1997 A2 Racer intro via the Avid wiki)."""
    with open(os.path.join(ROOT, 'docs', 'media', name), 'rb') as f:
        return base64.b64encode(f.read()).decode()


def write_html(path, allf, sub_of, order, al, head, notes, title='RRR.EXE', logo='redcat.png',
               alt="RedCat on his rocket kart, the Start! button of the game's menu", src='src/rrr.c'):
    fs = []
    for a, n, s in allf:
        f = {'a': a, 'n': n, 's': s, 'sub': sub_of.get(n, 'unsorted')}
        if s == 'asm':
            f['t'] = notes.get(a, '')
        if s == 'near' and a in al:
            f.update(al[a])
        elif s == 'near':
            f.update({'d': 0, 'i': 0, 'r': 0.0, 'h': []})
        fs.append(f)
    subs = [g for g in order if any(f['sub'] == g for f in fs)]
    subs += ['unsorted'] if any(f['sub'] == 'unsorted' for f in fs) else []
    data = json.dumps({'commit': head, 'subsystems': subs, 'functions': fs}, separators=(',', ':'))
    t = open(os.path.join(TOOLS, 'progress.html')).read()
    for k, v in (('/*TITLE*/', title), ('/*ALT*/', alt), ('/*SRC*/', src), ('/*ICON*/', logo_png(logo))):
        t = t.replace(k, v)
    t = t.replace('/*DATA*/', data.replace('</', '<\\/'))
    open(path, 'w').write(t)


def write_readme(path, lines):
    """The summary between README.md's progress markers; the rest of the README is left alone."""
    t = open(path).read()
    m = re.search(r'(<!-- progress -->\n).*?(<!-- /progress -->)', t, re.S)
    if not m:
        print('%s: no <!-- progress --> markers, not updated' % os.path.relpath(path, ROOT))
        return
    open(path, 'w').write(t[:m.end(1)] + ''.join(x + '\n' for x in lines) + t[m.start(2):])


def write_svg(path, done, total, label='RRR.EXE', logo='redcat.png'):
    """A README badge: a logo, a label, and a bar filled to the byte-identical share."""
    pct = 100.0 * done / total
    w = 290 * pct / 100
    svg = (
        '<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" '
        'width="320" height="240" viewBox="0 0 320 240">\n'
        '<rect width="320" height="240" rx="8" fill="#01162b"/>\n'
        '<image x="85" y="8" width="150" height="128" style="image-rendering:pixelated" '
        'xlink:href="data:image/png;base64,%s"/>\n'
        '<text x="160" y="176" text-anchor="middle" font-family="monospace" font-weight="bold" font-size="22" '
        'fill="#e8c030">%s</text>\n'
        '<clipPath id="fill"><rect x="15" y="196" width="%.2f" height="24"/></clipPath>\n'
        '<rect x="15" y="196" width="290" height="24" fill="#000" stroke="#eef2f8" stroke-width="1.5"/>\n'
        '<text x="160" y="213" text-anchor="middle" font-family="monospace" font-weight="bold" font-size="14" '
        'fill="#eef2f8">%.1f%%</text>\n'
        '<g clip-path="url(#fill)"><rect x="15" y="196" width="290" height="24" fill="#e8c030"/>\n'
        '<text x="160" y="213" text-anchor="middle" font-family="monospace" font-weight="bold" font-size="14" '
        'fill="#01162b">%.1f%%</text></g>\n'
        '</svg>\n') % (logo_png(logo), label, w, pct, pct)
    open(path, 'w').write(svg)



def reken():
    """REKEN.EXE's own functions, [(address, name, size, module, status)] with the status of allf, and
    align_all()'s diffs. A module's functions count only when its fixup targets agree too."""
    import rekenmatch
    chk = run(['src/reken/check.sh'])
    if 'DATA: ' not in chk:
        sys.exit('src/reken/check.sh did not finish:\n' + chk[-2000:])
    if re.search(r'^  (WRONG|segment .*DISAGREES)', chk, re.M):
        sys.exit('src/reken/check.sh: a fixup target is wrong; not counted, fix it first')
    st = {int(a, 16): 'match' if k == 'MATCH at' else 'near' for k, a in re.findall(
        r'^\S+\s+\d+ bytes  (MATCH at|differs from) (0x[0-9a-f]+)', chk, re.M)}
    out = [(a, n.rstrip('_') if n != '?' else 'fn_%x' % a, size, mod.split('\\')[-1], st.get(a, 'none'))
           for a, size, mod, n, _ in rekenmatch.functions() if rekenmatch.owner(mod) == 'game']
    objs = os.path.join(ROOT, re.search(r'^BUILD: (\S+)', chk, re.M).group(1))   # not `latest`: another worktree may write it
    return out, align_all({a: n for a, n, _, _, s in out if s == 'near'}, 'reken', objs)


def program(prog):
    """INTRO.EXE's or RRRMENU.EXE's functions as src/<prog>/check.sh compares them, in the form of reken()."""
    chk = run(['src/%s/check.sh' % prog])
    if 'DATA: ' not in chk:
        sys.exit('src/%s/check.sh did not finish:\n%s' % (prog, chk[-2000:]))
    if re.search(r'^  (WRONG|segment .*DISAGREES)', chk, re.M):
        sys.exit('src/%s/check.sh: a fixup target is wrong; not counted, fix it first' % prog)
    objs = os.path.join(ROOT, re.search(r'^BUILD: (\S+)', chk, re.M).group(1))
    out, mods = [], []
    for name in os.listdir(objs):                 # which source each function is in, by our object's publics
        if name.endswith('.OBJ'):
            mods.append((name[:-4].lower() + '.c', own_functions(os.path.join(objs, name))))
    for name, size, kind, a in re.findall(
            r'^(\S+)\s+(\d+) bytes  (MATCH at|differs from|not found|FOUND at)(?: (0x[0-9a-f]+))?', chk, re.M):
        if not a or kind == 'FOUND at':
            sys.exit('src/%s/check.sh: %s has no address (analysis/%s_names.txt)' % (prog, name, prog))
        mod = [m for m, fs in mods if name in fs]
        if len(mod) != 1:
            sys.exit('src/%s: %s is in %s' % (prog, name, mod or 'no object'))
        out.append((int(a, 16), name.rstrip('_'), int(size), mod[0], 'match' if kind == 'MATCH at' else 'near'))
    out.sort()
    return out, align_all({a: n for a, n, _, _, s in out if s == 'near'}, prog, objs)


def own_functions(path):
    import libmatch as L
    import objmatch as M
    (_, recs), = list(L.modules(open(path, 'rb').read()))
    segs = L.code_of(recs)
    return {n for seg, off, n in M.publics(recs) if seg in segs}


def module_table(w, fns, pct, num):
    """PROGRESS.md's table per module; returns the modules in address order."""
    mods = []
    for f in fns:
        if f[3] not in mods:
            mods.append(f[3])
    w('| Module | Functions | Byte-identical | Near misses | Not written | Bytes done |')
    w('|---|---:|---:|---:|---:|---:|')
    for m in mods:
        fs = [f for f in fns if f[3] == m]
        ks = [f[4] for f in fs]
        w('| %s | %d | %d | %d | %d | %s of %s |' % (
            m, len(fs), ks.count('match'), ks.count('near'), ks.count('none'),
            num(sum(f[2] for f in fs if f[4] == 'match')), num(sum(f[2] for f in fs))))
    w('')
    return mods


# (src/ directory, file prefix in docs/, what it is, where its functions are, picture, what it shows)
SMALL = (('intro', 'INTRO', 'the intro film\'s player', '`src/intro/`',
          'intro.png', 'RedCat in his flying saucer, from the intro film'),
         ('rrrmenu', 'RRRMENU', 'the menu',
          '`src/rrrmenu/`, the form library in `src/lib/form/`, and `smacker.c` and `mouse.c` of `src/lib/` in its version',
          'menu.png', 'Brutus, as he stands in the menu'))


def main():
    out = os.path.join(ROOT, 'PROGRESS.md')
    if '--out' in sys.argv:
        out = sys.argv[sys.argv.index('--out') + 1]

    chk = run(['src/check.sh'])
    funcs = {}                                   # game address -> (name, size, matched)
    for name, size, kind, addr in re.findall(
            r'^(\S+)\s+(\d+) bytes  (MATCH at|differs from) (0x[0-9a-f]+)', chk, re.M):
        funcs[int(addr, 16)] = (name.rstrip('_'), int(size), kind == 'MATCH at')
    if not funcs:
        sys.exit('src/check.sh printed no comparisons:\n' + chk[-2000:])
    # src/lib/'s Davilex library modules compare past LIB_START: counted on their own (lib_rows),
    # so the headline stays the game's own C
    libfuncs = {a: v for a, v in funcs.items() if a >= LIB_START}
    allfuncs = funcs
    funcs = {a: v for a, v in funcs.items() if a < LIB_START}

    # the game's C functions src/rrr.c does not have: funcs.py's starts and the names file's
    # functions in the C range that fall inside none of ours
    named = names_file()
    calls_in = {}
    for line in open(os.path.join(ANALYSIS, 'rrr_funcs.tsv')):
        if line.startswith('0x'):
            f = line.split('\t')
            calls_in[int(f[0], 16)] = int(f[1])
    found = set(calls_in) | set(named)
    spans = sorted((a, a + s) for a, (_, s, _) in funcs.items())
    # funcs.py also seeds from a byte scan, so some of its starts are not entries at
    # all: the body before them runs straight through the address. Drop those, see
    # tools/entries.py. A start is an entry when something calls it, when the names
    # file has it, or when the code before it ends before it starts.
    img = Image('rrr')
    entries = {a for a in found if a in named or calls_in.get(a)} | set(funcs)
    missing = {}
    for a in sorted(found):
        if not C_START <= a < LIB_START or any(s <= a < e for s, e in spans):
            continue
        below = [e for e in entries if e < a]
        above = [e for e in found | set(funcs) if e > a]
        if below and above:
            ins, _blocks = sweep(img, max(below), min(above))
            if any(x < a < x + ins[x].size for x in ins):
                continue
        missing[a] = named.get(a, 'fn_%x' % a)

    notes = nearmiss_notes()          # an unwritten function can already carry a status (ASM:)
    al = align_all({a: n for a, (n, _, ok) in allfuncs.items() if not ok})
    rows = {a: v['d'] for a, v in al.items()}

    libmap = os.path.join(ANALYSIS, 'rrr_libmap.tsv')
    run([PY, os.path.join(TOOLS, 'libmap.py'), '--tsv', libmap], timeout=1200)
    owners, watcom_bytes = {}, 0
    libfn = {}                        # soundlib/winlib start -> (owner, module, name), from REKEN's, RKLEUR's or topo's debug info
    for line in open(libmap):
        if line.startswith('0x'):
            f = line.rstrip('\n').split('\t')
            owners[f[3]] = owners.get(f[3], 0) + int(f[2])
            if f[3] in ('soundlib', 'winlib'):
                path, name = f[5].rsplit(' ', 1)
                libfn[int(f[0], 16)] = (f[3], path.split('\\')[-1], name)
            if f[4] == 'libmatch' and f[3] in ('clib', 'math', 'emu', 'startup'):
                watcom_bytes += int(f[2])

    order, sub_of = subsystems()
    allf = [(a, n, 'match' if ok else 'near') for a, (n, _, ok) in funcs.items()]
    allf += [(a, n, 'asm' if notes.get(a, '').startswith('ASM') else 'none')
             for a, n in missing.items()]
    allf = [(a, n[1:] if n.startswith('_') and n[1:] in sub_of else n, s) for a, n, s in allf]   # cdecl's _
    allf.sort()
    total = len(allf)
    done = sum(1 for _, _, s in allf if s == 'match')
    near = sum(1 for _, _, s in allf if s == 'near')
    asm = sum(1 for _, _, s in allf if s == 'asm')
    unwritten = total - done - near - asm
    head = run(['git', 'rev-parse', '--short', 'HEAD']).strip()

    def pct(a, b):
        return '%.1f%%' % (100.0 * a / b) if b else '-'

    def num(x):
        return '{:,}'.format(x)

    c_bytes = sum(sz for _, (_, sz, ok) in allfuncs.items() if ok)

    def lib_label(a):
        o, m, _ = libfn.get(a, ('davilex-diff', '?', ''))
        return '%s %s' % ({'soundlib': 'SOUNDLIB', 'winlib': 'WINLIB'}.get(o, 'Davilex'), m)
    libl = sorted((a, n, 'match' if ok else 'near') for a, (n, _, ok) in libfuncs.items())

    def lib_status(owner):
        ks = [a for a, (o, _, _) in libfn.items() if o == owner]
        m_ = sum(1 for a in ks if a in libfuncs and libfuncs[a][2])
        n_ = sum(1 for a in ks if a in libfuncs and not libfuncs[a][2])
        return '; in `src/lib/`: %d of %d functions byte-identical, %d near misses' % (m_, len(ks), n_)
    whole = CODE_END - C_START
    overall = c_bytes + watcom_bytes

    L = []
    w = L.append
    w('# Progress')
    w('')
    w('How much of `RRR.EXE` (the race) is rebuilt from source. Generated by `reverse-engineering/tools/progress.py`')
    w('(do not edit by hand), measured at commit `%s`.' % head)
    w('')
    w('**%d of the %d functions known in the game\'s own code (C and two assembly blits) build to the original\'s exact bytes (%s).**'
      % (done, total, pct(done, total)))
    w('')
    w('Of RRR.EXE\'s code object after `BEGTEXT` (%s bytes), %s bytes (%s) are rebuilt byte for byte or '
      'identified as byte-identical Watcom library code.' % (num(whole), num(overall), pct(overall, whole)))
    w('')
    w('A function counts only when our build of `src/` (Watcom C/C++ 10.5, `-3r -s -ox`; WASM for `src/*.asm`) gives')
    w('the same bytes as the game at the same address, with every address it refers to checked as')
    w('well. A near miss compiles but its code still differs: the number is how many instructions')
    w('differ (`reverse-engineering/tools/wc/fndiff.py`). The list of functions not written yet comes')
    w('from a recursive-descent scan that finds about 60% of the code, so the total will grow.')
    w('')
    w('To search and filter the functions and see each near miss\'s diff, open')
    w('[`docs/RRRPROGRESS.HTML`](docs/RRRPROGRESS.HTML) (the game\'s own C) or')
    w('[`docs/RRRLIBPROGRESS.HTML`](docs/RRRLIBPROGRESS.HTML) (the Davilex libraries) in a browser.')
    w('')
    w('## RRR.EXE part by part')
    w('')
    w('| Part | Code | Status |')
    w('|---|---|---|')
    w('| The game\'s own C (sndman.c, main.c, new2io.c, order.c, shade.c, init.c, raceanim.c, heap.c, map.c, ...), `src/rrr.c` '
      '| 0x%05X-0x%05X, %s bytes | %d of %d functions byte-identical (%s), %d near misses, '
      '%d not written yet, %d assembly |'
      % (C_START, LIB_START - 1, num(LIB_START - C_START), done, total, pct(done, total), near,
         unwritten, asm))
    LIBROWS = [
        ('clib', 'Watcom C library (`CLIB3R.LIB` 10.6)', 'byte for byte against the LIB (a few small modules only via REKEN\'s copy); linked from the library, nothing to rewrite'),
        ('startup', 'Watcom start-up (cstrt386, cmain386, ...)', 'byte for byte against the LIB except cstrt386\'s _TEXT (725 B), which only matches REKEN\'s copy'),
        ('math', 'Watcom math library (`MATH387R.LIB`, `MATH3R.LIB` 10.6)', 'byte for byte'),
        ('emu', 'Watcom 387 emulator (emu387)', 'the same bytes as REKEN\'s emu387 module; 10.6\'s `EMU387.LIB` does not match it, so not counted above'),
        ('soundlib', 'Davilex SOUNDLIB (`C:\\PROTMOD\\SOUNDLIB\\wc32\\mod`: dma6.c, sndbuf.c, audio.c, read.c, ...)',
         'byte for byte the same as the copy in REKEN, Kleurboek (RKLEUR) or Stedentocht (topo), named by that program\'s debug info; C to rebuild'),
        ('winlib', 'Davilex WINLIB (`C:\\PROTMOD\\WINLIB\\mgl2\\fg2`: rctools.c, rcascii.c, mouse.c, ...)',
         'byte for byte the same as the copy in REKEN, Kleurboek (RKLEUR) or Stedentocht (topo), named by that program\'s debug info; C to rebuild'),
        ('davilex-diff', 'Davilex WINLIB/SOUNDLIB functions that differ from every sibling\'s copy (REKEN, RKLEUR, topo)',
         'owned by their source-file strings, not byte-matched; C to rebuild'),
        ('davilex-asm', 'Davilex assembly (doscalls.asm, cpy.asm)', 'byte for byte the same as REKEN\'s copy; rebuilt from `src/lib/doscalls.asm` and `src/lib/cpy.asm`'),
        ('fastgraph', 'Fastgraph V4.03 (the upper-case *.ASM modules)', 'byte for byte against Fastgraph 4.03\'s FG32.LIB and FG32DPMI.LIB (29 modules); commercial, linked from the LIB'),
        ('smacker', 'Smacker player 2.1e-2.1j (RAD)', 'shared byte for byte with INTRO, RRRMENU and install, called only from smacker.c; the decompressor core equals the 2.1g SMACKW32.DLL; named by RKLEUR\'s and topo\'s debug info (RAD\'s D:\\DEVEL\\PROJECTS\\SMACK\\*.c); the DOS SDK LIB is not found'),
        ('unknown', 'Not identified yet', 'nothing matched'),
    ]
    for k, what, how in LIBROWS:
        if k in ('soundlib', 'winlib'):
            how += lib_status(k)
        w('| %s | inside 0x%05X-0x%05X | %s bytes, %s |' % (what, LIB_START, CODE_END - 1, num(owners.get(k, 0)), how))
    w('')
    w('## The game\'s own C by subsystem')
    w('')
    w('The original\'s modules are not known function by function, so the subsystems are groups of')
    w('functions, not files. The grouping is ours: `reverse-engineering/analysis/rrr_subsystems.txt`.')
    w('')
    w('| Subsystem | Functions | Byte-identical | Near misses | Not written | Assembly | Done |')
    w('|---|---:|---:|---:|---:|---:|---:|')
    groups = order + (['unsorted'] if any(n not in sub_of for _, n, _ in allf) else [])
    for g in groups:
        fs = [s for _, n, s in allf if sub_of.get(n, 'unsorted') == g]
        if not fs:
            continue
        m_, n_, x_, a_ = (fs.count('match'), fs.count('near'), fs.count('none'), fs.count('asm'))
        w('| %s | %d | %d | %d | %d | %d | %s |' % (g, len(fs), m_, n_, x_, a_, pct(m_, len(fs))))
    w('| **All** | **%d** | **%d** | **%d** | **%d** | **%d** | **%s** |'
      % (total, done, near, unwritten, asm, pct(done, total)))
    w('')
    w('## Every function')
    w('')
    w('In address order. Names without a meaning yet keep their address (`fn_10010`); the evidence for')
    w('each name is in `reverse-engineering/analysis/rrr_names.txt`.')
    w('')
    w('| Address | Function | Subsystem | Status |')
    w('|---|---|---|---|')
    for a, n, s in allf:
        st = {'match': 'byte-identical', 'none': 'not in src/ yet',
              'asm': 'assembly, not C (ASM note in src/nearmiss.txt)'}.get(s)
        if s == 'near':
            st = 'near miss, %s instructions differ' % rows[a] if rows.get(a) is not None else 'near miss'
        w('| 0x%05X | `%s` | %s | %s |' % (a, n, sub_of.get(n, 'unsorted'), st))
    w('')
    if libl:
        w('## Davilex library functions in src/lib/')
        w('')
        w('SOUNDLIB and WINLIB modules (one `src/lib/<module>.c` per REKEN debug-info module), not counted in')
        w('the headline above. Names and modules from the debug info of REKEN.EXE, RKLEUR.EXE and topo.exe (`rrr_libmap.tsv`).')
        w('')
        w('| Address | Function | Module | Status |')
        w('|---|---|---|---|')
        for a, n, s in libl:
            st = 'byte-identical' if s == 'match' else (
                'near miss, %s instructions differ' % rows[a] if rows.get(a) is not None else 'near miss')
            w('| 0x%05X | `%s` | %s | %s |' % (a, n, lib_label(a), st))
        w('')
    pool = ThreadPoolExecutor(3)                 # three checks with a build folder each
    jobs = [pool.submit(program, p[0]) for p in SMALL]
    rk, rk_al = reken()
    rk_done, rk_bytes = sum(1 for f in rk if f[4] == 'match'), sum(f[2] for f in rk if f[4] == 'match')
    w('## REKEN.EXE')
    w('')
    w('The arithmetic part: its own modules (`C:\\WORK\\REKENM\\PROG`), rebuilt in `src/reken/`. The list of')
    w('functions is the program\'s own debug info, which names public functions only. **%d of %d functions (%s), %s of'
      % (rk_done, len(rk), pct(rk_done, len(rk)), num(rk_bytes)))
    w('%s bytes, are byte-identical.** The Davilex libraries it links are not counted here' % num(sum(f[2] for f in rk)))
    w('(`reverse-engineering/tools/rekenmatch.py` says how many of their functions `src/lib/` already gives).')
    w('')
    rk_mods = module_table(w, rk, pct, num)
    small = []                                   # INTRO.EXE and RRRMENU.EXE
    for (prog, pre, what, where, pic, alt), (fns, diffs) in zip(SMALL, [j.result() for j in jobs]):
        n_ok, n_bytes = sum(1 for f in fns if f[4] == 'match'), sum(f[2] for f in fns if f[4] == 'match')
        w('## %s.EXE' % pre)
        w('')
        w('%s: %s. There is no debug info; the list is what' % (what[0].upper() + what[1:], where))
        w('`src/%s/check.sh` compares. **%d of %d functions (%s), %s of %s bytes, are byte-identical.** The other library'
          % (prog, n_ok, len(fns), pct(n_ok, len(fns)), num(n_bytes), num(sum(f[2] for f in fns))))
        w('modules it links are not counted here.')
        w('')
        mods = module_table(w, fns, pct, num)
        doc = os.path.join(ROOT, 'docs', pre + 'PROGRESS')
        write_html(doc + '.HTML', [(a, n, s) for a, n, _, _, s in fns], {f[1]: f[3] for f in fns}, mods, diffs, head, {},
                   pre + '.EXE', pic, alt, 'src/%s/' % prog)
        write_svg(doc + '.SVG', n_ok, len(fns), pre + '.EXE', pic)
        small.append((pre, what, n_ok, len(fns), n_bytes, sum(f[2] for f in fns)))
    open(out, 'w').write('\n'.join(L))
    write_html(os.path.join(ROOT, 'docs', 'REKENPROGRESS.HTML'), [(a, n, s) for a, n, _, _, s in rk],
               {f[1]: f[3] for f in rk}, rk_mods, rk_al, head, {}, 'REKEN.EXE', 'reken.png',
               'RedCat, as he looks out of the exercise screen', 'src/reken/')
    write_svg(os.path.join(ROOT, 'docs', 'REKENPROGRESS.SVG'), rk_done, len(rk), 'REKEN.EXE', 'reken.png')
    write_html(os.path.join(ROOT, 'docs', 'RRRPROGRESS.HTML'), allf, sub_of, order, al, head, notes)
    # the library page: src/lib/'s functions, and the SOUNDLIB/WINLIB ones not written yet (libmap's
    # names keep WCC's register-call `_`)
    libpage = libl + [(a, n[:-1] if n.endswith('_') else n, 'none')
                      for a, (_, _, n) in libfn.items() if a not in libfuncs]
    lib_sub = {n: lib_label(a) for a, n, _ in libpage}
    write_html(os.path.join(ROOT, 'docs', 'RRRLIBPROGRESS.HTML'), sorted(libpage), lib_sub,
               sorted(set(lib_sub.values())), al, head, notes, 'DAVILEX LIBRARIES', 'davilex.png',
               'The Davilex logo', 'src/lib/')
    write_svg(os.path.join(ROOT, 'docs', 'RRRPROGRESS.SVG'), done, total)
    lib_m, lib_n = sum(1 for x in libl if x[2] == 'match'), sum(1 for x in libl if x[2] == 'near')
    lib_total = len(set(libfn) | set(libfuncs))   # every SOUNDLIB/WINLIB function, and the rest of src/lib/
    write_svg(os.path.join(ROOT, 'docs', 'RRRLIBPROGRESS.SVG'), lib_m, lib_total, 'SOUNDLIB+WINLIB', 'davilex.png')
    write_readme(os.path.join(ROOT, 'README.md'), [
        '**%d of the %d functions known in the game\'s own code** (C and two assembly blits) build to the original\'s exact bytes (%s),'
        % (done, total, pct(done, total)),
        'and %d of the %d Davilex library functions known (%s, %d near misses in `src/lib/`). %s of the %s bytes of'
        % (lib_m, lib_total, pct(lib_m, lib_total), lib_n, num(overall), num(whole)),
        'RRR.EXE\'s code after `BEGTEXT` (%s) are rebuilt or identified as Watcom library code. Measured'
        % pct(overall, whole),
        'at commit `%s` by `reverse-engineering/tools/progress.py`.' % head,
        '',
        'Of `REKEN.EXE`, the arithmetic part, **%d of the %d functions** in its own modules are done (%s; %s of %s bytes).'
        % (rk_done, len(rk), pct(rk_done, len(rk)), num(rk_bytes), num(sum(f[2] for f in rk)))] + [
        'Of `%s.EXE`, %s, **%d of the %d functions** compared are done (%s; %s of %s bytes).'
        % (pre, what, n, t, pct(n, t), num(b), num(tb)) for pre, what, n, t, b, tb in small])
    print('%s: %d of %d byte-identical (%s), %d near misses, %d not written, %d assembly; src/lib/ %d MATCH, %d near'
          % (os.path.relpath(out, ROOT), done, total, pct(done, total), near, unwritten, asm,
             sum(1 for x in libl if x[2] == 'match'), sum(1 for x in libl if x[2] == 'near')))
    print('REKEN.EXE: %d of %d' % (rk_done, len(rk)))
    for pre, _, n, t, _, _ in small:
        print('%s.EXE: %d of %d' % (pre, n, t))


if __name__ == '__main__':
    main()
