/* src/lib/mouse.c - WINLIB mouse.c (REKEN's debug info names it C:\PROTMOD\WINLIB\mgl2\fg2\mouse.c).
   The seven winlib rows of RRR.EXE's 0x2935f-0x29c82 (reverse-engineering/analysis/rrr_libmap.tsv),
   in address order: rev_blt_char_ 0x2935f, xvga_check_mouse_buttons_ 0x29388, g_bk_mouse_get_
   0x294a6, g_bk_mouse_set_ 0x2952b, SET_MOUSE_ON 0x29854, SET_MOUSE_OFF 0x29881, handle_mouse_
   0x29bb9.
   2026-12-05: the rest of the module is Kleurboek's RKLEUR.EXE mouse.c, function for function in
   the same order and (where rrr_libmap.tsv could compare them, 24 bytes and up) byte for byte
   (research/discoveries.md "Sibling Davilex titles"). RKLEUR's debug info names the gaps too:
   set_mouse_anim_status_/get_mouse_anim_status_/set_mouse_hotspot_ (the 24 bytes at 0x2948e),
   TMP_SET_MOUSE_OFF/TMP_SET_MOUSE_ON (0x29824, 0x2983c), SET_MOUSE_ANIM_CTRL, SET_MOUSE_PRESS_1_ANIM,
   SET_MOUSE_DELAY, SET_MOUSE_PRESS_2_ANIM (0x299bc-0x29a02), check_mouse_installed_ 0x29a02 and
   EXIT_MOUSE_SYSTEM 0x29b84 (a lone `ret`). All of them are below, so the module is complete; only
   handle_mouse_ is REKEN's version rather than RKLEUR's.

   The module's data is defined here. The places of the declarations matter: they give _BSS the game's order in both
   games (MATCHING.md, "_BSS order goes per block").

   CONFIRMED: the names of the globals, from REKEN's identical code. REKEN's handle_mouse_ 0x1fd91
   has the same bytes as RRR's 0x29bb9 apart from fixups, and each of its fixups lands on a REKEN
   global wdbg.py names, so the RRR address in the same slot is that global:
     0x6040c  _mouse_anim_set   (REKEN 0x46f3c; the gate every function here tests)
     0x6040e  _xvga_mx          (REKEN 0x66c80)    0x60412  _xvga_my  (REKEN 0x66c7c)
     0x60418  _hotspotx         (REKEN 0x46f40)    0x6041c  _hotspoty (REKEN 0x46f44)
     0x60432  _init_mouse_ok    (REKEN 0x46f56, the "can't handle uninitialised mouse" test)
     0x80cd0  _rcs_mouse        (REKEN 0x66c58; +4/+6 the drawn cursor's x/y, +0xc on)
   and from the other functions: 0x60416 _xvga_old_mouse (SET_MOUSE_ON, REKEN 0x46f3e), 0x60424/
   0x60428 _button1/_button2 (xvga_check_mouse_buttons_, REKEN 0x46f4c/0x46f50), 0x80cf4
   _mouse_bk_buffer (REKEN 0x66c54), 0x80cf8 _mouse_on (REKEN 0x66c84), 0x80cfc/0x80cfe/0x80d00/
   0x80d02 _old_ms_image_ysize/_ms_image_xsize/_ms_image_ysize/_old_ms_image_xsize (REKEN 0x66c88-
   0x66c8e, same order). RRR keeps _xvga_mx/_xvga_my in _DATA right after _mouse_anim_set, where
   REKEN has them in _BSS, and has 4 more bytes before _init_mouse_ok: a different version of the
   module. The game's _DATA holds hotspotx = hotspoty = 10 (0x60418, 0x6041c).
   CONFIRMED: _xvga_mx is the column. handle_mouse_ passes &_xvga_mx as the first argument of
   xvga_get_mouse_pos_ (0x29bf5), which hands it to Fastgraph MOUSEPOS.ASM 0x33d82 as its first
   pointer, and MOUSEPOS stores INT 33h function 3's CX - the column - through that pointer
   (0x33d91-0x33dee); xvga_get_mouse_pos_ clamps it against scr_x_size (0x29405). So handle_mouse_
   calls handle_buttons_ with (x + hotspotx, y + hotspoty), while handle_buttons_ compares its first
   parameter with the record fields SET_BUTTON draws as rows (src/lib/rcbutton.c): one of the two
   transposes. Whether a click on a button in the game misses is not tested (open-questions.md). */

#include <stdlib.h>
#ifdef INTRO               /* INTRO.EXE has REKEN.EXE's version, with another order in _BSS: one header more, */
#include <string.h>        /* and xvga_mx and xvga_my further down (which header is SPECULATIVE) */
#endif

extern void fatal_exit(char *fmt, ...);                         /* 0x1be78, rctools.c */
extern void blt_char(void *dst, void *img, int x, int y, int w, int h);  /* 0x2425d, rcascii.c */
extern int  get_clipping_toggle(void);                        /* 0x23ff9, rcascii.c */
extern void debugmsg(const char *fmt, ...);                   /* 0x1f063, rctools.c */
extern int __cdecl fg_mousepos(int *x, int *y, int *buttons); /* 0x33d82, MOUSEPOS.ASM */
int   mouse_on;                             /* 0x80cf8 */
extern int __cdecl fg_mouseini(void);                         /* 0x33e09, MOUSEINI.ASM */
extern void __cdecl fg_mouselim(int minx, int maxx, int miny, int maxy);  /* 0x34c01, MOUSELIM.ASM */
extern void __cdecl fg_mousemov(int x, int y);                /* 0x34c8f, MOUSEMOV.ASM */
extern short handle_buttons(short y, short x);                /* 0x2e614, src/lib/rcbutton.c */
#ifdef RRRMENU
extern int   handle_fm_slots(short x, short y);               /* 0x21470, src/lib/form/fm2.c */
#endif
void g_bk_mouse_get(int x, int y);
void g_bk_mouse_set(short x, short y);
void g_fg_mouse_set(short x, short y);
void set_bk_mouse(void);
void get_bk_mouse(void);
extern int __cdecl fg_mousebut(int n, int *count, int *x, int *y); /* 0x33cdd, MOUSEBUT.ASM */

typedef struct {
    int   unused00;
    short x;          /* +0x04 */
    short y;          /* +0x06 */
    short unused08, unused0a;   /* +0x08 INIT_MOUSE_SYSTEM clears both */
    short on;         /* +0x0c */
    short shown;      /* +0x0e */
    short ctrl;       /* +0x10 SET_MOUSE_ANIM_CTRL */
    short delay;      /* +0x12 SET_MOUSE_DELAY */
    short mode;       /* +0x14 which of the three animations g_fg_mouse_set shows */
    short unused16;
    short anim, frame;    /* +0x18 SET_MOUSE_ANIM */
    short anim1, frame1;  /* +0x1c SET_MOUSE_PRESS_1_ANIM */
    short anim2, frame2;  /* +0x20 SET_MOUSE_PRESS_2_ANIM */
} rcs_mouse_s;        /* 0x24 bytes: mouse_bk_buffer follows at 0x80cf4 */

typedef struct { short mode; short image; } animstep;            /* rcobj.c's */
typedef struct { short count; short used; animstep *steps; } animset;
typedef struct { void *img; short w, h; short cx, cy; } memimage;   /* rcimgret.c's */
extern animset  *xvga_anims;          /* 0x804bc, rcobj.c */
extern short     max_anim_ptr;        /* 0x600ca, rcobj.c */
extern memimage *xvga_mem_images;     /* 0x600d0, rcimgret.c */
extern short     max_mem_image_ptr;   /* 0x600d4, rcimgret.c */

extern short scr_x_size, scr_y_size;            /* 0x7f95e, 0x7f962 */
static rcs_mouse_s rcs_mouse;               /* 0x80cd0 */
#if defined(REKEN) && !defined(INTRO)
int   xvga_mx, xvga_my;
#endif
#ifndef REKEN
static char *mouse_bk_buffer;               /* 0x80cf4 */
#endif
extern char *xvga_screen;                    /* 0x7f954 */
extern int   mouse_keys[];                    /* 0x804c0 */
/* REKEN.EXE has an older version: no clipping toggle, a fixed 12000 bytes for the background, ms_set as a flag
   and not a count, and other line numbers. */
#ifdef REKEN
#define LINE(rrr, reken) reken
#else
#define LINE(rrr, reken) rrr
#endif

static short mouse_anim_set = 0;            /* 0x6040c */
#ifndef REKEN
int   xvga_mx = 0, xvga_my = 0;             /* 0x6040e, 0x60412 */
#endif
static short old_ms_image_ysize;            /* 0x80cfc */
static short ms_image_xsize;                /* 0x80cfe */
static short ms_image_ysize;                /* 0x80d00 */
static short old_ms_image_xsize;            /* 0x80d02 */
static short xvga_old_mouse = 0;            /* 0x60416 */
static int   hotspotx = 10;                 /* 0x60418 */
static int   hotspoty = 10;                 /* 0x6041c */
static int   mouse_anim_allowedp = LINE(0, 1);  /* 0x60420 */
static int   button1 = 0;                   /* 0x60424 */
static int   button2 = 0;                   /* 0x60428 */
#ifndef REKEN
static int   mouse_alloc_buffer_size = 20000;   /* 0x6042c */
#endif
#ifdef INTRO
int   xvga_mx, xvga_my;
#endif
static short ms_set = 0;                    /* 0x60430 */
static int   init_mouse_ok = 0;             /* 0x60432 */

/* 0x2935f. A w x h block from src to a packed dst; gap is what src skips after each row. */
void rev_blt_char(char *src, char *dst, int w, int h, int gap)
{
    int y, x;

    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++)
            *dst++ = *src++;
        src += gap;
    }
}

/* 0x29388. Bit 0: left button, bit 1: right button. */
void xvga_check_mouse_buttons(int *buttons, int *x, int *y)
{
    fg_mousebut(1, &button1, x, y);
    fg_mousebut(2, &button2, x, y);
    *buttons = 0;
    if (button1)
        *buttons = 1;
    if (button2)
        *buttons += 2;
}

/* 0x293d6. The mouse position, kept so the whole cursor stays on the screen unless clipping is on. */
void xvga_get_mouse_pos(int *x, int *y)
{
    int buttons;

    fg_mousepos(x, y, &buttons);
#ifndef REKEN
    if (!get_clipping_toggle())
#endif
    {
        if (*x + ms_image_xsize > scr_x_size)
            *x = scr_x_size - ms_image_xsize;
        if (*y + ms_image_ysize > scr_y_size)
            *y = scr_y_size - ms_image_ysize;
    }
}

/* 0x29437. Line 121 is the game's. */
void set_mouse_anim_frame(int frame)
{
    if (frame < 0 || frame >= xvga_anims[rcs_mouse.anim].count)
        fatal_exit(" %s(%d) : illegal frame nr for mouse %d (max %d), current animation %d\n", "mouse.c", LINE(121, 116),
                 frame, xvga_anims[rcs_mouse.anim].count, rcs_mouse.anim);
    rcs_mouse.frame = frame;
}

#ifdef REKEN
static char *mouse_bk_buffer;               /* 0x80cf4 */
#endif
/* 0x2948e, 0x29494, 0x2949a. */
void set_mouse_anim_status(int on)
{
    mouse_anim_allowedp = on;
}

int get_mouse_anim_status(void)
{
    return mouse_anim_allowedp;
}

void set_mouse_hotspot(int x, int y)
{
    hotspotx = x;
    hotspoty = y;
}

/* 0x294a6. Saves the screen under the cursor into mouse_bk_buffer. */
void g_bk_mouse_get(int x, int y)
{
    if (mouse_anim_set) {
        if (x > scr_x_size - old_ms_image_xsize)
            x = scr_x_size - old_ms_image_xsize;
        if (x < 0)
            x = 0;
        if (y > LINE(scr_y_size, scr_x_size) - old_ms_image_ysize)
            y = LINE(scr_y_size, scr_x_size) - old_ms_image_ysize;
        if (y < 0)
            y = 0;
        rev_blt_char(xvga_screen + y * scr_x_size + x, mouse_bk_buffer, old_ms_image_xsize,
                     old_ms_image_ysize, scr_x_size - old_ms_image_xsize);
    }
}

/* 0x2952b. Puts the saved background back. */
void g_bk_mouse_set(short x, short y)
{
    if (mouse_anim_set) {
        if (x > scr_x_size - old_ms_image_xsize)
            x = scr_x_size - old_ms_image_xsize;
        if (x < 0)
            x = 0;
        if (y > LINE(scr_y_size, scr_x_size) - old_ms_image_ysize)
            y = LINE(scr_y_size, scr_x_size) - old_ms_image_ysize;
        if (y < 0)
            y = 0;
        blt_char(xvga_screen, mouse_bk_buffer, x, y, old_ms_image_xsize, old_ms_image_ysize);
    }
}

/* 0x295bb. Draw the cursor at (x, y): the current frame of the animation the mode picks (normal,
   button 1, button 2), stepped when animation is allowed, kept on the screen unless clipping is on,
   with the background saved first. */
/* 0x295bb. Draw the mouse cursor for the current animation mode; x and y are clipped to
   the screen unless clipping is off. The re-read of the image inside the mode-0 arm is what
   the bytes require (MATCH 2026-12-14, 469 bytes): WCC proves it recomputes the value already
   in image and emits no load, but the extra definition is what puts the anim1 index in EDX for
   the mode-1 arm (without it 13 rows, all in that arm's movsx/shl/add vs lea). The original
   text is not known. */
#ifndef REKEN
void g_fg_mouse_set(short x, short y)
{
    int image;

    if (!mouse_anim_set)
    {
        return;
    }
    image = xvga_anims[rcs_mouse.anim].steps[rcs_mouse.frame].image;
    switch (rcs_mouse.mode)
    {
    case 0:
        if (mouse_anim_allowedp)
        {
            image = xvga_anims[rcs_mouse.anim].steps[rcs_mouse.frame].image;
            rcs_mouse.frame = (rcs_mouse.frame + 1) % xvga_anims[rcs_mouse.anim].count;
        }
        break;

    case 1:
        image = xvga_anims[rcs_mouse.anim1].steps[rcs_mouse.frame1].image;
        if (mouse_anim_allowedp)
        {
            rcs_mouse.frame1 = (rcs_mouse.frame1 + 1) % xvga_anims[rcs_mouse.anim1].count;
        }
        break;

    case 2:
        image = xvga_anims[rcs_mouse.anim2].steps[rcs_mouse.frame2].image;
        if (mouse_anim_allowedp)
        {
            rcs_mouse.frame2 = (rcs_mouse.frame2 + 1) % xvga_anims[rcs_mouse.anim2].count;
        }
        break;
    }

    ms_image_xsize = xvga_mem_images[image].w;
    ms_image_ysize = xvga_mem_images[image].h;
    if (!get_clipping_toggle())
    {
        if (x > (scr_x_size - ms_image_xsize))
        {
            x = scr_x_size - ms_image_xsize;
        }
        if (x < 0)
        {
            x = 0;
        }
        if (y > (scr_y_size - ms_image_ysize))
        {
            y = scr_y_size - ms_image_ysize;
        }
        if (y < 0)
        {
            y = 0;
        }
    }
    old_ms_image_xsize = xvga_mem_images[image].w;
    old_ms_image_ysize = xvga_mem_images[image].h;
    g_bk_mouse_get(x, y);
    blt_char(xvga_screen, xvga_mem_images[image].img, x, y, ms_image_xsize, ms_image_ysize);
}
#else
/* REKEN 0x1f7b6. The old size is the one just drawn, and the y limit is taken from the screen's width: a slip,
   harmless as long as the mouse driver keeps y on the screen. */
void g_fg_mouse_set(short x, short y)
{
    short image;

    if (mouse_anim_set) {
        switch (rcs_mouse.mode) {
        case 0:
            image = xvga_anims[rcs_mouse.anim].steps[rcs_mouse.frame].image;
            if (mouse_anim_allowedp)
                rcs_mouse.frame = (rcs_mouse.frame + 1) % xvga_anims[rcs_mouse.anim].count;
            break;
        case 1:
            image = xvga_anims[rcs_mouse.anim1].steps[rcs_mouse.frame1].image;
            if (mouse_anim_allowedp)
                rcs_mouse.frame1 = (rcs_mouse.frame1 + 1) % xvga_anims[rcs_mouse.anim1].count;
            break;
        case 2:
            image = xvga_anims[rcs_mouse.anim2].steps[rcs_mouse.frame2].image;
            if (mouse_anim_allowedp)
                rcs_mouse.frame2 = (rcs_mouse.frame2 + 1) % xvga_anims[rcs_mouse.anim2].count;
            break;
        }
        ms_image_xsize = xvga_mem_images[image].w;
        ms_image_ysize = xvga_mem_images[image].h;
        if (x > scr_x_size - ms_image_xsize)
            x = scr_x_size - ms_image_xsize;
        if (x < 0)
            x = 0;
        if (y > scr_x_size - ms_image_ysize)
            y = scr_x_size - ms_image_ysize;
        if (y < 0)
            y = 0;
        blt_char(xvga_screen, xvga_mem_images[image].img, x, y, ms_image_xsize, ms_image_ysize);
        old_ms_image_xsize = xvga_mem_images[image].w;
        old_ms_image_ysize = xvga_mem_images[image].h;
    }
}
#endif

/* 0x29790. Restore the background under the drawn cursor; ms_set counts the hides. */
void set_bk_mouse(void)
{
    if (mouse_anim_set && rcs_mouse.shown) {
        g_bk_mouse_set(rcs_mouse.x, rcs_mouse.y);
#ifdef REKEN
        ms_set = 0;
#else
        ms_set++;
#endif
    }
}

/* 0x297c1. Save the background at the mouse and, once every hide is matched, draw the cursor. */
void get_bk_mouse(void)
{
    if (mouse_anim_set && rcs_mouse.shown) {
        rcs_mouse.x = xvga_mx;
        rcs_mouse.y = xvga_my;
        g_bk_mouse_get(xvga_mx, xvga_my);
#ifdef REKEN
        if (ms_set == 0) {
            ms_set = 1;
            g_fg_mouse_set(xvga_mx, xvga_my);
        }
#else
        ms_set--;
        if (ms_set <= 0)
            g_fg_mouse_set(xvga_mx, xvga_my);
#endif
    }
}

/* 0x29824, 0x2983c. */
void _pascal TMP_SET_MOUSE_OFF(void)
{
    if (mouse_anim_set && mouse_on)
        set_bk_mouse();
}

void _pascal TMP_SET_MOUSE_ON(void)
{
    if (mouse_anim_set && mouse_on)
        get_bk_mouse();
}

/* 0x29854 */
void _pascal SET_MOUSE_ON(void)
{
    if (mouse_anim_set) {
        rcs_mouse.on = xvga_old_mouse;
        if (rcs_mouse.on)
            get_bk_mouse();
        mouse_on = rcs_mouse.on;
    }
}

/* 0x29881 */
void _pascal SET_MOUSE_OFF(void)
{
    if (mouse_anim_set) {
        if (rcs_mouse.on)
            set_bk_mouse();
        rcs_mouse.on = 0;
        mouse_on = 0;
    }
}

/* 0x298ae. Lines 369, 376, 379 are the game's. */
void _pascal SET_MOUSE_ANIM(short anim)
{
    short image;

    if (anim < 0 || anim >= max_anim_ptr)
        fatal_exit(" %s(%d) : illegal animation for mouse %d (max %d), current animation %d\n", "mouse.c", LINE(369, 356),
                 anim, max_anim_ptr);
    rcs_mouse.anim = anim;
    rcs_mouse.frame = 0;
    image = xvga_anims[anim].steps[0].image;
    if (image < 0 || image >= max_mem_image_ptr)
        fatal_exit("%s(%d) : image %d used, is out side bounds (%d).\n", "mouse.c", LINE(376, 363), image, max_mem_image_ptr);
    if (xvga_mem_images[image].img == 0)
        fatal_exit("%s(%d) : mouse image (%d) is trying to dereference a NULL pointer.\n", "mouse.c", LINE(379, 366), image);
#ifndef REKEN
    if (!mouse_anim_set)
#endif
    {
        ms_image_xsize = xvga_mem_images[image].w;
        ms_image_ysize = xvga_mem_images[image].h;
        old_ms_image_xsize = xvga_mem_images[image].w;
        old_ms_image_ysize = xvga_mem_images[image].h;
        mouse_anim_set = 1;
#ifndef REKEN
        g_bk_mouse_get(xvga_mx, xvga_my);
#endif
    }
}

/* 0x299bc-0x29a02. */
void _pascal SET_MOUSE_ANIM_CTRL(short v)
{
    rcs_mouse.ctrl = v;
}

void _pascal SET_MOUSE_PRESS_1_ANIM(short anim)
{
    rcs_mouse.frame1 = 0;
    rcs_mouse.anim1 = anim;
}

void _pascal SET_MOUSE_DELAY(short d)
{
    rcs_mouse.delay = d;
}

void _pascal SET_MOUSE_PRESS_2_ANIM(short anim)
{
    rcs_mouse.frame2 = 0;
    rcs_mouse.anim2 = anim;
}

/* 0x29a02. */
int check_mouse_installed(void)
{
    return init_mouse_ok;
}

/* 0x29a08. Lines 432-462 are the game's; a missing driver is only logged. */
void _pascal INIT_MOUSE_SYSTEM(void)
{
    if (fg_mouseini() < 0) {
        debugmsg(" %s(%d) : mouse driver NOT found\n", "mouse.c", LINE(432, 411));
        return;
    }
    debugmsg(" %s(%d) : mouse driver installed\n", "mouse.c", LINE(436, 415));
    rcs_mouse.shown = 1;
    rcs_mouse.on = 1;
    xvga_old_mouse = 1;
    rcs_mouse.unused08 = 0;
    rcs_mouse.unused0a = 0;
    rcs_mouse.mode = 0;
    fg_mouselim(0, scr_x_size - 1, 0, scr_y_size - 1);
    fg_mousemov(scr_x_size / 2, scr_y_size / 2);
    xvga_get_mouse_pos(&xvga_mx, &xvga_my);
    if (!init_mouse_ok) {
        if ((mouse_bk_buffer = malloc(LINE(mouse_alloc_buffer_size, 12000))) == NULL)
            fatal_exit(" %s(%d) : mouse buffer allocation failed.", "mouse.c", LINE(453, 432));
    }
    rcs_mouse.x = xvga_mx;
    rcs_mouse.y = xvga_my;
    init_mouse_ok = 1;
    mouse_on = rcs_mouse.on;
    debugmsg(" %s(%d) : mouse driver init ok\n", "mouse.c", LINE(462, 441));
}

#ifndef REKEN
/* 0x29b42. Line 473 is the game's. */
void set_mouse_alloc_buffer_size(int n)
{
    mouse_alloc_buffer_size = n;
    if (init_mouse_ok) {
        free(mouse_bk_buffer);
        if ((mouse_bk_buffer = malloc(mouse_alloc_buffer_size)) == NULL)
            fatal_exit(" %s(%d) : mouse buffer allocation failed.", "mouse.c", 473);
    }
}
#endif

/* 0x29b84. */
void _pascal EXIT_MOUSE_SYSTEM(void)
{
}

/* 0x29b85. Its tail is get_bk_mouse's (0x29bb4 `jmp 0x29816`). */
void update_mouse_cursor(void)
{
    g_bk_mouse_set(rcs_mouse.x, rcs_mouse.y);
    rcs_mouse.x = xvga_mx;
    rcs_mouse.y = xvga_my;
#ifdef REKEN
    g_bk_mouse_get(xvga_mx, xvga_my);
#endif
    g_fg_mouse_set(xvga_mx, xvga_my);
}

/* 0x29bb9. One poll: moves the cursor, and a left click goes to the buttons, a right click
   presses key 1 (Esc). CONFIRMED (MATCH): the game tests handle_buttons' result with `test ax,ax;
   jne E; jge E; jmp E` (0x29c5a-0x29c61), three branches to one epilogue. Only a source with two
   redundant tests gives it: `k != 0` (or `k`) then `k < 0`; `k > 0` first gives `jg` (1 row), a plain
   `return handle_buttons(...)` 8 rows (.work/pi/mouse/v.py, v2.py). RRRMENU.EXE
   shows where the second test comes from: there handle_fm_slots is called between the two (a click on a field of a form).
   STRONGLY SUPPORTED: the other games' copy is this function without that call. */
short handle_mouse(void)
{
    int x, y, buttons;
    short k;

    if (rcs_mouse.on && mouse_anim_set) {
        if (!init_mouse_ok)
            fatal_exit("can't handle uninitialised mouse");
        xvga_get_mouse_pos(&xvga_mx, &xvga_my);
        if (rcs_mouse.x != xvga_mx || rcs_mouse.y != xvga_my)
            update_mouse_cursor();
        xvga_check_mouse_buttons(&buttons, &x, &y);
        if (buttons & 1) {
            k = handle_buttons(xvga_mx + hotspotx, xvga_my + hotspoty);
            if (k != 0) return k;
#ifdef RRRMENU             /* a click on a field of a form: -(field + 1). RRR and REKEN lack the form library, but keep the test */
            k = handle_fm_slots(xvga_mx + hotspotx, xvga_my + hotspoty);
            if (k < 0) return k;
            return 0;
#else
            if (k < 0) return k;
            return k;
#endif
        }
        if (buttons & 2) {
            mouse_keys[1] = 1;
            return 1;
        }
    }
    return 0;
}
