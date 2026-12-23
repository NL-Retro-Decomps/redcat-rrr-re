/* drive.c: player_tick 0x11eb5, RedCat driving. It used to hold bull_tick 0x12826 and muis_tick
   0x130f8 too; since 2026-11-27 those are src/bull.c and src/muis.c (their notes say why and what is
   not proven). Placeholder module name, same reasoning as tick.c. */

#include "rrr.h"

/* ---- 0x11eb5 -------------------------------------------------------------------------------- */

/* RedCat driving: the only tick that reads the keyboard, so it is player_crash_tick 0x19497 below
   with the AI blocks swapped for input. It refreshes the six per-frame key flags, advances
   waypoint_index0 when the body nears its waypoint, then on key edges fires the rocket
   (fire_rocket 0x185d4, one per key press) and the boost (+speed and +vz, one boost item), drives
   while any steering key is held, and steers through steer_tbl 0x56030 applied twice through
   turn_tbl. Its puff counter is keymap[2] 0x71454, the keymap slot no keyboard action reads.
   Unlike the other ticks it asks ground_check for the ground height and only scrapes along when the
   body is under it, its landing sound is play_fx(21, ...) when the bounce is hard, and hitting a
   racer plays play_fx(13, ...) plus - when rand() % 100 is NOT under the limit, nine times in ten
   against racer 4, four in five against racer 2 - play_fx(4, 0). Its go/want pair is dead code like
   the crash tick's, and the game shares one tail between the two bounce tests: racer 2's arm
   compares rand() % 100 with 20 at 0x12696 and jmps into racer 4's `jl` at 0x12628, past the call.

   MATCH 2026-12-22 (0x11eb5, 2417 bytes). What the text depends on (history: src/nearmiss.txt):
   - `want = 0;` first: the game keeps that zero in EBP and stores it to the key globals.
   - `hz` is its own local, not the steer `h` (two homes in the game).
   - the frame lookup goes through `set` and `steps`, read in the game's order (anim, animset, frame):
     with `animset[an].steps[...]` written directly, anim and frame swap ESI and EDI.
   - the y difference is held in `dy` with one copy inside the expression. The copy emits nothing; it
     raises the difference's use count, which gives y EBX and z EAX. A holder for z alone loads z
     first (the game loads y first), and `dy` as its own statement costs 60 rows.
   - `impact` and the copy of `bounce` are the same kind of allocator prop: 86 and 10 rows without them. */
int player_tick(short n)
{
    int hz;
    short k;
    unsigned f;
    unsigned want;
    int t, vv, m, d, go, h, g, impact;

    want = 0;
    key_forward = 0;
    key_back = 0;
    key_right = 0;
    key_left = 0;
    player_drives = 0;
    rocket_key = 0;
    bodies[n].order_bias = 0;
    boost_key = 0;
    xvga_sprites[xvga_objects[n].sprite].mode = 1;
    m = 0x1f;
    h = 1;
    vv = 1;
    go = 0;
    if (xvga_objects[n].period == -1)
        return 0;
    if (stats[bodies[n].stats].damage < 0) {
        crash0 = 1;
        return 0;
    }
    if (stats[bodies[n].stats].fuel < 0) {
        crash0 = 1;
        return 0;
    }
    d = fixdiv(0x1e0000, stats[bodies[n].stats].mass);
    if (lights_done) {
        key_forward = KEYISPRESSED(keymap[5]);
        key_back = KEYISPRESSED(keymap[4]);
        key_right = KEYISPRESSED(keymap[6]);
        key_left = KEYISPRESSED(keymap[3]);
        boost_key = KEYISPRESSED(keymap[1]);
        rocket_key = KEYISPRESSED(keymap[0]);
    }
    if (key_forward || key_back || key_left || key_right)
        player_drives = 1;
    if (abs((bodies[0].x >> 16) - (waypoint0[waypoint_index0].x >> 16))
            + abs((bodies[0].y >> 16) - (waypoint0[waypoint_index0].y >> 16)) < 0x78) {
        if (!finished0 && waypoint_count0 - 1 > waypoint_index0)
            waypoint_index0++;
    }
    if (go) {
        switch (want) {
        case 0:
            stats[bodies[n].stats].action = 0;
            break;
        case 3:
            bodies[n].speed += d << 4;
            stats[bodies[n].stats].action = want;
            stats[bodies[n].stats].boosts--;
            break;
        }
    } else if (!finished0) {
        f = stats[bodies[n].stats].action;
        if (f <= 0) {
            if (rocket_key) {
                if (!rocket_fired) {
                    rocket_fired = 1;
                    if (stats[bodies[n].stats].rockets) {
                        fire_rocket(n);
                        stats[bodies[n].stats].rockets--;
                        play_fx(20, 0);
                    }
                }
            } else
                rocket_fired = 0;
            if (boost_key) {
                if (!boost_used) {
                    if (bodies[n].z < 0x280000) {
                        boost_used = 1;
                        if (stats[bodies[n].stats].boosts) {
                            bodies[n].speed += d << 4;
                            bodies[n].vz += d << 6;
                            play_fx(16, 0);
                            stats[bodies[n].stats].boosts--;
                        }
                    }
                }
            } else
                boost_used = 0;
            if (player_drives) {
                if (bodies[n].speed <= stats[bodies[n].stats].top_speed) {
                    if (bodies[n].speed < 0x3333)
                        play_fx(15, 0);
                    bodies[n].speed += d;
                    keymap[2]++;
                    stats[bodies[n].stats].fuel -= 0x666;
                    if (keymap[2] > 3) {
                        spawn_puffs(1, 0, stats[bodies[n].stats].damage);
                        keymap[2] = 0;
                    }
                } else if (bodies[n].speed > stats[bodies[n].stats].top_speed + 0x40000)
                    spawn_trail(1, 0);
            }
            if (key_left)
                h = 0;
            if (key_right)
                h = 2;
            if (key_forward)
                vv = 0;
            if (key_back)
                vv = 2;
            t = steer_tbl[vv][h];
            if (t != -1) {
                h = stats[bodies[n].stats].heading;
                /* the mask as its own statement, both turns: 48 -> 34 (decomp-permuter, in place) */
                h = turn_tbl[t & m][h];
                h = h & m;
                stats[bodies[n].stats].heading = h;
                h = turn_tbl[t & m][h];
                h = h & m;
                stats[bodies[n].stats].heading = h;
            }
            if (!player_drives || bodies[n].speed > stats[bodies[n].stats].top_speed) {
                bodies[n].speed = fixmul(bodies[n].speed, 0xf851);
                if (bodies[n].speed < 0x3333)
                    bodies[n].speed = 0;
            }
        }
    }
    if (!finished0) {
        bodies[n].vx = fixmul(bodies[n].speed, cos_tbl[stats[bodies[n].stats].heading]);
        bodies[n].vy = fixmul(bodies[n].speed, sin_tbl[stats[bodies[n].stats].heading]);
    } else {
        bodies[n].vx = 0;
        bodies[n].vy = 0;
    }
    g = ground_check(n);
    bodies[n].z += bodies[n].vz;
    if (bodies[n].vz > -0x140000) {
        int bounce = fixmul(0x4000, abs(bodies[n].vz)) + 0x4000;
        { int copy = bounce; bounce = copy; }
        bodies[n].vz -= bounce;
    }
    if ((g * 1000) << 16 > bodies[n].z) {
        bodies[n].vx -= fixmul(bodies[n].vx, 0x2666);
        bodies[n].vy -= fixmul(bodies[n].vy, 0x2666);
        bodies[n].z = 0;
        if (abs(bodies[n].vz) > 0x10000) {
            bodies[n].vz = -fixmul(0x4ccc, bodies[n].vz);
            if (abs(bodies[n].vz) > 0x20000)
                play_fx(21, (short)(abs(bodies[n].vz) >> 16) * 10);
        } else
            bodies[n].vz = 0;
    }
    bodies[n].x += bodies[n].vx;
    bodies[n].y += bodies[n].vy;
    if (racer_contact(n, 4)) {
        if (!player_bounced) {
            racer_bounce(n, 4);
            play_fx(13, (short)(abs(bodies[n].speed) >> 16) * 10);
            if (rand() % 100 >= 10)
                play_fx(4, 0);
            player_bounced = 1;
        }
    } else if (racer_contact(n, 2)) {
        if (!player_bounced) {
            racer_bounce(n, 2);
            play_fx(13, (short)(impact = abs(bodies[n].speed) >> 16) * 10);
            if (rand() % 100 >= 20)
                play_fx(4, 0);
            player_bounced = 1;
        }
    } else
        player_bounced = 0;
    cell_checks(n);
    if (bodies[n].x > 0x18e00000)
        bodies[n].x = 0x18e00000;
    else if (bodies[n].x < 0)
        bodies[n].x = 0;
    if (bodies[n].y > 0x1f180000)
        bodies[n].y = 0x1f180000;
    else if (bodies[n].y < 0)
        bodies[n].y = 0;
    if (bodies[n].vz > 0x30000) {
        if (bodies[n].vz > 0x40000)
            hz = 0x40;
        else
            hz = 0x20;
    } else if (bodies[n].vz < -0x50000) {
        if (bodies[n].vz < -0x70000)
            hz = 0x80;
        else
            hz = 0x60;
    } else
        hz = 0;
    xvga_objects[n].frame = stats[bodies[n].stats].heading + hz;
    {
        int an = xvga_objects[n].anim;
        struct animset *set = xvga_anims;
        int fr = xvga_objects[n].frame;
        struct animstep *steps = set[an].steps;
        k = steps[fr].frame;
    }
    xvga_objects[n].x = (short)(bodies[n].x >> 16) - xvga_mem_images[k].cx - 16;
    {
        int dy, copy;
        xvga_objects[n].y = (short)(dy = (bodies[n].y >> 16) - (bodies[n].z >> 16), copy = dy, dy = copy)
                       - xvga_mem_images[k].cy;
    }
    return 0;
}

