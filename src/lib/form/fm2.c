/* src/lib/fm2.c - Davilex's fm2.c (its name is in the messages): forms, a window with fields to fill in and buttons.
   RRRMENU.EXE's 0x20dd5-0x225f6; no other game has it. Function and variable names from RKLEUR.EXE's debug info, which
   has the module too, mostly with the same bytes. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "form.h"

/* The field number for the log. There is no active list in a form: DOS then lets it read address 0x10 */
#ifdef PORT
#define ACTIVE_CUR (active_cl ? active_cl->cur : 0)
#else
#define ACTIVE_CUR active_cl->cur
#endif

int   prompt_color = 193;                       /* 0x45cf4 */
int   prompt_active_color = 45;
int   prompt_text_color = 41;
int   field_color = 194;
int   field_active_color = 45;
int   field_text_color = 41;
int   form_text_color = 15;
int   field_editp = 0;                          /* 0x45d10 */
int   screen_fm_toggle = 0;
int   cl_bk_page_status = 0;
fm_s *active_fm = NULL;                         /* 0x45d1c */
fm_s *active_cl = NULL;                         /* 0x45d20 */

/* 0x20dd5 */
int strlen2(char *s)
{
    if (s)
        return strlen(s);
    return 0;
}

/* 0x20dec */
int ignore_fieldp(field_s *f)
{
    switch (f->type) {
    case 6:
    case 7:
    case 8:
        return 1;
    }
    return 0;
}

/* 0x20e05 */
int image_fieldp(field_s *f)
{
    switch (f->type) {
    case 1:
    case 3:
    case 6:
        return 1;
    }
    return 0;
}

/* 0x20e29: clear a piece of the screen for a field and set the text colour; a colour below 0 is the stone background */
void __pascal SET_SLOT(int active, int color, int active_color, int text_color, int x1, int y1, int x2, int y2)
{
    debugmsg(" %s(%d) : slot color is %d,%d,%d\n", "fm2.c", 102, active, color, active_color);
    if ((!active && color >= 0) || (active && active_color >= 0)) {
        if (active)
            SET_ASCII_BK_COLOR(active_color);
        else
            SET_ASCII_BK_COLOR(color);
        G_CLEAR_SLOT(x1, y1, x2, y2);
        debugmsg(" %s(%d) : clr clear slot\n", "fm2.c", 112);
    } else {
        G_CLEAR_STONE_SLOT(x1, y1, x2, y2);
        debugmsg(" %s(%d) : stone clear slot\n", "fm2.c", 115);
    }
    SET_ASCII_FG_COLOR(text_color);
}

/* 0x20ee0 */
void __pascal SET_FM_COLORS(int prompt, int prompt_active, int prompt_text, int field, int field_active, int field_text, int form_text)
{
    prompt_color = prompt;
    prompt_active_color = prompt_active;
    prompt_text_color = prompt_text;
    field_color = field;
    debugmsg(" %s(%d) : fieldcolor is %d\n", "fm2.c", 138, field_color);
    field_active_color = field_active;
    field_text_color = field_text;
    form_text_color = form_text;
}

/* 0x20f3a */
int fm_goto_field(fm_s *fm, int d)
{
    int i = fm->cur;
    int n = fm->n;
    field_s *f = fm->fields;

    do {
        i += d;
        if (i >= fm->n)
            i = 0;
        else if (i < 0)
            i = fm->n - 1;
        if (!ignore_fieldp(&f[i]))
            return i;
    } while (n-- > 0);
    return fm->cur;
}

/* 0x20f87 */
int fm_first_field(fm_s *fm)
{
    field_s *f = fm->fields;
    int i;

    for (i = 0; i < fm->n; f++, i++)
        if (!ignore_fieldp(f))
            return i;
    return fm->cur;
}

/* 0x20fb8 */
int fm_last_field(fm_s *fm)
{
    int i;
    field_s *f, *first;

    first = fm->fields;
    i = fm->n;
    i--;
    f = &first[i];
    for (; i >= 0; f--, i--)
        if (!ignore_fieldp(f))
            return i;
    return fm->cur;
}

/* 0x20fed: characters up to and including the first white space */
int calc_word_length(char *s)
{
    int i = 0;

    for (;;) {
        switch (s[i++]) {
        case 0:
        case 9:
        case 10:
        case ' ':
            return i;
        }
    }
}

/* 0x21010 */
int calc_space_length(char *s)
{
    int i = 0;

    for (;;) {
        switch (s[i++]) {
        case 0:
        case 9:
        case 10:
        case ' ':
            break;
        default:
            return i;
        }
    }
}

/* 0x21031 */
fm_s *alloc_fm(char *title, field_s *fields, button_s *buttons)
{
    int nb = 0;
    int w = 2, h = 2;
    int i, d, x, j, l;
    int a, b, c;
    fm_s *fm;

    fm = malloc(sizeof(fm_s));
    if (!fm)
        fatal_exit("te weinig geheugen error, %s : %d\n", "fm2.c", 274);
    fm->wn = malloc(sizeof(wn_t));
    if (!fm->wn)
        fatal_exit("te weinig geheugen error, %s : %d\n", "fm2.c", 278);
    fm->fields = fields;
    for (i = 0; fm->fields[i].text; i++) {
        if (image_fieldp(&fm->fields[i])) {
            w *= xvga_ascii_xsize;
            h *= xvga_ascii_ysize;
        }
        x = fm->fields[i].x;
        l = fm->fields[i].w;
        if (x + l > w) {
            w = x + l + 2;
            if (fm->fields[i].prompt)
                w += strlen2(fm->fields[i].prompt);
        }
        if (fm->fields[i].y + fm->fields[i].h >= h)
            h = fm->fields[i].y + fm->fields[i].h;
        if (image_fieldp(&fm->fields[i])) {
            w /= xvga_ascii_xsize;
            h /= xvga_ascii_ysize;
        }
    }
    fm->n = i;
    fm->cur = fm_first_field(fm);
    fm->title = title;
    h += calc_nr_of_lines(0, w, title);
    if (buttons) {
        h += 2;
        fm->buttons = buttons;
        if (init_mem_button(buttons) == 2000)
            fatal_exit("te weinig geheugen error, %s : %d\n", "fm2.c", 314);
        for (j = 0; fm->buttons[j].used; j++)
            ;
        nb = j;
    } else
        fm->buttons = NULL;
    if (w > current_screen_width)
        w = current_screen_width;
    if (h > current_screen_height)
        h = current_screen_height;
    fm->wn->x = (current_screen_width - w) / 2;
    if (fm->wn->x < 0)
        fm->wn->x = 0;
    fm->wn->y = (current_screen_height - h) / 2;
    if (fm->wn->y < 0)
        fm->wn->y = 0;
    for (i = 0; fm->fields[i].text; i++) {
        if (!image_fieldp(&fm->fields[i])) {
            fm->fields[i].x += fm->wn->x;
            fm->fields[i].y += fm->wn->y;
            fm->fields[i].x2 = fm->fields[i].x + fm->fields[i].w;
            fm->fields[i].y2 = fm->fields[i].y + fm->fields[i].h;
        } else {
            fm->fields[i].x += fm->wn->x * xvga_ascii_xsize;
            fm->fields[i].y += fm->wn->y * xvga_ascii_ysize;
            fm->fields[i].x2 = fm->fields[i].x + fm->fields[i].w;
            fm->fields[i].y2 = fm->fields[i].y + fm->fields[i].h;
        }
    }
    fm->wn->sort = 1;
    fm->wn->w = w;
    fm->wn->h = h;
    if (buttons) {
        d = ((b = buttons[nb - 1].y2, c = b, b = c, a = scr_x_size) - b) / 2;
        for (j = 0; j < nb; j++) {
            buttons[j].y1 = buttons[j].y1 + d;
            buttons[j].y2 = buttons[j].y2 + d;
            buttons[j].x1 = buttons[j].x1 + (fm->wn->y + h - 3) * xvga_ascii_xsize;
            buttons[j].x2 = buttons[j].x2 + (fm->wn->y + h - 3) * xvga_ascii_xsize;
        }
    }
    return fm;
}

/* 0x21386: a form over the whole screen: no window, the fields stay where they are */
fm_s *alloc_screen_fm(field_s *fields, button_s *buttons)
{
    fm_s *fm;
    int i, nb;

    fm = malloc(sizeof(fm_s));
    if (!fm)
        fatal_exit("te weinig geheugen error, %s : %d", "fm2.c", 381);
    fm->fields = fields;
    fm->cur = fm_first_field(fm);
    for (i = 0; fm->fields[i].text; i++)
        ;
    fm->n = i;
    fm->cur = fm_first_field(fm);
    fm->title = NULL;
    if (buttons) {
        fm->buttons = buttons;
        if (init_mem_button(buttons))
            fatal_exit("te weinig geheugen error, %s : %d", "fm2.c", 396);
        for (nb = 0; fm->buttons[nb].used; nb++)
            ;
    } else
        fm->buttons = buttons;
    return fm;
}

/* 0x21430 */
int calc_max_fields(fm_s *fm)
{
    field_s *f = fm->fields;
    int i;

    for (i = 0; f->text; i++)
        f++;
    return i;
}

/* 0x21446 */
int calc_max_buttons(fm_s *fm)
{
    int i;

    if (fm->buttons) {
        for (i = 0; fm->buttons[i].used; i++)
            ;
        return i;
    }
    return 0;
}

/* 0x21470: the field under the mouse as -(index + 1), or 0; handle_mouse calls it */
int handle_fm_slots(short x, short y)
{
    int i;
    short c;
    field_s far *f;
    field_s far *g;

    c = x;
    x = c;
    if (active_fm)
        g = active_fm->fields;
    else if (active_cl)
        g = active_cl->fields;
    else
        return 0;
    f = g;
    for (i = 0; f->text; i++, f++) {
        switch (f->type) {
        case 0:
        case 2:
        case 9:
            if (x >= xvga_ascii_xsize * f->x && x <= (strlen2(f->prompt) + f->x + f->w) * xvga_ascii_xsize
                && y >= xvga_ascii_ysize * f->y && y <= (f->y + f->h) * xvga_ascii_ysize)
                return -(i + 1);
            break;
        case 1:
        case 3:
            if (x >= f->x && x <= f->x + f->w && y >= f->y && y <= f->y + f->h)
                return -(i + 1);
            break;
        }
    }
    return 0;
}

/* 0x215a1 */
void __pascal SET_FIELD_PROMPT(field_s *f)
{
    char *s = f->prompt;
    int x = f->x;
    int y = f->y;

    if (s) {
        debugmsg("field prompt\n");
        SET_SLOT(0, prompt_color, prompt_active_color, prompt_text_color, x, y, strlen2(s) + x, y + 1);
        scr_printf(x, y, "%s", s);
    }
}

/* 0x21616 */
void __pascal SET_FIELD_VAR(field_s *f, int active)
{
    int x = f->x;
    int y = f->y;
    int x2 = f->w + x;
    int y2 = y + f->h;
    int l = 0;

    if (f->text) {
        if (f->prompt)
            l = strlen2(f->prompt);
        SET_SLOT(active, field_color, field_active_color, field_text_color, x + l, y, x2 + l, y2);
        display_string(x + l, y, x2 + l, y2, f->text);
    }
}

/* 0x21694: the picture of the field; over it the last one of the animation when the field is active */
void __pascal SET_FIELD_IMAGE(field_s *f, int active)
{
    int n;
    step_s *s;
    int c;
    int last;

    s = xvga_anims[f->anim].steps;
    n = f->step;
    c = xvga_anims[f->anim].n - 1;
    n = s[n].frame;
    last = s[c].frame;
    blt_char(xvga_screen, xvga_mem_images[n].img, f->x, f->y, xvga_mem_images[n].w, xvga_mem_images[n].h);
    if (active)
        blt_char(xvga_screen, xvga_mem_images[last].img, f->x, f->y, xvga_mem_images[last].w, xvga_mem_images[last].h);
}

/* 0x2174d */
void __pascal SET_FIELD(field_s *f)
{
    switch (f->type) {
    case 0:
    case 2:
    case 7:
    case 9:
        SET_FIELD_PROMPT(f);
        debugmsg(" %s(%d) : set field %d\n", "fm2.c", 570, ACTIVE_CUR);
        SET_FIELD_VAR(f, 0);
        break;
    case 1:
    case 3:
    case 6:
        SET_FIELD_PROMPT(f);
        SET_FIELD_IMAGE(f, 0);
        break;
    }
}

/* 0x217d5 */
void __pascal SET_FIELD_CL(field_s *f)
{
    switch (f->type) {
    case 0:
    case 2:
    case 7:
    case 9:
        SET_FIELD_PROMPT(f);
        debugmsg(" %s(%d) : set field CL\n", "fm2.c", 591, ACTIVE_CUR);
        SET_FIELD_VAR(f, 0);
        break;
    case 1:
    case 3:
    case 6:
        SET_FIELD_PROMPT(f);
        SET_FIELD_IMAGE(f, 0);
        break;
    }
}

/* 0x2185d */
void __pascal SET_ACTIVE_FIELD(field_s *f)
{
    switch (f->type) {
    case 0:
    case 2:
    case 7:
    case 9:
        SET_FIELD_PROMPT(f);
        debugmsg(" %s(%d) : set active field\n", "fm2.c", 613, ACTIVE_CUR);
        SET_FIELD_VAR(f, 1);
        break;
    case 1:
    case 3:
    case 6:
        SET_FIELD_PROMPT(f);
        SET_FIELD_IMAGE(f, 1);
        break;
    }
}

/* 0x218e5 */
void __pascal SET_ACTIVE_FIELD_CL(field_s *f)
{
    switch (f->type) {
    case 0:
    case 2:
    case 7:
    case 9:
        SET_FIELD_PROMPT(f);
        debugmsg(" %s(%d) : set active field CL\n", "fm2.c", 634, ACTIVE_CUR);
        SET_FIELD_VAR(f, 1);
        break;
    case 1:
    case 3:
    case 6:
        SET_FIELD_PROMPT(f);
        SET_FIELD_IMAGE(f, 1);
        break;
    }
}

/* 0x2196d */
void __pascal SET_FM(fm_s *fm)
{
    int i;

    TMP_SET_MOUSE_OFF();
    WN_SET(fm->wn, -1, -1);
    SET_ASCII_FG_COLOR(15);
    SET_ASCII_BK_COLOR(255);
    print_centered_wrapped(fm->wn->x + 1, fm->wn->y + 1, fm->wn->x + fm->wn->w, fm->title);
    for (i = 0; fm->fields[i].text; i++)
        if (fm->fields[i].type != 8)
            SET_FIELD_PROMPT(&fm->fields[i]);
    for (i = 0; fm->fields[i].text; i++) {
        switch (fm->fields[i].type) {
        case 0:
        case 2:
        case 7:
        case 9:
            SET_FIELD_VAR(&fm->fields[i], 0);
            break;
        case 1:
        case 3:
        case 6:
            SET_FIELD_IMAGE(&fm->fields[i], 0);
            break;
        }
    }
    SET_ACTIVE_FIELD_CL(&fm->fields[fm->cur]);
    if (fm->buttons) {
        ACTIVATE_BUTTONS(fm->buttons);
        show_active_buttons();
    } else
        ACTIVATE_BUTTONS(NULL);
    TMP_SET_MOUSE_ON();
}

/* 0x21a79 */
void __pascal SET_SCREEN_FM(fm_s *fm)
{
    int i;

    TMP_SET_MOUSE_OFF();
    SET_ASCII_FG_COLOR(15);
    SET_ASCII_BK_COLOR(255);
    for (i = 0; fm->fields[i].text; i++)
        if (fm->fields[i].type != 8)
            SET_FIELD_PROMPT(&fm->fields[i]);
    for (i = 0; fm->fields[i].text; i++) {
        switch (fm->fields[i].type) {
        case 0:
        case 2:
        case 7:
        case 9:
            SET_FIELD_VAR(&fm->fields[i], 0);
            break;
        case 1:
        case 3:
        case 6:
            SET_FIELD_IMAGE(&fm->fields[i], 0);
            break;
        }
    }
    SET_ACTIVE_FIELD_CL(&fm->fields[fm->cur]);
    if (fm->buttons) {
        ACTIVATE_BUTTONS(fm->buttons);
        show_active_buttons();
    } else
        ACTIVATE_BUTTONS(NULL);
    TMP_SET_MOUSE_ON();
}

/* 0x21afd: the field of a list that shows this step of the animation */
int search_image_cl_field(fm_s *cl, int step)
{
    int i;

    for (i = 0; i < cl->n; i++)
        if (!ignore_fieldp(&cl->fields[i]) && cl->fields[i].step == step)
            return i;
    return step;
}

/* 0x21b3c */
void __pascal UNSET_FM(fm_s *fm)
{
    SET_ASCII_BK_COLOR(255);
    SET_ASCII_FG_COLOR(14);
    WN_UNSET(fm->wn);
}

/* 0x21b5c */
void __pascal UNSET_SCREEN_FM(fm_s *fm)
{
    SET_ASCII_BK_COLOR(255);
    SET_ASCII_FG_COLOR(14);
}

/* 0x21b70: let the user change field n; below 0: another field is chosen, -(index + 1) */
int handle_field_edit(fm_s *fm, int n)
{
    int r0;
    fm_s *save;
    fm_s *cl;
    field_s *f;
    field_s *g;
    field_s *p;

    f = &fm->fields[n];
    switch (f->type) {
    case 0:
        field_editp = 1;
        if (fm->fields[n].prompt) {
            SET_SLOT(0, field_color, field_active_color, field_text_color, strlen2(fm->fields[n].prompt) + fm->fields[n].x, fm->fields[n].y,
                fm->fields[n].x + strlen2(fm->fields[n].prompt) + fm->fields[n].w, fm->fields[n].y + fm->fields[n].h);
            USE_KEYBUFFER(1);
            r0 = scr_input2(fm->fields[n].x + strlen2(fm->fields[n].prompt), fm->fields[n].y, fm->fields[n].w, fm->fields[n].h, fm->fields[n].text);
            USE_KEYBUFFER(0);
        } else {
            SET_SLOT(0, field_color, field_active_color, field_text_color, fm->fields[n].x, fm->fields[n].y,
                fm->fields[n].w + fm->fields[n].x, fm->fields[n].y + fm->fields[n].h);
            USE_KEYBUFFER(1);
            r0 = scr_input2(fm->fields[n].x, fm->fields[n].y, fm->fields[n].w, fm->fields[n].h, fm->fields[n].text);
            USE_KEYBUFFER(0);
        }
        SET_ACTIVE_FIELD_CL(&fm->fields[n]);
        return r0;
    case 1:
        fm->fields[n].step = (f->step + 1) % xvga_anims[f->anim].n;
        SET_ACTIVE_FIELD_CL(&(g = fm->fields, p = g, g = p)[n]);
        break;
    case 2:
        field_editp = 1;
        save = active_fm;
        active_fm = NULL;
        cl = fm->fields[n].arg;
        r0 = handle_cl(cl);
        if (r0 >= 0)
            strcpy(save->fields[n].text, cl->fields[r0].text);
        active_fm = save;
        SET_ACTIVE_FIELD_CL(&fm->fields[n]);
        if (active_fm->buttons)
            ACTIVATE_BUTTONS(fm->buttons);
        else
            ACTIVATE_BUTTONS(NULL);
        break;
    case 3:
        field_editp = 1;
        save = active_fm;
        active_fm = NULL;
        USE_KEYBUFFER(0);
        cl = fm->fields[n].arg;
        cl->cur = search_image_cl_field(cl, fm->fields[n].step);
        r0 = handle_cl(cl);
        if (r0 >= 0)
            fm->fields[n].step = cl->fields[r0].step;
        USE_KEYBUFFER(1);
        active_fm = save;
        SET_ACTIVE_FIELD_CL(&fm->fields[n]);
        if (active_fm->buttons)
            ACTIVATE_BUTTONS(fm->buttons);
        else
            ACTIVATE_BUTTONS(NULL);
        break;
    case 9:
        field_editp = 1;
        if (fm->fields[n].prompt) {
            SET_SLOT(0, field_color, field_active_color, field_text_color, fm->fields[n].x + strlen2(fm->fields[n].prompt), fm->fields[n].y,
                fm->fields[n].x + strlen2(fm->fields[n].prompt) + fm->fields[n].w, fm->fields[n].y + fm->fields[n].h);
            USE_KEYBUFFER(1);
            r0 = num_input2(strlen2(fm->fields[n].prompt) + fm->fields[n].x, fm->fields[n].y, fm->fields[n].w, fm->fields[n].h, fm->fields[n].text, fm->fields[n].arg);
            USE_KEYBUFFER(0);
        } else {
            SET_SLOT(0, field_color, field_active_color, field_text_color, fm->fields[n].x, fm->fields[n].y,
                fm->fields[n].x + fm->fields[n].w, fm->fields[n].h + fm->fields[n].y);
            USE_KEYBUFFER(1);
            r0 = num_input2(fm->fields[n].x, fm->fields[n].y, fm->fields[n].w, fm->fields[n].h, fm->fields[n].text, fm->fields[n].arg);
            USE_KEYBUFFER(0);
        }
        SET_ACTIVE_FIELD_CL(&fm->fields[n]);
        return r0;
    }
    return 0;
}

/* 0x21f1a: a form with one field: no moving between fields. Returns a random value when no key is down (as the original) */
int handle_bonje_fm(fm_s *fm)
{
    int r;
    fm_s *save;

    fm_last_field(fm);
    fm_first_field(fm);
    save = active_fm;
    calc_max_buttons(fm);
    active_fm = fm;
    SET_FM(fm);
    EMPTY_KEY_BUFFER();
    init_fm_slots();
    field_editp = 0;
    handle_field_edit(fm, 0);
    if (KEYISPRESSED(0x1c) || KEYISPRESSED(0x41) || KEYISPRESSED(0x25))
        r = 0x41;
    if (KEYISPRESSED(1) || KEYISPRESSED(0x1e))
        r = 1;
    UNSET_FM(fm);
    active_fm = save;
    init_fm_slots();
    return r;
}

/* 0x21fc6: 0x41 (F7), 0x25 or Enter: done, returns 0x41; Esc or A: 1; a button: its key */
short handle_fm(fm_s *fm)
{
    /* n0-n2, e0, e1, q0 and g only steer the compiler's register and stack slot choice (MATCHING.md) */
    int q0;
    int i;
    fm_s *save;
    int nb;
    int n1;
    int j;
    int e0;
    int n2;
    int r;
    int n0;
    int last;
    int first;
    int k;
    fm_s *e1;
    field_s *g;

    last = fm_last_field(fm);
    first = fm_first_field(fm);
    save = active_fm;
    r = 1;
    nb = calc_max_buttons(fm);
    active_fm = fm;
    SET_FM(fm);
    EMPTY_KEY_BUFFER();
    init_fm_slots();
    field_editp = 0;
    goto edit;
    for (;;) {
        if (KEYISPRESSED(1) || KEYISPRESSED(0x1e)) {
            k = 1;
            break;
        }
        if (KEYISPRESSED(0x50) || KEYISPRESSED(0x51) || KEYISPRESSED(0xf)) {
            EMPTY_KEY_BUFFER();
            if (fm_goto_field(fm, -1) != fm->cur) {
                SET_FIELD_CL(&fm->fields[fm->cur]);
                fm->cur = fm_goto_field(fm, 1);
                SET_ACTIVE_FIELD_CL(&fm->fields[fm->cur]);
            }
        }
        if (KEYISPRESSED(0x48) || KEYISPRESSED(0x49) || ((KEYISPRESSED(0x2a) || KEYISPRESSED(0x36)) && KEYISPRESSED(0xf))) {
            EMPTY_KEY_BUFFER();
            if (fm_goto_field(fm, -1) != fm->cur) {
                SET_FIELD_CL(&fm->fields[fm->cur]);
                fm->cur = fm_goto_field(fm, -1);
                SET_ACTIVE_FIELD_CL(&fm->fields[fm->cur]);
            }
        }
        if (KEYISPRESSED(0x4f) && fm->cur != last) {
            EMPTY_KEY_BUFFER();
            g = fm->fields;
            SET_FIELD_CL(&g[fm->cur]);
            fm->cur = last;
            SET_ACTIVE_FIELD_CL(&fm->fields[fm->cur]);
        }
        if (KEYISPRESSED(0x47) && fm->cur != first) {
            EMPTY_KEY_BUFFER();
            n1 = fm->cur;
            SET_FIELD_CL(&fm->fields[n1]);
            fm->cur = first;
            SET_ACTIVE_FIELD_CL(&fm->fields[fm->cur]);
        }
        for (j = 0; j < nb; j++) {
            if (KEYISPRESSED(active_fm->buttons[j].key)) {
                UNSET_FM(fm);
                active_fm = NULL;
                e1 = save;
                save = e1;
                init_fm_slots();
                return fm->buttons[j].key;
            }
        }
        r = handle_mouse();
        if (r < 0) {
edit:
            do {
                n2 = abs(r);
                i = n2 - 1;
                e0 = nb;
                nb = e0;
                q0 = nb;
                nb = q0;
                n0 = fm->cur;
                if (n0 != i) {
                    SET_FIELD_CL(&fm->fields[fm->cur]);
                    fm->cur = i;
                }
                r = handle_field_edit(fm, i);
            } while (r < 0);
            fm->cur = i;
        }
        if (r > 0) {
            k = r;
            break;
        }
        if (KEYISPRESSED(0x1c) || KEYISPRESSED(0x41) || KEYISPRESSED(0x25)) {
            k = 0x41;
            break;
        }
    }
    UNSET_FM(fm);
    active_fm = save;
    init_fm_slots();
    return k;
}

/* 0x222a4: the same for a form over the whole screen, where Enter starts typing */
short handle_screen_fm(fm_s *fm)
{
    int first;
    int last;
    fm_s *save;
    int nb;
    int i;
    int j;
    int n;
    int r;

    last = fm_last_field(fm);
    first = fm_first_field(fm);
    save = active_fm;
    nb = calc_max_buttons(fm);
    active_fm = fm;
    SET_SCREEN_FM(fm);
    EMPTY_KEY_BUFFER();
    init_fm_slots();
    field_editp = 0;
    for (;;) {
        r = handle_mouse();
        if (r < 0) {
            do {
                i = abs(r) - 1;
                if (i != fm->cur) {
                    SET_FIELD_CL(&fm->fields[fm->cur]);
                    fm->cur = i;
                }
                r = handle_field_edit(fm, i);
            } while (r < 0);
            fm->cur = i;
            mouse_keys[0x41] = 0;
            mouse_keys[0x1c] = 0;
            keys[0x41] = 0;
            keys[0x1c] = 0;
        }
        if (r > 0) {
            n = r;
            break;
        }
        if (KEYISPRESSED(0x41) || KEYISPRESSED(0x25)) {
            n = 0x41;
            break;
        }
        if (KEYISPRESSED(1) || KEYISPRESSED(0x1e)) {
            n = 1;
            break;
        }
        if (KEYISPRESSED(0x1c)) {
            while (KEYISPRESSED(0x1c))
                ;
            r = -(fm->cur + 1);
            do {
                i = abs(r) - 1;
                if (i != fm->cur) {
                    SET_FIELD_CL(&fm->fields[fm->cur]);
                    fm->cur = i;
                }
                r = handle_field_edit(fm, i);
            } while (r < 0);
            fm->cur = i;
            mouse_keys[0x41] = 0;
            mouse_keys[0x1c] = 0;
            keys[0x41] = 0;
            keys[0x1c] = 0;
        }
        if (KEYISPRESSED(0x50) || KEYISPRESSED(0x51) || KEYISPRESSED(0xf)) {
            EMPTY_KEY_BUFFER();
            if (fm_goto_field(fm, -1) != fm->cur) {
                SET_FIELD_CL(&fm->fields[fm->cur]);
                fm->cur = fm_goto_field(fm, 1);
                SET_ACTIVE_FIELD_CL(&fm->fields[fm->cur]);
            }
        }
        if (KEYISPRESSED(0x48) || KEYISPRESSED(0x49) || ((KEYISPRESSED(0x2a) || KEYISPRESSED(0x36)) && KEYISPRESSED(0xf))) {
            EMPTY_KEY_BUFFER();
            if (fm_goto_field(fm, -1) != fm->cur) {
                SET_FIELD_CL(&fm->fields[fm->cur]);
                fm->cur = fm_goto_field(fm, -1);
                SET_ACTIVE_FIELD_CL(&fm->fields[fm->cur]);
            }
        }
        if (KEYISPRESSED(0x4f) && fm->cur != last) {
            EMPTY_KEY_BUFFER();
            SET_FIELD_CL(&fm->fields[fm->cur]);
            fm->cur = last;
            SET_ACTIVE_FIELD_CL(&fm->fields[fm->cur]);
        }
        if (KEYISPRESSED(0x47) && fm->cur != first) {
            EMPTY_KEY_BUFFER();
            SET_FIELD_CL(&fm->fields[fm->cur]);
            fm->cur = first;
            SET_ACTIVE_FIELD_CL(&fm->fields[fm->cur]);
        }
        for (j = 0; j < nb; j++) {
            if (KEYISPRESSED(active_fm->buttons[j].key)) {
                UNSET_FM(fm);
                active_fm = NULL;
                init_fm_slots();
                return fm->buttons[j].key;
            }
        }
    }
    UNSET_SCREEN_FM(fm);
    active_fm = save;
    init_fm_slots();
    return n;
}
