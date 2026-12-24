#!/bin/sh
# Build the WebAssembly game (port/web/out/redcat.*). The C sources are the
# desktop port's own; the web-only part is the __EMSCRIPTEN__ main loop in
# game.c.
#
#   port/web/build.sh      (needs Emscripten: source emsdk_env.sh first, or
#                           have it in .work/emsdk)
#   port/web/serve.sh      then open http://localhost:8080/redcat.html
#
# No game data goes into out/: the page asks for the player's own game folder
# once and keeps the files it needs in the browser (shell.html, save.js).
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
PORT=$(cd "$HERE/.." && pwd)
ROOT=$(cd "$PORT/.." && pwd)

if ! command -v emcc >/dev/null 2>&1; then
    if [ -x "$ROOT/.work/emsdk/upstream/emscripten/emcc" ]; then
        PATH="$ROOT/.work/emsdk/upstream/emscripten:$PATH"
    else
        echo "emcc not found: install Emscripten (emsdk) or source its emsdk_env.sh" >&2
        exit 1
    fi
fi

# the source list of a CMake target in CMakeLists.txt
sources() {
    sed -n "/add_$1($2/,/)/p" "$PORT/CMakeLists.txt" | tr -d ' ' | grep '\.c$'
}

OUT="$HERE/out"
mkdir -p "$OUT"
cd "$PORT"
CORE=$(sources library rccore)
emcc -O2 -std=gnu99 -Isrc $CORE $(sources executable redcat) \
    -sUSE_SDL=2 -sALLOW_MEMORY_GROWTH=1 \
    -sFORCE_FILESYSTEM=1 -lidbfs.js --pre-js "$HERE/save.js" \
    -sINVOKE_RUN=0 -sEXPORTED_RUNTIME_METHODS=callMain,FS \
    --shell-file "$HERE/shell.html" \
    -o "$OUT/redcat.html"

# reken.html: REKEN.EXE from the original source (port/orig/), with the options of CMakeLists.txt's
# reken_original. A function two files declare differently is an error: calling it would stop the
# program. The original waits in loops; Asyncify lets the browser have its turn in the middle.
OBJ=$(mktemp -d)
ORIGINAL="-O2 -Iorig/include -Iorig -I../src/reken -DREKEN -Dmain=reken_main -include orig/watcom.h
    -std=gnu89 -funsigned-char -fno-strict-aliasing -fwrapv -fno-builtin -w
    -Wno-int-conversion -Wno-incompatible-pointer-types -Wno-return-mismatch"
sed -n '/set(REKEN_ORIGINAL/,/^  )/p' CMakeLists.txt | tr ' ' '\n' | sed -n 's,^${RC_SRC}/,../src/,p' |
    { cat; echo orig/asm.c; } |
    xargs -P 6 -I{} sh -c 'f={}; case $f in */dma6.c|*/int9v2.c) h=-DRC_HARDWARE;; *) h=;; esac
        emcc '"$(echo $ORIGINAL)"' $h -c $f -o '"$OBJ"'/$(basename $f .c).o'
emcc -O2 -std=gnu99 -Iorig -DORIGINAL_NAME='"REKEN"' -DORIGINAL_MAIN=reken_main orig/main.c orig/dospc.c orig/dosfile.c "$OBJ"/*.o \
    -sUSE_SDL=2 -sALLOW_MEMORY_GROWTH=1 -sASYNCIFY -sASYNCIFY_STACK_SIZE=65536 \
    -Wl,--fatal-warnings \
    -sFORCE_FILESYSTEM=1 -lidbfs.js --pre-js "$HERE/save.js" \
    -sINVOKE_RUN=0 -sEXPORTED_RUNTIME_METHODS=callMain,FS \
    --shell-file "$HERE/shell.html" \
    -o "$OUT/reken.html"
echo "built $OUT/reken.html"

# the page's stylesheet, fonts, favicons and box cover (shell.html links them)
cp -R "$HERE/site/." "$OUT/"
echo "built $OUT/redcat.html"
