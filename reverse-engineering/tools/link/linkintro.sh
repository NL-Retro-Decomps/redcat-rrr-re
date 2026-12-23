#!/bin/sh
# Link INTRO.EXE from src/intro/, the src/lib/ modules in its version and the libraries, and compare
# the whole file with the game's.
#
#   src/check.sh && src/intro/check.sh && reverse-engineering/tools/link/linkintro.sh [OUTDIR]
#                                                               (default: a new .work/link/intro.XXXXXX)
#
# INTRO.EXE has no debug info, so this goes by address, as linkall.sh does for RRR.EXE: srcplace.py finds
# where each object belongs, introlibs.args lists the library modules, blob.py takes the rest from the
# game's bytes. A src/lib/ source with an `#ifdef REKEN` or `INTRO` is compiled here with both defined; the
# other objects come from src/check.sh, so do not run that beside this. MODS must all fit. Linker and
# libraries: Watcom 10.6; starter: 10.5's WSTUB.EXE.
set -eu
cd "$(dirname "$0")/../../.."
MODS='STDLIB DMA6 SNDBUF RCTOOLS EASY FILEPATH FILEIO SFILEIO SMACKER INT9V2 SUPPORT AUDIO DOSCALLS PLAYER RCPCX
      RCBUTTON MOUSE RCASCII COMMANDS NOTES AUTOMATO PAL RCOBJ RCIMGRET CPY TRACKER READ'
t=reverse-engineering/tools/link; w=.work/watcom/dos; py=.work/venv/bin/python
export LINKPROG=INTRO
mkdir -p .work/link
out=${1:-$(mktemp -d .work/link/intro.XXXXXX)}; mkdir -p "$out/lib" "$out/src"
own=$(cat .work/intro/latest)/MAIN.OBJ
[ -f "$own" ] || { echo "linkintro.sh: no $own: run src/intro/check.sh first"; exit 1; }
set -- "$own"
cp src/rrr.h "$out/src/RRR.H"
for m in $MODS; do
    c=src/lib/$(echo "$m" | tr A-Z a-z).c; o=.work/src/$m.OBJ
    if [ -f "$c" ] && grep -q '^#if.*\(REKEN\|INTRO\)' "$c"; then
        o=$out/src/$m.OBJ; cp "$c" "$out/src/$m.C"
        reverse-engineering/tools/wc/wcc.sh "$out/src" "$m.C" -bt=dos -3r -s -ox -dREKEN -dINTRO "-fo=$m.OBJ" > "$out/src/$m.log" 2>&1 || true
        [ -f "$o" ] || { cat "$out/src/$m.log"; echo "linkintro.sh: $c does not compile with -dINTRO"; exit 1; }
    fi
    [ -f "$o" ] || { echo "linkintro.sh: no $o: run src/check.sh first"; exit 1; }
    set -- "$@" "$o"
done
$py $t/libargs.py "$out/lib" < $t/introlibs.args > "$out/libs.txt"
$py $t/srcplace.py "$@" > "$out/src.txt" 2> "$out/src.log"
if grep ' NO    ' "$out/src.log"; then echo "linkintro.sh: these modules do not fit"; exit 1; fi
echo "$(grep -c -- --obj "$out/src.txt") src/ modules, $(grep -c -- --obj "$out/libs.txt") library modules"
cp $t/INTRO.LNK "$out/INTRO.LNK"; cp $w/C/WATCOM/BINW/WSTUB.EXE "$out/WSTUB105.EXE"
$py $t/blob.py .work/iso/INTRO.EXE "$out" $(cat "$out/libs.txt" "$out/src.txt") > "$out/link.log" 2>&1 || { tail -5 "$out/link.log"; exit 1; }
$t/wlink.sh "$out" INTRO.LNK >> "$out/link.log" 2>&1
[ -f "$out/INTRO.EXE" ] || { tail -5 "$out/link.log"; echo "linkintro.sh: no INTRO.EXE (see $out/WLINK.OUT)"; exit 1; }
$py $t/lecmp.py "$out/INTRO.EXE" .work/iso/INTRO.EXE > "$out/cmp.log"
tail -3 "$out/cmp.log"
cmp "$out/INTRO.EXE" .work/iso/INTRO.EXE
