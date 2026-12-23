#!/bin/sh
# Link REKEN.EXE from src/reken/, the src/lib/ modules it shares with RRR.EXE and the libraries, and
# compare the whole file with the game's: starter, program and debug info.
#
#   src/reken/check.sh && reverse-engineering/tools/link/linkreken.sh [OUTDIR]   (default: a new .work/link/reken.XXXXXX)
#
# modcarve.py cuts the game into its 200 modules by its own debug info and puts a real object in the
# place of every module we have. OWN must all fit, or it stops with the reason; the rest is left to the
# game's bytes when it does not fit (log: OUTDIR/carve.log). A src/lib/ source with an `#ifdef REKEN` is
# compiled here with -dREKEN. src/lib/ objects come from src/check.sh, so
# do not run that beside this. Linker and libraries: Watcom 10.6; starter: 10.5's WSTUB.EXE.
set -eu
cd "$(dirname "$0")/../../.."
OWN='main infio gfx module1 module2 module3 module4 menuanim logic somdata'
t=reverse-engineering/tools/link; w=.work/watcom/dos; l=$w/C106/WATCOM/LIB386
mkdir -p .work/link
out=${1:-$(mktemp -d .work/link/reken.XXXXXX)}; mkdir -p "$out"
o=$(cat .work/reken/latest)
set --
for m in $OWN; do set -- "$@" --obj "$o/$(echo $m | tr a-z A-Z).OBJ=$m.c"; done
set -- "$@" --try "$o/INVOER.OBJ=invoer.c"
while read -r f m; do
    case $f in ''|'#'*) continue;; esac
    [ -f ".work/src/$f.OBJ" ] || { echo "linkreken.sh: no .work/src/$f.OBJ: run src/check.sh first"; exit 1; }
    o=.work/src/$f.OBJ
    c=src/lib/$(echo "$f" | tr A-Z a-z).c
    if [ -f "$c" ] && grep -q '^#if.*def REKEN' "$c"; then      # another version here: compile it as such
        mkdir -p "$out/lib"; cp "$c" "$out/lib/$f.C"; cp src/rrr.h "$out/lib/RRR.H"
        reverse-engineering/tools/wc/wcc.sh "$out/lib" "$f.C" -bt=dos -3r -s -ox -dREKEN "-fo=$f.OBJ" > "$out/lib/$f.log" 2>&1 || true
        o=$out/lib/$f.OBJ
        [ -f "$o" ] || { cat "$out/lib/$f.log"; echo "linkreken.sh: $c does not compile with -dREKEN"; exit 1; }
    fi
    set -- "$@" --try "$o=$m"
done < $t/rekenlibs.args
for f in $l/DOS/CLIB3R.LIB $l/MATH387R.LIB $l/DOS/EMU387.LIB .work/dl/fgchain/W/FG32.LIB; do set -- "$@" --lib "$f"; done
.work/venv/bin/python $t/modcarve.py .work/iso/REKEN.EXE "$out" "$@" > "$out/carve.log" 2>&1 || { tail -12 "$out/carve.log"; exit 1; }
tail -1 "$out/carve.log"
cp $t/REKEN.LNK "$out/REKEN.LNK"; cp $w/C/WATCOM/BINW/WSTUB.EXE "$out/WSTUB105.EXE"
$t/wlink.sh "$out" REKEN.LNK > "$out/link.log" 2>&1
[ -f "$out/REKEN.EXE" ] || { tail -5 "$out/link.log"; echo "linkreken.sh: no REKEN.EXE (see $out/WLINK.OUT)"; exit 1; }
.work/venv/bin/python $t/lecmp.py "$out/REKEN.EXE" .work/iso/REKEN.EXE > "$out/cmp.log"
tail -3 "$out/cmp.log"
cmp "$out/REKEN.EXE" .work/iso/REKEN.EXE
