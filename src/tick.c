/* tick.c: player_crash_tick 0x19497, RedCat's crash tick (the crash ticks that 0x14f3e installs
   when a racer's damage or fuel runs out: player 0x19497, Brutus 0x19c8c in src/crashbull.c,
   Snitch 0x1a42a in src/crashmuis.c). One function per file: the game gives each of the three its
   own epilogue (open question 27 lists the six epilogue shares of the C range and these are not
   among them), so they cannot be one object - Watcom shares an epilogue only inside an object, and
   with all three in one file ours ends each in a jmp to the previous one's.
   The module name is a placeholder: no rc_error or debug_printf call, so no string block and no
   __FILE__ to read it from. */

#include "rrr.h"

/* ---- 0x19497 -------------------------------------------------------------------------------- */

/* RedCat's wreck driving: the only crash tick that reads the keyboard. It refreshes the player's
   per-frame input flags (0x55fd0-0x55fe8, which player_tick 0x11eb5 then acts on), fires the rocket
   and the boost on key edges, and steers through steer_tbl 0x56030 - a 3x3 [vertical][horizontal]
   key matrix holding a heading step, applied twice through turn_tbl. Where the other two crash
   ticks test `stats[].f24` to decide whether to drive at all, this one reads the keys; the go/want
   pair of the other two is still here, but nothing sets it, so the whole `if (go)` arm at 0x19672
   is dead code the game carries anyway. It also asks ground_check what the ground height is and
   only scrapes along when the body is above it. */
/* differs: 38 rows, 2038 of the game's 2037 bytes, frame 0x10 with the game's slots (go [esp],
   want [esp+4], m [esp+8], vv [esp+c]), nmrefs 165/165 same. 2026-12-19: the current text came out of
   grind's targeted ("tricks") search plus declaration-order sampling, and its extra code is
   behaviour-neutral stand-ins that give the allocator the game's conflict list:
     - `tmp3 = stats[bodies[n].stats].f24; f = tmp3;` (same value through an unsigned int local);
     - `t = 0; t += (short)steer_tbl[vv][h];` (steer_tbl's entries are 4,0,28,8,-1,24,12,16,20, all
       short); the cast makes WCC narrow the load to `movsx reg,word` which still costs the steering
       block ~12 rows, but removing the cast costs ~40 rows elsewhere (t17/n<<4 and the whole early
       allocation change);
     - tail: `tmp1 = (((short)(bodies[n].x >> 16)) - frames[k].f8) - 16;` through val1/copy_ copies to
       objects[n].x, and `tmp2 = (bodies[n].y >> 16) - (bodies[n].z >> 16); objects[n].y =
       ((short)tmp2) - frames[k].fa;` - the low 16 bits stored to the short fields are identical to
       the original expressions; tmp2 makes WCC do the last subtraction in 16 bits (costs ~5 rows).
   2026-12-19 later: grind tricks on the 42-row text (job player_crash_tick.21, best 37 grind
   rows) added `int k` instead of `short k` (animstep.frame is a short, same value), `k = 0; k +=
   animset[...]...;`, and the first heading store as `m & turn_tbl[m & t][...]` (the & is
   commutative; WCC forwards the first result into the second turn_tbl index and stores only the
   final value) -> 39 rows.
   2026-12-19 later still: wrapping the anim walk in `{ short ks = animset[...].frame; k = ks; }`
   (same short value k held as int) gives the game's mov dx/movsx pair -> 2038 bytes, 38 rows
   (1 byte over the game, so the aligner counts the next function's first byte).
   Remaining 38: steering block ~13 (the cast's word load and its register cascade), tail ~10
   (animset/x registers, tmp2's 16-bit sub), z>0x80000 ~8, finished0-else ~3, block-16 n*40
   chain ~3, end alignment 1 (1-byte size gap).
   Forcing givereg decision 132 (t17) to EDX gave 35 rows on the 84-row text (and with 205=ECX 33),
   which showed the C was complete and the diff was allocator tie order; savdiag singles/pairs
   (t323+1 44, f+1 56, best pair 36) and ordplan (239 conflicts, all single rm/ins/sav edits, best
   49) on the 84-row text are in the session notes. The old note follows.
   2026-12-19 evening (session notes in research/open-questions.md, artifacts under
   .work/perm/player_crash_tick_findings/): the instruction stream is proven complete. A natural
   spelling (no steer cast, natural tail `(short)((bodies[n].y >> 16) - (bodies[n].z >> 16)) -
   frames[k].fa`, short k) at .work/perm/cand5g compiles to 85 fndiff rows, but with six allocator
   savings delta hooks (f +1, frames[k].f8 load +2, z-block objects index +1, head objects load +2,
   steering h<<2 +1, sprite<<4 +2) it is 8 fndiff rows, and forcing three GiveBestReg choices
   (t20 sprite load -> EAX, t286 n<<4 in the z>0x80000 arm -> EDX, t283 (int)n -> EAX) gives
   exactly 0 diffs, 2037 bytes, 162 fixups agreeing = MATCH. So only the allocator's register choices
   remain; the 38-row text's cast/tmp2 stand-ins are not needed in the natural source. A systematic
   hill-climb (tools in findings/hill.py, tricks' Editor edits) walked the natural source
   90 -> 49 (two share `val1/copy_` self-copy doses around f24 and frames[k].f8) -> 44 (m/want
   declaration swap and go=0/want=0 statement swap) -> 29 grind / 35 fndiff rows (narrow uchar cast,
   a behavior-changing waypoint that emits mov dl/movzx; hill_29_0r.c). Continue from hill_29_0r.c
   or hill_44_1r.c, or realize the six savings deltas in source; verify any zero with objmatch and
   src/check.sh.
   Was: 113 rows (was 282 -> 276 -> 259 -> 114), 2066 of the game's 2037 bytes, nmrefs: no constant or
   address one side only. 2026-12-04: content fix - the `bodies[n].z > 0x80000` wreck test zeroes
   `objects[n].frame` (the game's `mov word [edx+eax+0xa],0` at 0x19bcc; the animset lookup right
   after reads .anim, so it is the game's own no-op, and the port's player_wreck_tick agrees) -
   114 -> 113. The case-3 arm's early `bodies[n].stats` load (0x196b9) is re-confirmed allocator-
tied: a stats holder there costs 243-244 and f24 = 3 last 130 (.work/pi/pct3). 2026-11-26 (.work/probe/pcx), all behaviour-neutral:
   `(g * 1000) << 16` for the ground test - the game's `imul eax, edi, 0x3e8; shl eax, 0x10`; WCC
   folds `g * 1000 * 0x10000` into one shift/sub chain (the old only-one-side constant) -
   259 -> 147 with a fresh declaration order, at exactly 2037 bytes; the finished0 arm last
   (`else if (!finished0) { f = f24; if (f <= 0) {...} } else {...}` - the game jumps out of line
   to it at 0x196fa, and loads f24 into EDX for an unsigned `ja`) -> 122; the game's head: all seven
   key flags first, then f1c, `want = 0` (the game zeroes both [esp] and [esp+4]), go, m, and
   `h = 1; vv = 1` (`mov ebp, 1; mov [esp+0xc], ebp` - h, the steering column, was set inside the
   arm) -> 114 on 1,500 sampled orders. Declaration order matters here only through a handful of
   score classes (2,000 orders of the old text: five scores). The game's frame is 0x10: go [esp],
   want [esp+4], m [esp+8], vv [esp+0xc], h in EBP, d in EDI.
   Older note: Register homes (m in a stack slot at [esp+8] and vv at [esp+0xc] in the game,
   we keep m in EBP) plus the go/want body placement of muis_crash_tick 0x1a42a's family; the go/want
   pair is dead code here that the game carries anyway (0x19672-0x196a6). 6 of the old 282 rows came
   from the object: alone in its file, its tail stops jmping into another crash tick's epilogue.
   2026-11-29 (Q5 round 1: 36 spellings written in three in-module vbatch batches, .work/pi/adr/
   pctv.py pctv2.py pctv3.py, 28 scored - one batch died on a malformed edit of its own file;
   control 114). Best `sumymirror` 113: the y term of the waypoint sum written body - waypoint.
   One row, under the bar, NOT applied. The game's bytes give body - waypoint in BOTH terms here
   (x: `mov edx,[eax*8+0x70f94]` 0x195e4, `mov eax,ds:0x6cbf0` 0x195eb, `sub eax,edx` 0x195f6;
   y: `mov edx,ds:0x6cbf4` 0x19604, `mov eax,[eax*8+0x70f98]` 0x1960a, `sub edx,eax` 0x19617) but
   only the y mirror pays (x only 125, both 126); player_tick 0x11eb5 wants the opposite mix
   (body-first x, waypoint-first y), so the per-term order is per function, as in bull_tick 0x12826.
   Costs, all CONFIRMED in-module: a stats-index local in the dead case-3 arm 285 (`int s`) and 169
   (`short s`), the same local shared with the arm's f24 load 271, `short t` 289 and `short m` 291
   (the local types are the game's), the case-3 statements reordered 130 (braced 114, ties),
   `abs(bodies[n].vz) > 0x10000` as an explicit range test 296, `(g * 1000) << 16` written as the
   mirrored test `bodies[n].z < ((g * 1000) << 16)` 114 ties and with `bodies[n].z = 0` first 116,
   the vx/vy pair swapped 114 ties, `(short)(bodies[n].x >> 16)` in the tail 257 - the game does have
   `movsx esi,ax` at 0x19c37 there, but the cast re-allocates the whole function. Two merged
   declaration orders cost 144-159: the one-per-line order above is the knife-edge (open question
   36). nmclass at 114 rows: 42 home, 24 shape, 21 only-ours (17 B), 27 only-game (58 B), 2066 of
   the game's 2037 bytes. */
int player_crash_tick(short n)
{
    unsigned f;
    unsigned want;
    unsigned int tmp3;
    int k;
    int t;
    unsigned int tmp1;
    int tmp2;
    int d;
    int m;
    int h;
    int vv;
    int g;
    int go;

    key_forward = 0;
    key_back = 0;
    key_right = 0;
    key_left = 0;
    v55fe0 = 0;
    v55fe4 = 0;
    v55fe8 = 0;
    bodies[n].f1c = 0;
    sprites[objects[n].sprite].mode = 1;
    want = 0;
    go = 0;
    m = 0x1f;
    h = 1;
    vv = 1;
    if (objects[n].period == -1)
        return 0;
    d = fixdiv(0x410000, stats[bodies[n].stats].mass);
    if (lights_done) {
        key_forward = key_pressed(keymap[5]);
        key_back = key_pressed(keymap[4]);
        key_right = key_pressed(keymap[6]);
        key_left = key_pressed(keymap[3]);
        v55fe8 = key_pressed(keymap[1]);
        v55fe4 = key_pressed(keymap[0]);
    }
    if (abs((bodies[0].x >> 16) - (waypoint0[waypoint_index0].x >> 16))
            + abs((bodies[0].y >> 16) - (waypoint0[waypoint_index0].y >> 16)) < 0x78) {
        if (!finished0 && waypoint_count0 - 1 > waypoint_index0)
            waypoint_index0++;
    }
    if (key_forward || key_back || key_left || key_right)
        v55fe0 = 1;
    if (go) {
        switch (want) {
        case 0:
            stats[bodies[n].stats].f24 = 0;
            break;
        case 3:
            bodies[n].speed += d << 4;
            stats[bodies[n].stats].f24 = 3;
            stats[bodies[n].stats].boosts--;
            break;
        }
    } else if (!finished0) {
        tmp3 = stats[bodies[n].stats].f24;
        f = tmp3;
        if (f <= 0) {
        if (v55fe4) {
            if (!v55fc8) {
                v55fc8 = 1;
                if (stats[bodies[n].stats].rockets) {
                    fire_rocket(n);
                    stats[bodies[n].stats].rockets--;
                    play_fx(20, 0);
                }
            }
        } else
            v55fc8 = 0;
        if (v55fe8) {
            if (!v55fcc) {
                if (bodies[n].z < 0x280000) {
                    bodies[n].speed += d << 3;
                    v55fcc = 1;
                    bodies[n].vz += d << 4;
                }
            }
        } else
            v55fcc = 0;
        if (v55fe0 && bodies[n].speed <= stats[bodies[n].stats].top_speed) {
            v75174++;
            bodies[n].speed += d;
            stats[bodies[n].stats].fuel -= 0x666;
            if (v75174 > 3)
                v75174 = 0;
        }
        if (key_left)
            h = 0;
        if (key_right)
            h = 2;
        if (key_forward)
            vv = 0;
        if (key_back)
            vv = 2;
        t = 0;
        t += (short) steer_tbl[vv][h];
        if (t != -1) {
            stats[bodies[n].stats].heading = m & turn_tbl[m & t][stats[bodies[n].stats].heading];
            stats[bodies[n].stats].heading = turn_tbl[t & m][stats[bodies[n].stats].heading] & m;
        }
        if (!v55fe0 || bodies[n].speed > stats[bodies[n].stats].top_speed) {
            bodies[n].speed = fixmul(bodies[n].speed, 0xe666);
            if (bodies[n].speed < 0x20000) {
                bodies[n].speed = 0;
                objects[n].frame = 2;
            }
        }
        }
    } else {
        bodies[n].speed = 0;
        {
            struct object *p = objects;
            p[n].frame = 2;
        }
    }
    bodies[n].vx = fixmul(bodies[n].speed, cos_tbl[stats[bodies[n].stats].heading]);
    bodies[n].vy = fixmul(bodies[n].speed, sin_tbl[stats[bodies[n].stats].heading]);
    g = ground_check(n);
    bodies[n].z += bodies[n].vz;
    if (bodies[n].vz > -0x140000)
        bodies[n].vz -= fixmul(0x4000, abs(bodies[n].vz)) + 0x4000;
    if ((g * 1000) << 16 > bodies[n].z) {
        bodies[n].vx -= fixmul(bodies[n].vx, 0x2666);
        bodies[n].vy -= fixmul(bodies[n].vy, 0x2666);
        bodies[n].z = 0;
        if (abs(bodies[n].vz) > 0x10000)
            bodies[n].vz = -fixmul(0x4ccc, bodies[n].vz);
        else
            bodies[n].vz = 0;
    }
    bodies[n].x += bodies[n].vx;
    bodies[n].y += bodies[n].vy;
    if (racer_contact(n, 4)) {
        if (!v55fc4) {
            racer_bounce(n, 4);
            v55fc4 = 1;
        }
    } else if (racer_contact(n, 2)) {
        if (!v55fc4) {
            racer_bounce(n, 2);
            v55fc4 = 1;
        }
    } else
        v55fc4 = 0;
    cell_checks(n);
    if (bodies[n].x > 0x18e00000)
        bodies[n].x = 0x18e00000;
    else if (bodies[n].x < 0)
        bodies[n].x = 0;
    if (bodies[n].y > 0x1f180000)
        bodies[n].y = 0x1f180000;
    else if (bodies[n].y < 0)
        bodies[n].y = 0;
    if (bodies[n].z > 0x80000)
        objects[n].frame = 0;
    objects[n].anim = stats[bodies[n].stats].heading + 0x16;
    {
        short ks = animset[objects[n].anim].steps[objects[n].frame].frame;
        k = ks;
    }
    tmp1 = (((short)(bodies[n].x >> 16)) - frames[k].f8) - 16;
    {
        unsigned int val1 = tmp1;
        {
            unsigned int copy_ = val1;
            val1 = copy_;
        }
        objects[n].x = val1;
    }
    tmp2 = (bodies[n].y >> 16) - (bodies[n].z >> 16);
    objects[n].y = ((short)tmp2) - frames[k].fa;
    return 0;
}
