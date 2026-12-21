#!/usr/bin/env python3
"""behave.py: does a compiled function behave like the game's? A differential test under Unicorn.

usage: behave.py RUN_DIR [CAND.c ...]        grind run directory; candidates (default: its base.c), compiled
                                             as grind scores them (in place in the run's module)
       behave.py --obj FILE.OBJ FUNC [SRC.c] an object as src/check.sh builds it (.work/src/MOD.OBJ); the
                                             prototypes come from src/rrr.h and SRC.c
options: --trials N (default 300), --prog rrr, -v (print both traces of the first divergence)

Each trial runs the game's function (in the LE image, at its names-file address) and the candidate's (its
object's segments linked at scratch addresses, externals resolved through the names file) from the same
state, and compares what they do, not how:

- every call out of the function: the callee (by name), its arguments read per its prototype (Watcom
  register order eax, edx, ebx, ecx or its `#pragma aux parm`, then the stack; each masked to its type's
  width; a pointer into the stack compares as STK, a pointer to a string as the string), and every byte
  outside the stack written so far, with its value;
- the return: EAX masked to the return type, the stack pointer's change, the bytes written.

Callees are stubbed: they return a value from the trial's stream (one per call, in call order) and keep
every other register. The inputs are random but the same on both sides: the parameters, the named globals
of the data object, and every page touched outside the image (mapped on first touch, filled from the
address). Values are drawn mostly from 0, 1, 2, -1 and small numbers so that tests go both ways.

What is NOT the same on both sides is the garbage: the registers that carry no parameter, the bits of a
parameter above its type's width, and the stack around the frame. A candidate that reads an unset local
or a register it never loaded diverges. The game's function is run twice with different garbage; a trial
where it diverges from itself is counted as `target reads garbage` and not compared.

Limits: callees write nothing through their pointer arguments; varargs compare their fixed arguments
only; a pointer to a string stored into memory compares by address; float arguments are not supported.
The last line gives the target's instruction coverage over all trials: a path no trial reached is not
tested.
"""
import os
import random
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.dirname(HERE))
import libmatch as L  # noqa: E402
from lelib import Image  # noqa: E402

from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE,  # noqa: E402
                     UC_HOOK_MEM_READ_UNMAPPED, UC_HOOK_MEM_WRITE_UNMAPPED)
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_ECX, UC_X86_REG_EDX,  # noqa: E402
                               UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBP, UC_X86_REG_ESP,
                               UC_X86_REG_EIP)

ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
REG = {'eax': UC_X86_REG_EAX, 'edx': UC_X86_REG_EDX, 'ebx': UC_X86_REG_EBX, 'ecx': UC_X86_REG_ECX,
       'esi': UC_X86_REG_ESI, 'edi': UC_X86_REG_EDI, 'ebp': UC_X86_REG_EBP}
WATCOM_ORDER = ['eax', 'edx', 'ebx', 'ecx']
STACK_LO, STACK_HI = 0x00e00000, 0x00f00000
ENTRY_ESP = STACK_HI - 0x8000
SENTINEL = 0x00dff000                 # return address of the call under test (mapped, never executed)
CAND_CODE = 0x30000000
CAND_DATA = 0x31000000
LIMIT = 2_000_000                     # instructions per run


# ---------------------------------------------------------------- prototypes

class Proto:
    def __init__(self, ret, params, varargs=False, regs=None, stack_only=False, known=True):
        self.ret, self.params, self.varargs = ret, params, varargs
        self.regs, self.stack_only, self.known = regs, stack_only, known

    def slots(self):
        """[(param width, 'reg name' or stack index)]"""
        out, order = [], [] if (self.varargs or self.stack_only) else list(self.regs or WATCOM_ORDER)
        k = 0
        for w in self.params:
            if order and w <= 4:
                out.append((w, order.pop(0)))
            else:
                out.append((w, k))
                k += 1
        return out

    def callee_pops(self):
        return 0 if self.varargs else 4 * sum(1 for _, s in self.slots() if isinstance(s, int))


CLIB = '''
void free(void *p); void *malloc(unsigned n); void *calloc(unsigned n, unsigned s); void *realloc(void *p, unsigned n);
char *strcpy(char *d, const char *s); char *strcat(char *d, const char *s); unsigned strlen(const char *s);
int strcmp(const char *a, const char *b); int stricmp(const char *a, const char *b);
char *strncpy(char *d, const char *s, unsigned n); void *memset(void *d, int c, unsigned n);
void *memcpy(void *d, const void *s, unsigned n); int memcmp(const void *a, const void *b, unsigned n);
int rand(void); void srand(unsigned s); int abs(int x);
int sprintf(char *b, const char *f, ...); int printf(const char *f, ...); int fprintf(void *fp, const char *f, ...);
void *fopen(const char *n, const char *m); int fclose(void *fp); unsigned fread(void *b, unsigned s, unsigned n, void *fp);
unsigned fwrite(const void *b, unsigned s, unsigned n, void *fp); int fseek(void *fp, long o, int w); long ftell(void *fp);
void exit(int c); int atoi(const char *s);
'''


def strip_comments(t):
    t = re.sub(r'/\*.*?\*/', ' ', t, flags=re.S)
    return re.sub(r'//[^\n]*', ' ', t)


def type_width(t, typedefs):
    t = re.sub(r'\b(extern|static|const|volatile|register|__near|__far)\b', ' ', t).strip()
    if '*' in t or '[' in t:
        return 4
    words = t.split()
    for _ in range(8):
        if len(words) == 1 and words[0] in typedefs:
            nt = typedefs[words[0]]
            if '*' in nt:
                return 4
            words = nt.split()
        else:
            break
    if not words or words == ['void']:
        return 0
    if 'char' in words:
        return 1
    if 'short' in words:
        return 2
    if 'double' in words or 'float' in words:
        raise ValueError('float types are not supported: %r' % t)
    if 'struct' in words or 'union' in words:
        raise ValueError('a struct by value is not supported: %r' % t)
    return 4


def parse_protos(texts):
    """{name: Proto} from C texts: prototypes, definitions and #pragma aux parm lines (later texts win)"""
    protos, typedefs, pragmas = {}, {}, {}
    for text in [CLIB] + list(texts):
        for m in re.finditer(r'#pragma\s+aux\s+(\w+)([^\n]*)', text):
            name, rest = m.group(1), m.group(2)
            pm = re.search(r'\bparm\s+(routine\s*)?((?:\[[^\]]*\]\s*)*)', rest)
            if pm:
                regs = re.findall(r'\[([^\]]*)\]', pm.group(2))
                pragmas[name] = (bool(pm.group(1)), [r.strip() for r in regs if r.strip()])
        t = strip_comments(re.sub(r'#[^\n]*', ' ', text))
        for m in re.finditer(r'typedef\s+([^;{}()]+?)\s*\b(\w+)\s*;', t):
            typedefs[m.group(2)] = m.group(1)
        for m in re.finditer(r'(?:^|(?<=[;}]))\s*((?:[\w\s\*]+?))\b(\w+)\s*\(([^()]*)\)\s*[;{]', t):
            ret, name, params = m.group(1), m.group(2), m.group(3).strip()
            if not ret.strip() or name in ('if', 'while', 'for', 'switch', 'return', 'sizeof') or \
                    re.search(r'\b(return|else|do|case|goto)\b', ret):     # a call, not a declaration
                continue
            try:
                rw = type_width(ret or 'int', typedefs)
                if params in ('', ) and not m.group(0).rstrip().endswith('{'):
                    protos.setdefault(name, Proto(rw, [], known=False))
                    continue
                ps, va = [], False
                for p in [p.strip() for p in params.split(',')] if params not in ('', 'void') else []:
                    if p == '...':
                        va = True
                        continue
                    pt = re.sub(r'\b\w+\s*$', '', p) if re.search(r'[\w\]]\s*$', p) and len(p.split()) > 1 \
                        or '*' in p and re.search(r'\w$', p) else p
                    if '[' in p:
                        pt = p
                    ps.append(type_width(pt, typedefs))
                protos[name] = Proto(rw, ps, va)
            except ValueError as e:
                protos[name] = Proto(4, [], known=False)
                protos[name].why = str(e)
    for name, (routine, regs) in pragmas.items():
        if name in protos:
            protos[name].stack_only = routine
            protos[name].regs = regs or None
    return protos


# ---------------------------------------------------------------- the candidate's object, linked

def plain(sym):
    return sym[:-1] if sym.endswith('_') else sym[1:] if sym.startswith('_') else sym


def lookup(names, sym):
    """the names-file address of an OMF symbol, decorated as Watcom does (name_, _name) or not"""
    for n in (sym, plain(sym), sym.strip('_'), sym[1:] if sym.startswith('_') else None):
        if n and n in names:
            return names[n]
    return None


def derive_externs(img, names, cache=os.path.join(ROOT, '.work', 'behave-externs.json')):
    """{symbol: game address} for externals the names file lacks, read off the game's bytes at the fixups of
    every function in .work/src/*.OBJ that matches the game at its names-file address (fixup bytes masked).
    Cached; the cache is rebuilt when an object is newer than it."""
    import glob
    import json
    objs = sorted(glob.glob(os.path.join(ROOT, '.work', 'src', '*.OBJ')) +
                  glob.glob(os.path.join(ROOT, '.work', 'src', '*', '*.OBJ')))
    old = json.load(open(cache)) if os.path.exists(cache) else {}
    if old and all(os.path.getmtime(o) <= os.path.getmtime(cache) for o in objs):
        return old
    out, cb = {}, img.code_base
    for o in objs:
        try:
            (_, recs), = list(L.modules(open(o, 'rb').read()))
        except ValueError:
            continue
        segs = L.code_of(recs)
        pubs = sorted((s, off, n) for s, off, n in L_publics(recs) if s in segs)
        for i, (seg, off, sym) in enumerate(pubs):
            a = lookup(names, sym)
            if a is None or not cb <= a < cb + len(img.code):
                continue
            end = next((q[1] for q in pubs[i + 1:] if q[0] == seg), len(segs[seg][0]))
            raw, mask = segs[seg]
            game = img.code[a - cb:a - cb + end - off]
            if len(game) != end - off or any(not mask[off + k] and raw[off + k] != game[k] for k in range(end - off)):
                continue
            for s2, at, loc, selfrel, kind, nm, disp in L.fixups_of(recs):
                if s2 != seg or not off <= at < end or loc != 9 or kind != 'ext' or lookup(names, nm) is not None:
                    continue
                ga = a + at - off
                v = struct.unpack_from('<I', img.code, ga - cb)[0]
                if selfrel:
                    t = (ga + 4 + v - disp) & 0xffffffff
                else:
                    t = (v - disp - struct.unpack_from('<i', bytes(raw), at)[0]) & 0xffffffff
                out.setdefault(nm, t)
    for k, v in old.items():           # an object being rewritten (src/check.sh running) must not lose entries
        out.setdefault(k, v)
    json.dump(out, open(cache + '.tmp', 'w'), indent=0, sort_keys=True)
    os.replace(cache + '.tmp', cache)
    return out


class Linked:
    """the object's segments at scratch addresses, its fixups resolved (externals through the names file)"""

    def __init__(self, obj_data, func, names, externs=None):
        externs = externs or {}
        (_, recs), = list(L.modules(obj_data))
        segs = L.code_of(recs, only_code=False)
        code_segs = L.code_of(recs)
        self.segs, self.base = {}, {}
        cp, dp = CAND_CODE, CAND_DATA
        for name, (buf, _) in segs.items():
            if name in code_segs:
                self.base[name], cp = cp, cp + ((len(buf) + 0xfff) & ~0xfff) + 0x1000
            else:
                self.base[name], dp = dp, dp + ((len(buf) + 0xfff) & ~0xfff) + 0x1000
            self.segs[name] = bytearray(buf)
        pubs = [(s, o, n) for s, o, n in L_publics(recs)]
        self.pub_addr = {n: self.base[s] + o for s, o, n in pubs if s in self.base}
        self.entries = {}                       # our code address -> plain name, for the publics
        for s, o, n in pubs:
            if s in code_segs:
                self.entries[self.base[s] + o] = plain(n)
        hit = [n for n in self.pub_addr if n in (func + '_', func) or plain(n) == func]
        if not hit:
            raise SystemExit('behave: the object has no public %s' % func)
        self.func_sym = hit[0]
        self.start = self.pub_addr[self.func_sym]
        seg = next(s for s, o, n in pubs if n == self.func_sym)
        offs = sorted(o for s, o, n in pubs if s == seg)
        mine = next(o for s, o, n in pubs if n == self.func_sym)
        nxt = next((o for o in offs if o > mine), len(self.segs[seg]))
        self.end = self.base[seg] + nxt
        self.unresolved = set()
        for seg, at, loc, selfrel, kind, nm, disp in L.fixups_of(recs, only_code=False):
            if loc not in (9, 13) or seg not in self.base:
                continue
            p = self.base[seg] + at
            if kind == 'seg':
                tgt = self.base.get(nm)
            elif kind == 'ext':
                tgt = self.pub_addr.get(nm)
                if tgt is None:
                    tgt = lookup(names, nm)
                if tgt is None:
                    tgt = externs.get(nm)
            else:
                tgt = None
            if tgt is None:
                self.unresolved.add('%s %s' % (kind, nm))
                continue
            buf = self.segs[seg]
            if selfrel:
                v = tgt + disp - (p + 4)
            else:
                v = tgt + disp + struct.unpack_from('<i', bytes(buf), at)[0]
            struct.pack_into('<I', buf, at, v & 0xffffffff)
        self.data_ranges = [(self.base[n], self.base[n] + len(b)) for n, b in self.segs.items()
                            if n not in code_segs]

    def map_into(self, uc):
        for name, buf in self.segs.items():
            size = (len(buf) + 0xfff) & ~0xfff or 0x1000
            uc.mem_map(self.base[name], size)
            uc.mem_write(self.base[name], bytes(buf))


def L_publics(recs):
    """[(segname, offset, symbol)] (PUBDEF and LPUBDEF)"""
    lnames, segs, out = [None], [None], []
    for t, b in recs:
        if t == 0x96:
            p = 0
            while p < len(b):
                n = b[p]
                lnames.append(b[p + 1:p + 1 + n].decode('latin1'))
                p += 1 + n
        elif t in (0x98, 0x99):
            p0 = 1 + (3 if b[0] >> 5 == 0 else 0)
            for lsize in ((4, 2) if t == 0x99 else (2, 4)):
                ln, p = L.index(b, p0 + lsize)
                cl, p = L.index(b, p)
                if 0 < ln < len(lnames) and 0 < cl < len(lnames) and p + 1 == len(b):
                    break
            segs.append(lnames[ln] if ln < len(lnames) else '?')
        elif t in (0x90, 0x91, 0xB6, 0xB7):
            g, p = L.index(b, 0)
            s, p = L.index(b, p)
            if g == 0 and s == 0:
                p += 2
            wide = t in (0x91, 0xB7)
            while p < len(b):
                n = b[p]
                name = b[p + 1:p + 1 + n].decode('latin1')
                p += 1 + n
                off = struct.unpack_from('<I' if wide else '<H', b, p)[0]
                p += 4 if wide else 2
                _, p = L.index(b, p)
                out.append((segs[s], off, name))
    return out


# ---------------------------------------------------------------- one run

def rnd(seed):
    return random.Random(repr(seed))


def draw(rng):
    r = rng.random()
    if r < 0.25:
        return 0
    if r < 0.35:
        return 1
    if r < 0.40:
        return 2
    if r < 0.50:
        return 0xffffffff
    if r < 0.70:
        return rng.randrange(32)
    return rng.getrandbits(32)


def fill(seed, n):
    rng = rnd(seed)
    return b''.join(struct.pack('<I', draw(rng)) for _ in range((n + 3) // 4))[:n]


class Input:
    """one trial's inputs: the seed of memory (named globals, pages), the parameters, and the callees'
    return values in call order (past the list: drawn from the seed)"""

    def __init__(self, seed, args, rets=()):
        self.seed, self.args, self.rets = seed, list(args), list(rets)

    def ret(self, k):
        return self.rets[k] if k < len(self.rets) else draw(rnd(('ret', self.seed, k)))


class Run:
    def __init__(self, ctx, side, inp, garbage):
        trial = inp.seed
        self.ctx, self.side, self.inp, self.trial, self.g = ctx, side, inp, trial, rnd(garbage)
        img = ctx.img
        uc = self.uc = Uc(UC_ARCH_X86, UC_MODE_32)
        for o, (base, b, _) in zip(img.meta['objects'], img.objs):
            size = (max(o['vsize'], len(b)) + 0xfff) & ~0xfff
            uc.mem_map(base, size)
            uc.mem_write(base, b)
        for a, n in ctx.globals_:                       # the named globals: the trial's inputs
            uc.mem_write(a, fill((trial, a), n))
        uc.mem_map(SENTINEL, 0x1000)
        uc.mem_map(STACK_LO, STACK_HI - STACK_LO)
        uc.mem_write(STACK_LO, bytes(self.g.getrandbits(8) for _ in range(0x100)) * ((STACK_HI - STACK_LO) // 0x100))
        if side == 'cand':
            ctx.cand.map_into(uc)
        self.events, self.dirty, self.calls, self.count = [], {}, 0, 0
        self.covered, self.used = set(), []
        uc.hook_add(UC_HOOK_MEM_READ_UNMAPPED | UC_HOOK_MEM_WRITE_UNMAPPED, self._unmapped)
        uc.hook_add(UC_HOOK_MEM_WRITE, self._write)
        uc.hook_add(UC_HOOK_CODE, self._code)

    def _unmapped(self, uc, access, addr, size, value, _):
        page = addr & ~0xfff
        for p in range(page, ((addr + size - 1) & ~0xfff) + 0x1000, 0x1000):
            try:
                uc.mem_map(p, 0x1000)
                uc.mem_write(p, fill((self.trial, 'page', p), 0x1000))
            except UcError:
                return False
        return True

    def _write(self, uc, access, addr, size, value, _):
        if STACK_LO <= addr < STACK_HI:
            return
        for k in range(size):
            self.dirty[addr + k] = (value >> (8 * k)) & 0xff

    def _snapshot(self):
        return tuple(sorted(self.dirty.items()))

    def norm(self, v, w):
        v &= (1 << (8 * w)) - 1 if w else 0xffffffff
        if w < 4:
            return v
        if STACK_LO <= v < STACK_HI:
            return 'STK'
        ctx = self.ctx
        if v in ctx.global_addrs:
            return v
        inside = ctx.img.data_base <= v < ctx.img.data_base + len(ctx.img.data) or \
            (self.side == 'cand' and any(a <= v < b for a, b in ctx.cand.data_ranges))
        if inside:
            try:
                b = bytes(self.uc.mem_read(v, 200))
            except UcError:
                return v
            s = b.split(b'\0')[0]
            if len(s) < len(b) and all(32 <= c < 127 or c in (9, 10, 13) for c in s):
                return 'str:' + s.decode('latin1')
        return v

    def _code(self, uc, addr, size, _):
        self.count += 1
        if self.count > LIMIT:
            self.events.append(('timeout',))
            uc.emu_stop()
            return
        ctx = self.ctx
        if self.side == 'game':
            if ctx.addr <= addr < ctx.end:
                self.covered.add(addr)
                return
            name = ctx.game_entries.get(addr)
        else:
            if ctx.cand.start <= addr < ctx.cand.end:
                return
            name = ctx.cand.entries.get(addr) or ctx.game_entries.get(addr)
        if name is None:
            return
        self._stub(uc, name)

    def _stub(self, uc, name):
        p = self.ctx.protos.get(name) or Proto(4, [], known=False)
        esp = uc.reg_read(UC_X86_REG_ESP)
        args = []
        if p.known:
            for w, slot in p.slots():
                v = uc.reg_read(REG[slot]) if isinstance(slot, str) else \
                    struct.unpack('<I', uc.mem_read(esp + 4 + 4 * slot, 4))[0]
                args.append(self.norm(v, w))
        self.events.append(('call', name, tuple(args), self._snapshot()))
        self.calls += 1
        v = self.inp.ret(self.calls - 1)
        self.used.append(v)
        uc.reg_write(UC_X86_REG_EAX, v)
        ret = struct.unpack('<I', uc.mem_read(esp, 4))[0]
        uc.reg_write(UC_X86_REG_ESP, esp + 4 + p.callee_pops())
        uc.reg_write(UC_X86_REG_EIP, ret)

    def go(self):
        uc, ctx, g, args = self.uc, self.ctx, self.g, self.inp.args
        for r in REG.values():
            uc.reg_write(r, g.getrandbits(32))
        esp = ENTRY_ESP
        stack = {}
        for (w, slot), v in zip(ctx.proto.slots(), args):
            garb = g.getrandbits(32) & ~((1 << (8 * w)) - 1) if w < 4 else 0
            val = (v & ((1 << (8 * w)) - 1)) | garb
            if isinstance(slot, str):
                uc.reg_write(REG[slot], val)
            else:
                stack[slot] = val
        uc.mem_write(esp, struct.pack('<I', SENTINEL))
        for k, v in stack.items():
            uc.mem_write(esp + 4 + 4 * k, struct.pack('<I', v))
        uc.reg_write(UC_X86_REG_ESP, esp)
        start = ctx.addr if self.side == 'game' else ctx.cand.start
        try:
            uc.emu_start(start, SENTINEL, count=LIMIT + 10)
        except UcError as e:
            # compared without its address: the same fault after the same calls and writes
            self.events.append(('fault', str(e).split(' (')[0], self._snapshot()))
            return self.events
        if self.events and self.events[-1][0] == 'timeout':
            return self.events
        rw = ctx.proto.ret
        eax = uc.reg_read(UC_X86_REG_EAX)
        self.events.append(('ret', self.norm(eax, rw) if rw else None,
                            uc.reg_read(UC_X86_REG_ESP) - esp, self._snapshot()))
        return self.events


# ---------------------------------------------------------------- the check

class Context:
    def __init__(self, prog, func, obj_data, proto_texts, names_path):
        self.img = Image(prog)
        names = {}
        for line in open(names_path):
            p = line.split('#')[0].split()
            if len(p) >= 2 and p[0].startswith('0x'):
                names[p[1]] = int(p[0], 16)
        self.names = names
        cb, ce = self.img.code_base, self.img.code_base + len(self.img.code)
        db, de = self.img.data_base, self.img.data_base + len(self.img.data)
        self.game_entries = {a: n for n, a in names.items() if cb <= a < ce}
        self.addr = names[func]
        later = [a for a in self.game_entries if a > self.addr]
        self.end = min(later) if later else ce
        del self.game_entries[self.addr]
        data_names = sorted(a for a in names.values() if db <= a < de)
        self.globals_ = [(a, min(64, (data_names[i + 1] if i + 1 < len(data_names) else de) - a))
                         for i, a in enumerate(data_names)]
        self.global_addrs = set(data_names)
        self.protos = parse_protos(proto_texts)
        if func not in self.protos or not self.protos[func].known:
            raise SystemExit('behave: no prototype for %s' % func)
        self.proto = self.protos[func]
        self.externs = derive_externs(self.img, names)
        self.cand = Linked(obj_data, func, names, self.externs)
        if self.cand.unresolved:
            raise SystemExit('behave: no game address for %s (not in the names file, and no MATCHing function in '
                             '.work/src references it)' % ', '.join(sorted(self.cand.unresolved)))
        self.func = func


SMALL = (0, 1, 2, 0xffffffff, 3, 4, 0x80, 0xff, 0xffff, 0x7fffffff)


def mutate(rng, inp, used, nparams):
    """a child of INP: one callee result, one parameter or the memory seed changed"""
    c = Input(inp.seed, inp.args, inp.rets + used[len(inp.rets):])
    r = rng.random()
    if c.rets and r < 0.65:
        k = rng.randrange(len(c.rets))
        c.rets[k] = rng.choice(SMALL) if rng.random() < 0.7 else draw(rng)
        del c.rets[k + 1:]                  # what follows a changed result is drawn afresh
        c.seed = rng.getrandbits(30) if rng.random() < 0.2 else c.seed
    elif nparams and r < 0.9:
        k = rng.randrange(nparams)
        c.args[k] = rng.choice(SMALL) if rng.random() < 0.6 else draw(rng)
    else:
        c.seed = rng.getrandbits(30)
    return c


def explore(ctx, budget, out=sys.stdout):
    """inputs that reach the game's function's paths: coverage-guided, the callees' results mutated first"""
    rng = rnd('explore')
    n = len(ctx.proto.params)
    corpus, covered = [], set()
    for t in range(budget):
        if t < 20 or not corpus:
            g = rnd(('args', t))
            inp = Input(t, [draw(g) for _ in range(n)])
        else:
            parent, used = rng.choice(corpus)
            inp = mutate(rng, parent, used, n)
        run = Run(ctx, 'game', inp, ('explore', t))
        run.go()
        new = run.covered - covered
        if new:
            covered |= new
            corpus.append((inp, run.used))
    return [inp for inp, _ in corpus], covered


def check(ctx, trials, verbose=False, out=sys.stdout, explore_budget=600):
    same = diverged = unstable = bad_target = 0
    first = None
    corpus, covered = explore(ctx, explore_budget)
    g = rnd('extra')
    n = len(ctx.proto.params)
    inputs = corpus + [Input(10 ** 6 + t, [draw(g) for _ in range(n)]) for t in range(trials)]
    for t, inp in enumerate(inputs):
        ga = Run(ctx, 'game', inp, (t, 'g1'))
        a = ga.go()
        covered |= ga.covered
        b = Run(ctx, 'game', inp, (t, 'g2')).go()
        if a != b:
            unstable += 1
            continue
        if a[-1][0] == 'timeout' or a[-1][0] == 'fault' and 'fetch' in a[-1][1]:
            bad_target += 1             # a loop, or a jump through garbage: nothing to compare
            continue
        c = Run(ctx, 'cand', inp, (t, 'g3')).go()
        if a == c:
            same += 1
        else:
            diverged += 1
            if first is None:
                first = (t, inp.args, a, c)
    n_ins = count_instructions(ctx)
    print('%d inputs (%d found by exploring): %d same, %d DIVERGE, %d target reads garbage, %d target loops/jumps wild'
          % (len(inputs), len(corpus), same, diverged, unstable, bad_target), file=out)
    if first:
        t, args, a, c = first
        k = next((i for i, (x, y) in enumerate(zip(a, c)) if x != y), min(len(a), len(c)))
        print('first divergence: trial %d, args %s, event %d' % (t, [hex(v) for v in args], k), file=out)
        for side, ev in (('game', a), ('cand', c)):
            e = ev[k] if k < len(ev) else ('(ends)',)
            print('  %-4s %s' % (side, describe(e, ev[k - 1] if k else None)), file=out)
        if verbose:
            for side, ev in (('game', a), ('cand', c)):
                print('  %s trace:' % side, file=out)
                for e in ev:
                    print('    ' + describe(e, None), file=out)
    print('coverage: %d of %d target instructions reached' % (len(covered), n_ins), file=out)
    if ctx.cand.unresolved:
        print('unresolved fixups: %s' % ', '.join(sorted(ctx.cand.unresolved)), file=out)
    unknown = sorted(n for n, p in ctx.protos.items() if not p.known and n in called_names(ctx))
    if unknown:
        print('callees without a prototype (arguments not compared): %s' % ', '.join(unknown), file=out)
    return same, diverged


def describe(e, prev):
    if e[0] == 'call':
        return 'call %s(%s)  written: %s' % (e[1], ', '.join(a if isinstance(a, str) else hex(a) for a in e[2]),
                                            fmt_dirty(e[3]))
    if e[0] == 'ret':
        return 'ret %s esp%+d  written: %s' % (None if e[1] is None else e[1] if isinstance(e[1], str)
                                               else hex(e[1]), e[2], fmt_dirty(e[3]))
    return ' '.join(str(x) for x in e)


def fmt_dirty(d):
    if not d:
        return '-'
    runs, cur = [], None
    for a, v in d:
        if cur and a == cur[0] + len(cur[1]):
            cur[1].append(v)
        else:
            cur = [a, [v]]
            runs.append(cur)
    return ' '.join('%x=%s' % (a, bytes(v).hex()) for a, v in runs)


def called_names(ctx):
    return set(ctx.game_entries.values()) | set(ctx.cand.entries.values())


def count_instructions(ctx):
    from capstone import Cs, CS_ARCH_X86, CS_MODE_32
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    code = ctx.img.code[ctx.addr - ctx.img.code_base:ctx.end - ctx.img.code_base]
    return sum(1 for _ in md.disasm_lite(code, ctx.addr))


def main():
    a = sys.argv[1:]
    trials, verbose, prog, objmode = 300, False, 'rrr', False
    while a and a[0].startswith('-'):
        o = a.pop(0)
        if o == '--trials':
            trials = int(a.pop(0))
        elif o == '-v':
            verbose = True
        elif o == '--prog':
            prog = a.pop(0)
        elif o == '--obj':
            objmode = True
        else:
            raise SystemExit(__doc__)
    names_path = os.path.join(ROOT, 'reverse-engineering/analysis/%s_names.txt' % prog)
    if objmode:
        obj, func = a[0], a[1]
        texts = [open(os.path.join(ROOT, 'src/rrr.h')).read()] + [open(p).read() for p in a[2:]]
        ctx = Context(prog, func, open(obj, 'rb').read(), texts, names_path)
        print('%s: %s' % (func, obj))
        check(ctx, trials, verbose)
        return
    if not a:
        raise SystemExit(__doc__)
    d = a.pop(0)
    from grind import perm
    import json
    import tempfile
    run = json.load(open(os.path.join(d, 'run.json')))
    func = run['cname']
    headers = [open(os.path.join(d, h)).read() for h in run['headers']]
    module = open(os.path.join(d, run['module'])).read()
    cands = a or [os.path.join(d, 'base.c')]
    tmp = tempfile.mkdtemp(prefix='behave.')
    for c in cands:
        if os.path.isdir(c):
            c = os.path.join(c, 'source.c')
        out = os.path.join(tmp, 'c.obj')
        if not perm.compile_candidate(d, c, out, tmp=tmp, whole=True):
            print('%s: compile failed' % c)
            continue
        ctx = Context(prog, func, open(out, 'rb').read(), headers + [module, open(c).read()], names_path)
        print('%s:' % c)
        check(ctx, trials, verbose)


if __name__ == '__main__':
    main()
