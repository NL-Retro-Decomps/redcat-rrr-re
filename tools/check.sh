#!/bin/sh
# Rebuild the four programs from src/ and compare them with the game's: every function, then the whole files.
#
#   tools/check.sh [--no-link]      --no-link: only the functions
#
# Exit 0 when nothing got worse: no function differs, no address is wrong, and every file is identical. It takes
# well under a minute. Needs what tools/setup.sh checks. One run at a time per folder: the scripts share .work/src.
set -u
cd "$(dirname "$0")/.."
mkdir -p .work
log=$(mktemp -d .work/check.XXXXXX)
fail=0

functions() {       # name, script, how many functions have to match
    "$2" > "$log/$1.log" 2>&1; rc=$?
    n=$(grep -c ' MATCH at' "$log/$1.log"); wrong=$(grep -cE 'WRONG |DISAGREES' "$log/$1.log")
    if [ $rc -eq 0 ] && [ "$n" -ge "$3" ] && [ "$wrong" -eq 0 ]; then echo "ok      $1.EXE: $n functions match"
    else echo "FAILED  $1.EXE: $n of $3 functions match, $wrong wrong addresses or segments ($log/$1.log)"; fail=1; fi
}
file() {            # name, script
    if "tools/link/$2" > "$log/$1.link.log" 2>&1; then echo "ok      $1.EXE: the file is identical"
    else echo "FAILED  $1.EXE: the file differs or does not link ($log/$1.link.log)"; fail=1; fi
}

functions RRR src/check.sh "$(cat src/matched.baseline)"
functions REKEN src/reken/check.sh "$(cat src/reken/matched.baseline)"
functions RRRMENU src/rrrmenu/check.sh "$(cat src/rrrmenu/matched.baseline)"
functions INTRO src/intro/check.sh "$(cat src/intro/matched.baseline)"
if [ "${1:-}" != --no-link ]; then
    if [ $fail -ne 0 ]; then echo "Not linked: fix the functions first."
    else
        file RRR linkall.sh; file REKEN linkreken.sh; file RRRMENU linkrrrmenu.sh; file INTRO linkintro.sh
    fi
fi
exit $fail
