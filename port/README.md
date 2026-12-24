# RedCat's Razende Rekenrace: port

The original game on today's computers. All four programs are compiled from their own decompiled source (`../src/`), which also
rebuilds the original files byte for byte: INTRO.EXE, the film, RRRMENU.EXE, the menu, RRR.EXE, the race, and REKEN.EXE, the
exercises. Under them lies a small layer that stands in for DOS and the 1996 PC. The original game data is read unchanged; nothing
here modifies or redistributes original files.

## Playing

```sh
port/play.sh <game data dir> [--race 1..23] [--fps N] [--scale N] [--fullscreen] [--save DIR] [/NI] [/NOMUSIC]
```

This builds the port when needed (CMake, a C compiler, SDL2) and starts `motor`, the whole game. The data dir is the CD, or the folder
the game was installed in, with the RCS and RC archives and `TRANS.DAT`. File names are matched without regard to case, as on DOS.

- `/NI` skips the intro. `--race N` plays only that race, with a full kart, in a save folder of its own, so the pupil's record stays as it is.
- The race's keys are set in the menu under Bediening. At first the arrows drive, Enter boosts and the right Shift fires a rocket.
  F1, F2 and F3 pick the racer to follow, T is the horn, Esc goes back to the menu. F11 switches to full screen.
- The record (RRRIO.INF), the pupils' results (`.SMD`) and the high scores (RRRHIGH.DAT) go to `--save`, else to SDL's preferences path (on
  Linux `~/.local/share/Davilex/RedCat`); in the browser to IndexedDB. The game data directory is only read.

## The programs

```sh
<build dir>/motor [--save <dir>] [--scale n] [--fullscreen] [--fps n] [--race n] <game data dir> [/NI] [/NOMUSIC]
<build dir>/intro <game data dir> [/NOSOUND]
<build dir>/reken --save <dir for saves> <game data dir> [G3..G8] [M1..M4]
<build dir>/rrrmenu --save <dir for saves> <game data dir> [/1] [/NOMUSIC]
<build dir>/rrr --save <dir for saves> [--fps N] <game data dir> [/NOSOUND] [/NOMUSIC] [/STEREO] [/DAVILEX /DEBUG]
```

`motor` (`orig/motor.c`) does what MOTOR.EXE did: the intro (not with `/NI`), then the menu, and after that whatever the exit code of the
last program names: 40 the race, 43 the exercises, 42 the menu, anything else ends the game. Each program is a process of its own, because
the originals count on starting with clean variables; the window closes and opens in between. `/1` is what MOTOR passes the menu the
first time: it then asks who is playing.

The race reads which track to run from RRRIO.INF in the save folder, which the menu writes. Before the first race of a world the story is
told over the loading screen; S, Esc, Enter or Space skips it. The race shows 30 pictures a second (`--fps`, see Frame rate; 0 is as fast
as possible).

`src/` is compiled as it is, on a stand-in for what it expects:

| file | what |
|---|---|
| `orig/watcom.h` | Watcom C and DOS, put in front of every original file |
| `orig/dospc.c` | the PC: clock, keyboard and Sound Blaster at their ports and interrupts, the mouse and Fastgraph |
| `orig/dosfile.c` | files (read from the save and game folders, written to the save folder) and C library functions |
| `orig/asm.c` | the assembly routines in C |
| `orig/smack.c` | RAD's Smacker calls, on the port's own decoder (`src/smacker.c`) and with RAD's clock |
| `orig/rrr_data.c`, `orig/rrrmenu_data.c`, `orig/intro_data.c` | variables that no decompiled file defines; the race's come out of RRR.EXE with `tools/gen_race_data.py` |
| `orig/race_trace.c` | only for `tools/check_race.py`: a driver, and a log of everything the race does |

The original keyboard handler and sound mixer run unchanged. Where `src/` leans on Watcom's habits it has an `#ifdef PORT`; the original
build does not see it, and the `check.sh` scripts keep it so.
`reverse-engineering/tools/duel.py` plays an original in DOSBox-X and its port with the same keys and compares every screen.

The race has too much chance and speed for that. `tools/check_race.py` runs RRR.EXE's own machine code in an emulator (Unicorn) and the
port with the same seed and the same keys, and compares every picture, sound, film, saved file and the state of all objects:

```sh
cmake --build <build dir> --target race_trace
.work/venv/bin/python port/tools/check_race.py --sound [--map 0,5] [--pictures 1200] <build dir>/race_trace <new output dir>
```

In the browser `game.html` plays the whole game and `intro.html`, `reken.html`, `rrrmenu.html` and `rrr.html` one program (`web/build.sh`
builds them all). `web/programs.js` loads the programs one after the other into the same page, each with clean memory. The original waits in loops, which would freeze a
page; Asyncify pauses the program where `dospc.c` waits. The page passes options on: `reken.html?arg=G6&arg=M2`. WebAssembly
stops at a call of a function that two files declare differently, so `build.sh` treats that as an error.

`--test "wait:3000 key:0x1c click:100:200 shot:a.ppm quit"` plays without window or sound in simulated time (`orig/dospc.c`), and
`reken_gen` prints the sums for `tools/check_reken.py`.

Not tested: a joystick, and the port on Windows and macOS.

### Frame rate

The original race has no frame timer: it ran as fast as the PC allowed (29
frames/s under DOSBox at 40000 cycles, 105 at 120000), and every speed is per
frame. The port runs a fixed 30 frames/s; `--fps` changes it.

## Building

```sh
cmake -S port -B <build dir> && cmake --build <build dir>      # what play.sh does, in port/build
cmake --build <build dir> --target race_trace reken_gen        # only for tools/check_race.py and tools/check_reken.py
```

### In the browser

The public copy is <https://redcat-rrr.beroports.nl/>. The server builds it with `web/build.sh` and serves `game.html` as `index.html`.

```sh
port/web/build.sh                    # needs Emscripten (emcc, or .work/emsdk)
port/web/serve.sh                    # then open http://localhost:8080/game.html
port/web/serve.sh 8080 192.168.1.0/24    # the same, also for other devices on that network
RC_PAGE=game.html .work/venv/bin/python port/web/test_web.py <shots dir> data:<game data dir> play wait:10 shot:intro
```

The build holds no game data. The page asks once for the player's game
folder (the CD or the installed RCREKEN) and copies the archives the port
reads into the browser's IndexedDB (`shell.html`, `programs.js`), next to the
saves. The browser starts the sound after the first click or key.

On a touch screen the page puts buttons beside the picture, or below it when the screen is upright (`touch.js`, `site/touch.css`):
steering, gas, brake, Boost and Raket in the race, Esc and OK elsewhere, and Type, which opens the device's keyboard for the
name question. They send the scan codes of keys (`dospc_key` in `orig/dospc.c`); the race's are read from RRRIO.INF, so keys changed
in Bediening keep working. The menus and the sums take taps on the picture. A key on a real keyboard hides the buttons, a touch brings
them back. Tested in emulated phones (Chromium, WebKit) and on one real phone.

The page wears the look of retrodecomps.nl and the Grachten Racer site: the
same colours, Bungee and Barlow type and bevelled buttons, in light and dark.
Its stylesheet, fonts (SIL Open Font License), favicons and box cover are in
`port/web/site/`; `build.sh` copies them into `out/`. `port.css` is the same
file in both web ports except for the scene under the title.

## Data tools

`port/rctools` is a stdlib-only Python package for the same formats:

```sh
python3 port/rctools -d <data dir> list RCS
python3 port/rctools -d <data dir> extract RCS out/
python3 port/rctools -d <data dir> sprites RC RCS:track2.img out/rc/
python3 port/rctools -d <data dir> map 0 track1a.png 4
```

## Deliberate differences

- a fixed frame rate in the race (above);
- `set_mixer_frequency` gets the sound's rate, which RRR.EXE passes in the wrong place (`../research/discoveries.md`);
- the tiles of the race are drawn from the original's generated machine code by an interpreter (`run_tile` in `../src/lib/rctools.c`).

## History

Until December 2026 the port was an engine written by hand after the original (`redcat`, with the viewer `rcview`). The last version is
in the git history at `a668102`.
