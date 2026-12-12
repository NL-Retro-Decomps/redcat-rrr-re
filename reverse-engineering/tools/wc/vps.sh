#!/bin/sh
# vps.sh: run the decomp-permuter grind for bull_crash_tick on a VPS.
# WCC386 runs inside unicorn (reverse-engineering/tools/wc/wccemu.py), so the target box needs no Wine.
#
# here:   reverse-engineering/tools/wc/vps.sh bundle [OUT.tar.gz]
# there:  tar xf OUT.tar.gz && cd rrr-perm
#         reverse-engineering/tools/wc/vps.sh setup            # venv + deps + a permuter run dir
#         reverse-engineering/tools/wc/vps.sh verify           # pipeline self-check: must print 3
#         reverse-engineering/tools/wc/vps.sh grind [H] [J]    # H hours (default 24), J jobs (default nproc)
#         reverse-engineering/tools/wc/vps.sh stop             # the grind: wcperm.py run and the permuter
#         reverse-engineering/tools/wc/vps.sh status
#         reverse-engineering/tools/wc/vps.sh ui [stop]  # read-only web page at https://$UI_HOST (grindui.py behind
#                                  Traefik: Let's Encrypt, basic auth user 'grind', password asked once); the
#                                  DNS A record must point here and ports 80/443 be open
set -eu
root=$(cd "$(dirname "$0")/../../.." && pwd)
func=bull_crash_tick
run_dir() { ls -d "$root"/.work/perm/"$func"*/ 2>/dev/null | sed "s:/*$::" | sort -V | tail -1; }

case ${1:-} in
bundle)
    out=${2:-rrr-perm.tar.gz}
    cd "$root"
    tar czf "$out" \
        --exclude='__pycache__' \
        reverse-engineering/tools/wc \
        reverse-engineering/analysis/rrr_names.txt \
        src/rrr.h src/crashbull.c \
        .work/watcom/dos/C/WATCOM/BINW/WCC386.EXE \
        .work/watcom/dos/C/WATCOM/H \
        .work/le/rrr.obj1.bin .work/le/rrr.json \
        .work/ext-permuter
    echo "made $(cd "$(dirname "$out")" && pwd)/$(basename "$out") ($(du -h "$out" | cut -f1))"
    echo "on the VPS: mkdir rrr-perm && tar xf $(basename "$out") -C rrr-perm && cd rrr-perm"
    echo "            reverse-engineering/tools/wc/vps.sh setup && reverse-engineering/tools/wc/vps.sh verify"
    ;;
setup)
    cd "$root"
    command -v python3 >/dev/null || { echo "setup: python3 missing"; exit 1; }
    [ -d .work/venv ] || python3 -m venv .work/venv
    .work/venv/bin/pip -q install --upgrade pip >/dev/null 2>&1 || true
    .work/venv/bin/python -m pip -q install unicorn capstone toml flask
    .work/venv/bin/python reverse-engineering/tools/wc/wcperm.py setup src/crashbull.c "$func"
    echo "setup done: $(run_dir)"
    ;;
verify)
    cd "$root"
    d=$(run_dir); [ -n "$d" ] || { echo "verify: no run dir; run setup first"; exit 1; }
    ( cd "$d" && ./compile.sh base.c -o base.check.obj ) >/dev/null
    .work/venv/bin/python reverse-engineering/tools/wc/fndiff.py rrr "$d/base.check.obj" "$func" | tail -3
    echo "verify: expect '3 instruction diffs' above (the game materialises the f24 load, we fold it)"
    ;;
grind)
    cd "$root"
    h=${2:-24} j=${3:-$(nproc)}
    mkdir -p .work/pi
    nohup .work/venv/bin/python reverse-engineering/tools/wc/wcperm.py run \
        --hours "$h" --jobs "$j" src/crashbull.c:"$func" > .work/pi/grind.log 2>&1 &
    echo $! > .work/pi/grind.pid
    sleep 5
    echo "grinding: ${h}h on ${j} jobs -> .work/pi/grind.log"
    echo "  watch:  tail -f .work/pi/grind.log ; tail -c 300 \$(ls -t .work/perm/*.log | head -1)"
    echo "  stop:   reverse-engineering/tools/wc/vps.sh stop"
    ;;
stop)
    # wcperm.py run starts the permuter in its own session (its process group holds the workers), so killing
    # wcperm.py alone leaves the permuter grinding (2026-12-13): stop both. Candidates already written stay;
    # this skips run's closing rows.txt, which grindui.py's own counts stand in for.
    cd "$root"
    p=$(cat .work/pi/grind.pid 2>/dev/null || true)
    if [ -n "$p" ] && kill -0 "$p" 2>/dev/null; then
        groups=$(pgrep -P "$p" || true)          # the permuter: the leader of its process group
        kill "$p"
    else                                        # a grind started before grind.pid existed
        pkill -f "^[^ ]*python[^ ]* [^ ]*wcperm.py run" || true
        groups=$(pgrep -f "^[^ ]*python[^ ]* [^ ]*ext-permuter/permuter.py" | while read -r q; do ps -o pgid= -p "$q"; done | sort -u)
    fi
    for g in $groups; do kill -INT -"$g" 2>/dev/null || true; done
    sleep 5
    for g in $groups; do kill -KILL -"$g" 2>/dev/null || true; done
    : > .work/pi/grind.pid
    left=$(pgrep -fc "^[^ ]*python[^ ]* [^ ]*(ext-permuter/permuter.py|wcperm.py run)" || true)
    echo "stopped; grind processes left: ${left:-0}"
    ;;
ui)
    cd "$root"
    host=${UI_HOST:-grindmachine.retrodecomps.nl} port=${UI_PORT:-8000} tv=v3.3.4
    t=$root/.work/pi/traefik
    mkdir -p "$t"
    for p in "$root/.work/pi/ui.pid" "$t/traefik.pid"; do
        if [ -s "$p" ] && kill -0 "$(cat "$p")" 2>/dev/null; then kill "$(cat "$p")" 2>/dev/null || sudo kill "$(cat "$p")" || true; fi
        [ -e "$p" ] && : > "$p"
    done
    [ "${2:-}" = stop ] && { echo "ui stopped"; exit 0; }
    if [ ! -x "$t/traefik" ]; then
        case $(uname -m) in x86_64) a=amd64 ;; aarch64) a=arm64 ;; *) echo "ui: no Traefik build for $(uname -m)"; exit 1 ;; esac
        curl -fsSL "https://github.com/traefik/traefik/releases/download/$tv/traefik_${tv}_linux_$a.tar.gz" | tar xz -C "$t" traefik
    fi
    if [ ! -s "$t/htpasswd" ]; then
        printf 'password for user grind: '; stty -echo; read -r pw; stty echo; echo
        [ -n "$pw" ] || { echo "ui: empty password"; exit 1; }
        printf '%s' "$pw" | openssl passwd -apr1 -stdin | sed 's/^/grind:/' > "$t/htpasswd"
        chmod 600 "$t/htpasswd"
    fi
    cat > "$t/traefik.yml" <<YML
entryPoints:
  web:
    address: ":80"
    http:
      redirections:
        entryPoint: { to: websecure, scheme: https }
  websecure:
    address: ":443"
certificatesResolvers:
  le:
    acme:
      storage: $t/acme.json
      httpChallenge: { entryPoint: web }
providers:
  file: { filename: $t/dynamic.yml }
log: { filePath: $t/traefik.log }
YML
    cat > "$t/dynamic.yml" <<YML
http:
  routers:
    grind:
      rule: "Host(\`$host\`)"
      entryPoints: [websecure]
      middlewares: [auth]
      service: grind
      tls: { certResolver: le }
  middlewares:
    auth:
      basicAuth:
        users: ['$(cat "$t/htpasswd")']
  services:
    grind:
      loadBalancer:
        servers: [{ url: "http://127.0.0.1:$port" }]
YML
    nohup .work/venv/bin/python reverse-engineering/tools/wc/grindui.py --port "$port" > .work/pi/ui.log 2>&1 &
    echo $! > .work/pi/ui.pid
    sudo sh -c "nohup '$t/traefik' --configFile='$t/traefik.yml' >> '$t/traefik.out' 2>&1 & echo \$! > '$t/traefik.pid'"
    sleep 3
    echo "ui: https://$host (user grind); logs .work/pi/ui.log, $t/traefik.log"
    echo "    DNS for $host must point at this box and ports 80/443 must be open; the first visit waits for Let's Encrypt"
    ;;
status)
    cd "$root"
    d=$(run_dir)
    echo "run dir: ${d:-none}"
    [ -n "$d" ] && ls "$d" | grep -E '^output-' | head -5
    log=$(ls -t .work/perm/*.log 2>/dev/null | head -1) || log=
    [ -n "${log:-}" ] && { echo "log: $log"; tr '\r' '\n' < "$log" | grep -vE '^\s*$' | tail -4; } || true
    ;;
*)
    sed -n '2,14p' "$0"; exit 2 ;;
esac
