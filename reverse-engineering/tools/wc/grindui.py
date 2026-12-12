#!/usr/bin/env python3
"""grindui.py: a read-only web page for a decomp-permuter grind (vps.sh grind, wcperm.py run).

usage: grindui.py [--port 8000] [--host 127.0.0.1]

Serves grindui.html (fonts from grindui-fonts/: retrodecomps.nl's Bungee and Barlow, SIL OFL) and a JSON API on HOST:PORT (vps.sh ui puts Traefik with TLS and basic auth in front).
It never starts or stops anything; the only things it writes are
  .work/pi/ui-samples.jsonl            one line per run per 10 s while its log grows: the log has no timestamps,
                                       so these samples are where "score over time" and "iterations/h" come from
  <run>/output-*/ui-rows.txt, ui-fndiff.txt, ui.obj
  <run>/ui-base-rows.txt, ui-base-fndiff.txt, ui-base.obj
                                       each candidate (and base.c) compiled once in the module, as wcperm.py run
                                       does at the end, and counted with fndiff.py: the permuter's score does
                                       not follow fndiff's rows closely, so the page shows both
Compiles run one at a time at nice 19, only for the run the page is looking at.
"""
import argparse
import difflib
import json
import os
import queue
import re
import subprocess
import threading
import time

from flask import Flask, abort, jsonify, request, send_file, send_from_directory

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
PERM = os.path.join(ROOT, '.work', 'perm')
PI = os.path.join(ROOT, '.work', 'pi')
SAMPLES = os.path.join(PI, 'ui-samples.jsonl')
PY = os.path.join(ROOT, '.work', 'venv', 'bin', 'python')
WCPERM = os.path.join(HERE, 'wcperm.py')
FNDIFF = os.path.join(HERE, 'fndiff.py')

RUN_RE = re.compile(r'^([A-Za-z_]\w*?)(?:\.(\d+))?$')
OUT_RE = re.compile(r'^output-(\d+)-(\d+)$')
STATUS_RE = re.compile(rb'iteration (\d+), (\d+) errors, (?:(\d+) permuter failures, )?score = (\w+)')
BASE_RE = re.compile(rb'base score = (\d+)')
BEST_RE = re.compile(rb'found new best score! \((\d+) vs')
ROWS_RE = re.compile(r', (\d+) instruction diffs')
SAMPLE_EVERY = 10
LIVE_SECS = 120


class Log:
    """what the permuter has printed so far, read incrementally (its status lines end in \\r)"""

    def __init__(self, path):
        self.path, self.offset = path, 0
        self.iteration = self.errors = self.failures = 0
        self.last = self.base = self.best = None
        self.lock = threading.Lock()

    def update(self):
        with self.lock:
            self._update()

    def _update(self):
        try:
            if os.path.getsize(self.path) < self.offset:        # a new log under the same name
                self.__init__(self.path)
            with open(self.path, 'rb') as f:
                f.seek(self.offset)
                data = f.read()
        except OSError:
            return
        end = max(data.rfind(b'\r'), data.rfind(b'\n')) + 1     # leave a half-written line for next time
        data = data[:end]
        self.offset += end
        m = BASE_RE.search(data)
        if m and self.base is None:
            self.base = int(m.group(1))
        for m in BEST_RE.finditer(data):
            s = int(m.group(1))
            self.best = s if self.best is None else min(self.best, s)
        last = None
        for last in STATUS_RE.finditer(data):
            pass
        if last:
            self.iteration, self.errors = int(last.group(1)), int(last.group(2))
            self.failures = int(last.group(3) or 0)
            self.last = last.group(4).decode()


lock = threading.Lock()
logs = {}                   # run name -> Log
samples = {}                # run name -> [[t, iteration, errors, failures, best], ...]
runs_cache = [0.0, []]
work = queue.Queue()
queued = set()


def run_dir(name):
    if not RUN_RE.match(name or ''):
        abort(404)
    d = os.path.join(PERM, name)
    if not os.path.isfile(os.path.join(d, 'settings.toml')):
        abort(404)
    return d


def list_runs():
    """every .work/perm/FUNC[.N] that the permuter ran in (it has FUNC[.N].log), newest log first (rescanned at most once a minute:
    .work/perm also holds tens of thousands of other entries)"""
    with lock:
        if time.time() - runs_cache[0] < 60:
            return runs_cache[1]
    out = []
    with os.scandir(PERM) as it:
        for e in it:
            m = RUN_RE.match(e.name)
            if not m or not e.is_dir() or not os.path.isfile(os.path.join(e.path, 'settings.toml')):
                continue
            log = e.path + '.log'
            if not os.path.exists(log):     # setup's own directory (vps.sh setup, verify): the permuter never ran in it
                continue
            out.append(dict(name=e.name, func=m.group(1), mtime=os.path.getmtime(log), log=True))
    out.sort(key=lambda r: -r['mtime'])
    with lock:
        runs_cache[:] = [time.time(), out]
    return out


def log_of(name):
    with lock:
        if name not in logs:
            logs[name] = Log(os.path.join(PERM, name) + '.log')
        lg = logs[name]
    lg.update()
    return lg


def sampler():
    """every SAMPLE_EVERY s, one sample for each run whose log moved on"""
    while True:
        for r in list_runs():
            try:                                    # the cached list's mtime and log flag can be a minute old
                if time.time() - os.path.getmtime(os.path.join(PERM, r['name']) + '.log') > LIVE_SECS:
                    continue
            except OSError:
                continue
            lg = log_of(r['name'])
            with lock:
                prev = samples.setdefault(r['name'], [])
                if prev and prev[-1][1] == lg.iteration:
                    continue
                s = [round(time.time(), 1), lg.iteration, lg.errors, lg.failures, lg.best]
                prev.append(s)
            with open(SAMPLES, 'a') as f:
                f.write(json.dumps(dict(run=r['name'], s=s)) + '\n')
        time.sleep(SAMPLE_EVERY)


def prog_of(d):
    try:
        raw = open(os.path.join(d, 'target.o'), 'rb').read()
        return json.loads(raw[raw.index(b'WCPERM') + 6:])['prog']
    except (OSError, ValueError, KeyError):
        return 'rrr'


def recount(d, func, src, obj, rows_file, asm_file):
    """compile SRC as wcperm.py's compile.sh does and count its rows with fndiff.py"""
    nice = dict(preexec_fn=lambda: os.nice(19), capture_output=True, text=True)
    module = os.path.join(d, 'module')
    cmd = [PY, WCPERM, 'cc']
    if os.path.isdir(module):
        cmd += ['--module', os.path.join(module, os.listdir(module)[0]), '--func', func]
    r = subprocess.run(cmd + [src, '-o', obj], **nice)
    if r.returncode:
        open(asm_file, 'w').write('compile failed\n' + r.stdout + r.stderr)
        open(rows_file, 'w').write('fail\n')
        return
    r = subprocess.run([PY, FNDIFF, prog_of(d), obj, func + '_'], **nice)
    m = ROWS_RE.search(r.stdout)
    open(asm_file, 'w').write(r.stdout + r.stderr)
    open(rows_file, 'w').write((m.group(1) if m else 'fail') + '\n')


def worker():
    while True:
        job = work.get()
        try:
            recount(*job)
        except Exception as e:      # one bad candidate must not stop the rest
            open(job[4], 'w').write('fail\n')
            open(job[5], 'w').write('ui error: %r\n' % e)
        with lock:
            queued.discard(job[4])


def rows_from(path, d, func, src, obj, asm):
    """the cached row count, or None after queueing the compile"""
    try:
        v = open(path).read().strip()
        return int(v) if v.isdigit() else v
    except OSError:
        pass
    with lock:
        if path not in queued:
            queued.add(path)
            work.put((d, func, src, obj, path, asm))
    return None


def base_job(d, func):
    return (os.path.join(d, 'ui-base-rows.txt'), d, func, os.path.join(d, 'base.c'),
            os.path.join(d, 'ui-base.obj'), os.path.join(d, 'ui-base-fndiff.txt'))


def cand_job(d, func, name):
    o = os.path.join(d, name)
    return (os.path.join(o, 'ui-rows.txt'), d, func, os.path.join(o, 'source.c'),
            os.path.join(o, 'ui.obj'), os.path.join(o, 'ui-fndiff.txt'))


app = Flask(__name__)


@app.route('/')
def index():
    return send_file(os.path.join(HERE, 'grindui.html'))


@app.route('/fonts/<name>')
def fonts(name):
    return send_from_directory(os.path.join(HERE, 'grindui-fonts'), name, max_age=86400)


@app.route('/api/runs')
def api_runs():
    return jsonify([dict(r, outputs=sum(1 for x in os.listdir(os.path.join(PERM, r['name'])) if OUT_RE.match(x)))
                    for r in list_runs()])


@app.route('/api/state')
def api_state():
    runs = list_runs()
    name = request.args.get('run') or (runs[0]['name'] if runs else None)
    d = run_dir(name)
    func = RUN_RE.match(name).group(1)
    lg = log_of(name)
    cands = []
    for x in os.listdir(d):
        m = OUT_RE.match(x)
        if m:
            cands.append(dict(name=x, score=int(m.group(1)), found=os.path.getmtime(os.path.join(d, x, 'score.txt')),
                              rows=rows_from(*cand_job(d, func, x))))
    cands.sort(key=lambda c: (c['rows'] if isinstance(c['rows'], int) else 1 << 30, c['score'], c['name']))
    logpath = d + '.log'
    grind = ''
    try:
        grind = open(os.path.join(PI, 'grind.log')).read()[-2000:]
    except OSError:
        pass
    with lock:
        ss = list(samples.get(name, []))
        pending = len(queued)
    return jsonify(dict(
        run=name, func=func, now=time.time(),
        live=os.path.exists(logpath) and time.time() - os.path.getmtime(logpath) < LIVE_SECS,
        started=os.path.getmtime(os.path.join(d, 'settings.toml')),
        iteration=lg.iteration, errors=lg.errors, failures=lg.failures, last=lg.last,
        base_score=lg.base, best_score=lg.best, base_rows=rows_from(*base_job(d, func)),
        samples=ss, candidates=cands, pending=pending, grind_log=grind))


def func_only(text, func):
    """FUNC's definition alone (as wcperm.func_text finds it): base.c carries struct and extern stubs that the
    permuter's source.c leaves out, and a diff of the whole files is mostly those"""
    m = re.search(r'^[A-Za-z_][^\n;]*\b%s\s*\([^;{]*\)\s*\{' % re.escape(func), text, re.M)
    if not m:
        return text
    i, depth = m.end(), 1
    while depth and i < len(text):
        depth += {'{': 1, '}': -1}.get(text[i], 0)
        i += 1
    return text[m.start():i] + '\n'


@app.route('/api/cand')
def api_cand():
    name = request.args.get('run', '')
    d = run_dir(name)
    func = RUN_RE.match(name).group(1)
    c = request.args.get('name', '')
    if not OUT_RE.match(c) or not os.path.isdir(os.path.join(d, c)):
        abort(404)
    try:        # the permuter's own diff: both sides through its pretty-printer, so only the real change shows
        cdiff = open(os.path.join(d, c, 'diff.txt')).read().strip()
    except OSError:
        base = func_only(open(os.path.join(d, 'base.c')).read(), func).splitlines(keepends=True)
        src = func_only(open(os.path.join(d, c, 'source.c')).read(), func).splitlines(keepends=True)
        cdiff = ''.join(difflib.unified_diff(base, src, 'base.c', c + '/source.c', n=3))
    job = cand_job(d, func, c)
    rows = rows_from(*job)
    try:
        asm = open(job[5]).read()
    except OSError:
        asm = None
    return jsonify(dict(name=c, rows=rows, cdiff=cdiff or '(no change)', asm=asm))


def load_samples():
    try:
        f = open(SAMPLES)
    except OSError:
        return
    with f:
        for line in f:
            try:
                j = json.loads(line)
                samples.setdefault(j['run'], []).append(j['s'])
            except (ValueError, KeyError):
                pass


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--host', default='127.0.0.1')
    ap.add_argument('--port', type=int, default=8000)
    a = ap.parse_args()
    os.makedirs(PI, exist_ok=True)
    load_samples()
    threading.Thread(target=sampler, daemon=True).start()
    threading.Thread(target=worker, daemon=True).start()
    app.run(host=a.host, port=a.port, threaded=True)


if __name__ == '__main__':
    main()
