#!/usr/bin/env python3
"""fwdfix.py: put an assembled object's forward references first, as Davilex's assembler did.

usage: fwdfix.py FILE.OBJ     (rewritten in place; wasm.sh runs it)

WLINK writes RRR.EXE's fixup table in the order the objects give their fixups. WASM gives them by
address. In doscalls.asm the game has one out of order: `mov ebx, offset timer` (0x2b3b3) comes before
the fixups at 0x2b399-0x2b3a8, and it is the module's only absolute reference to a label further down.
CONFIRMED for that one; that the assembler does it for every forward reference is LIKELY, and where
exactly it puts them (front of the module here) one case cannot tell. No byte changes, only the order:
the reference's 4 bytes become an LEDATA + FIXUPP of their own, ahead of the rest.
"""
import struct
import sys


def rec(t, body):
    return bytes([t]) + struct.pack('<H', len(body) + 1) + body + b'\0'


def main():
    raw, p, recs = open(sys.argv[1], 'rb').read(), 0, []
    while p < len(raw):
        n = struct.unpack_from('<H', raw, p + 1)[0]
        recs.append((raw[p], raw[p + 3:p + 2 + n]))
        p += 3 + n
    first, out, at = [], [], None
    i = 0
    while i < len(recs):
        t, b = recs[i]
        if t not in (0xA0, 0xA1):
            out.append((t, b))
            i += 1
            continue
        at = len(out) if at is None else at                  # where the module's bytes start
        w, fmt = (4, '<I') if t == 0xA1 else (2, '<H')
        seg, off, data = b[:1], struct.unpack_from(fmt, b, 1)[0], b[1 + w:]
        ft, fix = recs[i + 1] if i + 1 < len(recs) and recs[i + 1][0] in (0x9C, 0x9D) else (None, b'')
        i += 2 if ft else 1
        ents, q = [], 0
        while q < len(fix):                                  # Watcom's plain form: LOCAT, FIXDAT, index
            if fix[q] & 0xC0 != 0xC0 or not fix[q + 2] & 4 or fix[q + 3] & 0x80:
                raise SystemExit('%s: a fixup form fwdfix.py does not know' % sys.argv[1])
            ents.append(((fix[q] & 3) << 8 | fix[q + 1], fix[q] & 0xFC, fix[q + 2:q + 4]))
            q += 4
        ahead = [e for e in ents if e[2][0] & 3 == 0 and e[2][1:] == seg      # into its own segment
                 and struct.unpack_from('<I', data, e[0])[0] > off + e[0]]
        lo = 0
        for cut in sorted(e[0] for e in ahead) + [len(data)]:
            if cut > lo:
                part = [e for e in ents if lo <= e[0] < cut]
                out.append((t, seg + struct.pack(fmt, off + lo) + data[lo:cut]))
                if part:
                    out.append((ft, b''.join(bytes([c | (o - lo) >> 8, (o - lo) & 255]) + d for o, c, d in part)))
            lo = cut + 4
        for o, c, d in ahead:
            first += [(t, seg + struct.pack(fmt, off + o) + data[o:o + 4]), (ft, bytes([c, 0]) + d)]
    if first:
        out[at:at] = first
        open(sys.argv[1], 'wb').write(b''.join(rec(t, b) for t, b in out))


if __name__ == '__main__':
    main()
