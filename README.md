# RedCat's Razende Rekenrace: reverse engineering and port

<img src="docs/media/cover.jpg" align="right" width="200" alt="The original Dutch box cover: RedCat, Brutus and Snitch above the title, and a sum, 2 x 3 = 6, in the desert">

A study of the 1996 DOS game **RedCat's Razende Rekenrace** (Davilex), a
racing game for primary-school arithmetic, and a reimplementation in C that
plays it on Linux and in the browser.

![The port: the start lights go out, Brutus and Snitch pull away, and RedCat drives down the canyon past the cacti and a ramp](docs/media/redcat-race.gif)

The research half is notes on how the original works, worked out from its
executables (Watcom C, DOS/4GW) and its data, and from experiments with it
running under DOSBox-X. Each finding records the code addresses it rests on
and how sure it is.

The port is a new engine in C (SDL2) that reads the original game data
unchanged. It plays the game's round as the original does: the intro film,
the menu, the races, the four kinds of arithmetic exercises in between, the
podium and the high scores. The same sources build for the web with
Emscripten.

<p>
  <img src="docs/media/menu.jpg" width="32%" alt="The menu: Start!, Rapport, Bediening and Geluid, the groep buttons 3 to 8, and the first race, De Welkomstrace">
  <img src="docs/media/start.jpg" width="32%" alt="The start lights over RedCat, Brutus and Snitch in the desert">
  <img src="docs/media/exercise.jpg" width="32%" alt="Handig rekenen: the sum 40 : 4 = 10 typed on the exercise screen, a SAM Boost as the prize">
</p>

All of these are the port, captured in the first world, De Welkomstrace.

**The game itself is not included.** You need your own copy of the CD.
Nothing here changes or redistributes the original files.

## Matching decompilation

<a href="https://nl-retro-decomps.github.io/redcat-rrr-re/RRRPROGRESS.HTML"><img src="docs/RRRPROGRESS.SVG" width="32%" alt="RRR.EXE: the share of the race program's own C functions that compile to the original's bytes"></a>
<a href="https://nl-retro-decomps.github.io/redcat-rrr-re/REKENPROGRESS.HTML"><img src="docs/REKENPROGRESS.SVG" width="32%" alt="REKEN.EXE: the share of the arithmetic part's own C functions that compile to the original's bytes"></a>
<a href="https://nl-retro-decomps.github.io/redcat-rrr-re/RRRMENUPROGRESS.HTML"><img src="docs/RRRMENUPROGRESS.SVG" width="32%" alt="RRRMENU.EXE: the share of the menu's functions that compile to the original's bytes"></a>
<a href="https://nl-retro-decomps.github.io/redcat-rrr-re/INTROPROGRESS.HTML"><img src="docs/INTROPROGRESS.SVG" width="32%" alt="INTRO.EXE: the share of the intro film player's functions that compile to the original's bytes"></a>
<a href="https://nl-retro-decomps.github.io/redcat-rrr-re/RRRLIBPROGRESS.HTML"><img src="docs/RRRLIBPROGRESS.SVG" width="32%" alt="Davilex libraries: the share of RRR.EXE's SOUNDLIB and WINLIB functions that compile to the original's bytes"></a>

<!-- progress -->
**147 of the 147 functions known in the game's own code** (C and two assembly blits) build to the original's exact bytes (100.0%),
and 397 of the 397 Davilex library functions known (100.0%, 0 near misses in `src/lib/`). 134,469 of the 201,760 bytes of
RRR.EXE's code after `BEGTEXT` (66.6%) are rebuilt or identified as Watcom library code. Measured
at commit `7186f96` by `reverse-engineering/tools/progress.py`.

Of `REKEN.EXE`, the arithmetic part, **139 of the 139 functions** in its own modules are done (100.0%; 41,415 of 41,415 bytes).
Of `INTRO.EXE`, the intro film's player, **12 of the 12 functions** compared are done (100.0%; 1,830 of 1,830 bytes).
Of `RRRMENU.EXE`, the menu, **172 of the 172 functions** compared are done (100.0%; 33,185 of 33,185 bytes).
<!-- /progress -->

All four programs of the game rebuild to files identical to the originals:

| Program | What it is | Functions | File |
|---|---|---|---|
| `RRR.EXE` | the race | 544 | 419,179 bytes |
| `REKEN.EXE` | the arithmetic part | 139 | 348,706 bytes |
| `INTRO.EXE` | the intro | 12 | 273,829 bytes |
| `RRRMENU.EXE` | the menu | 172 | 332,723 bytes |

"Functions" counts what each program's own check compares: for `RRR.EXE` with the Davilex libraries, for the others with only the
library modules that differ from its version. The link adds the rest, and the Watcom and Fastgraph library modules.
Third-party parts without source or a matching library (the Smacker video player, the 387 emulator, Watcom's start-up
module) are copied from the original file, so you need your own copy of the game to build them.

Next to the port, the original's C is being rebuilt function by function so
that it compiles to the same bytes, with the game's own compiler: Watcom
C/C++ 10.5, `wcc386 -3r -s -ox`, under Wine. [`docs/RRRPROGRESS.HTML`](https://nl-retro-decomps.github.io/redcat-rrr-re/RRRPROGRESS.HTML) lists every function of the game's own C,
and [`docs/RRRLIBPROGRESS.HTML`](https://nl-retro-decomps.github.io/redcat-rrr-re/RRRLIBPROGRESS.HTML) every Davilex library function
(and the same for [`REKEN.EXE`](https://nl-retro-decomps.github.io/redcat-rrr-re/REKENPROGRESS.HTML), [`RRRMENU.EXE`](https://nl-retro-decomps.github.io/redcat-rrr-re/RRRMENUPROGRESS.HTML) and
[`INTRO.EXE`](https://nl-retro-decomps.github.io/redcat-rrr-re/INTROPROGRESS.HTML)):
search it, filter it by status or subsystem, and click a near miss to see its
instruction diff against the game. [`PROGRESS.md`](PROGRESS.md) has the same
numbers as tables. `reverse-engineering/tools/progress.py` writes them all
from a fresh build. The workflow is in [`MATCHING.md`](MATCHING.md), the
compiler set-up in
[`reverse-engineering/watcom.md`](reverse-engineering/watcom.md). To help through the grind machine, by
lending your cores or by sending near misses to decomp-permuter, see [`GRIND.md`](GRIND.md).

```sh
src/check.sh                                          # compile src/*.c (one object per module), compare every function
src/reken/check.sh                                    # the same for REKEN.EXE's own modules
src/intro/check.sh                                    # INTRO.EXE
src/rrrmenu/check.sh                                  # RRRMENU.EXE and the form library
reverse-engineering/tools/link/linkall.sh             # link RRR.EXE and compare the whole file
reverse-engineering/tools/link/linkreken.sh           # REKEN.EXE; linkintro.sh and linkrrrmenu.sh do the others
.work/venv/bin/python reverse-engineering/tools/progress.py   # rewrite PROGRESS.md and docs/RRRPROGRESS.*
```

## Playing

You need CMake, a C compiler and SDL2. Point the launcher at the game's data:
the CD root, or the installed `C:\DAVILEX\RCREKEN` (the directory with
`RCS.IND`, `RC.IND` and `TRANS.DAT`):

```sh
port/play.sh <game data dir>                 # the whole game, intro first
port/play.sh <game data dir> --no-intro      # straight to the menu
port/play.sh <game data dir> --race          # straight into a race
```

This starts the engine written by hand. The same game built from the decompiled source, all four programs, is `motor`
(`port/build/motor <game data dir>`, [`port/README.md`](port/README.md)), and that is also what the browser runs.

`play.sh` builds the port the first time. The game directory is only read: the
record (`RRRIO.INF`), the pupils' results and the high scores go to
`~/.local/share/Davilex/RedCat`, or to the directory given with `--save`.
The other options are in [`port/README.md`](port/README.md).

### In the browser

```sh
port/web/build.sh    # needs Emscripten (emcc)
port/web/serve.sh    # then open http://localhost:8080/game.html
```

The page asks for your game folder (the CD or the installed game) once and
keeps the files it needs in the browser's storage.

## Layout

| Path | Contents |
|---|---|
| `research/discoveries.md` | What has been established, with evidence |
| `research/hypotheses.md` | Ideas that are not settled yet |
| `research/open-questions.md` | Open and resolved questions |
| `reverse-engineering/` | Reference docs: executables, file formats, architecture, running the original under DOSBox-X |
| `reverse-engineering/tools/` | LE loader, disassembler, function finder, xrefs, Unicorn emulation and the DOSBox-X driver; `wc/`: the Watcom compile-and-compare tools |
| `reverse-engineering/analysis/` | Function lists, names, CD inventory |
| `src/` | The matching decompilation: `rrr.h`, one `.c` per known module (`new2io.c`, `order.c`), `rrr.c` for the rest, `check.sh`, the baseline and the near-miss list ([`MATCHING.md`](MATCHING.md)) |
| `port/` | The C port; [`port/README.md`](port/README.md) is its detailed manual |
| `port/web/` | The WebAssembly build |
| `port/rctools/` | Python tools for the game's archives, images and maps |

## How the research works

Each finding carries a label: CONFIRMED, STRONGLY SUPPORTED, LIKELY or
SPECULATIVE. The notes never present an inference as fact. Evidence from the
binaries and from runtime experiments comes before outside documentation.
Where the port's behaviour comes from the original, its source comments name
the address it was taken from, for example `0x1103e` for the start lights.
Where the port deliberately differs, `port/README.md` says so. The working
rules, and how to set up `.work/`, are in [`AGENTS.md`](AGENTS.md).

The 32-bit programs are LE executables, which most tools do not open.
`reverse-engineering/tools/leparse.py` applies their fixups and writes each
as an ELF image at its run-time addresses. The original runs in a patched
DOSBox-X that `reverse-engineering/tools/dosrun.py` drives on a hidden
display: keys, screenshots, memory and save states; see
[`reverse-engineering/runtime-dosbox.md`](reverse-engineering/runtime-dosbox.md).
The tools need Python 3 with `capstone`, and some `unicorn`.

## Status

The game's round is playable from the intro to the closing film. Not ported
yet: the menu's joystick set-up and the error sound of the Grote
getallenspel. The unanswered questions are in `research/open-questions.md`.

## License

Copyright (C) 2026 Berobloom

This program is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later
version. It comes WITHOUT ANY WARRANTY. The full text is in [LICENSE](LICENSE).

It covers this project's own code and notes, not the game.

## Legal

RedCat's Razende Rekenrace, its data and its box art (Davilex Software BV,
1996; the cover image is from MobyGames) are the property of their rights
holders. This project contains no game data and is meant for people who own
the game.
