#!/bin/sh
# Link RRR.EXE from every src/ module and every library module we have, and compare it with the game.
#
#   src/check.sh && reverse-engineering/tools/link/linkall.sh [OUTDIR]     (default .work/link/all)
#
# src/check.sh leaves the objects in .work/src; srcplace.py finds where each belongs (and refuses one
# whose code, fixup sites or data do not fit). libs.args lists the library modules as LIB:MODULE@ADDR,
# taken out of the libraries here. What no object covers still comes from the game's own bytes
# (blob.py). The last line is the score; every src/ module has to be in the link or it fails.
set -eu
cd "$(dirname "$0")/../../.."
t=reverse-engineering/tools/link; out=${1:-.work/link/all}; py=.work/venv/bin/python
mkdir -p "$out/lib"
$py $t/libargs.py "$out/lib" < $t/libs.args > "$out/libs.txt"
$py $t/srcplace.py .work/src/*.OBJ > "$out/src.txt" 2> "$out/src.log"
if grep ' NO    ' "$out/src.log"; then echo "linkall.sh: these modules do not fit"; exit 1; fi
echo "$(grep -c -- --obj "$out/src.txt") src/ modules, $(grep -c -- --obj "$out/libs.txt") library modules"
$t/link.sh "$out" $(cat "$out/libs.txt" "$out/src.txt") > "$out/link.log" 2>&1 || { tail -5 "$out/link.log"; exit 1; }
tail -3 "$out/link.log"
cmp "$out/RRR.EXE" .work/iso/RRR.EXE
