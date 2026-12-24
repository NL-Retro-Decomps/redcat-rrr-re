#!/bin/sh
# Build (if needed) and play the game from a game directory: the CD root or the
# installed C:\DAVILEX\RCREKEN (the one with RCS.IND, RC.IND and TRANS.DAT).
#   port/play.sh <game data dir> [--race 1..23] [--fps N] [--scale N] [--fullscreen] [--save DIR] [/NI] [/NOMUSIC]
# /NI: no intro. --race: only that race.
set -e
PORT=$(cd "$(dirname "$0")" && pwd)
DATA=${1:?usage: play.sh <game data dir> [--race 1..23] [--fps N] [--scale N] [--fullscreen] [--save DIR] [/NI] [/NOMUSIC]}
shift
if [ -f "$PORT/build/CMakeCache.txt" ] &&
        ! grep -qxF "CMAKE_HOME_DIRECTORY:INTERNAL=$PORT" "$PORT/build/CMakeCache.txt"; then
    # the project folder was moved: set the build up again
    cmake --fresh -S "$PORT" -B "$PORT/build" >/dev/null
elif [ ! -x "$PORT/build/motor" ]; then
    cmake -S "$PORT" -B "$PORT/build" >/dev/null
fi
cmake --build "$PORT/build" -j >/dev/null
exec "$PORT/build/motor" "$DATA" "$@"
