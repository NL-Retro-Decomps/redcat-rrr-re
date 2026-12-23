/* objects.c (our name; the original's is not known): 0x1467c-0x148da, between racer.c and init.c.
   Split from rrr.c, whose other functions (0x138ed-0x14049) are on the far side of racer.c: one
   object's code is one run, so the two cannot be one module. */

#include "rrr.h"

/* ---- 0x1467c -------------------------------------------------------------------------------- */

int ai_unstick(int racer)
{
    if (bodies[racer].vx == 0 && bodies[racer].vy == 0) {
        if (racer == 2) {
            stuck2++;
            if (stuck2 > 20) {
                stats[bodies[racer].stats].heading = (rand() % 40 + stats[bodies[racer].stats].heading + 8) & 31;
                stuck2 = 0;
                return 1;
            }
        } else if (racer == 4) {
            stuck4++;
            if (stuck4 > 20) {
                stats[bodies[racer].stats].heading = (rand() % 40 + stats[bodies[racer].stats].heading + 8) & 31;
                stuck4 = 0;
                return 1;
            }
        }
    }
    return 0;
}

/* ---- 0x1475f -------------------------------------------------------------------------------- */

void center_camera(int racer)
{
    scroll_x = (short)(bodies[racer].x >> 16) - view_tiles_w * 32 / 2;
    if (scroll_x < 0)
        scroll_x = 0;
    if ((map_x_size - (view_tiles_w + 1)) * 32 < scroll_x)
        scroll_x = (map_x_size - (view_tiles_w + 1)) * 32;
    scroll_y = (short)(bodies[racer].y >> 16) - view_tiles_h * 40 / 2;
    if (scroll_y < 0)
        scroll_y = 0;
    if ((map_y_size - (view_tiles_h + 1)) * 40 < scroll_y)
        scroll_y = (map_y_size - (view_tiles_h + 1)) * 40;
    tile_x = scroll_x / 32;
    tile_y = scroll_y / 40;
}

/* ---- 0x14861 -------------------------------------------------------------------------------- */

void clear_objects(void)
{
    int i;
    for (i = 0; i < max_object_ptr; i++) {
        bodies[i].order_bias = 0;
        xvga_objects[i].period = -1;
        xvga_objects[i].sprite = i;
        xvga_sprites[i].x = xvga_sprites[i].y = 4000;
        xvga_objects[i].anim = 0;
        xvga_objects[i].frame = 0;
    }
}
