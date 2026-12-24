#!/bin/sh
# Build the WebAssembly game (port/web/out/): game.html is the whole game with the original programs, redcat.html
# the hand-written one. The C sources are the
# desktop port's own; the web-only part is the __EMSCRIPTEN__ main loop in
# game.c.
#
#   port/web/build.sh      (needs Emscripten: source emsdk_env.sh first, or
#                           have it in .work/emsdk)
#   port/web/serve.sh      then open http://localhost:8080/game.html
#
# No game data goes into out/: the page asks for the player's own game folder
# once and keeps the files it needs in the browser (shell.html, programs.js).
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

# How every program is linked: as a module the page starts (programs.js), with exit() telling the page its code
LINK="-sUSE_SDL=2 -sALLOW_MEMORY_GROWTH=1 -sMODULARIZE -sEXIT_RUNTIME=1
    -sFORCE_FILESYSTEM=1 -lidbfs.js -sINVOKE_RUN=0 -sEXPORTED_RUNTIME_METHODS=callMain,FS,IDBFS"
page() {        # a page from the shell
    sed "s/@PROGRAM@/$1/" "$HERE/shell.html" > "$OUT/$1.html"
    echo "built $OUT/$1.html"
}

emcc -O2 -std=gnu99 -Isrc $(sources library rccore) $(sources executable redcat) \
    $LINK -sEXPORT_NAME=program_redcat -o "$OUT/redcat.js"
page redcat

# The programs from the original source (port/orig/), with the options and sources of CMakeLists.txt. A function
# two files declare differently is an error: calling it would stop the program. The original waits in loops;
# Asyncify lets the browser have its turn in the middle.
#   original <program> <list of sources> <options> <what main returns> [more of the port's files]
original() {
    obj=$(mktemp -d)
    flags="-O2 -Iorig/include -Iorig $3 -Dmain=$1_main -include orig/watcom.h
        -std=gnu89 -funsigned-char -fno-strict-aliasing -fwrapv -fno-builtin -w
        -Wno-int-conversion -Wno-incompatible-pointer-types -Wno-return-mismatch"
    sed -n "/set($2/,/^  )/p" CMakeLists.txt | tr ' ' '\n' | sed -n 's,^${RC_SRC}/,../src/,p' |
        { cat; echo orig/asm.c; } |
        xargs -P 4 -I{} sh -c 'f={}; case $f in
                */dma6.c|*/int9v2.c) h=-DRC_HARDWARE;;
                */smacker.c) h=-Dpalette=xvga_lib_pal;;
                */form/fm2.c) h="-Dcalc_word_length=fm_word_length -Dcalc_space_length=fm_space_length";;
                *) h=;; esac
            emcc '"$(echo $flags)"' $h -c $f -o '"$obj"'/$(basename $f .c).o'
    name=$(echo "$1" | tr a-z A-Z)
    [ ! -f orig/$1_data.c ] || emcc $flags -c orig/$1_data.c -o "$obj/$1_data.o"
    emcc -O2 -std=gnu99 -Iorig $(echo "$3" | tr ' ' '\n' | grep FPS) "-DORIGINAL_NAME=\"$name\"" "-DORIGINAL_MAIN=$1_main" -DORIGINAL_RETURNS=$4 \
        orig/main.c orig/dospc.c orig/dosfile.c $5 "$obj"/*.o \
        $LINK -sASYNCIFY -sASYNCIFY_STACK_SIZE=65536 -Wl,--fatal-warnings \
        -sEXPORT_NAME=program_$1 -o "$OUT/$1.js"
    page "$1"
}
original reken REKEN_ORIGINAL "-I../src/reken -DREKEN" void & reken=$!
original rrrmenu RRRMENU_ORIGINAL "-I../src/rrrmenu -I../src/lib/form -DREKEN -DRRRMENU" int "orig/smack.c src/smacker.c"
original intro INTRO_ORIGINAL "-I../src/intro -DREKEN -DINTRO" int "orig/smack.c src/smacker.c"
original rrr RRR_ORIGINAL "-I../src -Dxvga_lib_pal=palette -DORIGINAL_FPS=30" int "orig/smack.c src/smacker.c"
wait $reken
page game       # all of them, as MOTOR.EXE runs them

# the page's stylesheet, fonts, favicons and box cover (shell.html links them)
cp -R "$HERE/site/." "$HERE/programs.js" "$OUT/"
echo "built $OUT/redcat.html"
