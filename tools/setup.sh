#!/bin/sh
# Check what this computer has for building the port and for the matching decompilation. Changes nothing.
#
#   tools/setup.sh [--port]      --port: only what the port needs
#
# Exit 0 when everything is there. docs/COMPILER.md explains how to get what is missing.
set -u
cd "$(dirname "$0")/.."
missing=0
ok()   { echo "  ok       $1"; }
miss() { echo "  MISSING  $1"; echo "           $2"; missing=1; }
have() { command -v "$1" >/dev/null 2>&1; }
file() { if [ -e "$1" ]; then ok "$1"; else miss "$1" "$2"; fi; }

echo "The port:"
if have cmake; then ok cmake; else miss cmake "install CMake 3.16 or newer"; fi
if have cc; then ok "a C compiler"; else miss "a C compiler" "install gcc or clang"; fi
if have sdl2-config || pkg-config --exists sdl2 2>/dev/null; then ok SDL2
else miss SDL2 "install its development files (Debian and Ubuntu: libsdl2-dev)"; fi

if [ "${1:-}" != --port ]; then
    echo "The matching decompilation:"
    if have wine && have winepath; then ok wine; else miss wine "it runs the 1996 compiler"; fi
    if .work/venv/bin/python -c 'import capstone, unicorn, PIL' 2>/dev/null; then ok "Python packages in .work/venv"
    else miss "Python packages in .work/venv" \
        "python3 -m venv .work/venv && .work/venv/bin/pip install capstone unicorn pillow"; fi
    file .work/watcom/dos/C/WATCOM/BINNT/WCC386.EXE "Watcom C/C++ 10.5 (docs/COMPILER.md)"
    file .work/watcom/dos/C106/WATCOM/BINNT/WLINK.EXE "Watcom 10.6's linker, libraries and WASM (docs/COMPILER.md)"
    file .work/dl/fgchain/W/FG32.LIB "Fastgraph's library, for linking REKEN.EXE (docs/COMPILER.md)"
    for p in rrr reken rrrmenu intro; do
        file ".work/le/$p.elf" "python3 tools/leparse.py .work/iso/$(echo $p | tr a-z A-Z).EXE .work/le/$p"
    done
    echo "The game (data/original.sha256):"
    while read -r sum name; do
        case $name in .work/iso/*) ;; *) continue;; esac       # the programs; the disc image itself is not needed
        if [ ! -f "$name" ]; then miss "$name" '7z x -o.work/iso "<your disc image>"'
        elif [ "$(sha256sum "$name" | cut -d' ' -f1)" = "$sum" ]; then ok "$name"
        else miss "$name" "this is another version, or it was changed: extract it again from the disc"; fi
    done < data/original.sha256
fi
[ $missing -eq 0 ] && echo "Everything is there."
exit $missing
