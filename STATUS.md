# STATUS

Short: where the project stands, and what is next. History is in git; no diary. (The diary kept here until 2026-12-24:
`git show a0dac3d:STATUS.md`. QUEUE.md refers to it in places.)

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
- **Compiler:** Watcom C/C++, `-3r -s -ox`, under Wine (`reverse-engineering/watcom.md`). 10.5 and 10.6 give the same code for `src/`, so
  either will do. The C library tells them apart: RRR, REKEN and INTRO have 10.6's, RRRMENU 10.5's (`research/discoveries.md`).

## Checks

| check | proves | result |
|---|---|---|
| `src/check.sh`, `src/reken/check.sh`, `src/intro/check.sh`, `src/rrrmenu/check.sh` | every function and the data | 544, 139, 12, 172 MATCH, no WRONG |
| `reverse-engineering/tools/link/linkall.sh`, `linkreken.sh`, `linkintro.sh`, `linkrrrmenu.sh` | the whole file | every file byte identical |
| `port/tools/check_race.py` | the port's race against RRR.EXE's machine code | same on all 23 tracks |
| `port/tools/check_reken.py` | the port's sums and prizes against REKEN.EXE's | 0 differ |
| `reverse-engineering/tools/duel.py` | the port's screens against DOSBox-X | same for the menu and the exercises; the intro was compared picture by picture (discoveries) |

Run the links after the check scripts, not beside them: both write in `.work/src`. How to use the port's: `port/README.md`.

## Next

QUEUE.md goes first. Its seven open items look finished and wait for the human's tick: Q2, Q3, Q4 (the link), Q5, Q6 (all functions
match), Q7 (the libraries), Q8 (`logic.c`).

1. Test the port where it has not been: a joystick, phones, Windows and macOS, and the race's sound by ear.
2. The pace of the race next to DOSBox-X. It has no clock of its own; the port shows 30 pictures a second.
3. Bring the older notes up to date: `research/open-questions.md` 27, 28, 31, 32, 34 and 36 and part of `research/hypotheses.md` are
   about near misses that match now, and MATCHING.md section 8 lists work that is done.
