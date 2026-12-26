# MATCHING: rebuilding RRR.EXE's C byte for byte

The method is wacky-re's (itself after fnv_decomp and sam-re), adapted to a 1996 Watcom C game in
a DOS/4GW LE executable:

1. pin one exact binary;
2. recover the exact toolchain;
3. match the libraries first (they are free matches);
4. keep one list of every function: the plan and the progress meter;
5. one check nobody can argue with: a function is byte-identical or it is not;
6. rewrite functions one at a time in C until each compiles to the same bytes;
7. name things with their evidence, and say what is known about every near miss.

This file is the workflow. The numbers live in `src/matched.baseline`, `src/nearmiss.txt` and
`PROGRESS.md`; do not copy them here.

## 0. The target (CONFIRMED)

`RRR.EXE` from the CD (419,179 bytes, MD5 69da5879..., `docs/reference/executables.md`): an MZ
stub with DOS/4GW bound in front of an LE program. Addresses are the LE image's own (code object at
0x10000), as `tools/leparse.py` loads them into `.work/le/rrr.*`.

| Range | What | Rebuilt from |
|---|---|---|
| 0x10000-0x1000F | `BEGTEXT` (`int3`, `jmp $-1`, padding) | the Watcom start-up |
| 0x10010-0x1B915 | **the game's own C**: sndman.c, main.c, new2io.c, order.c, shade.c, init.c, raceanim.c, heap.c, map.c, ... | `src/*.c` with `src/rrr.h` (this file's subject) |
| 0x1B916-0x4142F | library modules in the order WLINK pulled them in: Watcom's clib and math library mixed with Davilex's own libraries (`C:\PROTMOD\WINLIB\mgl2\fg2`, `C:\PROTMOD\SOUNDLIB\wc32\mod`), Fastgraph V4.03 and the Smacker player; owner of every range in `data/rrr_libmap.tsv` (`tools/libmap.py`) | Watcom's libraries as they are; Davilex's C to rebuild; Fastgraph and Smacker from their LIBs (not in hand) |

The game's own C ends where the first library module starts (clib `sprintf` at 0x1B916, then
`fopen` at 0x1B959): the functions before it carry RRR's own source files' names, the ones after it
the libraries' (`rrr_funcs.tsv`). STRONGLY SUPPORTED. Its `sprintf` module is byte-identical to
**10.6**'s CLIB3R and one byte off 10.5's (`89 d3` mov ebx,edx where 10.5 has `88 d3` mov bl,dl) -
the fingerprint that names the compiler version (open question 24, discoveries "Executables").

REKEN, RRRMENU and INTRO have the same structure (`src/reken/`, `src/rrrmenu/`, `src/intro/`; REKEN's appended debug info names
its modules, `docs/research/discoveries.md`).

## 1. The toolchain

- **Compiler: Watcom C/C++ 10.6** (was recorded as 10.5). CONFIRMED by the library fingerprint: 10.6's
  CLIB3R.LIB matches RRR in 118 modules byte for byte, 10.5's in 108, 10.0a's in 42 (`libmatch.py`,
  discoveries "Executables"). It makes no difference to `src/`: 10.5 and 10.6 emit identical segments
  for every module, so `src/check.sh` counts the same either way. `docs/COMPILER.md`
  installs both; `WC=.work/watcom/dos/C106/WATCOM src/check.sh` picks 10.6.
- **Options: `-3r -s -ox`**, plus `-bt=dos` under Wine (GOTCHAS). CONFIRMED on four functions; `-4r`, `-5r`, `-oneatx`, `-os`, `-ot`
  each change at least two of them.
- **Install and Wine:** `docs/COMPILER.md`.
- **Driver:** `tools/wc/wcc.sh SRCDIR FILE.C [options]` runs WCC386 under Wine.
  It writes the object and the compiler's messages (`WCC.OUT`) into SRCDIR and exits 0 only when
  the object is newer than the start of the run. Give `-fo=` a relative name: Wine wants DOS paths.
- There is no per-function optimisation control in WCC386: every function is compiled with the
  same options.

## 2. Libraries first

`tools/wc/libmatch.py [-l] rrr LIB...` rebuilds each module of an OMF library
with the fixup bytes masked and searches for it in the code object. The clib and math modules match
as they are, so they need no source. Fastgraph V4.03 and Smacker are commercial libraries: match
them against their own LIB files when we have them, do not rewrite them. Davilex's own libraries
(rctools.c, fileio.c, audio.c, ...) are C of the same compiler and are the next thing to rebuild
after the game's own C (REKEN keeps their full paths).

They live in **`src/lib/<module>.c`**, one file per REKEN debug-info module (`beep.c`, `dma6.c`,
`rctools.c`, ...; owner, module and name of every range in `rrr_libmap.tsv`), functions in address
order. `src/check.sh` compiles them with the same options next to `src/*.c` and counts their MATCHes
in the same baseline; `progress.py` lists them in their own section and leaves the headline to the
game's own C. vbatch.py, psweep.py, inplace.py, splitprobe.py and mkscratch.sh find definitions in
`src/lib/` too. Rules found on beep.c (CONFIRMED, 7 of 7 MATCH at 0x26af5-0x26c17, 2026-11-29):

- the options are the game's (`-3r -s -ox`); a library module includes the real Watcom headers
  (`<conio.h>`, `<time.h>`, ...), not `rrr.h`, and its module name must not clash with a `src/*.c` one;
- upper-case names without `_` (`SPEAKERON`, `KEYISPRESSED`, `INIT_FXS`, ...) are `__pascal`: arguments
  pushed left to right, `ret N` in the callee, so at entry [esp+4] is the rightmost and [esp+8] the
  leftmost parameter; a param pushed straight on for another call (`push dword [esp+8]`) is an `int`,
  one read through `movsx` is a `short` with an `int` copy (SET_VGA_PALETTE 0x32293 vs
  GET_VGA_PALETTE 0x3227c, CONFIRMED 2026-11-29); lower-case `name_` are register calls;
- REKEN's debug-info function names keep WCC's decoration: a lower-case `name_` is written in C as
  `name` (WCC adds the trailing `_` for a register call) and an upper-case `NAME` as `NAME` - keep the
  C name undecorated or `objmatch.py` reports FOUND instead of MATCH (fileio.c 0x231bf);
- CONFIRMED 2026-11-29 (probe .work/pi/probe/order/Q.C, and file_path 0x218e4 MATCHes on it): a
  **register call's argument registers are EAX, EDX, EBX, ECX** (1st..4th) and the 5th is pushed -
  WCC sets them up in reverse (ECX, EBX, EDX, EAX). So `_splitpath(path, drive, dir, fname, ext)`
  takes dir in EBX and fname in ECX; the reverse reading is wrong. Two more from the same probe and
  from filepath.c: WCC lays the first declared local at the **highest** stack address (DOS
  `_MAX_DRIVE/_MAX_DIR/_MAX_FNAME/_MAX_EXT` = 3/130/9/5 in that order reproduce filepath.c's frame
  0x9c and its leas exactly), and an index written `(unsigned char)(c + 1)` gives
  `inc al; movzx eax,al` where `c + 1` alone folds the +1 into the displacement (is_cdrom_drive
  0x217bf, 17 -> 11 rows); putting a value copy in a `#pragma aux` body string, e.g.
  `"int 0x2f" "mov eax, ebx" value [eax]`, is what makes WCC materialise the result instead of
  testing the value register (11 -> 5 rows).
- `inp`/`outp` are the conio intrinsics (`sub eax,eax; in al,dx`), `& ~2` gives the byte `and al,0xfd`;
- CONFIRMED 2026-11-30 (INIT_BUTTON_INDEX 0x2ddf0 MATCHes on it): do not read a library error call's
  argument list off its format string, read it off the pushes and the `add esp,N`. Several WINLIB
  literals end in the module's own name ('%s(%d) : filename too big :%d is max.rcbutton.c' 0x548cb)
  because the source put `__FILE__` inside the literal but left the `%s` in, and then passed one
  argument too few - the game pushes fmt, line, max and cleans 0xc. Writing the call the way the
  format seems to want (fmt, "rcbutton.c", 83, 20) adds a push and turns the `add esp` into 0x10: the
  two calls of INIT_BUTTON_INDEX went 17 -> 9 rows with the copy-destination spelling, then 9 -> 0
  (MATCH) once the extra argument was dropped.
- LIKELY (one case so far, CALCNOTEFREQ): a short parameter the game loads with `movsx` into a 32-bit
  register is an `int` copy of it (`int note = nt;`), and the copies' declaration order picks their
  registers (`short i;` first matches, five other orders swap ECX/ESI); PLAYFREQ likewise needs its
  quotient in an `int` before the `short` (`e = 1190000 / freq; SPEAKERON(); d = e;`);
- names: `rrr_names.txt`'s Davilex block has REKEN's name for every SOUNDLIB/WINLIB function; 18
  addresses already had a name from `src/` (`key_pressed` = `KEYISPRESSED`, `delay_ms` =
  `WAITMILLISEC`, `mem_images_*` = `*_ANIM_BASE`, ...), there the REKEN name is a second line
  (objmatch.py accepts both). When a module that defines one of them is written, define it under
  REKEN's name and rename the game-side uses in the same commit (check.sh must stay at the count).

## 3. The list of work

- `data/rrr_names.txt`: every function and global by address,
  `0xADDR name  # LEVEL: why`. `src/check.sh` takes each function's address from here by name, so a
  function without an entry is not compared; a global used by `src/rrr.c` needs an entry too, or its
  fixups are listed as `unnamed`.
- `src/nearmiss.txt`: every function that compiles but differs, ranked by instruction rows
  (`tools/wc/nearmiss.sh` regenerates the numbers; the status column is kept by
  hand). Status: empty = open, `MATCH`, `SKIP: <causes, what was tried>`, `LAYOUT: <why it is not
  fixable in C>`, `ASM: <why the game's function is hand-written assembly, so check.sh never compares
  it and nearmiss.sh never lists it>` (that line is written by hand).
- `data/rrr_subsystems.txt`: our grouping of the functions, for the report.
- `PROGRESS.md`, `docs/progress/RRRPROGRESS.HTML`, `docs/progress/RRRPROGRESS.SVG`, `docs/progress/RRRLIBPROGRESS.HTML` and
  `docs/progress/RRRLIBPROGRESS.SVG`: written by
  `tools/progress.py` from a fresh build, never by hand.

**REKEN.EXE** has its own directory, `src/reken/` (`reken.h`, one `.c` per module of its debug info), check
(`src/reken/check.sh`, baselines beside it) and names file (`reken_names.txt`, the original's names). It builds in a new folder
under `.work/reken/` each time and deletes nothing, so old `run.*` folders pile up there. `tools/rekenmatch.py [-v]` lists every
function of REKEN with the function of ours that has the same bytes. Its library modules are partly other builds than
RRR's: compare before assuming a `src/lib/` function fits.

## 4. The check: `src/check.sh`

**One file per original module.** `src/rrr.h` holds the shared types, globals and prototypes;
each module whose boundary is known has its own file (`src/new2io.c`, `src/order.c`), and
`src/rrr.c` holds the rest in address order until their boundaries are found. A module boundary
shows in the game as (1) the module's error strings naming its source file, (2) its strings
starting on a fresh boundary (one padding byte after the previous module's last string), (3) a
function that ends without the shared epilogue/jump-table layout one object would give. Splitting
matters for matching: within one object Watcom merges identical epilogues across functions and
places jump tables and padding differently (order_add 8 rows -> MATCH, main 31 -> 6).

```sh
src/check.sh            # compile each src/*.c into .work/src/<MODULE>.OBJ, compare every function
src/check.sh -v         # also the differing bytes
src/check.sh 2>&1 | grep -c ' MATCH at'    # the number that counts
```

It deletes the old object first (a compile error must not score the previous one), compiles with
the options above and runs `tools/wc/objmatch.py rrr`: each public's bytes,
fixup bytes masked, against the game at its address from the names file. Then it checks that the
fixup targets agree with the names ("fixups: N named targets agree"; a `WRONG` line is a wrong name
or a wrong global in the C). Its `_TEXT DISAGREES` line is expected while functions between the
matched ones are missing: the bases agree only once the module is complete in address order.

`_TEXT DISAGREES` within one object means its functions are not one contiguous run of the game's code.

**grind for REKEN.EXE.** `src/reken/grind.toml` is its configuration: `.work/venv/bin/grind --project src/reken submit
src/lib/rcpcx.c:load_pcc_file`. A src/lib/ file compiles there with -dREKEN. Runs are in `.work/perm-reken/`.

**The link of REKEN.EXE.** `src/reken/check.sh && tools/link/linkreken.sh` (about 5 s) does the same for
REKEN.EXE, by another way: modcarve.py cuts the game into its own 200 modules, which its debug info names. It compares
sizes, bytes, fixup sites and the symbols with their order, and says per module why an object does not fit.

**RRRMENU.EXE.** Its own code is in `src/rrrmenu/`, and Davilex's form library (fm2.c, cl2.c, stredit.c; of the four programs only RRRMENU has it) in `src/lib/form/`. `src/rrrmenu/check.sh` compiles both, and `src/lib/smacker.c` and `mouse.c` in RRRMENU's version (`-dRRRMENU`): 66 + 56 + 24 + 26 functions, data 10781.
`src/check.sh && src/rrrmenu/check.sh && tools/link/linkrrrmenu.sh` (about 5 s) links the whole file, by address as
INTRO.EXE's. Its library modules (rrrmenulibs.args) are Watcom **10.5's**, where the other three programs have 10.6's.

**The link of INTRO.EXE.** `src/intro/check.sh && tools/link/linkintro.sh` (about 5 s), by address as RRR.EXE's.
`#ifdef INTRO` in src/lib/ goes on top of REKEN's version (-dREKEN -dINTRO). The placement tools (dataobj, dataplace, srcplace,
libplace) look in the program named by `LINKPROG` (default RRR); introlibs.args and rrrmenulibs.args were made with them.

**The link.** `src/check.sh && tools/link/linkall.sh` (5 s) links all of `src/` and
the library modules of `tools/link/libs.args` with WLINK and compares the file with RRR.EXE; the score is
its `LINK:` line. Run it after any change to `src/`: it sees what a per-function MATCH cannot. [generic]
The first full link (2026-12-23) found, in modules where every function was a MATCH:
- two swapped `case`s (`set_extended`: a jump table's entries are fixups, and fixups are masked);
- `errno` where the game reads `_doserrno` (the names file had the address wrong, and agreed with itself);
- missing functions between two matched ones, and one file holding two separate runs of code;
- tables and strings nobody had defined, and a `static` two modules each have under the same name.
What to look for: a `DISAGREES` line in check.sh's output is one of these, not noise.

**Data.** After the functions, each object's data segments (today only `CONST`: every global is
`extern` in `src/rrr.h`, so no `_DATA` is defined yet) are compared with the game's data object at
the base their references give, fixup bytes masked: `data CONST ... IDENTICAL at 0x...` or `differs
at ...: K of N agree, first at +D` with both sides shown. A segment counts only when all of it is
identical; `check.sh`'s last line is `DATA: N of M data-segment bytes identical in place`, and
`src/data.baseline` holds N. Like the MATCH count it only goes up, raised in the commit that raises
it. A string block that differs at +0 usually means a missing or extra literal (hiscore.c's block
starts with `" error\n"` in the game; init.c's has two bytes `"@"` ahead of ours).

**The rule:** the MATCH count only goes up. `src/matched.baseline` holds it; raise it in the same
commit as the code that adds a MATCH, and only after `src/check.sh` shows the count one higher.

**Assembly.** `src/*.asm` and `src/lib/*.asm` are Davilex's hand-written assembly, one file per original module, built by
`tools/wc/wasm.sh` (WASM 10.6) and compared like the C. WASM is not the assembler they used: theirs
encodes `op reg, reg` as "reg, r/m", leaves four NOPs after a short forward jump (three after `jmp`) and puts no
size prefix on a segment register's move to or from memory. `src/asmenc.inc` has macros for all three.
It also listed a forward reference's fixup ahead of the others, which no function check sees, only the link:
`wasm.sh` runs `fwdfix.py` for that. WASM 10.6 ignores `org` in the object it writes; do not use it. Write the plain instruction first and use a macro only where
the bytes ask for it. [generic]

## 5. Matching one function

1. **Write the C** in its module's file (or `src/rrr.c`) at its address order (address order, types and externs first).
   Disassemble the game's function with `tools/disasm.py rrr 0xADDR --func`;
   Ghidra's output (`.work/ghidra/rrr.c`) helps with the shape, but it has no Watcom register
   convention.
2. **Run `src/check.sh`.** MATCH: raise the baseline, commit.
3. **Otherwise read the diff before changing anything:**
   `tools/wc/fndiff.py rrr .work/src/<MODULE>.OBJ NAME 0xADDR`. OURS is the LEFT
   column, the game the RIGHT. `fncompare.py` (instruction counts per side, same text but different
   encoding) and `objdiff.py` (both full listings) answer what fndiff cannot.
4. **Probe spellings in bulk.** `tools/wc/variants.py` scores many copies of the
   function in one compile; compile the winner in place before believing it. If the only rows are
   stack displacements (two `[esp+...]` numbers differ), stop permuting spellings and compare frames:
   `tools/wc/stackmap.py .work/src/<MODULE>.OBJ rrr NAME` prints the slots a
   compiled function touches and the holes it leaves (see the frame-layout lever below).
   **Then let decomp-permuter search** (2026-12-06) with `grind` (../grind-machine; `grind.toml`
   here; install it with `.work/venv/bin/python -m pip install -e ../grind-machine/app`):
   `.work/venv/bin/grind run [--hours 1] src/FILE.c:FUNC ...` runs it on this machine,
   `grind submit [--hours 24] [--cores N] src/FILE.c:FUNC ...` on the grind machine (8 cores,
   a queue; `grind status`, `grind cancel ID`, `grind pull` copies the results back into the
   run directories, and `grind run .work/perm/FUNC.N` grinds on in one here). Either way the
   emulated wcc386 compiles each candidate in place in a snapshot of its module (about 5k tries an
   hour on 12 jobs; `--alone` is 21k but scores the wrong target, GOTCHAS), with the game's bytes
   as target, and every candidate is re-counted with fndiff's count into
   `.work/perm/FUNC[.N]/rows.txt`, the best 20 kept. Its first
   twenty hours took camera_follow to MATCH (19 -> 0), bull_crash_tick 42 -> 3, muis_tick 24 -> 21
   and camera_ease_to 15 -> 3, with spellings no hand sweep had tried (GOTCHAS, Matching). Apply a
   candidate to the real module, score it there, and read it for meaning before keeping it.
   `regswap.py SRC.c FUNC` tells first whether the rows are register tie order at all.
5. **Write down what you learned.** A near miss keeps a `/* differs: ... */` note above it in
   `src/rrr.c` with the causes and the spellings tried; the `nearmiss.txt` line gets the count and
   the status. Commit after each function, MATCH or SKIP.

Levers seen so far (add to this list when one produces a MATCH):

- **An empty switch case is a use of the switched value.** [generic] `x <= 0` on an unsigned value
  (`test; ja` / `cmp 0; jbe`) is suspect: nobody writes it, and `switch (x) { case 0: ... break; case 3:
  break; }` gives the same instructions. The empty case leaves no code but counts as one more use of x, so
  x moves in the allocator. A switch with only `case 0` is not the same: it gives `jne`. `player_crash_tick`
  0x19497: 96 rows with the `if`, 0 with the switch, and the stand-ins elsewhere in the function all came
  out (MATCH 2026-12-23). A sibling switch on the same field nearby is the hint. grind does it in one edit
  (`ifswitch`).
- **When stand-ins pile up, go back to the natural text.** [generic] The 34-row text had five of them and no
  way down; the natural text scored 96 and was one edit from 0. Compare allocator decisions (`givereg.py`)
  with a forced target instead of rows: they named the value (`f`, savings +1) that the source had to explain.

- **Separate the two halves of a register swap: allocation order, then instruction order.** [generic]
  `player_tick` 0x11eb5 (7 -> 4 -> 0, MATCH 2026-12-22). fndiff masks addresses, so a row like
  `sub eax,ebx` vs `sub ebx,eax` hides which operand is loaded first. Read the fixups. A block-local
  holder on ONE operand moves its load to the front, and then no allocation order can match; an
  allocator oracle on that text still reports 0 rows, because its forced spill reorders the loads.
  Put the holder and its copy on the whole expression, inside it with commas: `(short)(dy = a - b,
  c_ = dy, dy = c_)`. That raises the use count without moving a load.
- **Bump the operand that must win the register, and keep the load order with a comma.** [generic]
  When the game computes `a - b` but reads b first, write `(vb = b, va = a, c_ = va, va = c_) - vb`: the
  subtraction keeps its direction, b is loaded first and a's one copy (no code) allocates it before b.
  To read a first and favour b: `va = a; va - (vb = b, c_ = vb, vb = c_)`. Which operand to bump is in
  `givereg.py`: look for the one that shows `MEMORY`, or comes later than its rival, where the game
  has it in the register. `muis_tick` 0x130f8: 10 -> 3 at the waypoint test, and the same lever in its
  tail (MATCH 2026-12-22). Reusing a dead variable as the holder and moving one declaration can matter
  where a fresh local adds rows elsewhere; the first `abs()` of a sum may want a local of its own.
  C leaves the order inside `(vb = b, ...) - vb` open; Watcom does the deeper side first (the matched
  bytes show it), another compiler may not, so don't copy this form into `port/`.
  grind's targeted search makes these edits since 2026-12-22: `bump` (this lever; it finds
  muis_tick's 10 -> 3 in one edit) and `loads` ("Pointer lookups" below; player_tick 7 -> 3 in one).
- **Score each site, not only the function.** [generic] Split fndiff's rows by address range (head,
  each site, tail). An edit that fixes its site and breaks another is a base to build on, but its
  total hides that: `muis_tick`'s winning tail form scored 7 against a base of 3.
- **Pointer lookups: name the steps in the game's load order.** `k = animset[an].steps[fr].frame` lists
  the scaled index before the `steps` load whatever the operand order in C (pointer + int is
  normalised). Locals for each load, in the order of the game's instructions (`an`, `set = animset`, `fr`,
  `steps = set[an].steps`), flip it with no copies. `steps` alone, without `set`, gives the right
  registers but loses the `[ebx+esi*8+4]` address fold (+3 bytes).

- **Reducing return-value (`t4`) savings by merging duplicate `return K;` statements via `goto`.**
  When `grind.alloc` reports that the function's return-value temporary (`t4`, written by every
  `return K;` statement) needs lower savings (`savings N-2`), each `return K;` replaced by `goto L;`
  jumping to an identical `L: return K;` removes one write to `t4` without changing emitted code or
  moving the epilogue. `add_sound_fx` 0x1e73d (21 rows, 609 B in clean `add_stereo_sound_fx` form)
  had a single-conflict 0-row oracle (`t4` savings `9-2`); sharing the free-slot arm's `err: return
  0x7d0;` and `done: return 0;` from the infreq arm dropped `t4`'s writes from 7 to 5 and matched
  byte-for-byte (619 B, `src/lib/` 375/375 = 100%, CONFIRMED 2026-12-22).

- **Split `if (a && b) { X; return K; } Y;` into nested `if (a) { if (!b) Y; else X; } else Y;` and
  wrap early `if (!cond) return 0;` guards in `if (cond) { ... } return 0;`.** Even when WCC
  tail-merges the two `Y` copies back into one block, putting `Y` inside `if (!b)` changes the CFG
  and live-range graph before register allocation: `add_stereo_sound_fx` 0x1e9a8 went 72 -> 12 -> 0
  fndiff rows (629 -> 603 B, 100% clean C, eliminating the `push edi` save of `short file` and
  shrinking the frame `sub esp, 0x10` -> `sub esp, 0xc`) from writing `if (stereo) { if (!busy_fx(..))
  add_stereo_fx(..); else if (vol > ..) set_vol_fx2(..); } else { add_stereo_fx(..); }` in both arms.
  Its final 1-byte `+50` diff (`je 0x1eb8e` skipping `xor eax, eax` vs the game's `je 0x1eb8c`
  hitting `xor eax, eax`) was resolved by wrapping the body in `if (check_free_fx()) { ... } return 0;`
  instead of `if (!check_free_fx()) return 0;` — when `cond` is already 0 in `eax` on the false
  branch, WCC optimizes the early `return 0` to jump past `xor eax, eax`, whereas the wrapped form
  falls through/jumps to the shared `xor eax, eax` return (CONFIRMED 2026-12-22).

- **Block-local + `copy_` on an oracle-named temporary (including call expressions).** When the
  allocator oracle (`grind.alloc`) says a single temporary's savings needs `+1` or `+2` to reach 0
  rows, wrapping that expression in a block-local with a single `{ T c_ = v_; v_ = c_; }` copy
  raises its savings with zero extra bytes emitted: `bull_tick` 0x12826 matched (9 -> 0 rows) with
  `{ int v_ = fixmul(0x4000, abs(bodies[n].vz)) + 0x4000; { int c_ = v_; v_ = c_; } bodies[n].vz -=
  v_; }` (giving conflict 82 / `t259` its +2 savings, which also produced WCC's `mov eax,ebx; ...;
  xor eax,ebx` `return 0` tail automatically), and `muis_crash_tick` 0x1a42a matched (5 -> 0 rows)
  with `int v_ = n;` + 1 copy block across its `else`-arm stores plus `{ struct object *p_ =
  objects; p_[v_].frame = 2; }`. Always check `objmatch.py` when `fndiff` hits 0 rows: `fndiff`
  masks branch targets as `@`, so both functions still had a 1-byte `je` displacement diff until
  their brake `if` (`bull_brakes`/`muis_brakes`) was nested inside their throttle `if` (`bull_drives`/`muis_drives`)
  (CONFIRMED 2026-12-22).

- **A tail that other functions jump into must change in all of them at once.** dropped2_tick
  0x178f6 sat at 2 rows for three weeks, and four grind jobs found a "1-row" candidate that shrank it
  to 570 B and broke seven neighbours. givereg.py named the choice (one temp, ESI vs EDI tied at
  2 saves); forcing it reproduced the shrink, and the shrink's jmp went into dropped0_tick's own copy
  of the tail. In the game dropped0_tick and dropped4_tick jump INTO dropped2_tick's tail, so the
  game's register choice there is the choice of all three copies: the same code-free edit
  (`{ int tmp1 = 0; tmp1 += ... - 16; objects[n].x = tmp1; }`) in all three = 15 of 15 MATCH
  (2026-12-20). [generic] When a candidate's in-place compile jumps into another function, read
  where it jumps and apply the edit there too, before rejecting it.

- **Frame layout: put the value in an object, not a local.** WCC lays the frame out as a band of
  4-byte scalars at the top, then a gap (its FP temporaries / alignment), then what it will not band -
  local arrays and 8-byte objects - at the next 8-byte-aligned offset; unused locals, dead stores,
  propagated constants and `register` cost no frame space. Declaration order only picks which scalar
  gets which band slot. cos_sin_init 0x13c34 stayed at 2 rows through 156 spellings of a local `x`
  (always [esp+10]) and matched as `int v[3]` with the value in `v[2]` (the game's 12-byte object at
  [esp+0..0xB]), with the angle expression written twice so WCC CSEs it and no `double t` is needed.
  Check the shape with `tools/wc/stackmap.py`; found by sweeping 216 array-element x declaration-order
  spellings (`tools/wc/sweeps/cos_sin_init_frames.py`, table in `data/
cos_sin_init_frames.txt`, 2026-11-27).

- **Scoreboard stomp: a same-base store defeats store-to-load forwarding.** WCC 10.x scoreboards
  registers against memory (OW `bld/cg/c/sc*.c`): after `x.f = v;` a later read of `x.f` is replaced
  by `v`'s register (`test reg,reg` instead of the game's `cmp [mem],0`). Any store to the SAME base
  symbol after it, in source order, frees the scoreboard entry (scinfo.c ScoreStomp/ScoreKillInfo)
  even if the scheduler later moves that store elsewhere in the bytes - init_objects 0x148db matched
  with `stats[b].f24 = 0;` written after the damage store it tests (2026-12-09, open question 35).
  A call kills the entry too; a different-base store, volatile, labels and do-while do not.

- **A dead store WCC folds into a call argument moves the allocator without emitting a byte.**
  xvga_src_fseek 0x22b58 matched with `pos = 65;` just before `fatal_exit(..., "fileio.c", 65);`:
  WCC propagates the 65 into the push and drops the store, but the extra definition renumbers the
  conflicts and moves the fp/offset register tie (0x22b5a/0x22b5c). The same function needs
  `(*(FILE *volatile *)&data_fp)` in its two case `fseek` calls so WCC reloads data_fp for their
  shared tail (a plain global keeps the entry load live). CONFIRMED 2026-12-14, 210 bytes. When
  decomp-permuter's win is a no-op assignment inside an argument, check whether the compiler folds
  it: the candidate can be real code even though the store never executes.

- **An empty `#pragma aux` keeps identical code apart.** Two arms that compile to the same code
  get merged (or, with a second temp, cross-jumped and given a frame slot of their own).
  newirq7_mono_rm 0x1daee matched with one arm's value passed through
  `unsigned mono_pass(unsigned); #pragma aux mono_pass = "" parm [ecx] value [ecx] modify exact []
  nomemory;` - no byte emitted, but the optimiser cannot see through it (2026-12-18). Treat it as a
  stand-in, like the dead-store lever above: it reproduces the bytes, not the source.

- **Option sweep as a diagnostic.** Compile the module under other option sets and see which one
  turns a near miss into a MATCH. The option itself is almost never the answer: the game's and the
  libraries' modules are all plain `-ox` (2026-12-05 sweep of 34 option sets over dma6.c, sndbuf.c,
  rcbutton.c and tracker.c; every one costs MATCHes elsewhere in the module). But it names the kind
  of difference. same_pagep 0x1d060 matched under `-oxa` (relaxed aliasing), and under `-ox` it
  matched once the local `end` had its address taken (`unsigned long *p = &end; *p = ...;`),
  after 22 earlier spellings had not. Tool: `tools/wc/optsweep.sh OUTDIR src/lib/x.c "fn ..."`.
  2026-12-05: the same 34 sets over the game's own near-miss modules (rrr.c, shadeobj.c,
  shadeobj2.c, racer.c, heap.c, crashmuis.c, muis.c, init.c) move none of left_of, camera_ease_to,
  camera_follow, dropped2_tick, follower_tick, hit_test, spawn_dropped_object, muis_crash_tick,
  muis_tick or init_objects below its -ox count, and Watcom 10.6 (`WC=.work/watcom/dos/C106/WATCOM`)
  gives the same counts as 10.5 for all eight modules. What is left in them is C, not the build.

- **Loop shape.** `-ox` includes loop rotation: a `for` loop with the test at the bottom of the
  generated code becomes a test at the top only when written as `while (cond && ...)`
  (`stage_is_last`).
- **Chained assignments.** `a = b = 4000;` and `b = 4000; a = b;` compile differently
  (`clear_objects`).
- **Two-value switches nest.** `switch (finish_order[0])` with a `switch (finish_order[1])` in each
  case gives the game's `<2 / ==2 / ==4` compare tree exactly (`podium`); an if chain gives 40 rows
  and `else if` 27 (variants.py, 2026-11-23).
- **Write the `default:` the game jumps to.** A ten-arm jump table whose empty arms (kinds 11, 14,
  17) all go to the switch exit means an explicit `default: break;`: without it Watcom places the
  merged `check_object_nr`+store+loop-increment block after the last case body, with it after the
  first, which is where the game has it (`find_bonus_objects` 32 rows -> 1, variants.py 2026-11-25).
  Case bodies are emitted in source order, so a jump table also fixes the order to write them in.
- **A function's neighbours decide its tail.** Watcom merges an epilogue into the previous function
  when they agree; if the function before us is wrong our shared tail lands elsewhere, so the last
  jmp of an otherwise perfect function can wait for its predecessor (`find_bonus_objects` waits for
  `find_waypoints`, like `mine_tick` waits for `dropped2_tick`).
- **Two switch cases with the same code: write the text twice, identically.** Duplicating case 15's
  test and bodies in case 16 made Watcom re-emit the two compares and jump into case 15's shared
  blocks, which is exactly what the game does at 0x19123 (`cell_effect` 17 rows -> MATCH). Any other
  spelling of the same behaviour (`damage >= 1 && fuel >= 1`, `> 0 &&`, `!(<= 0 ||)`, nested ifs,
  early break/return) folds or duplicates the blocks instead - `>= 1 &&` costs 87 rows.
- **Negate the tests, not the arms, to keep two identical store blocks apart.** A nested if/else over
   four cases merges them: `if (finished2) {...} else if (finished4) {...} else {...}` and the
   positive-test nested forms all fold the two `finish_order[1] = 2;` stores into one block (794 of
   the game's 806 bytes, 11-14 rows). Writing both tests negated - `if (!finished2)` and `if
   (!finished4)` inside each arm - keeps them separate the way the game has them, because one of them
   jumps to the shared `finish_order[2] = 4` and the other falls into it (`main` 0x111e8 6 rows ->
   MATCH; removing any one of the three `!` costs a row, 72 spellings in .work/probe/mn).
- **Watcom shares an epilogue only inside one object.** When the game gives a function its own
  `pop`/`ret` and ours jmps into an earlier function's, the two are in different objects: move the
  function and everything the jmp crosses into a new `src/` file and re-check. `racer_contact` (5 rows
  left) and `racer_bounce` (0 rows, tail jmp only) both went to MATCH with no C change at all that way
  (`src/racer.c`, 0x1404a-0x1467b: racer_bounce jmps into racer_contact's epilogue, so those four are
  one module). The game shares an epilogue only 6 times in 0x10010-0x1B915, our one-object `rrr.c`
  dozens of times - which is how the mismatch is spotted (discoveries.md "The game's own C is many
  objects"). `follower_tick` 0x167aa is the other direction: the game gives it its own epilogue, so it
  now sits alone in `src/shadeobj.c` and the callbacks moved to `src/shadeobj2.c` (13 -> 9 rows);
  there the string blocks say the same thing (one padding byte, 0x51783, between the two modules'
  strings) - take the boundary when both tests agree. Read the two epilogues before using this test in
  that direction: WCC shares only *identical* ones, so a function that ends in its own `pop`/ret next
  to a neighbour whose epilogue differs anyway (`add esp` count, the return-value instruction) proves
  nothing. The three normal ticks are the case: 0x1281a `xor eax,eax; add esp,0x10`, 0x130ec `xor
  eax,ebx; add esp,0x10`, 0x138e1 `xor eax,eax; add esp,0xc` - their split into src/drive.c, src/bull.c
  and src/muis.c is worth 7 rows and 6 bytes, but the module question stays open (open question 27).
- **Negate the whole test to choose the fall-through arm.** Two conditions joined by `||` are not the
  same text as the negated pair: the game's `jle` into the `frame = 32` store with the `heading` store
  forward means it wrote `if (!(damage > 0 && fuel > 0)) frame = 32; else frame = heading & 31;`.
  `damage <= 0 || fuel <= 0` costs 30 rows and swapping the arms 20 (`follower_tick` 41 -> 13). Same
  family as the duplicated switch case above: it is the source text, not the meaning, that picks the
  block layout.
- **Operand order picks the SIB pair in `lea`.** `map[(x + y * map_x_size) * 6 + 4]` gives
  `lea eax, [edi + ebx]` (x as base) and `(y * map_x_size + x)` gives `[ebx + edi]`; same semantics,
  one row (last row of `cell_effect`). Where Watcom uses a plain `add` the order is invisible.
- **Narrow type, no temp for a subexpression.** `find_waypoints` 0x1517a sat at 190 rows through
  14 declaration orders and five probe files; `int w` + `int n` costs four 32-bit live values, a
  spill of the shifted x/y to `[esp]`, `n*8` kept instead of a scale-8 SIB, and `-1` compared as an
  immediate in the hole-check loop instead of hoisted into EBX. Writing `unsigned short w` and no
  `n` at all - `(w & 0xff)` wherever the number is used - gives the game's allocation exactly: the
  value stays in BX (load `mov bx, word [...]`, mask `xor bh, bh`), its int copy in ESI indexes
  with the SIB, the shifted value in EBP, no stack slot: **0 instruction rows** (variants.py,
  2026-11-24; `.work/probe/FW2VAR.C` V04, `unsigned short` beats `short` 7 to 10 rows and inline
  `(w & 0xff)` beats an `n` local by ~140). The 16-bit holder is what frees the register.
- **Where a store sits in a long store sequence decides whether Watcom re-reads it.** `init_objects`
  0x148db stored the twelve player/racer fields in the order its disassembly reads; writing
  `stats[bodies[0].stats].damage = rrrio.damage;` after `fuel` instead of last (its own store is
  then not the last one) makes WCC386 emit the game's `cmp dword [stats+0x28],0` reload in the
  crash0 test instead of `test edx,edx`, and with it the game's exact 1635-byte length: 16 rows ->
  7, and the two following racers' heading stores came right with it (one of the two).
- **The comparison's sign is C-level, and it shows in the opcode.** An `unsigned` local makes WCC386
  emit `test edx,edx` + `jbe`/`ja` where an `int` of the same value gives `jle`/`jg` (0x76/0x7F vs
  0x7E/0x7F): `muis_crash_tick` 0x1a42a's f24 and `want` tests go from four rows of wrong jump
  opcodes to identical when the two locals are declared `unsigned`. So a `jbe`/`ja` after a `test`
  in the game is evidence that the original variable was unsigned, and `stats[].f24` is LIKELY too.
- **Which arm you write first picks which body Watcom puts after the test chain.** For three tests
  of one field (`f == 0`, `f == 3`, anything else) `muis_crash_tick` 0x1a42a emits the `f == 0`
  body inline right after `test edx,edx; jbe +7; cmp edx,3; je B; jmp END`. Written as
  `if (f > 0) { if (f == 3) B } else A` WCC386 puts `B` inline and `A` at the end; written
  `if (f <= 0) A; else if (f == 3) B` it puts `A` inline and `B` at the end, which is the game's
  order: 78 rows -> 70. `f <= 0` and `!(f > 0)` score the same.
- **An index the game takes from a register the loop does not own is the source's own slip.**
  RAW_WN_SET 0x2561f (WINLIB rcascii.c) picks its left/right edge tiles with `movsx edx,si`: ESI is
  the finished top/bottom counter `i`, not the edge loop's `j`. Writing `[i % 2]` there is 0 rows
  and the game's 798 bytes; the "correct" `[j % 2]` is 131 rows, because it frees ESI and moves j
  out of its stack slot. Before permuting spellings of a large diff, check which variable each
  index register really holds (2026-12-03).
- **A `lea r,[s+1]` before a call that `mov s,r` commits is `*s++` inside the argument.** The WINLIB
  text writers (G_WRITE_TEXT2 0x24cb3, G_WRITE_WORD 0x250b6, ...) compute s+1 into EBX ahead of the
  glyph test and copy it to ESI on both paths; that is `if (ascii_set[*s]) draw(.., ascii_set[*s++],
  ..); else s++;`, not a trailing `s++` (35 -> 3 rows -> MATCH with the case order fixed too).
- **A `mov edi,eax` right before an indirect call is an inline-asm pragma, not `parm [edi]`.**
  draw_bk_image_ 0x1fa94 (WINLIB rctools.c) builds the address in EAX and moves it to EDI before
  `call [table]`: a one-instruction `#pragma aux set_edi = "mov edi, eax" parm [eax] modify [edi];`
  then a call with no arguments MATCHes; a function-pointer type with `parm [edi]` builds it in EDI
  directly (10-12 rows, whatever the modify list) (2026-12-04).
- **A 5-byte `add eax,imm32` for a small constant means a 16-bit operand.** `05 3e 00 00 00` where
  `83 c0 3e` would do is Watcom adding to a value it holds as a short: in message_ 0x20651 that was
  `f0e = f0a + 62` (a short field read back), not `(scr_x_size - 62) / 2 + 62` (21 rows -> MATCH).
- **"Fits on this line" arms come first.** The WINLIB wrap functions (calc_nr_of_lines_ 0x203d2,
  print_wrapped_ 0x20548, ...) test `indent + l + w <= width` with the printing arm first; the
  overflow-first `>` spelling inverts the branch and moves the block (10-57 rows) (2026-12-04).
- **An unreferenced label is a lever.** A label at the start of a block (even one no `goto`
  names; WCC warns W118) makes WCC treat the block as entered from anywhere: values computed
  before it (index chains, a kept i*24 offset) are re-derived inside it, and the allocation of the
  whole function can change with it. ai_waypoint_action 0x1af83 went 64 -> 0 with `rocket2:` and
  `rocket4:` at the head of its two rocket arms, after ~110 spellings had sat at 64. Symptom to look
  for: one block of the game re-derives `bodies[n].stats`-style chains its neighbours reuse.
  Labels between two tests inside the block did nothing there (2026-12-04).
- **_BSS order is not definition order.** WCC 10.5 lays out uninitialised globals by where each
  symbol is first declared (and by name and type), so reordering the definitions changes nothing,
  while an earlier `extern` or a definition placed after some functions moves a symbol. dma6.c's
  eleven fall in the game's order when the included files' globals are defined at those files'
  starts (snd_buffer in fxs.c; irq_status_word, oldirq7, checkirq7 in irq7.c) (2026-12-04).
- **`#line` inside a function body is unreliable in WCC 10.5.** For `__FILE__` use a file-level
  `#line N "name.c"`; write the `__LINE__` values the game pushes as literals (dma6.c).
- **A field written in both arms of an if/else is not a ternary.** add_fx2 0x1cb63 stores the
  clamped volume from BL inside the loop's offset register: `if (vol < max) f = vol; else f = max;`
  MATCHes, `f = vol < max ? vol : max` is 14 rows (2026-12-04).
- **A jump table's pad belongs to the object, not the function.** Watcom 4-aligns a switch's jump
  table inside its own object, so the pad before it (a 2-byte `mov eax,eax` or a 3-byte
  `lea eax,[eax]`) depends on the size mod 4 of everything the object holds before it. That is the
  whole remaining diff of `find_waypoints`: +0..+1009 identical, then the game pads
  `find_bonus_objects`' ten-entry table with three bytes and we with two (LAYOUT in
  `src/nearmiss.txt`). Adding a function to the module can fix or break it - `draw_hud_counts` (20 B,
  0 mod 4) changes nothing, `init_objects` 0x148db (1635 B, 3 mod 4) would land the table right.
- **A value used twice is not automatically a local.** `ground_check` 0x1889d computed its x and y
  cell numbers into `ox`/`oy` locals; writing them inline in the two `map[]` reads moved the whole
  register picture to the game's (n in ESI, the cell height and the `/40` divisor in EDI): 41 rows
  -> 15. Declaration order changes nothing (all 720 permutations of the six locals: best 33 rows).
- **... but two identical address chains only merge if the index comes from one variable.**
  `dropped2_tick` 0x178f6's two damage blocks both compute `stats[bodies[r].stats] * 48`; written with
  the literal racers (`stats[bodies[2].stats].damage -= 10;`, `stats[bodies[4].stats]...`) WCC colours
  the two index temporaries with different register pairs, so the chains are different text, the
  second block cannot `jmp` into the first's, and the function lands 10 bytes long - which also puts
  the epilogue the five 0-row callbacks jmp to out of place. Reading the first site's index through
  the `int h` the function reuses later (`h = bodies[2].stats; stats[h].damage -= 10;`) matches:
  16 -> 2 rows and seven functions to MATCH (117 -> 124). A dedicated `int s` does not merge (44
  rows), a `short s` merges but truncates the load to `mov ax,[..]` + `cwtl` (21), and the holder in
  both blocks does not (43) - the second site keeps its literal index (variants.py/inplace.py,
  .work/probe/d4-d7).

- **Count the variables, not just the spellings.** `start_lights` 0x1103e sat at 3 rows (one lamp's
  `imul` destination mirrored) through ~2400 spellings that all used one `struct frame *f` for the
  five lamps. Two locals, `f` for lamps 1, 2, 5 and `g` for lamps 3, 4, MATCH; 26 of the 52 ways to
  share locals among the lamps do (.work/probe/sl4, 2026-11-26). Each local is dead between its
  uses, but each C variable is its own allocation candidate in WCC386, so reusing one for unrelated
  values changes the register ties. Sweep the set partitions of a function's reused local.

- **... and where a holder is assigned.** `init_objects` 0x148db's `rrrio.fuel << 16` landed in EDX
  whether written inline or through a local assigned just before the fuel store. Assigning it to
  the dead loop counter `i` two statements EARLIER, before the `drops` store, puts the product in
  EBX and the next load after it, as in the game (7 rows -> 2, .work/probe/io2, 2026-11-26).

- **A near miss that is 50+ bytes short is missing code, not spelling: read the game's listing
  for it before sweeping.** `bull_tick` 0x12826 was 2170 of 2258 bytes at 133 rows; the gap was
  a second vx/vy fixmul pair the game computes unconditionally before the `if (!finished2)` one
  (a redundancy in the original source). Counting one table's references per function on the
  game's side (`cos_tbl` 0x73de0: 2 in bull_tick, 1 in the other five ticks) shows such a
  duplicate quickly. Adding it: 133 -> 111 rows before any spelling work (2026-11-26).

- **`imul r, x, K; shl r, S` is `(x * K) << S`, not `x * K * 2^S`.** WCC folds a product of
  constants into one multiplier and lowers it as a shift/add chain; the game's `imul eax, edi,
  0x3e8; shl eax, 0x10` keeps the two apart, so the C shifts. `player_crash_tick` 0x19497's
  ground test `(g * 1000) << 16`: the only one-side constant gone and 259 -> 147 rows after a
  declaration sample (2026-11-26). Same bits, so behaviour-neutral. player_tick 0x11eb5 has the
  same test.

- **Re-sweep declaration order after every text change.** An order swept once stops being the best
  when the C around it changes: `muis_crash_tick` 0x1a42a's negated want chain scored 72 under the
  old declarations and 46 under `short k; int go, d, m, h; unsigned want, f;`, 16 of 576 order x
  spelling combinations (2026-11-26). `.work/probe/declsweep.py FILE.c FUNC OUTDIR [MAX]` writes
  the orders for inplace.py; `tools/wc/psweep.py` scores them itself, 8 at a
  time (about 0.11 s an order, so all 5,040 orders of 7 declarations in ~9 min). In a file with several near misses, score the whole object: drive.c's
  three ticks share tails, so muis_tick's best order costs player_tick 7 rows.

- **`test; jbe A; cmp 3; je B; jmp join` is a switch.** On an unsigned value, WCC lowers
  `switch (v) { case 0: ... case 3: ... }` to that, with both arms out of line; `if (v <= 0) ...
  else if (v == 3) ...` puts them in the fall-through slot instead. `muis_crash_tick` 0x1a42a's
  f24 chain: 46 -> 40 rows (2026-11-26). Spotting it needs the game's listing, not fndiff: fndiff
  only shows the missing `jmp`.

- **Run regswap on the spelling with the game's control flow, not only on the closest one.**
  `spawn_dropped_object` 0x18759 sat at 8 rows as a `switch` (right registers, Watcom's range tree)
  and 11 as an if/else-if chain (the game's tree, n << 4 and the objects pointer in swapped
  registers). regswap on the switch said 8 -> 8, "not tie order", and 70+ spellings followed. On the
  chain, `regswap.py --all-pairs` found that exchanging one savings-5 tie (sort 1, t6/t5) gives
  0 rows. A tie follows temporary creation order, which any statement can move, not only the one
  with the wrong registers. Here it was the commutative operand order of a later line:
  `bodies[n].y = bodies[racer].y + fixmul(...)` (2026-12-10, MATCH). Once regswap names a tie,
  sweep cheap same-code rewrites across the whole function: operand order of `+`, `==`, `!x`.
  When no single exchange reaches 0, `tools/wc/regorder.py SRC.c FUNC` tries every move of one
  conflict and every order of the top six. If none of those ~800 orders reaches 0 either, the
  remaining rows are instructions, not registers, and the text has to change shape. left_of
  0x1401d (2026-12-10): floor 6 over 816 orders, caused by an in-place `imul` that the game does
  as copy + `imul`.
  Faster, where Open Watcom 2.0 compiles the function like 10.5 (check first; true for left_of,
  false for most): `tools/ow/owsweep.py BODIES.py` forces every order of a
  shape's first 8 conflicts in the instrumented OW build (~5 ms a compile, 40,320 orders in ~25 s)
  and reports orders that give the game's bytes exactly. With OWDUMPBLK=1 the same compiler prints
  the IR, so each tN is its instruction. Patch and rebuild steps: tools/ow/owgit-instrument.patch.

- **Reuse a variable to raise its savings.** When the forced-order search shows a conflict must be
  allocated before one with more references (left_of 0x1401d: `x3 - x2` before x1), statement order
  cannot help - WCC sorts by savings (about one per use and one per definition, more next to a hard
  register). Reusing the variable for a later value adds references without adding instructions:
  `d = x3 - x2; ... d = y1 * d - f * e; return d > 0;` matched where 250 spellings with a fresh
  result did not (2026-12-10). The route that found it: regorder/owsweep (is there an order at
  all?) -> constraints common to every hitting order -> the savings they need -> spellings.

- **A dead store moves a computation earlier.** WCC's CSE runs before dead stores are removed. When
  `v = expr;` is followed by a reassignment of v before expr's next use, CSE (cse.c ProcessExpr,
  RESULT_DIES) computes expr into a fresh temp at the dead store and reuses that temp later, and only
  then does the store go away. So `t = n << 4;` just before `t = check_object_nr(n - 1, ...)` puts the
  objects[n] index's `shl` before the call, which the game does (follower_tick 0x167aa, 2026-12-10;
  `cwde; mov esi,eax; dec eax; shl esi,4; call`). Signs that you need it: the game computes something
  before a call that our IR only computes after it, and no allocation order (regorder, random orders)
  gives the game's instructions. A dead pointer `o = &objects[n];` does NOT work: it is removed before
  CSE because nothing reassigns it. To find such shapes, generate candidates and let
  `tools/ow/owprefix.py` count, per shape, the random OW orders whose head matches a regex (milliseconds
  a compile, so a thousand shapes take minutes). Then confirm the hits in 10.5.

- **Switch on the field, not on a copy of it.** `f = stats[...].f24; switch (f)` and
  `switch (stats[...].f24)` are the same compares, but the local is one more allocation candidate
  and it moves registers all over the function: `muis_crash_tick` 0x1a42a went 23 -> 6 rows on
  that one line (the field unsigned, 2026-11-26). It only showed once the game's other spellings
  were in together (`switch (want)`, body - waypoint, `h - heading`), each of which costs rows
  alone: when several "true" spellings each score worse, try them all at once and re-sweep the
  declarations, one variable per line (.work/probe/mcb).

- **A `movsx` after a `sar` is a `(short)` cast in the C.** The tick tails' `movsx ebx, bx` straight
  after `sar ebx, 0x10` comes from `(short)(bodies[n].x >> 16)`: without the cast WCC emits no
  movsx there, with it it does (observed, not a documented rule). Worth 3-30 rows per tick function (2026-11-26), but
  usually only together with a fresh declaration-order sweep.

- **Inside `abs(a - b) + abs(c - d)` the operand order is per SUM and per TERM.** `bull_tick`
  0x12826: its waypoint sum is `abs((bodies[2].x >> 16) - (waypoint2[i].x >> 16)) + abs((waypoint2[i].y
  >> 16) - (bodies[2].y >> 16))` - the first term body-first, the second waypoint-first - while its
  `play_fx(6, distance to RedCat)` sum is `bodies[n] - bodies[0]` in both terms. Mirroring the second
  term of the first sum wins 2 rows (50 -> 48), mirroring the play_fx pair costs 1-7 and mirroring
  three of the four is worse than two (2026-11-28, .work/pi/bt/v.py, v2.py). Score each term on its
  own: a mirror written up as "costs rows" had only ever been scored bundled with the tail rewrite.

- **A store of 0 from a register means a local was zeroed first.** When the game opens with
  `xor ebp, ebp` and then stores EBP where the C stores 0, the local that lives in EBP (`go` in
  `bull_crash_tick` 0x19c8c) is assigned 0 before those stores: WCC reuses the zeroed register
  for the constant. Moving `go = 0;` from third to first statement, with the next item: 128 -> 48
  rows (2026-11-26, .work/probe/bcx/t2). The sibling crash ticks keep it third, so read each
  function's prologue rather than copying the order.

- **Which arm of an if/else comes first follows the C's arm order, not the test's sense.**
  `if (!racer_contact(n, 4)) bull_bounced = 0; else if (...)` puts the short arm in the fall-through slot;
  the game's `je` over the long arm to an out-of-line `bull_bounced = 0` is `if (racer_contact(n, 4)) {
  ... } else bull_bounced = 0;` (bull_crash_tick, -5 rows with or without `go = 0` first, which alone is -29: 82 -> 53 -> 48). Same rule as
  `main`'s negated tests: write the arm the game places first as the if-arm.

- **A spelling that costs rows alone can be the game's: score it again after the next lever.**
  bull_crash_tick's `(short)` x in the tail cost 60+ rows on the 48-row text (best 110 over 5,040
  orders); with four more neutral respellings found by a random search (.work/probe/bcx/genR.py) it
  reached 51, and a fresh declaration sweep then 42, with the tail matching the game's
  `sar edx, 0x10; movsx ebp, dx`. Keep the game-faithful spelling in the search set even when
  it looks worse.

- [generic] **A small local array instead of separate ints changes the registers.** REKEN module1.c's four sum
  generators keep their numbers in `int getal[N]`: genereeroptelsom went 73 -> 31 -> 0 rows, genereermaalsom 4 -> 0. No
  order of separate ints came close. Look at a sibling module first: module2.c has a global `getal`, which gave it away.
- [generic] **Calls whose result is dropped, plus a value held in two registers = a term times 0.** `getal[0] = a * b -
  rand() % n * tab[rand() % 2] * 0;` keeps both rand() calls and copies the product (genereerminussom, 57 -> 0 rows).
  A temporary that shares a stack slot with a constant is part of an expression, not a variable.
- [generic] **`x * y` with a call on each side:** which side is written first picks the `imul` direction, not the order
  of the calls. Try both.
- [generic] **Score a register-heavy near miss with the register names ignored** (e.g. 15 rows instead of 164): one
  swapped pair touches every row and hides which spelling has the right structure.
- [generic] **`givereg.py` and `regswap.py` also take src/reken/*.c** (the program follows from the included header).
  Read which conflict takes the register first: in genereerminussom the table index took EBX because `getal[0]` was
  assigned too late to conflict with it.
- [generic] **The order of global variables in _BSS** (Open Watcom `cc/c/csym.c`, FreeSym/SymBucket/GetSymList; 10.5 behaves the
  same): first by size class - multiples of 8, then of 4, even, 2, odd, 1 byte; inside a class per block of symbol numbers,
  names declared LATER first; inside a block by a hash of the name. So a variable that sits too early or late was declared
  elsewhere in the file (`start` in somdata.c, `snd_fx2` in main.c: right before the first function that uses them), and
  one in the wrong class has another size (`username` is not 256 bytes). Initialised variables keep their declaration order.
- [generic] **A register argument loaded before an unrelated call.** `old = x; f(); x++; g(x, old);` loads old after f(),
  because WCC keeps using x until it changes. If the game loads it before f(), put f() in g's argument list:
  `g((f(), ++x), old)`; arguments go right to left (REKEN handleform, 4 -> 0 rows; hundreds of other variants failed).
- [generic] **A string nothing refers to can be a dropped check.** `if (!p) error("...")` after p has been used gives no
  code, but the string stays and the registers change. Try it before volatile casts and dummy copies (fileio.c, sfileio.c).
- [generic] **A dead store can swap registers.** `n = 0;` before both arms of an if set n gave REKEN's
  load_xvga_map_images_mem its index and pointer registers (3 -> 0 rows, after about 1,300 other variants).
- [generic] **_BSS order goes per block of 25 symbols.** Prototypes, externs, variables, typedefs and function locals count,
  parameters do not. Later blocks come first; inside a block a hash of the name decides. So an extra header or prototype
  moves variables: vary the includes and the place of the declarations (mouse.c, fileio.c needs <malloc.h> for RRR).
- [generic] **Another _BSS order in another version of a module:** search over (number of names added before, place of one
  declaration); 400 builds take under a minute. Then look for a standard header that gives that number (INTRO's mouse.c, rcascii.c).
- [generic] **All bytes right but fixup records in another order** tells when the linker read a module. A module out of address order
  has a code segment of its own (blob.py `--cseg`); a data blob in the wrong place is an unidentified library module.
- [generic] **The return type moves registers inside the function.** REKEN's load_pcc_file kept its temporaries out of EAX and
  was 2 bytes longer than ours. The constants returned (`mov eax,1000`, `xor eax,eax`) look the same for int and short,
  but with `short` the return value takes EAX later: 13 rows -> 0. Try int, short and char returns before any search,
  above all when callers do not use the result or neighbouring functions use shorts. About 3,000 body variants missed it.
- [generic] **`mov eax,..; mov esi,eax` after a ?: is a second variable.** In RRRMENU's play_anim the start value went through EAX:
  `int begin` set in the ifs, then `for (i = begin; ...)` (9 -> 0 rows). Setting i itself writes the register directly.
- [generic] **`push a; jmp` / `push b` before one shared call is an if/else with two calls**, not `f(c ? a : b)`: that one goes through EAX.
- [generic] **Two adjacent ints are not an array when a smaller-class variable lies before them.** _BSS puts multiples of 8 first, so
  `int ok[2]` cannot come after an int[11] (RRRMENU joystick1_ok, joystick2_ok).
- [generic] **An image pointer in a local, its size not** (`img = images[n].img; blt(.., img, .., images[n].w, images[n].h)`) gave the
  registers of every draw call in the menu; all in one expression or w and h in locals did not.
- [generic] **First compare the constants when a whole module is "nearly" the same.** In INTRO's rctools.c 20 functions differed
  only in the line number of an error message, all by six lines; one macro (`#define LINE(rrr, reken) ((reken) - 6)`) fixed them.
- [generic] **Two versions of one library module:** put the difference behind `#ifdef REKEN` in src/lib/. src/check.sh compiles
  the file without it for RRR.EXE, linkreken.sh with -dREKEN. Both links have to stay identical.
- [generic] **`extern` hides an unchecked variable.** Declare every _BSS variable where the game defines it, unused ones too;
  the debug info's list gives names, order and which are `static`. linkreken.sh compares all of that.
- [generic] **Which constant gets a register in a loop is a count.** With two constants used equally often Watcom keeps the
  first one it meets. One more use of the other, even in an impossible test that leaves no code, turns the choice
  (showgetalleninvulspel: 41 -> 182). A dead use can also hide behind the switch or in a removed `default`.
- [generic] **An `inc [n]` after `mov [n+table],k`** is `table[n] = k; n++;`; `table[n++] = k` loads n, increments the copy and
  stores it. When the load of n stands in each branch and the rest is shared, the two statements are in both branches.
- [generic] **Constants loaded before earlier calls or after them:** a store written in both arms of the `if` before the calls,
  instead of once after it, keeps the arguments behind the calls (initmodule4, 5 -> 0 rows).
- [generic] **Two index parts added in the address (`[esi+eax+t]`) point to a flat table.** `t[groep][k][i]` adds them first;
  `t[k * 3 + i + groep * 15]` on a one-dimensional array gives the game's code and its extra induction variable
  (genereergetallen, 4 -> 0 rows).
- [generic] **A test that can never be true still leaves traces.** `if (n < 0) t[n] = n;` with an unsigned char n
  compiles to nothing, but the index before it becomes `mov ebx,edx; shl ebx,2; mov [ebx+t],eax` instead of
  `mov [edx*4+t],eax` (REKEN genereerminussomm3, 8 -> 0 rows). Suspect one when a lone `shl` replaces a scaled index; what the
  dead arm does matters (`= n` matches, `= 0` misses the copy).
- [generic] **`cmp r,1; jb; jbe; jmp` for a switch on 0 and 1 means a third case**, here an empty `case 2: break;`
  (showkaartjes). With two cases Watcom tests 0 and then 1.
- [generic] **Vary independent functions of a module in the same compile** and score each apart: one search of 150
  compiles solved three of module3.c's functions at once, two by the order of the locals alone.
- [generic] **One local reused for two jobs keeps the size right.** REKEN's handleform is 20 bytes short with a variable
  each for the old cursor place and the old field, and the right size with one `old`. When a near miss has the wrong
  length and every order of the locals gives the same best score, merge or split locals before more orders.
- [generic] **`push reg` of an int where ours has `movsx`:** the caller's prototype has an int (KEYISPRESSED in REKEN).
- [generic] **Pascal library calls clobber EBX and ECX.** A caller that spills a flag to the stack while EBX or ECX look free
  is calling a `__pascal` (upper-case, undecorated) function: declare it so before trying anything else (REKEN gfx.c: 4
  functions).
- [generic] **Search the locals' declaration order together with which fields go through a local.** REKEN's
  restorecenter_teken_frame: 41 rows as first written, 0 with `prev, img, cy, w, mouse, h, f` and only `cy` in a local
  (560 random picks of order and locals, 42 s, 6 compiles at a time).
- [generic] **Write `s[pos]`, not a pointer you walk next to `pos`.** The compiler makes the pointer itself (strength reduction),
  and a hand-written `p++; pos++` can give the same instructions with one basic block more. In stredit.c's scr_input2 that block
  mattered: with 52 or more blocks in front of it, `t = &string; push t` is no longer folded and comes out as `mov eax,imm;
  push eax` (6 bytes) instead of `push imm` (CONFIRMED: adding blocks keeps it, removing any one block in front restores the
  push; the originals never have the long form). [generic] An address constant that goes through a register for no reason = our
  function has too many blocks before it; `tempmap.py --all` numbers them.
- [generic] **A `while` with its test at the top and `jmp` back = `while (..) { ..; p++; }`; a jump to a test at the bottom =
  `for (; ..; n--)`** with the step in the header (stredit.c: uncheck_str; num_input2 and scr_input2 have the first form).
- [generic] **The last arm of a switch gets its shared code: an arm that returns goes last in the source.** num_input2's first
  switch ends in `case 0xd: case 0xc1: return 0;`; with a `break` arm last, all code after the switch moves.
- [generic] **One variable per live range.** A field index, a loop counter over the buttons and the return value each get their
  own variable (handle_fm, handle_screen_fm, handle_cl); sharing one changes `imul` operand order and registers. Enumerate the
  ways of sharing first, declaration order second.
- [generic] **A near pointer that becomes far through a second variable:** `far *g; g = near; f = g;` gives
  `mov eax,ds; mov [esp+4],eax` (handle_fm_slots).
- [generic] **`mov eax,i; add eax,base` instead of `mov eax,base; add eax,i`:** index through a copy that is written back,
  `j = pos; pos = j; p = s + j;`. For a base pointer that is a field: `(g = fm->fields, p = g, g = p)[n]` (handle_field_edit).
- [generic] **Stack slots in the wrong order, all else equal:** the order comes from an unstable sort, so any extra conflict can
  move it. Copy pairs (`e = v; v = e;`) inside the loop and named intermediates (`n2 = abs(r); i = n2 - 1;`) are the edits that
  worked (handle_fm); compare the map from variable to slot, not the number of rows.
- [generic] **0 rows is not a match:** a `je` to another place shows no row (alloc_cl: it jumped to a reload, the game past it).
  Compare the bytes.
- [generic] **A caller compiled without a prototype passes ints (LIKELY the cause here):** scr_input2 takes shorts, but fm2.c passes 32 bits, so form.h
  gives stredit.c and its callers different declarations.

## 6. A near miss is not a proof: `nmrefs.py`

A matching function proves the C means what the game's code does. A near miss does not: fndiff
prints every absolute address as `@`, so a wrong global or a wrong call can hide in a low row
count. `tools/wc/nmrefs.py rrr .work/src/RRR.OBJ [-v] [NAME=0xADDR ...]` reduces
both sides to the addresses they use (globals, strings, calls, jump targets). After a change, a new
address on one side is a behaviour difference: fix it or do not keep the change.

**Behaviour: `behave.py`.** nmrefs compares which addresses are used; `tools/wc/behave.py`
compares what the code does with them. It runs the game's function and ours under Unicorn from the same
inputs, with every callee stubbed, and compares the calls (callee, arguments per prototype, every byte
written outside the stack so far) and the return. Inputs are found coverage-guided (the callees' results
and the parameters mutated until the game's function's paths are reached; the last line gives the
instructions reached). Registers, stack garbage and parameter bits above their type differ between the
two sides, so an unset local or a truncating cast diverges.

```sh
behave.py --obj .work/src/SNDBUF.OBJ add_sound_fx src/lib/sndbuf.c   # our src/ against the game
behave.py .work/perm/add_sound_fx.7 .work/perm/add_sound_fx.7/output-815-1 ...   # grind candidates
```

Use it on every permuter candidate before judging it by eye: on 2026-12-21 it found add_sound_fx's
18-row output-815-1 faithful after a by-eye review had rejected it, and pointed each rejected candidate
at its exact divergence. Not covered: callees' writes through pointers, varargs beyond the fixed
arguments, float arguments. It needs the game addresses of the externals; those the names file lacks
are read off the game at the fixups of the functions that already MATCH (grind.toml `[behave] objects`).

The check is grind's (`grind/behave.py` in ../grind-machine; the tool here wraps it), and every grind job
runs it: a try that does not behave like the game is never kept, and the recount puts the verdict of each
candidate in the run's `behave.json` (a divergent one ranks after every faithful one in `rows.txt`).

## 7. Names, after the match, with their evidence

Names go in `data/rrr_names.txt` with an evidence level (CONFIRMED,
STRONGLY SUPPORTED, LIKELY, SPECULATIVE) and the reason. A function's name in `src/rrr.c` is the one
in the names file; `fn_XXXXX` stays until there is evidence for a better one. A match proves the
code, not the name.

On 2026-12-23 the last address-style and invented names were replaced: by the debug-info name where a
sibling title has one, else by a name for what the code does. `data/renames.txt`
lists old -> new; logs (QUEUE.md, src/nearmiss.txt, git) keep the old ones. `unusedNN` is a field at
offset 0xNN that nothing gives a meaning to. Renaming rules:

- [generic] Rename in the names file too: `objmatch.py` resolves externals by it, and the checks fail otherwise.
- [generic] WLINK ignores case, so a name can match everywhere and still break the link
  (`CD_DIRECTORY` against filepath.c's `cd_directory`: make ours `static`). Run the links after a rename.
- [generic] Watcom places uninitialised globals by a hash of the name (section on _BSS). A rename there can
  move data; it did not happen in this round.
- [generic] When two modules read one record, compare their views before naming: read.c, which fills the
  tracker's records, showed that player.c's "pitch" at +0x27 was the finetune.

**`#ifdef PORT`.** The port compiles `src/` too (`port/orig/`, `port/README.md`), 64-bit and with another compiler. Where a spelling only
works with Watcom (a stand-in, a mistake of the original that crashes, an open order of evaluation), the port's version goes in an
`#ifdef PORT`; the original's stays the other branch, untouched. `sizeof` instead of a number needs none, if the check stays at its count.

## 8. What is left

Every function and all data of the four programs match, and each links to the original file ([PLAN.md](PLAN.md), "Checks"). What the bytes leave open:

- Code that comes from the game itself in the links, because we have no source or library for it: RAD's Smacker, emu387 and cstrt386, and in RRR.EXE a few
  small pieces.
- Stand-ins: places where the C gives the right bytes but is unlikely to be what Davilex wrote (`do { } while (0);`, copies through a
  helper variable). `src/nearmiss.txt` and the comments in the source name them.
- Davilex's own file boundaries, where two neighbouring functions share nothing (open question 27).
- Names: RRR's own are ours or borrowed from the sibling titles; section 7 has the rules.

## 9. Other Watcom matching projects (read 2026-12-11)

Other projects match DOS games built with Watcom; their notes are worth reading before a near miss
is SKIPped. Read through a web fetch on 2026-12-11; items marked [summary] came from a model's
summary of the page's second half, not from the page text, so check them before relying on them.

- **Daggerfall** (github.com/brotchie/daggerfall-decomp, Watcom C32 10.0a, 100% matched):
  docs/natural_c.md, docs/progress.md. They found the same unstable Shell sort for registers and
  frame slots. Their last resort is a PATCHED compiler with `#pragma dagger reg/confwin/slots`
  pins ("a hint to the compiler, not a change to the C") - not open to us, since we compile with
  the real 10.5. They also note "`add eax,edx` versus OW's `add edx,eax` is register allocation and
  has no C-level fix" and changing a destination to `short` adds a conflict and reorders the sort.
  [summary] A tool (lift_all.py) flips "choice points" one at a time - commutative operand order:
  Watcom evaluates the left operand first when its tree has at least as many nodes as the right.
- **Theme Hospital** (github.com/matteo-pacini/theme-hospital-decomp, Watcom 10.5 C++,
  docs/MATCHING.md): evaluation order follows tree size (a struct field or a cast is a bigger
  tree), so a load "in the wrong order" may mean a field or a cast; commutative operand order sets
  the destination register; `if (x)` vs `x != 0` on a u16 changes allocation across the whole
  function; one register holding two values means one variable was reused; a `volatile` global
  turns `mov r,[g-2]; sar r,16` into `movsx r,word [g]`. Functions they could not match are
  assembly stand-ins, counted separately.
- **X-COM: Apocalypse** (github.com/ayrtondenner/ReverseApoc, 10.6, docs/matching.md) and **KKND**
  (github.com/Wyrelade/KKND-Decomp, COMPILER_ANALYSIS.md): 10.5 and 10.6 give identical code
  (both projects); register-candidate scalars ignore declaration order (use order, type and loop
  weight move them); KKND patched Open Watcom to stop jump threading.

- **"Layered Blind Rewriting"** (Werner Baumgarten, 2026, Zenodo DOI 10.5281/zenodo.24713348, v1.1;
  toolkit 10.5281/zenodo.24355304, MIT, not downloaded): 100% of a 32-bit C++ DOS game with
  Watcom 10.6 (-4r -oneatx -zp1 -s), and a v1.1 addendum on 10.5. Section 5 is the useful part:
  - an "Oracle" that forces ConfBefore, TempAllocBefore AND ScheduleIns to the target's order in the
    emulator - Rest 0 there proves the C is complete and only a tie is left (our regorder.py does
    the ConfBefore part only);
  - savings are loop-weighted (~1 per use at depth 0, ~20 at depth 1, ~400 at depth 2);
  - code-free savings raisers ("dose, then place"): `{ short u_ = x; x = u_; }` (+2 at depth 0) and
    a foreign value stored twice `i = r; i = r;` (+20), both removed before emission; lowering a
    savings without code is impossible, so lift the neighbours instead;
  - a SECOND register chooser, "LatePick": short-lived scratch registers come from a round-robin
    cursor in the load transformer, not from AssignConflicts, so savings and order do nothing to
    them; their lever is an extra cursor request merged away later (an if block duplicated into
    two identical branches, `p += size ^ size`);
  - "ghost variables": unused `volatile` locals change the symbol count N and so the Shell sort's
    gaps, with zero code - in their 10.6 C++ build.
  Tried here 2026-12-11 (all in module, 10.5 C): ghosts are INERT on follower_tick's tie (1-100
  `volatile int` at the top or after the declarations, and int/short/char/unsigned at every
  declaration position: all 7, 111 variants - scratch ft/b15.py, b16.py); live-range splits and
  duplicate stores of t/x/k/a/n at every statement gap: 7 or worse (135 variants, ft/b17.py);
  neutral picks (`vy += vy ^ vy`, `t += t ^ t`, ...) and duplicated identical branches in
  camera_ease_to: 3 or worse (52 variants, cam/b5.py). NOT tried yet: hooking LatePick in the
  10.5 emulator to see whether camera_ease_to's / bull_crash_tick's last rows are cursor picks.

Built from this (2026-12-11): `tools/wc/givereg.py SRC FUNC [--force K=REG]
[--try-all]` logs every GiveBestReg decision of FUNC (conflict, savings, each candidate register
with its CountRegMoves saves and TooGreedy result, the register given) and can force decision K to
another candidate, or try every alternative of every decision once. It is the paper's oracle for
the register CHOICE; regswap.py/regorder.py remain the oracle for the ORDER. The paper's second
chooser ("LatePick" = Open Watcom's LdStAlloc rover) is off under -3r (open question 38).
camera_ease_to: none of its 199 single forces goes below 3 rows - with the 3082 order changes,
this makes its 3 rows IR (the `?:` merge temp's coalescing), not allocation.
follower_tick: decision 40=edx + 41=esi gives 0 rows (CONFIRMED the C is complete; the 7 rows are
two register choices). Use `--force K=REG --try-all` to search a second force on top of a first.
`tools/wc/savdiag.py SRC FUNC [--pairs]` (the toolkit's savdiag, rewritten for
10.5): changes one conflict's savings by +-1/+-2 before the register sort and measures rows; with
--pairs it combines improving singles. A 0 names the conflicts whose use count differs from the
original. follower_tick: no single, but pure raises in pairs (t74 +1 and t57 +1) give 0.
`tools/wc/tempmap.py SRC FUNC [98 | t184 | name ...] [--all]` (2026-12-18) says what C is
behind such a conflict: it reads the code generator's instruction list at the register sort and prints the
instructions that write and read the conflict as C-like expressions (`t184 = (int)n`, then `t194 = (int)n << 4`),
with the block they are in (--all prints every block). Its labels and positions are savdiag's and the grind
oracle's. [generic] A temporary's savings is its own writes and reads in the instruction list (a CSE'd
conversion or load: 1 write + its readers), so a dose on the C variable (`{ short u_ = n; n = u_; }`) does not
reach the conversion `(int)n`, and an index scaled by a strength-reduced multiply (x48 = ((x<<2)-x)<<4) reads
its value a fixed number of times whatever the spelling (muis_crash_tick t184, bull_tick t425; src/nearmiss.txt).
`tools/wc/ordplan.py SRC FUNC WORKDIR [JOBS] [GOOD.txt]` goes one step further: a Python
copy of the unstable Shell sort (checked against the compiler's own order first) turns each list edit - one temp
fewer, one more conflict at raw place Q with savings S, savings +-d - into an order, and forces that order in the
real compiler. It names edits the source can make (add or remove a temp) instead of savings changes only.
follower_tick: one new low-savings conflict at raw place 6-7 plus one at 67-73 gives 0. [generic] A compiler
crash in a pool worker (SystemExit) hangs multiprocessing's Pool.map forever: catch it in the worker.
- **LEGO Island** (github.com/isledecomp/isle, MSVC 4.2, DLL at 100%; tool github.com/isledecomp/reprobit):
  calls hidden compiler state "entropy" (declaration order, paths, object order) and searches
  declaration-only "state carriers" before a function (`rbit discover grind`), each proven by a
  clean build and given a cost. Tried here: unused file-level declarations do not move wcc386
  10.5's register sort (follower_tick, 64 variants, all 7).

Tried here from these: `volatile` on bull_crash_tick's f24 guard changes no byte (it stays
`cmp [mem],0`). What worked instead was reading a sibling: see GOTCHAS "copy the sibling's
spelling of the same idiom".

## 10. Extra setup: the permuter and the sibling titles

The [README](../README.md#setup) has the normal setup. These two are only for new matching work.

```sh
# decomp-permuter, here or on the grind machine (grind.toml, section 4)
git clone https://github.com/simonlindholm/decomp-permuter .work/ext-permuter
git -C .work/ext-permuter checkout 860b6d95b5350c2677c89b0c195c7bf3bb6bad0b
.work/venv/bin/python -m pip install -e ../grind-machine/app

# other Davilex games with Watcom debug info (research/discoveries.md, "Sibling Davilex titles")
7z x -o.work/extra/stedentocht "Redcat Spannende Stedentocht.iso"   # topo.exe
7z x -o.work/extra/kleurboek "Redcat - Het Levende Kleurboek.iso"   # RKLEUR.EXE
7z x -o.work/extra/rcwoord RCWOORD.ISO                              # rww.exe (no debug info)
python3 tools/leparse.py .work/extra/kleurboek/RKLEUR.EXE .work/le/rkleur
python3 tools/leparse.py .work/extra/stedentocht/topo.exe .work/le/topo
```
