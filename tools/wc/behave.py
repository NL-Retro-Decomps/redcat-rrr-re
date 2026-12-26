#!/usr/bin/env python3
"""behave.py: does a compiled function behave like the game's? grind's behaviour check (grind/behave.py in
../grind-machine, installed in .work/venv), for redcat's own objects as well as grind runs.

usage: behave.py RUN_DIR [CAND.c|output-DIR ...]      grind run directory; its candidates (default: its base.c)
       behave.py --obj FILE.OBJ FUNC SRC.c            our src/ build (.work/src/MOD.OBJ) of FUNC against the game

The check runs the game's function and ours under Unicorn from the same coverage-guided inputs, every callee
stubbed, and compares the calls (callee, arguments per prototype, every byte written outside the stack) and
the return; registers, stack garbage and parameter bits above their type differ between the two sides, so an
unset local or a truncating cast diverges. MATCHING.md section 6 and grind's README have the details and the
limits.
"""
import os
import shutil
import sys
import tempfile

from grind import behave, perm, project

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))


def obj_mode(obj, func, src):
    """FUNC of our object OBJ, its prototypes from SRC.c and the headers: a temporary grind run whose base is
    the object itself"""
    tmp = tempfile.mkdtemp(prefix='behave.')
    try:
        d = perm.setup(project.find(ROOT), src, func, run_dir=os.path.join(tmp, 'run'))
        data = open(obj, 'rb').read()
        line = behave.prepare(d, lambda: data)
        print('%s: %s' % (func, obj))
        print(line.replace('base.c', 'ours') if line else 'no behaviour check for this target')
        return 0 if line and 'behaves like the game' in line else 1
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def main():
    a = sys.argv[1:]
    if not a or a[0] in ('-h', '--help'):
        print(__doc__)
        return 2
    if a[0] == '--obj':
        if len(a) != 4:
            print(__doc__)
            return 2
        return obj_mode(*a[1:])
    return behave.main(a)


if __name__ == '__main__':
    sys.exit(main())
