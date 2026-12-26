# Instructions for AI coding assistants

For the assistant (Claude Code, Codex, Cursor, Copilot and others) that helps someone with this repository.
[CONTRIBUTING.md](CONTRIBUTING.md) has the rules for everybody. Explain what you do to people who are new to this.

## What this project is

The 1996 DOS game RedCat's Razende Rekenrace (Davilex): its source in C, rebuilt to the same bytes, and a port of that source to the
desktop (SDL2) and the browser (WebAssembly). The decompilation is complete. [docs/PLAN.md](docs/PLAN.md) says what is left.

## Rules that are never broken

1. **No game or compiler files in git.** The disc image, `.work/` and anything extracted from the game stay out.
2. **Every function keeps matching.** After a change in `src/`, `tools/check.sh` has to pass. The counts in `src/**/matched.baseline`
   only go up, in the same commit as the code.
3. **No inline assembly in C.** The `.asm` files in `src/` were assembly in the original too; add no others.
4. **Never claim a result you have not seen.** Run the check and quote it. `MATCH` with a `WRONG` line below it is not a match.
5. **Never present an inference as fact.** Label findings CONFIRMED, STRONGLY SUPPORTED, LIKELY or SPECULATIVE, and give the address or
   experiment they rest on. Evidence from the binaries and from running the game comes before outside documentation.
6. **Generated files are never edited by hand:** everything in `docs/progress/`, and the README between its `progress` markers
   (`tools/progress.py` writes them).
7. **Never change the original files** in `.work/iso`. `data/original.sha256` has their checksums.

## Where things are

- `docs/MATCHING.md`: the workflow for matching. `docs/COMPILER.md`: the compiler. Read both before working in `src/`.
- `docs/GOTCHAS.md`: traps in the tools, and spellings that made Watcom produce the game's code. Comments in the source refer to its
  headings. Search it when something does not work; it is long.
- `docs/research/`: `discoveries.md`, `hypotheses.md` and `open-questions.md`. Search them before you investigate something, and write
  important findings there. Do not repeat what is there already.
- `docs/reference/`: file formats, architecture, the executables, running the original.
- `data/<prog>_names.txt`: names and addresses per program.
- `src/`: RRR.EXE, with `src/lib/` for Davilex's libraries. `src/reken/`, `src/rrrmenu/` and `src/intro/` have the other programs.
- `port/README.md`: the port. It compiles `src/` too: where it needs something else, use `#ifdef PORT` and leave the original's branch alone.

## Commands

The setup is in the [README](README.md#setup).

```sh
tools/setup.sh                  # what is missing on this computer
tools/check.sh                  # rebuild everything and compare it with the game
tools/lint.sh                   # what CI checks besides the port's build
src/check.sh -v                 # RRR.EXE's functions, with the bytes that differ
.work/venv/bin/python tools/disasm.py rrr 0xADDR --func             # disassembly of the original
.work/venv/bin/python tools/wc/fndiff.py rrr .work/src/MODULE.OBJ NAME_   # one function next to the original
.work/venv/bin/python tools/progress.py                             # the progress pages, when a count changes
```

- One check at a time per folder, and no link beside a check: they share `.work/src`. Give a second task its own git worktree.
- If Watcom's linker crashes, try a checkout in another folder: it did so in one under `/tmp` (`docs/GOTCHAS.md`).
- Addresses in the notes are the program's own (code object at 0x10000), as `tools/leparse.py` loads it. DOS/4GW loads code and data
  elsewhere, by different amounts: `tools/dosrun.py locate <prog>` gives both. See `docs/reference/runtime-dosbox.md`.

## Pull requests

- Keep it small, and commit each finished step.
- Say in the description that an assistant helped, what you ran, and what it printed.
- Do not upload the game's code or data anywhere. If a step needs that, or a login, leave it to the person.
