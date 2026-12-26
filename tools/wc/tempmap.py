#!/usr/bin/env python3
"""tempmap.py: what C is behind a register-allocator conflict? (wcc386 10.5, in the emulator)

usage: tempmap.py SRC.c FUNC [TARGET ...] [--sort K] [--depth D] [--all]

savdiag.py, givereg.py and the grind's allocator oracle name conflicts by position and label - `98 (t184)` - and
a temporary's label is only the code generator's id. This compiles SRC.c (a src/ or src/lib/ module) in the
emulator and, at register sort K (default 0) of FUNC, reads the code generator's instruction list, then prints
for each TARGET (a conflict position like 98, or a label like t184 or a variable's name) the instructions that
write it and read it, each as a C-like expression with the temporaries it reads expanded (up to depth D, default 3)
down to named variables, globals and constants. That says where in the source the value is, so a dose or a
rewrite can be aimed at it. --all prints the whole list, every block.

The instruction list (10.5 image offsets, read off the use-count routine 0x62c72 and checked on a calibration file
2026-12-18; Open Watcom bld/cg has the same shapes):
  blocks      HeadBlock [0x858fc], next block at +0x28, first instruction at +4
  instruction next at +4, opcode byte at +0x22 (0x4b = the block's end marker), operand count byte at +0x3f,
              operands at +0x44 (4 bytes each), result at +0x30
  names       class byte at +4: 0 constant (int value +0x10), 1 memory (symbol handle +0x14), 2 temporary
              (handle +0x14 when it is a C variable, id +0x24), 3 register, 4 indexed (index +0xc, base +0x10,
              offset +0x14); size at +8
  opcodes     1 + 3 - 5 * 7 / 8 % 9 & 10 | 11 ^ 12 >> 13 << 17 neg 18 ~ 36 convert 38 mov 44 parameter in
              48 == 49 != 50 > 51 <= 52 < 53 >= (a branch, or a 0/1 value when there is a result) 54 call
The labels match savdiag.py's and the oracle's for the same module text (the run's module is src/'s copy).
The probed compile is checked byte for byte against a plain one (it says so if not)."""
import argparse
import os
import struct
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import wccemu  # noqa: E402
import wccslots  # noqa: E402

B = wccemu.BASE
HEAD_BLOCK = 0x858fc
END = 0x4b
BIN = {1: '+', 3: '-', 5: '*', 7: '/', 8: '%', 9: '&', 10: '|', 11: '^', 12: '>>', 13: '<<',
       48: '==', 49: '!=', 50: '>', 51: '<=', 52: '<', 53: '>='}
UN = {17: '-', 18: '~'}
MOV, CONVERT, PARM, CALL = 38, 36, 44, 54


class IRProbe(wccslots.Probe):
    """wccslots' probe, plus the instruction list at the first register sort of every function"""

    def _conf_sort_call(self, uc, addr, size, _):
        if self.skip == addr:
            self.skip = None
            return
        f = self.cur()
        if not f.get('reg_sorts'):
            f['ir'] = self.ir()
        super()._conf_sort_call(uc, addr, size, _)
        self._stop_for_names(addr)

    def name(self, p, depth=0):
        if not p:
            return None
        b = bytes(self.uc.mem_read(p, 0x30))
        cls, size = b[4], struct.unpack_from('<I', b, 8)[0]
        n = dict(p=p, cls=cls, size=size)
        if cls == 0:
            n['value'] = struct.unpack_from('<i', b, 0x10)[0]
        elif cls == 1:
            n['sym'] = struct.unpack_from('<I', b, 0x14)[0]
            if n['sym'] < 0x100000 and n['sym'] not in self.names:
                self.pending.append(n['sym'])
        elif cls == 2:
            r = self.rec(p)          # queues a C variable's handle for its name
            n.update(sym=r['sym'], id=r['id'])
        elif cls == 3:
            n['reg'] = struct.unpack_from('<I', b, 0x14)[0]
        elif cls == 4 and depth < 2:
            ix, base = struct.unpack_from('<II', b, 0xc)
            n.update(index=self.name(ix, depth + 1), base=self.name(base, depth + 1),
                     off=struct.unpack_from('<i', b, 0x14)[0])
        return n

    def ir(self):
        blocks, b = [], self.d32(B + HEAD_BLOCK)
        while b and len(blocks) < 10000:
            ins, i = [], self.d32(b + 4)
            while i and len(ins) < 20000:
                raw = bytes(self.uc.mem_read(i, 0x48))
                if raw[0x22] == END:
                    break
                ops = [self.name(self.d32(i + 0x44 + 4 * k)) for k in range(raw[0x3f])]
                ins.append(dict(op=raw[0x22], res=self.name(self.d32(i + 0x30)), ops=ops))
                i = self.d32(i + 4)
            blocks.append(ins)
            b = self.d32(b + 0x28)
        return blocks


class Fn:
    """one function's instructions and conflicts, with names"""

    def __init__(self, probe, f, sort):
        self.pr, self.blocks = probe, f.get('ir') or []
        rs = f.get('reg_sorts') or []
        self.conf = [(c['name'] and probe.label(c['name']), c['savings']) for c in rs[sort]['before']] \
            if sort < len(rs) else []
        self.defs, self.uses = {}, {}
        for bi, ins in enumerate(self.blocks):
            for k, x in enumerate(ins):
                if x['res'] is not None and x['res']['cls'] == 2:
                    self.defs.setdefault(self.label(x['res']), []).append((bi, k))
                for o in x['ops'] + ([x['res']] if x['res'] and x['res']['cls'] == 4 else []):
                    for t in self.temps_in(o):
                        self.uses.setdefault(t, []).append((bi, k))

    def label(self, n):
        if n['cls'] == 2:
            return self.pr.names.get(n['sym'], '?%x' % n['sym']) if n['sym'] else 't%d' % n['id']
        return None

    def temps_in(self, n):
        if not n:
            return []
        if n['cls'] == 2:
            return [self.label(n)]
        if n['cls'] == 4:
            return self.temps_in(n.get('index')) + self.temps_in(n.get('base'))
        return []

    def expr(self, n, depth, seen=()):
        if n is None:
            return '?'
        c = n['cls']
        if c == 0:
            v = n['value']
            return str(v) if -4096 < v < 4096 else '%#x' % (v & 0xffffffff)
        if c == 1:
            return self.pr.names.get(n['sym'], 'mem%x' % n['sym'])
        if c == 3:
            return 'reg%x' % n['reg']
        if c == 4:
            parts = [self.expr(x, depth, seen) for x in (n.get('base'), n.get('index')) if x]
            if n.get('off'):
                parts.append(str(n['off']))
            return '[%s]%s' % (' + '.join(parts) or '?', '' if n['size'] == 4 else '.%d' % n['size'])
        lab = self.label(n)
        d = self.defs.get(lab, [])
        if not lab.startswith('t') or depth <= 0 or len(d) != 1 or lab in seen:
            return lab
        bi, k = d[0]
        return '(%s)' % self.rhs(self.blocks[bi][k], depth - 1, seen + (lab,))

    def rhs(self, x, depth, seen=()):
        op, a = x['op'], [self.expr(o, depth, seen) for o in x['ops']]
        if op in BIN and len(a) == 2:
            return '%s %s %s' % (a[0], BIN[op], a[1])
        if op in UN and len(a) == 1:
            return UN[op] + a[0]
        if op == MOV and len(a) == 1:
            return a[0]
        if op == CONVERT and len(a) == 1:
            return '(%s)%s' % ({1: 'char', 2: 'short', 4: 'int'}.get(x['res']['size'] if x['res'] else 0, 'cvt'), a[0])
        if op == PARM:
            return 'parameter'
        if op == CALL:
            return 'call %s' % (a[0] if a else '?')
        return 'op%d(%s)' % (op, ', '.join(a))

    def line(self, bi, k, depth):
        x = self.blocks[bi][k]
        r = self.rhs(x, depth)
        if x['op'] in range(48, 54) and x['res'] is None:
            return 'if (%s) goto ...' % r
        if x['res'] is None:
            return r
        return '%s = %s' % (self.expr(x['res'], 0), r)

    def target(self, t):
        if t.isdigit():
            k = int(t)
            if k >= len(self.conf):
                return None, None
            return self.conf[k][0], k
        for k, (lab, _) in enumerate(self.conf):
            if lab == t:
                return t, k
        return t, None


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('src')
    ap.add_argument('func')
    ap.add_argument('targets', nargs='*')
    ap.add_argument('--sort', type=int, default=0)
    ap.add_argument('--depth', type=int, default=3)
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--no-check', action='store_true')
    a = ap.parse_args()
    work = tempfile.mkdtemp(prefix='tempmap.')
    mod = wccemu.prepare(a.src, work)
    pr = IRProbe(work, mod)
    if pr.run():
        sys.stdout.write(pr.e.stdout.decode('latin-1'))
        raise SystemExit('tempmap: compile failed')
    probed = open(os.path.join(work, mod + '.OBJ'), 'rb').read()
    if not a.no_check:
        wccemu.prepare(a.src, work + '.plain')
        if wccslots.compile_plain(work + '.plain', mod, wccemu.DEFAULT_EXE) != probed:
            print('WARNING: the probed compile wrote a different object than a plain one')
    import libmatch as L
    import objmatch as M
    (_, recs), = list(L.modules(probed))
    segs = L.code_of(recs)
    fnames = [n.rstrip('_') for _, _, n in sorted(p for p in M.publics(recs) if p[0] in segs)]
    if len(fnames) != len(pr.funcs):
        print('NOTE: %d functions generated, %d code publics: names may be off' % (len(pr.funcs), len(fnames)))
    if a.func not in fnames:
        raise SystemExit('tempmap: %s is not among %s' % (a.func, ', '.join(fnames)))
    fn = Fn(pr, pr.funcs[fnames.index(a.func)], a.sort)
    print('%s: %d blocks, %d instructions, %d conflicts in sort %d'
          % (a.func, len(fn.blocks), sum(map(len, fn.blocks)), len(fn.conf), a.sort))
    if a.all:
        for bi, ins in enumerate(fn.blocks):
            print('block %d' % bi)
            for k in range(len(ins)):
                if ins[k]['op']:
                    print('    %s' % fn.line(bi, k, 0))
    for t in a.targets:
        lab, pos = fn.target(t)
        if lab is None:
            print('\n%s: no such conflict' % t)
            continue
        sav = ', savings %d' % fn.conf[pos][1] if pos is not None else ''
        where = 'conflict %d%s' % (pos, sav) if pos is not None else 'no conflict in this sort'
        print('\n%s (%s): written %d times, read %d times' % (lab, where, len(fn.defs.get(lab, [])),
                                                            len(fn.uses.get(lab, []))))
        for kind, sites in (('writes', fn.defs.get(lab, [])), ('reads', fn.uses.get(lab, []))):
            for bi, k in sites:
                print('  %-6s block %3d: %s' % (kind, bi, fn.line(bi, k, a.depth)))


if __name__ == '__main__':
    main()
