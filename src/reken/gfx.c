/* gfx.c: C:\WORK\REKENM\PROG\gfx.c, 0x10dd8-0x110e1: drawing one step of an animation on the screen
   (teken = draw, wis = erase). The mouse cursor is taken off the screen first when it is on. */

#include "reken.h"

/* ---- 0x10dd8 -------------------------------------------------------------------------------- */

void teken_frame(int anim, int step, int x, int y)
{
    int f = xvga_anims[anim].steps[step].frame;
    int mouse = mouse_on;
    unsigned char *img;
    int w, h;

    if (mouse)
        SET_MOUSE_OFF();
    if (f < 0 || f > max_mem_image_ptr)
        fatal_exit("%s(%d) : illegal frame image.", "gfx.c", 38);
    img = xvga_mem_images[f].img;
    w = xvga_mem_images[f].w;
    h = xvga_mem_images[f].h;
    buffer_blt_char(xvga_screen, img, x, y, w, h);
    if (mouse)
        SET_MOUSE_ON();
}

/* ---- 0x10e5b -------------------------------------------------------------------------------- */

/* copies the rectangle back from the stored screen; one column more than w */
void restorebackground(int x, int y, int w, int h)
{
    unsigned char *dst = xvga_screen + y * scr_x_size + x;
    unsigned char *src = xvga_buffer_screen + y * scr_x_size + x;
    int i, j;

#ifdef PORT     /* module 4 asks for 467 rows from row 168 (its help): the original writes past the screen */
    if (y + h > scr_y_size)
        h = scr_y_size - y;
#endif
    for (i = 0; i < h; i++) {
        for (j = 0; j < w + 1; j++)
            *dst++ = *src++;
        dst += scr_x_size - (w + 1);
        src += scr_x_size - (w + 1);
    }
}

/* ---- 0x10eaa -------------------------------------------------------------------------------- */

/* puts the background back where the previous step was, then draws this one */
void restore_teken_frame(int anim, int step, int x, int y)
{
    int f = xvga_anims[anim].steps[step].frame;
    int mouse = mouse_on;
    int prev;
    unsigned char *img;
    int w, h;

    if (step == 0)
        prev = f;
    else
        prev = xvga_anims[anim].steps[step - 1].frame;
    if (mouse)
        SET_MOUSE_OFF();
    if (f < 0 || f > max_mem_image_ptr)
        fatal_exit("%s(%d) : illegal frame image.", "gfx.c", 79);
    img = xvga_mem_images[f].img;
    w = xvga_mem_images[f].w;
    h = xvga_mem_images[f].h;
    restorebackground(x, y, xvga_mem_images[prev].w, xvga_mem_images[prev].h);
    buffer_blt_char(xvga_screen, img, x, y, w, h);
    if (mouse)
        SET_MOUSE_ON();
}

/* ---- 0x10f78 -------------------------------------------------------------------------------- */

/* the same with x, y the image's centre. The order of the locals and the single `cy` are what gives
   the game's stack slots and registers; other orders differ in 7 rows or more. */
void restorecenter_teken_frame(int anim, int step, int x, int y)
{
    int prev;
    unsigned char *img;
    int cy;
    int w;
    int mouse;
    int h;
    int f;

    f = xvga_anims[anim].steps[step].frame;
    mouse = mouse_on;
    if (step == 0)
        prev = f;
    else
        prev = xvga_anims[anim].steps[step - 1].frame;
    if (mouse)
        SET_MOUSE_OFF();
    if (f < 0 || f > max_mem_image_ptr)
        fatal_exit("%s(%d) : illegal frame image.", "gfx.c", 104);
    img = xvga_mem_images[f].img;
    w = xvga_mem_images[f].w;
    h = xvga_mem_images[f].h;
    cy = xvga_mem_images[prev].cy;
    restorebackground(x + 1 - xvga_mem_images[prev].cx, y - cy, xvga_mem_images[prev].w, xvga_mem_images[prev].h);
    buffer_blt_char(xvga_screen, img, x + 1 - xvga_mem_images[f].cx, y - xvga_mem_images[f].cy, w, h);
    if (mouse)
        SET_MOUSE_ON();
}

/* ---- 0x11070 -------------------------------------------------------------------------------- */

void wis_frame(int anim, int step, int x, int y)
{
    int f = xvga_anims[anim].steps[step].frame;
    int mouse = mouse_on;
    int w, h;

    if (mouse)
        SET_MOUSE_OFF();
    if (f < 0 || f > max_mem_image_ptr)
        fatal_exit("%s(%d) : illegal frame image.", "gfx.c", 125);
    w = xvga_mem_images[f].w;
    h = xvga_mem_images[f].h;
    restorebackground(x, y, w, h);
    if (mouse)
        SET_MOUSE_ON();
}
