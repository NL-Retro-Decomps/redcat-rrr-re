# Plan

Where the project stands and what is next. History is in git.

## State

- **The decompilation is complete.** All four programs rebuild from source to the original file, byte for byte:

  | program | what | functions | file |
  |---|---|---|---|
  | RRR.EXE | the race | 544 | 419,179 bytes |
  | REKEN.EXE | the exercises | 139 | 348,706 bytes |
  | RRRMENU.EXE | the menu | 172 | 332,723 bytes |
  | INTRO.EXE | the intro film | 12 | 273,829 bytes |

  The counts are of the check scripts: RRR's includes Davilex's libraries in `src/lib/`, which the others share. The link takes Watcom's
  and Fastgraph's code from their libraries, and a small rest from the original file itself: RAD's Smacker, emu387, cstrt386.
- **The port is the original source.** `port/orig/` stands in for DOS and the 1996 PC. `motor` and `port/play.sh` play the whole game on the
  desktop, `game.html` in the browser. The hand-written engine before it was removed on 2026-12-24 (last in a668102).
- **Compiler:** Watcom C/C++, `-3r -s -ox`, under Wine ([COMPILER.md](COMPILER.md)). 10.5 and 10.6 give the same code for `src/`, so
  either will do. The C library tells them apart: RRR, REKEN and INTRO have 10.6's, RRRMENU 10.5's ([discoveries](research/discoveries.md)).

## Checks

`tools/check.sh` runs the first two rows.

| check | proves | result |
|---|---|---|
| `src/check.sh`, `src/reken/check.sh`, `src/intro/check.sh`, `src/rrrmenu/check.sh` | every function and the data | 544, 139, 12, 172 MATCH, no WRONG |
| `tools/link/linkall.sh`, `linkreken.sh`, `linkintro.sh`, `linkrrrmenu.sh` | the whole file | every file byte identical |
| `port/tools/check_race.py` | the port's race against RRR.EXE's machine code | same on all 23 tracks |
| `port/tools/check_reken.py` | the port's sums and prizes against REKEN.EXE's | 0 differ |
| `tools/duel.py` | the port's screens against DOSBox-X | same for the menu and the exercises; the intro was compared picture by picture (discoveries) |

Run the links after the check scripts, not beside them: both use `.work/src`. How to use the port's: [port/README.md](../port/README.md).

## What is left

The port:

- Test a joystick, phones, and the race's sound by ear.
- Build and test on Windows and macOS.
- Compare the pace of the race with DOSBox-X. The original has no clock of its own; the port shows 30 pictures a second.

The source, where the bytes already match ([MATCHING.md](MATCHING.md), "What is left"):

- Replace stand-ins that only steer the compiler with what Davilex more likely wrote.
- Give unclear names a better one, with the reason.
- Find Davilex's own file boundaries, and answer the [open questions](research/open-questions.md).
