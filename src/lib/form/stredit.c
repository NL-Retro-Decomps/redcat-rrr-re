/* src/lib/stredit.c - Davilex's stredit.c (its name is in the messages): typing a text or a number in a field of a form
   (fm2.c). RRRMENU.EXE's 0x30b18-0x31aa4. Names from RKLEUR.EXE's debug info. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <bios.h>
#define STREDIT
#include "form.h"

int message(char *fmt, ...);

int sound_toggle = 0;                           /* 0x50074 */
int form_insert_cursor = '_';
int form_overwrite_cursor = '|';
int gcx = 0, gcy = 0;
int cursorx = 0, cursory = 0;
int cursor_char = '_';
int cursor_on = 1;
int num_edit_suffix = 2;                        /* 0x50098: digits after the point */
int str_insertmode = 1;

/* 0x30b18: -1 without a key; the character, or the scan code with bit 7 set */
int get_char(void)
{
    int c = -1;

    if (kbhit()) {
        c = _bios_keybrd(_KEYBRD_READ);
        if ((c & 0xff) == 0)
            return ((c >> 8) & 0xff) | 0x80;
        c &= 0xff;
    }
    return c;
}

/* 0x30b5a */
void set_form_cursor_char(int insert, int overwrite)
{
    if (insert < 0 || insert > 255)
        fatal_exit(" %s(%d) : illegal insert cursor char\n", "stredit.c", 93);
    if (overwrite < 0 || overwrite > 255)
        fatal_exit(" %s(%d) : illegal overwrite cursor char\n", "stredit.c", 96);
    form_insert_cursor = insert;
    form_overwrite_cursor = overwrite;
}

/* 0x30baa */
int init_fm_slots(void)
{
    return 0;
}

/* 0x30bad: where character `pos` of a field is on the screen */
int compute_xy(int pos, int x, int y, int x2, int y2)
{
    cursorx = x + pos % (x2 - x);
    cursory = y + pos / (x2 - x);
    if (cursory >= y2)
        cursory = y2 - 1;
    return y;
}

/* 0x30bed: fill the field with spaces up to its size */
int check_str(char *s, int w, int h)
{
    int n = 0;
    int i, j;

    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++) {
            if (s[n] == 0)
                s[n] = ' ';
            n++;
        }
    return 0;
}

/* 0x30c21: and take them away again */
int uncheck_str(char *s, int w, int h)
{
    int i = w * h - 1;
    int n = i;
    char *p = s + i;

    for (; n > 0; n--) {
        if (*p != ' ')
            break;
        *p = 0;
        p--;
    }
    return 0;
}

/* 0x30c42 */
int goto_xy(int x, int y, int x1, int y1, int w)
{
    return x - x1 + (y - y1) * w;
}

/* 0x30c50: n times character c */
void __pascal G_FILL_GAP(int x, int y, int n, int c)
{
    int top = xvga_ascii_ysize * y;

    gcx = x;
    gcy = y;
    while (--n != -1) {
        if (ascii_set[c])
            blt_char(screen_buf, ascii_set[c], gcx * xvga_ascii_xsize, top, xvga_ascii_xsize, xvga_ascii_ysize);
        gcx++;
    }
}

/* 0x30cca */
int display_string(int x, int y, int x2, int y2, char *s)
{
    int line = 0;
    int yy;
    int w = x2 - x;
    int len = strlen(s);
    int i;

    for (i = 0, yy = y; i < len; i += w) {
        yy++;
        scr_printf(x, y + line, "%-*.*s", w, w, s + i);
        line++;
        if (yy >= y2)
            return 0;
    }
    if (i - len > 0)
        G_FILL_GAP(x + i - len - 1, y + line, w - i + len, ' ');
    else if (y + line + 1 < y2)
        G_FILL_GAP(x, y + line + 1, w, ' ');
    return 0;
}

/* 0x30d6c */
void __pascal HANDLE_CURSOR(int x, int y, unsigned char c)
{
    if (c)
        scr_printf(x, y, "%c", c);
    else
        scr_printf(x, y, " ");
}

/* 0x30db1 */
int change_state1_to_state2(void)
{
    SET_MOUSE_ON();
    USE_KEYBUFFER(1);
    return 0;
}

/* 0x30dc6 */
int change_state2_to_state1(void)
{
    SET_MOUSE_OFF();
    EMPTY_KEY_BUFFER();
    USE_KEYBUFFER(0);
    if (screen_fm_toggle)
        SET_MOUSE_OFF();
    return 0;
}

/* 0x30dea: type a text of w * h characters. Returns handle_mouse's value below 0 (another field), -(field + 1) for
   the next or previous field (Tab), 0x1c for Enter, 1 for Esc, else 0 */
int scr_input2(short x, short y, short w, short h, char *s)
{
    /* e and j only steer the compiler's stack slot choice (MATCHING.md) */
    char redraw = 1;
    unsigned ticks = 0;
    int on = 0;
    int pos = 0;
    int size;
    int i;
    int j;
    int e;
    unsigned key;
    char *p;
    int r;

    if (x == -1)
        x = (current_screen_width - w) / 2;
    size = w * h;
    cursory = 0;
    cursorx = 0;
    while (pos < size - 1 && s[pos] != ' ' && s[pos])
        pos++;
    if (str_insertmode)
        cursor_char = '_';
    else
        cursor_char = '|';
    for (;;) {
        if (redraw) {
            SET_MOUSE_OFF();
            redraw = 0;
            display_string(x, y, x + w, (e = y + h), s);
            SET_MOUSE_ON();
        }
        do {
            check_str(s, w, h);
            r = handle_mouse();
            if (r) {
                EMPTY_KEY_BUFFER();
                if (r >= 0) {
                    if (r == 1) {
                        mouse_keys[r] = 0;
                        uncheck_str(s, w, h);
                        return 0;
                    }
                    mouse_keys[r] = 1;
                    uncheck_str(s, w, h);
                    return 0;
                }
                uncheck_str(s, w, h);
                return r;
            }
            if (ticks++ % 100 == 0) {
                compute_xy(pos, x, y, x + w, y + h);
                on = !on;
                if (on) {
                    HANDLE_CURSOR(cursorx, cursory, cursor_char);
                    WAITMILLISEC(10);
                } else
                    HANDLE_CURSOR(cursorx, cursory, s[pos]);
            }
            key = get_char();
        } while (key == -1);
        compute_xy(pos, x, y, x + w, y + h);
        HANDLE_CURSOR(cursorx, cursory, s[pos]);
        switch (key) {
        case 0xd2:
            str_insertmode = !str_insertmode;
            if (str_insertmode)
                cursor_char = form_insert_cursor;
            else
                cursor_char = form_overwrite_cursor;
            break;
        case 0xbb:
        case 0xbc:
        case 0xc0:
            EMPTY_KEY_BUFFER();
            uncheck_str(s, w, h);
            return 0;
        case 0xc4:
            message("String edit Beta Versie 2.0");
            break;
        case 0x1b:
            SET_MOUSE_OFF();
            EMPTY_KEY_BUFFER();
            uncheck_str(s, w, h);
            return 1;
        case 0xcb:
            if (pos > 0)
                pos--;
            break;
        case 0xcd:
            if (pos < strlen(s) && pos < size - 1)
                pos++;
            break;
        case 0xcf:
            while (pos < size - 1 && s[pos])
                pos++;
            break;
        case 0xc7:
            pos = 0;
            break;
        case 0xc9:
            if (cursory > y)
                pos = goto_xy(cursorx, cursory - 1, x, y, w);
            break;
        case 0xd1:
            if (cursory + 1 < y + h)
                pos = goto_xy(cursorx, cursory + 1, x, y, w);
            break;
        case 0xd3:
            p = s + pos;
            while (*p) {
                *p = p[1];
                p++;
            }
            redraw = 1;
            break;
        case 0:
            break;
        case 0xbd:
            break;
        case 0xbe:
            break;
        case 0xbf:
            break;
        case 0xc2:
            break;
        case 0xc3:
            break;
        case 0xd:
        case 0xc1:
            uncheck_str(s, w, h);
            return 0x1c;
        case 9:
            if (active_fm->cur < active_fm->n - 1) {
                EMPTY_KEY_BUFFER();
                uncheck_str(s, w, h);
                return -(active_fm->cur + 2);
            }
            EMPTY_KEY_BUFFER();
            uncheck_str(s, w, h);
            return -1;
        case 0x8f:
            if (active_fm->cur > 0) {
                EMPTY_KEY_BUFFER();
                uncheck_str(s, w, h);
                return -active_fm->cur;
            }
            EMPTY_KEY_BUFFER();
            uncheck_str(s, w, h);
            return -active_fm->n;
        case 8:
            if (pos)
                pos--;
            j = pos;
            pos = j;
            p = s + j;
            while (*p) {
                *p = p[1];
                p++;
            }
            redraw = 1;
            break;
        default:
            if (str_insertmode) {
                i = strlen(s) + 1;
                if (i >= size)
                    i = size - 1;
                while (i > pos) {
                    s[i] = s[i - 1];
                    i--;
                }
            }
            if (pos < size - 1)
                s[pos++] = key;
            else
                s[pos] = key;
            redraw = 1;
            check_str(s, w, h);
        }
    }
}

/* 0x313d8: read the number from the text and write it back in full */
void __pascal EXIT_NUM_EDIT(char *s, int w, int suffix, float *number)
{
    float f;
    char *end;

    f = strtod(s, &end);
    *number = f;
    sprintf(s, "%*.*f", w, suffix, f);
    if (screen_fm_toggle)
        SET_MOUSE_OFF();
}

/* 0x31427 */
void __pascal INIT_NUM_EDIT(char *s, int w, int suffix, float *number)
{
    float f;
    char *end;

    f = strtod(s, &end);
    *number = f;
    sprintf(s, "%-*.*f", w, suffix, f);
}

/* 0x31464: the same for a number */
int num_input2(int x, int y, int w, int h, char *s, float *number)
{
    char redraw = 1;
    unsigned ticks = 0;
    int pos = 0;
    int on = 0;
    int size, r, i;
    unsigned key;
    char *p, *end;

    INIT_NUM_EDIT(s, w, num_edit_suffix, number);
    if (str_insertmode)
        cursor_char = '_';
    else
        cursor_char = '|';
    if (x == -1)
        x = (current_screen_width - w) / 2;
    size = w * h;
    cursory = 0;
    cursorx = 0;
    for (;;) {
        if (redraw) {
            SET_MOUSE_OFF();
            redraw = 0;
            display_string(x, y, x + w, y + h, s);
            SET_MOUSE_ON();
        }
        do {
            check_str(s, w, h);
            r = handle_mouse();
            if (r) {
                if (r >= 0) {
                    if (r == 1) {
                        mouse_keys[r] = 0;
                        EXIT_NUM_EDIT(s, w, num_edit_suffix, number);
                        return 0;
                    }
                    mouse_keys[r] = 1;
                    EXIT_NUM_EDIT(s, w, num_edit_suffix, number);
                    return 0;
                }
                EXIT_NUM_EDIT(s, w, num_edit_suffix, number);
                return r;
            }
            if (ticks++ % 100 == 0) {
                compute_xy(pos, x, y, x + w, y + h);
                on = !on;
                if (on) {
                    HANDLE_CURSOR(cursorx, cursory, cursor_char);
                    WAITMILLISEC(10);
                } else
                    HANDLE_CURSOR(cursorx, cursory, s[pos]);
            }
            key = get_char();
        } while (key == -1);
        compute_xy(pos, x, y, x + w, y + h);
        HANDLE_CURSOR(cursorx, cursory, s[pos]);
        switch (key) {
        case 0xd3:
            i = pos;
            while (s[i]) {
                s[i] = s[i + 1];
                i++;
            }
            redraw = 1;
            break;
        case 0xd2:
            str_insertmode = !str_insertmode;
            if (str_insertmode)
                cursor_char = form_insert_cursor;
            else
                cursor_char = form_overwrite_cursor;
            break;
        case 0xbb:
        case 0xbc:
        case 0xc0:
            EMPTY_KEY_BUFFER();
            EXIT_NUM_EDIT(s, w, num_edit_suffix, number);
            return 0;
        case 0xc4:
            message("Number edit Beta  Versie 1.0 , value :%f", strtod(s, &end));
            break;
        case 0x1b:
            SET_MOUSE_OFF();
            EMPTY_KEY_BUFFER();
            EXIT_NUM_EDIT(s, w, num_edit_suffix, number);
            return 0;
        case 0xcb:
            if (pos > 0)
                pos--;
            break;
        case 0xcd:
            if (pos < strlen(s) && pos < size - 1)
                pos++;
            break;
        case 0xcf:
            while (pos < size - 1 && s[pos])
                pos++;
            break;
        case 0xc7:
            pos = 0;
            break;
        case 0xc9:
            if (cursory > y)
                pos = goto_xy(cursorx, cursory - 1, x, y, w);
            break;
        case 0xd1:
            if (cursory + 1 < y + h)
                pos = goto_xy(cursorx, cursory + 1, x, y, w);
            break;
        case 0xbd:
            break;
        case 0xbe:
            break;
        case 0xbf:
            break;
        case 0xc2:
            break;
        case 0xc3:
            break;
        case 0xd:
        case 0xc1:
            return 0;
        }
        switch (key) {
        case 9:
            if (active_fm->cur < active_fm->n - 1) {
                EXIT_NUM_EDIT(s, w, num_edit_suffix, number);
                return -(active_fm->cur + 2);
            }
            EXIT_NUM_EDIT(s, w, num_edit_suffix, number);
            return -1;
        case 0x8f:
            if (active_fm->cur > 0) {
                EXIT_NUM_EDIT(s, w, num_edit_suffix, number);
                return -active_fm->cur;
            }
            EXIT_NUM_EDIT(s, w, num_edit_suffix, number);
            return -active_fm->n;
        case 8:
            if (pos)
                pos--;
            i = pos;
            pos = i;
            p = s + i;
            while (*p) {
                *p = p[1];
                p++;
            }
            redraw = 1;
            break;
        case 0xd:
            if (cursory + 1 < y + h)
                pos = goto_xy(x, cursory + 1, x, y, w);
            else {
                EXIT_NUM_EDIT(s, w, num_edit_suffix, number);
                return 0;
            }
            break;
        case '.':
            if (!num_edit_suffix)
                goto wrong;
        case '-':
        case '0':
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
        case '8':
        case '9':
            if (str_insertmode) {
                i = strlen(s) + 1;
                if (i >= size)
                    i = size - 1;
                p = s + i;
                while (i > pos) {
                    *p = p[-1];
                    i--;
                    p--;
                }
            }
            if (pos < size - 1)
                s[pos++] = key;
            else
                s[pos] = key;
            redraw = 1;
            break;
        default:
wrong:
            putch(7);
            EMPTY_KEY_BUFFER();
        }
        check_str(s, w, h);
    }
}
