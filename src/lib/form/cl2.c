/* src/lib/cl2.c - Davilex's cl2.c (its name is in the messages): choice lists, forms where a field is chosen instead of
   filled in. RRRMENU.EXE's 0x225f6-0x22fe2. Names from RKLEUR.EXE's debug info; alloc_cl is a changed copy of alloc_fm. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "form.h"

fm_s    *question_cl = NULL;                    /* 0x45d24 */
field_s *xvga_question_flds = NULL;             /* 0x45d28 */

/* 0x225f6 */
int cl_goto_field(fm_s *fm, int d)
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

/* 0x22643 */
int cl_first_field(fm_s *fm)
{
    field_s *f = fm->fields;
    int i;

    for (i = 0; i < fm->n; f++, i++)
        if (!ignore_fieldp(f))
            return i;
    return fm->cur;
}

/* 0x22674 */
int cl_last_field(fm_s *fm)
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

/* 0x226a9: let the user choose one of the texts (a list that ends with NULL); -1: none */
int do_question(char *title, char **texts, int unused)
{
    int w = 15, h = 2;
    int i, n;
    char **p;

    for (i = 0, p = texts; *p; p++, i++) {
        if (i > 20) {
            fatal_exit("te veel velden in question in %s : %d", "cl2.c", 98);
            return 100;
        }
    }
    n = i;
    xvga_question_flds = malloc(n * sizeof(field_s) + 2);
    if (!xvga_question_flds) {
        fatal_exit("te weinig geheugen onder DOS in %s : %d", "cl2.c", 106);
        return 2000;
    }
    h += calc_nr_of_lines(0, w, title);
    for (i = 0; i < n; i++) {
        xvga_question_flds[i].prompt = NULL;
        xvga_question_flds[i].text = texts[i];
        xvga_question_flds[i].w = strlen2(texts[i]);
        if (xvga_question_flds[i].w > w)
            w = xvga_question_flds[i].w;
        xvga_question_flds[i].x = -1;
        xvga_question_flds[i].y = h + i;
    }
    xvga_question_flds[i].text = NULL;
    question_cl = alloc_cl(title, xvga_question_flds, NULL);
    if (!question_cl) {
        free(xvga_question_flds);
        fatal_exit("te weinig geheugen onder DOS in %s : %d", "cl2.c", 127);
        return 2000;
    }
    if (handle_cl(question_cl) >= 0) {
        n = question_cl->cur;
        free(xvga_question_flds);
        free(question_cl);
        return n;
    }
    free(xvga_question_flds);
    free(question_cl->wn);
    free(question_cl);
    return -1;
}

/* 0x2283c */
fm_s *alloc_cl(char *title, field_s *fields, button_s *buttons)
{
    int nb = 0;
    int w = 6, h = 2;
    int i, x, d, j, l;
    int a, b, c;
    fm_s *fm;
    field_s *f;

    fm = malloc(sizeof(fm_s));
    if (!fm)
        fatal_exit("te weinig geheugen onder DOS in %s : %d", "cl2.c", 160);
    fm->wn = malloc(sizeof(wn_t));
    if (!fm->wn)
        fatal_exit("te weinig geheugen onder DOS in %s : %d", "cl2.c", 164);
    fm->fields = fields;
    for (i = 0; fm->fields[i].text; i++) {
        if (image_fieldp(&fm->fields[i])) {
            h *= xvga_ascii_ysize;
            w = (w - 2) * xvga_ascii_xsize;
        }
        f = &fm->fields[i];
        x = f->x;
        l = f->w;
        if (w < x + l + 4) {
            l += x + 2;
            if (f->prompt) {
                l += strlen2(f->prompt);
                f = &fm->fields[i];            /* again: the original computes it twice */
            }
            w = l + image_fieldp(f) * xvga_ascii_xsize;
        }
        if (fm->fields[i].y + fm->fields[i].h >= h)
            h = fm->fields[i].y + fm->fields[i].h;
        if (image_fieldp(&fm->fields[i])) {
            w = (xvga_ascii_xsize + w - 1) / xvga_ascii_xsize + 1;
            h = (xvga_ascii_ysize + h - 1) / xvga_ascii_ysize + 1;
        }
    }
    fm->n = i;
    fm->cur = cl_first_field(fm);
    fm->title = title;
    h += calc_nr_of_lines(0, w, title);
    if (buttons) {
        h += 3;
        fm->buttons = buttons;
        if (init_mem_button(buttons) == 2000)
            fatal_exit("te weinig geheugen onder DOS in %s : %d", "cl2.c", 201);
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
    for (i = 0; i < fm->n; i++) {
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
        d = (scr_x_size - buttons[nb - 1].y2) / 2;
        for (j = 0; j < nb; j++) {
            buttons[j].y1 = buttons[j].y1 + d;
            buttons[j].y2 = buttons[j].y2 + d;
            buttons[j].x1 = buttons[j].x1 + (fm->wn->y + h - 3) * xvga_ascii_xsize;
            buttons[j].x2 = buttons[j].x2 + (fm->wn->y + h - 3) * xvga_ascii_xsize;
        }
    }
    return fm;
}

/* 0x22bca */
int calc_max_cl_buttons(fm_s *cl)
{
    int i;

    if (cl->buttons) {
        debugmsg(" buttons not NULL\n");
        for (i = 0; cl->buttons[i].used; i++)
            ;
        return i;
    }
    debugmsg(" buttons NULL\n");
    return 0;
}

/* 0x22c2e */
void set_cl(fm_s *fm)
{
    int i;

    SET_MOUSE_OFF();
    WN_SET(fm->wn, -1, -1);
    SET_ASCII_FG_COLOR(15);
    SET_ASCII_BK_COLOR(255);
    print_centered_wrapped(fm->wn->x + 1, fm->wn->y + 1, fm->wn->x + fm->wn->w, fm->title);
    for (i = 0; fm->fields[i].text; i++)
        if (fm->fields[i].type != 8 && fm->fields[i].prompt)
            SET_FIELD_PROMPT(&fm->fields[i]);
    for (i = 0; fm->fields[i].text; i++) {
        switch (fm->fields[i].type) {
        case 0:
        case 2:
        case 7:
            SET_FIELD_VAR(&fm->fields[i], 0);
            break;
        case 1:
        case 3:
        case 6:
            SET_FIELD_IMAGE(&fm->fields[i], 0);
            break;
        }
    }
    if (ignore_fieldp(&fm->fields[fm->cur]))
        fm->cur = cl_first_field(fm);
    SET_ACTIVE_FIELD_CL(&fm->fields[fm->cur]);
    if (fm->buttons) {
        ACTIVATE_BUTTONS(fm->buttons);
        show_active_buttons();
    } else
        ACTIVATE_BUTTONS(NULL);
    SET_MOUSE_ON();
}

/* 0x22d36 */
void unset_cl(fm_s *cl)
{
    SET_ASCII_BK_COLOR(255);
    SET_ASCII_FG_COLOR(14);
    WN_UNSET(cl->wn);
}

/* 0x22d5a: the chosen field, -1 (Esc, A) or the key of a button */
short handle_cl(fm_s *cl)
{
    int i;
    int j;
    int k;
    int r;
    int last;
    int first;
    int nb;
    int save;

    last = cl_last_field(cl);
    first = cl_first_field(cl);
    nb = calc_max_cl_buttons(cl);
    save = mouse_on;
    EMPTY_KEY_BUFFER();
    active_cl = cl;
    set_cl(cl);
    for (;;) {
        r = handle_mouse();
        if (r < 0) {
            k = abs(r) - 1;
            SET_FIELD_CL(&cl->fields[cl->cur]);
            cl->cur = k;
            SET_ACTIVE_FIELD_CL(&cl->fields[cl->cur]);
            goto cur;
        }
        if (KEYISPRESSED(0x41) || KEYISPRESSED(0x25)) {
cur:
            i = cl->cur;
            break;
        }
        if (KEYISPRESSED(1) || KEYISPRESSED(0x1e)) {
            while (KEYISPRESSED(1))
                ;
            i = -1;
            break;
        }
        if (KEYISPRESSED(0x1c)) {
            while (KEYISPRESSED(0x1c))
                ;
            i = cl->cur;
            break;
        }
        if (KEYISPRESSED(0x50) || KEYISPRESSED(0x51)) {
            EMPTY_KEY_BUFFER();
            WAITMILLISEC(40);
            SET_FIELD_CL(&cl->fields[cl->cur]);
            cl->cur = cl_goto_field(cl, 1);
            SET_ACTIVE_FIELD_CL(&cl->fields[cl->cur]);
        }
        if (KEYISPRESSED(0x48) || KEYISPRESSED(0x49)) {
            EMPTY_KEY_BUFFER();
            WAITMILLISEC(40);
            SET_FIELD_CL(&cl->fields[cl->cur]);
            cl->cur = cl_goto_field(cl, -1);
            SET_ACTIVE_FIELD_CL(&cl->fields[cl->cur]);
        }
        if (KEYISPRESSED(0x4f) && cl->cur != last) {
            EMPTY_KEY_BUFFER();
            WAITMILLISEC(40);
            SET_FIELD_CL(&cl->fields[cl->cur]);
            cl->cur = last;
            SET_ACTIVE_FIELD_CL(&cl->fields[cl->cur]);
        }
        if (KEYISPRESSED(0x47) && cl->cur != first) {
            EMPTY_KEY_BUFFER();
            WAITMILLISEC(40);
            SET_FIELD_CL(&cl->fields[cl->cur]);
            cl->cur = first;
            SET_ACTIVE_FIELD_CL(&cl->fields[cl->cur]);
        }
        for (j = 0; j < nb; j++) {
            if (KEYISPRESSED(active_cl->buttons[j].key)) {
                unset_cl(cl);
                active_cl = NULL;
                return cl->buttons[j].key;
            }
        }
    }
    unset_cl(cl);
    if (!save)
        SET_MOUSE_OFF();
    active_cl = NULL;
    return i;
}
