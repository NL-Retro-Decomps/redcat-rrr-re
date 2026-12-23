#!/bin/sh
# Compile INTRO.EXE's own modules (src/intro/*.c, sharing src/intro/intro.h) with the game's compiler
# and options (Watcom C/C++ 10.5, -3r -s -ox; MATCHING.md) and compare every function, fixup target
# and data segment with INTRO.EXE, at the addresses in the names file
# (reverse-engineering/analysis/intro_names.txt). src/check.sh does the same for RRR.EXE.
# Each run builds in a new folder .work/intro/run.XXXXXX and deletes nothing; .work/intro/latest
# names the last complete one.
#   src/intro/check.sh [-v]  (-v: also the differing bytes)
set -eu
cd "$(dirname "$0")/../.."
mkdir -p .work/intro
w=$(mktemp -d .work/intro/run.XXXXXX)
cp src/intro/intro.h "$w/INTRO.H"
for f in src/intro/*.c; do
    m=$(basename "$f" .c | tr a-z A-Z)
    cp "$f" "$w/$m.C"
    reverse-engineering/tools/wc/wcc.sh "$w" "$m.C" -bt=dos -3r -s -ox "-fo=$m.OBJ" | grep -iE 'error|warning' | grep -v ' 0 warnings, 0 errors' || true
    [ -f "$w/$m.OBJ" ] || { echo "src/intro/check.sh: no object for $f (see $w/WCC.OUT)"; exit 1; }
done
for f in src/intro/*.c; do
    m=$(basename "$f" .c | tr a-z A-Z)
    if [ "${1:-}" = -v ]; then .work/venv/bin/python reverse-engineering/tools/wc/objmatch.py intro "$w/$m.OBJ"
    else .work/venv/bin/python reverse-engineering/tools/wc/objmatch.py intro "$w/$m.OBJ" | grep -v '^      '; fi
done | tee "$w/check.out"
awk '/^data: /{s+=$2; t+=$4} END{printf "DATA: %d of %d data-segment bytes identical in place\n", s, t}' "$w/check.out"
echo "$w" > .work/intro/latest
echo "BUILD: $w"
