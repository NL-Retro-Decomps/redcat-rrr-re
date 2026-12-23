#!/usr/bin/env python3
"""libargs.py: take library modules out of their libraries and print blob.py's arguments for them.

usage: libargs.py OUTDIR < libs.args

A `--obj LIB:MODULE@ADDR,SEG=ADDR...` line becomes `--obj OUTDIR/<file>.OBJ@ADDR,...`; LIB is a name
given by an earlier `lib NAME PATH` line, which also becomes a `--lib PATH`. Other lines pass through.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from libobj import raw_modules           # noqa: E402


def main():
    out, libs = sys.argv[1], {}
    for line in sys.stdin:
        w = line.split('#')[0].split()
        if not w:
            continue
        if w[0] == 'lib':
            libs[w[1]] = {(n or '').lower(): raw for n, raw in raw_modules(open(w[2], 'rb').read())}
            print('--lib', w[2])
        elif w[0] == '--obj':
            what, at = w[1].rsplit('@', 1)
            lib, mod = what.split(':', 1)
            f = os.path.join(out, '%s_%s.OBJ' % (lib, ''.join(c if c.isalnum() or c == '_' else '_' for c in mod)))
            open(f, 'wb').write(libs[lib][mod.lower()])
            print('--obj %s@%s' % (f, at))
        else:
            print(' '.join(w))


if __name__ == '__main__':
    main()
