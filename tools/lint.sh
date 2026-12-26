#!/bin/sh
# What CI checks without the game or its compiler: no pasted machine code, no game files, no broken links in the docs.
set -u
cd "$(dirname "$0")/.."
fail=0
bad() { echo "$1"; fail=1; }

# The five assembly files were assembly in the original too (docs/MATCHING.md). C stays C.
asm=$(git ls-files 'src/*.asm' 'src/*.inc' | grep -vxE 'src/(asmenc\.inc|cpy732\.asm|trans\.asm|lib/cpy\.asm|lib/doscalls\.asm)')
[ -z "$asm" ] || bad "new assembly in src/: $asm"
inline=$(git grep -nE '\b(__asm|_asm|_emit|__emit__)\b' -- 'src/*.c' 'src/*.h')
[ -z "$inline" ] || bad "inline assembly in src/: $inline"

game=$(git ls-files | grep -iE '\.(exe|dll|iso|bin|cue|img|ind|rcs|smk|pcx|obj|lib)$')
[ -z "$game" ] || bad "game or compiler files: $game"
big=$(git ls-files -z -- ':!docs/media' | xargs -0 du -k | awk '$1 > 4096 { print $2 }')
[ -z "$big" ] || bad "files over 4 MB: $big"

python3 -I - <<'P' || fail=1
import os, re, subprocess, sys
bad = 0
for f in subprocess.check_output(['git', 'ls-files', '*.md'], text=True).splitlines():
    text = re.sub(r'```.*?```|`[^`\n]*`', '', open(f, encoding='utf-8').read(), flags=re.S)
    for to in re.findall(r'\]\(([^)\s]+)\)|(?:src|href)="([^"]+)"', text):
        to = (to[0] or to[1]).split('#')[0]
        if to and not re.match(r'[a-z]+:', to) and not os.path.exists(os.path.join(os.path.dirname(f), to)):
            print(f'{f}: broken link to {to}')
            bad = 1
sys.exit(bad)
P
[ $fail -eq 0 ] && echo "ok"
exit $fail
