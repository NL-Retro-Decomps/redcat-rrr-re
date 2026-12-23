#!/bin/sh
# Compile RRRMENU.EXE's own modules (src/rrrmenu/*.c, sharing src/rrrmenu/rrrmenu.h) and Davilex's form
# library (src/lib/form/*.c, form.h: of the four programs only RRRMENU has it) with the game's compiler
# and options (Watcom C/C++ 10.5, -3r -s -ox; MATCHING.md) and compare every function, fixup target
# and data segment with RRRMENU.EXE, at the addresses in the names file
# (reverse-engineering/analysis/rrrmenu_names.txt). src/check.sh does the same for RRR.EXE.
# Each run builds in a new folder .work/rrrmenu/run.XXXXXX and deletes nothing; .work/rrrmenu/latest
# names the last complete one.
#   src/rrrmenu/check.sh [-v]  (-v: also the differing bytes)
set -eu
cd "$(dirname "$0")/../.."
mkdir -p .work/rrrmenu
w=$(mktemp -d .work/rrrmenu/run.XXXXXX)
cp src/rrrmenu/rrrmenu.h "$w/RRRMENU.H"
cp src/lib/form/form.h "$w/FORM.H"
for f in src/rrrmenu/*.c src/lib/form/*.c; do
    m=$(basename "$f" .c | tr a-z A-Z)
    cp "$f" "$w/$m.C"
    reverse-engineering/tools/wc/wcc.sh "$w" "$m.C" -bt=dos -3r -s -ox "-fo=$m.OBJ" | grep -iE 'error|warning' | grep -v ' 0 warnings, 0 errors' || true
    [ -f "$w/$m.OBJ" ] || { echo "src/rrrmenu/check.sh: no object for $f (see $w/WCC.OUT)"; exit 1; }
done
# library modules shared with the other games, in RRRMENU's own version (-dRRRMENU)
own_lib="src/lib/smacker.c src/lib/mouse.c"
for f in $own_lib; do
    m=$(basename "$f" .c | tr a-z A-Z)
    cp "$f" "$w/$m.C"
    reverse-engineering/tools/wc/wcc.sh "$w" "$m.C" -bt=dos -3r -s -ox -dREKEN -dRRRMENU "-fo=$m.OBJ" | grep -iE 'error|warning' | grep -v ' 0 warnings, 0 errors' || true
    [ -f "$w/$m.OBJ" ] || { echo "src/rrrmenu/check.sh: no object for $f (see $w/WCC.OUT)"; exit 1; }
done
for f in src/rrrmenu/*.c src/lib/form/*.c $own_lib; do
    m=$(basename "$f" .c | tr a-z A-Z)
    if [ "${1:-}" = -v ]; then .work/venv/bin/python reverse-engineering/tools/wc/objmatch.py rrrmenu "$w/$m.OBJ"
    else .work/venv/bin/python reverse-engineering/tools/wc/objmatch.py rrrmenu "$w/$m.OBJ" | grep -v '^      '; fi
done | tee "$w/check.out"
awk '/^data: /{s+=$2; t+=$4} END{printf "DATA: %d of %d data-segment bytes identical in place\n", s, t}' "$w/check.out"
echo "$w" > .work/rrrmenu/latest
echo "BUILD: $w"
