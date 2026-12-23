/* muis.c: muis_tick 0x130f8, Snitch driving normally. Split out of drive.c on 2026-11-27: as one
   object it ended by jmping into bull_tick's epilogue, and the game ends it with its own (0x138e1
   `xor eax,eax; add esp,0xc; pop x6; ret`) - 2030 of 2037 bytes becomes 2036 of 2037. Whether the
   three normal ticks really are three objects is open (their game epilogues differ anyway, so
   non-sharing alone proves nothing - see the note in src/bull.c). Module name is a placeholder: no
   fatal_exit or debugmsg call, so no string block. */

#include "rrr.h"

/* ---- 0x130f8 -------------------------------------------------------------------------------- */

/* Snitch driving normally. Roughly three fifths of this is muis_crash_tick 0x1a42a below - the
   waypoint/ai_unstick/get_obj_2_pos_direction block, the muis_drives-muis_may_act tick state, the action/want pair,
   the throttle/brake/turn handling and the z/friction tail - and the rest is what only the living
   have: the damage and fuel test at the head that sets crash4 and hands the racer over to the crash
   tick, the drive sound (play_fx 7 with the distance to RedCat as its volume), puffs whose kind is
   the current damage instead of a fixed 100, no racer-contact test at all, and an anim number picked
   by how fast the body is rising or falling (0x20/0x40 climbing, 0x60/0x80 falling) instead of a
   frame from the heading. The boost limit is 0x1a0000, not Snitch's wreck 0x170000.

   MATCH 2026-12-22 (0x130f8, 2037 bytes). What the text depends on (history: src/nearmiss.txt):
   - the waypoint test computes body - waypoint but reads the waypoint's y first (the game spills it
     to [esp] at 0x131f2): a comma expression sets `y`, then `body_y` with one copy. The copy emits
     nothing; it raises body_y's use count, so body_y gets EAX and `y` the stack slot.
   - the tail's y difference is the same lever: `ty` first, then z in the reused `y` with one copy,
     which gives y EDX and z EAX. A fresh local for z costs rows.
   - play_fx's x distance is its own local `dx` (EBX in the game).
   - the copy of `k`, `want = 3;` and the declaration order are allocator props too: 15, 81 and 2 or
     more rows without them. */
int muis_tick(short n)
{
    int m;
    int go;
    int y;
    int body_y;
    int copy;
    unsigned f;
    int d;
    short k;
    int h;
    unsigned want;

    bodies[n].order_bias = 0;
    xvga_sprites[xvga_objects[n].sprite].mode = 1;
    go = 0;
    m = 0x1f;
    if (xvga_objects[n].period == -1)
        return 0;
    if (stats[bodies[n].stats].damage < 0) {
        crash4 = 1;
        return 0;
    }
    if (stats[bodies[n].stats].fuel < 0) {
        crash4 = 1;
        return 0;
    }
    d = fixdiv(0x1e0000, stats[bodies[n].stats].mass);
    if (lights_done) {
        if (!finished4) {
            if (abs((bodies[4].x >> 16) - (waypoint4[waypoint_index4].x >> 16))
                    + abs((y = waypoint4[waypoint_index4].y >> 16, body_y = bodies[4].y >> 16, copy = body_y, body_y = copy) - y) < 0x28) {
                ai_waypoint_action(n, waypoint_index4);
                if (!finished4 && waypoint_count4 - 1 > waypoint_index4)
                    waypoint_index4++;
            }
            if (!ai_unstick(n)) {
                h = get_obj_2_pos_direction(4, waypoint4[waypoint_index4].x,
                                          waypoint4[waypoint_index4].y);
                if (h - stats[bodies[n].stats].heading && h != -1)
                    stats[bodies[n].stats].heading =
                        turn_tbl[h][stats[bodies[n].stats].heading];
            }
            if (!finished4)
                muis_drives = 1;
            else
                muis_drives = 0;
        }
    }
    if (muis_drives || muis_brakes)
        muis_no_limiter = 1;
    if (!finished4 && !wait4) {
        f = stats[bodies[n].stats].action;
        switch (f) {
        case 0:
            if (muis_may_act && stats[bodies[n].stats].boosts
                    && bodies[n].speed < 0x1a0000) {
                go = 1;
                want = 3;
            }
            break;
        case 3:
            if (!muis_may_act || bodies[n].speed < 0x1a0000) {
                go = 1;
                want = 0;
            }
            break;
        }
        if (go) {
            switch (want) {
            case 0:
                stats[bodies[n].stats].action = 0;
                break;
            case 3:
                bodies[n].speed += d << 4;
                want = 3;
                stats[bodies[n].stats].action = want;
                stats[bodies[n].stats].boosts--;
                break;
            }
        } else {
            f = stats[bodies[n].stats].action;
            if (f <= 0) {
                if (muis_drives) {
                    if (bodies[n].speed < stats[bodies[n].stats].top_speed) {
                        if (bodies[n].speed < 0x20000) {
                            int dx = abs((bodies[n].x >> 16) - (bodies[0].x >> 16));

                            play_fx(7, dx + abs((bodies[n].y >> 16) - (bodies[0].y >> 16)));
                        }
                        muis_puff_count++;
                        bodies[n].speed += d;
                        if (muis_puff_count > 3) {
                            spawn_puffs(1, 4, stats[bodies[n].stats].damage);
                            muis_puff_count = 0;
                        }
                    }
                    if (muis_brakes) {
                        if (bodies[n].speed > -0x40000)
                            bodies[n].speed -= d;
                    }
                }
                if (muis_turns_left)
                    stats[bodies[n].stats].heading =
                        (stats[bodies[n].stats].heading + 1) & m;
                if (muis_turns_right)
                    stats[bodies[n].stats].heading =
                        (stats[bodies[n].stats].heading + m) & m;
            }
        }
    } else if (wait4)
        ai_waypoint_action(n, waypoint_index4 - 1);
    if (!muis_no_limiter || bodies[n].speed > stats[bodies[n].stats].top_speed) {
        bodies[n].speed = fixmul(bodies[n].speed, 0xf851);
        if (bodies[n].speed < 0x3333)
            bodies[n].speed = 0;
    }
    if (!finished4) {
        bodies[n].vx = fixmul(bodies[n].speed, cos_tbl[stats[bodies[n].stats].heading]);
        bodies[n].vy = fixmul(bodies[n].speed, sin_tbl[stats[bodies[n].stats].heading]);
    } else {
        bodies[n].vx = 0;
        bodies[n].vy = 0;
    }
    bodies[n].z += bodies[n].vz;
    if (bodies[n].vz > -0x140000)
        bodies[n].vz -= fixmul(0x4000, abs(bodies[n].vz)) + 0x4000;
    if (bodies[n].z < 0) {
        bodies[n].vx -= fixmul(bodies[n].vx, 0x2666);
        bodies[n].vy -= fixmul(bodies[n].vy, 0x2666);
        bodies[n].z = 0;
        if (abs(bodies[n].vz) > 0x10000)
            bodies[n].vz = -fixmul(0x4ccc, bodies[n].vz);
        else
            bodies[n].vz = 0;
    }
    ground_check(n);
    bodies[n].x += bodies[n].vx;
    bodies[n].y += bodies[n].vy;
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
            h = 0x40;
        else
            h = 0x20;
    } else if (bodies[n].vz < -0x50000) {
        if (bodies[n].vz < -0x70000)
            h = 0x80;
        else
            h = 0x60;
    } else
        h = 0;
    xvga_objects[n].frame = stats[bodies[n].stats].heading + h;
    k = xvga_anims[xvga_objects[n].anim].steps[xvga_objects[n].frame].frame;
    { short copy = k; k = copy; }
    xvga_objects[n].x = (short)(bodies[n].x >> 16) - xvga_mem_images[k].cx - 16;
    {
        int ty = bodies[n].y >> 16, copy;
        xvga_objects[n].y = (short)(ty - (y = bodies[n].z >> 16, copy = y, y = copy)) - xvga_mem_images[k].cy;
    }
    return 0;
}

