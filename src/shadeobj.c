/* shadeobj.c: 0x167aa-0x16944, one function. CONFIRMED boundary: its __FILE__ string 'shadeobj.c'
   starts a fresh string block at 0x51750 (one padding byte, 0x5174f, after raceanim.c's last
   string), 'illegal shade object : %d following :%d' follows it with no gap, and the callbacks'
   'illegal object : %d ' starts a new block at 0x51784 (padding byte 0x51783) - so the module ends
   with follower_tick. That is also why the game gives follower_tick its own pop/ret at 0x1693a
   while smoke_tick (0x16e46) jumps into dropped2_tick's epilogue at 0x17b5b: one object shares an
   epilogue, two do not. The callbacks are in src/shadeobj2.c. */

#include "rrr.h"

/* ---- 0x167aa -------------------------------------------------------------------------------- */

/* MATCH (2026-12-13). The head is `t = n << 4;` before the call: a dead store (t is the call's
   result one line on), but CSE (cse.c ProcessExpr, RESULT_DIES) has already moved its `shl` into a
   temp that the later objects[n] index reuses, so n << 4 is computed before the call (`cwde;
   mov esi,eax; dec eax; shl esi,4`). With that head the plain spelling is the game's: the
   `<= 0 ||` damage/fuel test and objects[n].x in one expression, no holder locals (the permuter's
   `x` holder and the negated-and test were the 7-row register tie). Record in src/nearmiss.txt. */
int follower_tick(short n)
{
    short k;
    int t;
    struct animset *a;

    t = n << 4;
#line 16 "shadeobj.c"
    t = check_object_nr(n - 1, "shadeobj.c", __LINE__);
    xvga_sprites[xvga_objects[n].sprite].mode = 6;
    if (xvga_objects[n].period == -1)
        return 0;
    if (t < 0 || t > 5)
        fatal_exit("illegal shade object : %d following :%d", (int)n, t);
    bodies[n].x = bodies[t].x;
    bodies[n].y = bodies[t].y;
    bodies[n].z = 0;
    bodies[n].order_bias = -100000;
    xvga_objects[n].anim = 4;
    if (stats[bodies[t].stats].damage <= 0 || stats[bodies[t].stats].fuel <= 0)
        xvga_objects[n].frame = 32;
    else
        xvga_objects[n].frame = stats[bodies[t].stats].heading & 31;
    a = &xvga_anims[xvga_objects[n].anim];
    k = a->steps[xvga_objects[n].frame].frame;
    xvga_objects[n].x = (bodies[n].x >> 16) - xvga_mem_images[k].cx - 16;
    xvga_objects[n].y = (bodies[n].y >> 16) - (bodies[n].z >> 16) - xvga_mem_images[k].cy;
    return 0;
}
