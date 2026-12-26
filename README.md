# RedCat's Razende Rekenrace

<!-- status -->
| Matching | Port | Progress |
|---|---|---|
| 100%: all four programs rebuild to the original files | [Play in the browser](https://redcat-rrr.beroports.nl/) | [All functions](https://nl-retro-decomps.github.io/redcat-rrr-re/progress/RRRPROGRESS.HTML) |
<!-- /status -->

**The game is not included.** You need your own copy of the CD. Nothing here changes or redistributes the original files.

<img src="docs/media/cover.jpg" align="right" width="200" alt="The original Dutch box cover: RedCat, Brutus and Snitch above the title, and a sum, 2 x 3 = 6, in the desert">

A study of the 1996 DOS game **RedCat's Razende Rekenrace** (Davilex), a
racing game for primary-school arithmetic: its source in C, rebuilt to the same
bytes, and a port of that source to Linux and the browser.

The research half is notes on how the original works, worked out from its
executables (Watcom C, DOS/4GW) and its data, and from experiments with it
running under DOSBox-X. Each finding records the code addresses it rests on
and how sure it is.

<br clear="right">

https://github.com/user-attachments/assets/6091e985-7128-40d6-9f09-71411d5b0582

The port compiles that source for today's computers, with a small layer in
place of DOS and the 1996 hardware (SDL2), and reads the original game data
unchanged. So it is the original game: the intro film, the menu, the races,
the four kinds of arithmetic exercises in between, the podium and the high
scores. The same sources build for the web with Emscripten.

<p>
  <img src="docs/media/menu.jpg" width="32%" alt="The menu: Start!, Rapport, Bediening and Geluid, the groep buttons 3 to 8, and the first race, De Welkomstrace">
  <img src="docs/media/start.jpg" width="32%" alt="The start lights over RedCat, Brutus and Snitch in the desert">
  <img src="docs/media/exercise.jpg" width="32%" alt="Handig rekenen: the sum 700 - 80 = 620 typed on the exercise screen, petrol as the prize">
</p>

All of these are the port, captured in the first world, De Welkomstrace.

## Play

You need CMake, a C compiler and SDL2. Point the launcher at the game's data:
the CD root, or the installed `C:\DAVILEX\RCREKEN` (the directory with
`RCS.IND`, `RC.IND` and `TRANS.DAT`):

```sh
port/play.sh <game data dir>                 # the whole game, intro first
port/play.sh <game data dir> /NI             # straight to the menu
port/play.sh <game data dir> --race 1        # only that race, 1 to 23
```

It builds the port the first time. The game directory is only read: the
record (`RRRIO.INF`), the pupils' results and the high scores go to
`~/.local/share/Davilex/RedCat`, or to the directory given with `--save`.
The other options are in [`port/README.md`](port/README.md).

### In the browser

Play it at <https://redcat-rrr.beroports.nl/>, with your own copy of the game, or build the page yourself:

```sh
port/web/build.sh    # needs Emscripten (emcc)
port/web/serve.sh    # then open http://localhost:8080/game.html
```

The page asks for your game folder (the CD or the installed game) once and
keeps the files it needs in the browser's storage.

## Matching decompilation

<a href="https://nl-retro-decomps.github.io/redcat-rrr-re/progress/RRRPROGRESS.HTML"><img src="docs/progress/RRRPROGRESS.SVG" width="32%" alt="RRR.EXE: the share of the race program's own C functions that compile to the original's bytes"></a>
<a href="https://nl-retro-decomps.github.io/redcat-rrr-re/progress/REKENPROGRESS.HTML"><img src="docs/progress/REKENPROGRESS.SVG" width="32%" alt="REKEN.EXE: the share of the arithmetic part's own C functions that compile to the original's bytes"></a>
<a href="https://nl-retro-decomps.github.io/redcat-rrr-re/progress/RRRMENUPROGRESS.HTML"><img src="docs/progress/RRRMENUPROGRESS.SVG" width="32%" alt="RRRMENU.EXE: the share of the menu's functions that compile to the original's bytes"></a>
<a href="https://nl-retro-decomps.github.io/redcat-rrr-re/progress/INTROPROGRESS.HTML"><img src="docs/progress/INTROPROGRESS.SVG" width="32%" alt="INTRO.EXE: the share of the intro film player's functions that compile to the original's bytes"></a>
<a href="https://nl-retro-decomps.github.io/redcat-rrr-re/progress/RRRLIBPROGRESS.HTML"><img src="docs/progress/RRRLIBPROGRESS.SVG" width="32%" alt="Davilex libraries: the share of RRR.EXE's SOUNDLIB and WINLIB functions that compile to the original's bytes"></a>

<!-- progress -->
**147 of the 147 functions known in the game's own code** (C and two assembly blits) build to the original's exact bytes (100.0%),
and 397 of the 397 Davilex library functions known (100.0%, 0 near misses in `src/lib/`). 134,469 of the 201,760 bytes of
RRR.EXE's code after `BEGTEXT` (66.6%) are rebuilt or identified as Watcom library code. Measured
at commit `26fe3e1` by `tools/progress.py`.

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

The original's C was rebuilt function by function, until it compiled to the same bytes with the game's own compiler: Watcom C/C++ 10.5,
`wcc386 -3r -s -ox`, under Wine. The progress pages list every function, for [`RRR.EXE`](https://nl-retro-decomps.github.io/redcat-rrr-re/progress/RRRPROGRESS.HTML),
[`REKEN.EXE`](https://nl-retro-decomps.github.io/redcat-rrr-re/progress/REKENPROGRESS.HTML), [`RRRMENU.EXE`](https://nl-retro-decomps.github.io/redcat-rrr-re/progress/RRRMENUPROGRESS.HTML), [`INTRO.EXE`](https://nl-retro-decomps.github.io/redcat-rrr-re/progress/INTROPROGRESS.HTML) and the
[Davilex libraries](https://nl-retro-decomps.github.io/redcat-rrr-re/progress/RRRLIBPROGRESS.HTML); [`PROGRESS.md`](docs/progress/PROGRESS.md) has the numbers as tables.

[`docs/MATCHING.md`](docs/MATCHING.md) describes the workflow and [`docs/COMPILER.md`](docs/COMPILER.md) the compiler.

```sh
tools/check.sh                              # compile everything, compare every function, link and compare the files
src/check.sh                                # only RRR.EXE's functions; src/reken/, src/intro/ and src/rrrmenu/ have their own
.work/venv/bin/python tools/progress.py     # rewrite the progress pages and the numbers above
```

The 32-bit programs are LE executables, which most tools do not open.
`tools/leparse.py` applies their fixups and writes each
as an ELF image at its run-time addresses. The original runs in a patched
DOSBox-X that `tools/dosrun.py` drives on a hidden
display: keys, screenshots, memory and save states; see
[`docs/reference/runtime-dosbox.md`](docs/reference/runtime-dosbox.md).
The tools need Python 3 with `capstone`, and some `unicorn`.

## Setup

For the port you need CMake, a C compiler and SDL2, and nothing below.

To rebuild the original programs you also need Wine, Python 3, your own disc and Watcom C/C++ 10.5 and 10.6, which are not included
([`docs/COMPILER.md`](docs/COMPILER.md) says how to install them in `.work/watcom/`). From the root of the repository:

```sh
7z x -o.work/iso "Redcat Razende Rekenrace.iso"
python3 -m venv .work/venv && .work/venv/bin/pip install capstone unicorn pillow
for p in RRR REKEN RRRMENU INTRO; do
  python3 tools/leparse.py .work/iso/$p.EXE .work/le/$(echo $p | tr A-Z a-z)
done
tools/setup.sh      # says what is still missing, and checks that your version of the game is ours
```

[`docs/reference/runtime-dosbox.md`](docs/reference/runtime-dosbox.md) has the setup for running the original in DOSBox-X, and
[`docs/MATCHING.md`](docs/MATCHING.md) the one for the permuter.

## Layout

| Path | Contents |
|---|---|
| `src/` | The matching decompilation, which the port is built from. `RRR.EXE` is in `src/` itself, Davilex's libraries in `src/lib/`, the other programs in `src/reken/`, `src/rrrmenu/` and `src/intro/` |
| `port/` | The layer that replaces DOS, and the builds; [`port/README.md`](port/README.md) is its manual |
| `port/web/` | The WebAssembly build |
| `port/rctools/` | Python tools for the game's archives, images and maps |
| `tools/` | Setup and checks, disassembler, emulation, the DOSBox-X driver; `wc/` compiles and compares, `link/` links |
| `data/` | Function lists, names, checksums, CD inventory |
| `docs/` | [The plan](docs/PLAN.md), [matching](docs/MATCHING.md), [the compiler](docs/COMPILER.md) and [gotchas](docs/GOTCHAS.md) |
| `docs/research/` | [Discoveries](docs/research/discoveries.md) with their evidence, [hypotheses](docs/research/hypotheses.md), [open questions](docs/research/open-questions.md) |
| `docs/reference/` | File formats, architecture, the executables, running the original |
| `docs/progress/` | The generated progress pages |

## Contributing

The functions are done; the port and the readability of the source are not. [`CONTRIBUTING.md`](CONTRIBUTING.md) says how to help, and
[`docs/PLAN.md`](docs/PLAN.md) what is left.

Each finding in the notes is labelled CONFIRMED, STRONGLY SUPPORTED, LIKELY or SPECULATIVE. An inference is never presented as fact.

## Credits

- The game: Davilex Software BV, 1996. The cover image is from MobyGames.
- [decomp-permuter](https://github.com/simonlindholm/decomp-permuter) by Simon Lindholm found the last instructions of many functions.
- The Watcom matching projects whose notes helped are listed in [`docs/MATCHING.md`](docs/MATCHING.md), section 9.
- [Capstone](https://www.capstone-engine.org) and [Unicorn](https://www.unicorn-engine.org) disassemble and run the original's code.
- The page uses the fonts [Barlow](https://github.com/jpt/barlow) and [Bungee](https://github.com/djrrb/Bungee).

## License

Our code and notes are under the [MIT license](LICENSE). Versions before 26 December 2026 were published under the GPL, version 3 or later.
The fonts in `port/web/site/fonts/` keep their SIL Open Font License.

The license does not cover the game. RedCat's Razende Rekenrace, its data and its box art are the property of their rights holders. This
repository contains no game data and is meant for people who own the game. It is a fan project, not affiliated with Davilex or its
successors.
