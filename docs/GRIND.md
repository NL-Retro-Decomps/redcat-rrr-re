# GRIND: helping with the matching decompilation through the grind machine

**Every function of RedCat matches now**, so this repository has nothing left to send. The page stays for its explanation of how to judge
a permuter's candidates, and for lending cores to other jobs on the grind machine.

The grind machine (`grindmachine.retrodecomps.nl`) runs [decomp-permuter](https://github.com/simonlindholm/decomp-permuter)
on functions that almost match. For hours, it tries thousands of small rewrites of one function's C and keeps the
ones that compile closer to the game's bytes. You can help in two ways:

| You want to... | You need | Section |
|---|---|---|
| Lend your computer's cores | A token from the maintainer. No clone of this repo, no game | [Lend your cores](#1-lend-your-cores) |
| Send redcat functions to it, and use what it finds | A token that may submit, this repo, your own copy of the game | [Send jobs](#2-send-jobs) |

Everyone can watch it: <https://grindmachine.retrodecomps.nl/>. That page shows each job, its rows left, its
candidates and who is grinding on it. It is read-only.

Tokens come from the maintainer (open an issue, or ask in a message). Keep yours private: it is stored nowhere
else, and a lost one is replaced, not recovered.

---

## 1. Lend your cores

Everything is on the join page: <https://grindmachine.retrodecomps.nl/hub/>. In short:

```sh
# 1. save the token
mkdir -p ~/.config/grind
printf '%s' 'PASTE-YOUR-TOKEN-HERE' > ~/.config/grind/token
chmod 600 ~/.config/grind/token

# 2. install grind from the grind machine (your token unlocks it)
python3 -m venv ~/grind-venv &&
curl -fsS -H "Authorization: Bearer $(cat ~/.config/grind/token)" \
  https://grindmachine.retrodecomps.nl/hub/app -o /tmp/grind-app.tar.gz &&
~/grind-venv/bin/pip install /tmp/grind-app.tar.gz

# 3. start
~/grind-venv/bin/grind worker --cores 4
```

- Linux or macOS (Windows: WSL), Python 3.11+, curl and the C preprocessor `cpp`, which decomp-permuter runs on
  every try. Debian/Ubuntu: `sudo apt install python3-venv cpp`; Fedora: `sudo dnf install cpp`; macOS:
  `xcode-select --install`.
- It runs at the lowest CPU priority. Lend half your cores to keep the computer pleasant to use.
- The first start downloads the Watcom compiler and the permuter once, into `~/.cache/grind`.
- `no work for this worker` means nothing is queued. It asks again every minute.
- `Ctrl-C` stops it. Whatever it found is already on the grind machine.
- `426 ... update it` means the grind machine got a new grind: run `~/grind-venv/bin/grind worker --update` once.

Your machine runs its own copy of the job with its own random start, so it adds to the search instead of
repeating it. Every candidate it sends is scored again on the grind machine when the job ends.

---

## 2. Send jobs

### What you need

1. **A token that may submit for `redcat-rrr-re`.** Save it in `~/.config/grind/token` as above.
2. **This repo and your own copy of the game.** Grind reads the function's address from
   `data/rrr_names.txt` and the game's bytes from `.work/le/rrr`, which you make from
   the CD:
   ```sh
   7z x -o.work/iso "Redcat Razende Rekenrace.iso"
   python3 -m venv .work/venv && .work/venv/bin/pip install capstone unicorn pillow
   python3 tools/leparse.py .work/iso/RRR.EXE .work/le/rrr
   ```
3. **grind in `.work/venv`,** from the grind machine:
   ```sh
   curl -fsS -H "Authorization: Bearer $(cat ~/.config/grind/token)" \
     https://grindmachine.retrodecomps.nl/hub/app -o /tmp/grind-app.tar.gz &&
   .work/venv/bin/pip install /tmp/grind-app.tar.gz
   ```
   Do this again when the grind machine gets a new grind: your grind writes the file the permuter starts from.

You do not need the Watcom compiler to send jobs: the grind machine compiles. You need it (and `src/check.sh`,
[`MATCHING.md`](MATCHING.md)) to try a candidate in your tree, so in practice you want it too.

### Pick a function

- The work list is [`src/nearmiss.txt`](../src/nearmiss.txt): take an open (or `OPEN`) line and read its notes first.
  A `SKIP:` line records what was already tried, permuter runs included.
- Check the dashboard: if the function is already running or queued, don't send it again.

### Send, follow, fetch

All from the repo root (`grind.toml` points grind at the grind machine):

```sh
.work/venv/bin/grind submit --hours 2 src/lib/sndbuf.c:add_sound_fx   # prints the job id
.work/venv/bin/grind status                                           # redcat's jobs
.work/venv/bin/grind pull                                             # fetch the results of your jobs
.work/venv/bin/grind cancel add_sound_fx-20261214175825-jrbg          # stop one; it keeps what it found
.work/venv/bin/grind remove --finished                                # clear your finished jobs
```

- **Jobs wait their turn.** First in, first out; a job uses all 8 cores unless you give `--cores`.
- **2 hours is a good default.** Finds keep coming late: two matches came after 57 and 110 minutes, and one
  run's best candidate after 113.
- **Leave `--alone` off.** It compiles the function without its module: faster, but in this project the
  module changes the code (inlined callees, shared epilogues), so its rows are not the real ones.
- Your token sees, pulls, cancels and removes only your own jobs.

### Read the results

`grind pull` puts each job in its run directory, `.work/perm/FUNC/` (`FUNC.2/`, ... for later runs):

| File | What's in it |
|---|---|
| `rows.txt` | Start here. The first line is the base's rows, then each candidate's, best first |
| `output-*/diff.txt` | What the candidate changed |
| `output-*/source.c` | The candidate's whole function |
| `permuter.log` | The permuter's own output |

**Rows** are instructions that differ from the game (`fndiff.py`'s count). **0 rows is a match.** If no candidate
is below the base's line, the job found nothing.

### Check a candidate before you use it

The permuter only counts rows, so it often wins by changing what the code does. The redcat runs so far rejected:

| Candidate | Why it is wrong |
|---|---|
| A `new_var` that is used before it is set (`add_sound_fx`, `muis_tick`) | Reads an uninitialised value |
| A test dropped from a condition (`add_stereo_sound_fx`: `stereo && busy_fx(...)`) | Different behaviour |
| A value from the other branch passed to a call (`play_sound_fx`: `old = 0xff, old`) | Different behaviour |
| An initializer dropped (`setup_effect`: `int v;` for `int v = n->f3;`) | Reads an uninitialised value |
| A statement before the first `case` of a `switch` | Dead code that never runs |
| `snd_buff_ptr += 0;`, `do { ... } while (0);` | No-ops that only nudge the compiler |

Accept a candidate only if it means the same as the base. A spelling the compiler treats the same (a cast that
does not change the value, a temporary, a different loop form) is fine. Even a rejected candidate is a hint:
it shows which spot of the function the remaining rows depend on.

### Use a find

1. Put the change into `src/`, by hand, and keep the code readable.
2. `src/check.sh`: the function must show `MATCH`, and the MATCH count must be one higher.
3. Raise `src/matched.baseline` in the same commit, and set the function's line in `src/nearmiss.txt` to `MATCH`.
4. Open a pull request. Name the job id in it, so the find can be traced.

Found nothing usable? Add a line to the function's `SKIP:` notes in `src/nearmiss.txt`: the job id, the best
rows, and why its candidates were not used. That saves the next person a run.

### When something goes wrong

| Problem | Try this |
|---|---|
| `grind worker: decomp-permuter needs the C preprocessor` | Install `cpp` (see [Lend your cores](#1-lend-your-cores)) |
| `failed: decomp-permuter stopped with exit code ...` | The worker waits longer after each failed shard. The message names the error; fix it, then restart the worker |
| `grind: no token` | Save your token in `~/.config/grind/token` (or set `$GRIND_TOKEN`) |
| `403 this token may not ...` | Your token may not submit, or not for redcat. Ask the maintainer |
| `grind: X has no address` | The function is not in `data/rrr_names.txt` |
| A job says `failed` | The dashboard shows why; `grind pull` and read `runner.log` |
| `permuter.log` shows many "permuter failures" | Tell the maintainer the names in its tracebacks (`KeyError: 'x'`): grind's base for the permuter is missing a type |
