#!/bin/sh
# Assemble with Watcom's WASM under Wine, next to wcc.sh.
#
#   reverse-engineering/tools/wc/wasm.sh SRCDIR FILE.ASM [wasm options]
#
# fwdfix.py then puts the forward references first, as the original assembler did.
# SRCDIR holds FILE.ASM and receives FILE.OBJ and WASM.OUT (the messages). Exit 0 when the object is
# newer than the start of this run. WC=<dir> picks another install (default: 10.6, the one
# whose Win32 WASM we have).
set -eu
[ $# -ge 2 ] || { sed -n 2,9p "$0"; exit 2; }
root=$(cd "$(dirname "$0")/../../.." && pwd)
wc=$(cd "${WC:-$root/.work/watcom/dos/C106/WATCOM}" && pwd); src=$(cd "$1" && pwd); file=$2; shift 2
base=${file%.*}
W=$(winepath -w "$wc" 2>/dev/null)
stamp=$(mktemp); trap 'rm -f "$stamp"' EXIT
(cd "$src" && WATCOM="$W" WINEPATH="$W\\BINW;$W\\BINNT" WINEDEBUG=-all \
    timeout 60 wine "$W\\BINNT\\WASM.EXE" "$@" "-fo=$base.OBJ" "$file" > WASM.OUT 2>&1) || true
tr -d '\r' < "$src/WASM.OUT" | grep -iE 'error|warning' | grep -v ' 0 warnings, 0 errors' | tail -8 || true
[ "$src/$base.OBJ" -nt "$stamp" ]
"$root/.work/venv/bin/python" "$root/reverse-engineering/tools/wc/fwdfix.py" "$src/$base.OBJ"
