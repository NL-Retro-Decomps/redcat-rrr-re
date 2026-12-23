#!/bin/sh
# Compile REKEN.EXE's own modules (src/reken/*.c, sharing src/reken/reken.h) with the game's compiler
# and options (Watcom C/C++ 10.5, -3r -s -ox; MATCHING.md) and compare every function, fixup target
# and data segment with REKEN.EXE, at the addresses its own debug info gives
# (reverse-engineering/analysis/reken_names.txt). src/check.sh does the same for RRR.EXE.
# Each run builds in a new folder .work/reken/run.XXXXXX and deletes nothing; .work/reken/latest
# names the last complete one.
#   src/reken/check.sh [-v]  (-v: also the differing bytes)
set -eu
cd "$(dirname "$0")/../.."
mkdir -p .work/reken
w=$(mktemp -d .work/reken/run.XXXXXX)
cp src/reken/reken.h "$w/REKEN.H"
for f in src/reken/*.c; do
    m=$(basename "$f" .c | tr a-z A-Z)
    cp "$f" "$w/$m.C"
    reverse-engineering/tools/wc/wcc.sh "$w" "$m.C" -bt=dos -3r -s -ox "-fo=$m.OBJ" | grep -iE 'error|warning' | grep -v ' 0 warnings, 0 errors' || true
    [ -f "$w/$m.OBJ" ] || { echo "src/reken/check.sh: no object for $f (see $w/WCC.OUT)"; exit 1; }
done
for f in src/reken/*.c; do
    m=$(basename "$f" .c | tr a-z A-Z)
    if [ "${1:-}" = -v ]; then .work/venv/bin/python reverse-engineering/tools/wc/objmatch.py reken "$w/$m.OBJ"
    else .work/venv/bin/python reverse-engineering/tools/wc/objmatch.py reken "$w/$m.OBJ" | grep -v '^      '; fi
done | tee "$w/check.out"
awk '/^data: /{s+=$2; t+=$4} END{printf "DATA: %d of %d data-segment bytes identical in place\n", s, t}' "$w/check.out"
echo "$w" > .work/reken/latest
echo "BUILD: $w"
