/* menuanim.c (its name is in the messages): 0x121b3-0x1232c, the animations of the menu and the loading of their
   images. The same three functions as in REKEN.EXE's menuanim.c. */

#include "rrrmenu.h"

/* ---- _DATA 0x4561c-0x45810 ------------------------------------------------------------------- */

struct step groep_uit[6] = {
    { 2, 1 }, { 2, 3 }, { 2, 5 }, { 2, 7 }, { 2, 9 }, { 2, 11 }
};
struct step groep_aan[6] = {
    { 2, 2 }, { 2, 4 }, { 2, 6 }, { 2, 8 }, { 2, 10 }, { 2, 12 }
};
struct step anim2[12] = {
    { 2, 13 }, { 2, 14 }, { 2, 15 }, { 2, 16 }, { 2, 17 }, { 2, 18 }, { 2, 19 }, { 2, 20 },
    { 2, 21 }, { 2, 22 }, { 2, 23 }, { 2, 24 }
};
struct step anim3[24] = {
    { 2, 30 }, { 2, 31 }, { 2, 32 }, { 2, 33 }, { 2, 34 }, { 2, 35 }, { 2, 36 }, { 2, 37 },
    { 2, 38 }, { 2, 39 }, { 2, 40 }, { 2, 41 }, { 2, 42 }, { 2, 43 }, { 2, 44 }, { 2, 45 },
    { 2, 46 }, { 2, 47 }, { 2, 48 }, { 2, 49 }, { 2, 50 }, { 2, 51 }, { 2, 52 }, { 2, 53 }
};
struct step anim4[5] = {
    { 2, 30 }, { 2, 31 }, { 2, 32 }, { 2, 31 }, { 2, 30 }
};
struct step anim5[12] = {
    { 2, 54 }, { 2, 55 }, { 2, 56 }, { 2, 57 }, { 2, 58 }, { 2, 59 }, { 2, 60 }, { 2, 61 },
    { 2, 62 }, { 2, 63 }, { 2, 64 }, { 2, 65 }
};
struct step anim6[8] = {
    { 2, 65 }, { 2, 66 }, { 2, 67 }, { 2, 68 }, { 2, 69 }, { 2, 70 }, { 2, 71 }, { 2, 72 }
};
struct step anim7[19] = {
    { 2, 72 }, { 2, 71 }, { 2, 70 }, { 2, 69 }, { 2, 68 }, { 2, 67 }, { 2, 66 }, { 2, 65 },
    { 2, 64 }, { 2, 63 }, { 2, 62 }, { 2, 61 }, { 2, 60 }, { 2, 59 }, { 2, 58 }, { 2, 57 },
    { 2, 56 }, { 2, 55 }, { 2, 54 }
};
struct step anim8[2] = {
    { 2, 28 }, { 2, 28 }
};
/* 0x45794: indices into anims */
int menu_cfg[10] = { 8, 0, 1, 2, 3, 7, 5, 6, 4, -1 };
struct anim anims[10] = {                       /* 0x457bc */
    { 6, 1, groep_uit },
    { 6, 1, groep_aan },
    { 12, 1, anim2 },
    { 24, 1, anim3 },
    { 5, 1, anim4 },
    { 12, 1, anim5 },
    { 8, 1, anim6 },
    { 19, 1, anim7 },
    { 2, 1, anim8 },
    { -1, -1, NULL }
};
static int init_anims_ok = 0;                  /* 0x4580c */

/* ---- _BSS ------------------------------------------------------------------------------------ */

static char buffer2[200];               /* 0x524ac */
static char buffer1[200];               /* 0x52574 */

/* ---- 0x121b3 -------------------------------------------------------------------------------- */

int init_anims(void)
{
    if (init_animations(anims))
        fatal_exit("not enough memory for animations");
    if (init_mem_images(file_path(buffer1, "rrranim.img"), 0))
        fatal_exit("not enough memory for animation data", max_mem_image_ptr);
    RESET_ANIM_BASE();
    init_anims_ok = 1;
    return 0;
}

/* ---- 0x12217 -------------------------------------------------------------------------------- */

int use_menu_cfg_anims(void)
{
#line 190 "menuanim.c"
    if (!init_anims_ok)
        fatal_exit(" %s(%d) : please call init_anims () first", "menuanim.c", __LINE__);
    disable_mem_images(anim_base);
    RESET_ANIM_BASE();
    ADD_ARRAY_TO_ANIM_BASE(anims, menu_cfg);
    if (use_mem_images(file_path(buffer1, "rrranim.img"), file_path(buffer2, "rrranim.ind"), anim_base)) {
        disable_mem_images(anim_base);
        return 2000;
    }
    return 0;
}

/* ---- 0x122a2 -------------------------------------------------------------------------------- */

int use_menu_cfg_demi_anims(void)
{
#line 205 "menuanim.c"
    if (!init_anims_ok)
        fatal_exit(" %s(%d) : please call init_anims () first", "menuanim.c", __LINE__);
    disable_mem_images(anim_base);
    RESET_ANIM_BASE();
    ADD_DEMI_ARRAY_TO_ANIM_BASE(anims, menu_cfg);
    if (use_mem_images(file_path(buffer1, "rrranim.img"), file_path(buffer2, "rrranim.ind"), anim_base)) {
        disable_mem_images(anim_base);
        return 2000;
    }
    return 0;
}
