#!/bin/sh
# Link RRRMENU.EXE from src/rrrmenu/, src/lib/form/, the src/lib/ modules in its version and the libraries,
# and compare the whole file with the game's.
#
#   src/check.sh && src/rrrmenu/check.sh && reverse-engineering/tools/link/linkrrrmenu.sh [OUTDIR]
#                                                               (default: a new .work/link/rrrmenu.XXXXXX)
#
# By address, as linkintro.sh does for INTRO.EXE; rrrmenulibs.args lists the library modules. A src/lib/ source
# with an `#ifdef REKEN` or `RRRMENU` is compiled here with both defined; the other objects come from
# src/check.sh, so do not run that beside this. All modules must fit. Libraries and starter: Watcom 10.5, where
# the other three programs have 10.6's libraries.
set -eu
cd "$(dirname "$0")/../../.."
MODS='STDLIB DMA6 SNDBUF RCTOOLS EASY FILEPATH FILEIO SFILEIO RCPCX RCASCII INT9V2 RCOBJ RCIMGRET BEEP RCBUTTON
      AUDIO SUPPORT DOSCALLS PLAYER PAL CPY COMMANDS NOTES AUTOMATO TRACKER READ'
t=reverse-engineering/tools/link; w=.work/watcom/dos; py=.work/venv/bin/python
export LINKPROG=RRRMENU
mkdir -p .work/link
out=${1:-$(mktemp -d .work/link/rrrmenu.XXXXXX)}; mkdir -p "$out/lib" "$out/src"
own=$(cat .work/rrrmenu/latest)
[ -f "$own/MAIN.OBJ" ] || { echo "linkrrrmenu.sh: no $own/MAIN.OBJ: run src/rrrmenu/check.sh first"; exit 1; }
set -- "$own"/*.OBJ                       # its own code, the form library, SMACKER and MOUSE
cp src/rrr.h "$out/src/RRR.H"
for m in $MODS; do
    c=src/lib/$(echo "$m" | tr A-Z a-z).c; o=.work/src/$m.OBJ
    if [ -f "$c" ] && grep -q '^#if.*\(REKEN\|RRRMENU\)' "$c"; then
        o=$out/src/$m.OBJ; cp "$c" "$out/src/$m.C"
        reverse-engineering/tools/wc/wcc.sh "$out/src" "$m.C" -bt=dos -3r -s -ox -dREKEN -dRRRMENU "-fo=$m.OBJ" > "$out/src/$m.log" 2>&1 || true
        [ -f "$o" ] || { cat "$out/src/$m.log"; echo "linkrrrmenu.sh: $c does not compile with -dRRRMENU"; exit 1; }
    fi
    [ -f "$o" ] || { echo "linkrrrmenu.sh: no $o: run src/check.sh first"; exit 1; }
    set -- "$@" "$o"
done
$py $t/libargs.py "$out/lib" < $t/rrrmenulibs.args > "$out/libs.txt"
$py $t/srcplace.py "$@" > "$out/src.txt" 2> "$out/src.log"
if grep ' NO    ' "$out/src.log"; then echo "linkrrrmenu.sh: these modules do not fit"; exit 1; fi
echo "$(grep -c -- --obj "$out/src.txt") src/ modules, $(grep -c -- --obj "$out/libs.txt") library modules"
cp $t/RRRMENU.LNK "$out/RRRMENU.LNK"; cp $w/C/WATCOM/BINW/WSTUB.EXE "$out/WSTUB105.EXE"
$py $t/blob.py .work/iso/RRRMENU.EXE "$out" $(cat "$out/libs.txt" "$out/src.txt") > "$out/link.log" 2>&1 || { tail -5 "$out/link.log"; exit 1; }
$t/wlink.sh "$out" RRRMENU.LNK >> "$out/link.log" 2>&1
[ -f "$out/RRRMENU.EXE" ] || { tail -5 "$out/link.log"; echo "linkrrrmenu.sh: no RRRMENU.EXE (see $out/WLINK.OUT)"; exit 1; }
$py $t/lecmp.py "$out/RRRMENU.EXE" .work/iso/RRRMENU.EXE > "$out/cmp.log"
tail -3 "$out/cmp.log"
cmp "$out/RRRMENU.EXE" .work/iso/RRRMENU.EXE
