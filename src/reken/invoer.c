/* invoer.c: C:\WORK\REKENM\PROG\invoer.c, 0x17f77-0x18a9c: the entry fields of the exercise screens
   (invoer = input). addtoform makes a field of each run of '?' in a text; handleform lets the pupil
   type in them until Enter, Stop or Help. */

#include "reken.h"

#define STOP_SOUND(track)       if (geluid) stop_track_fx(track)
#define PLAY_SOUND(track, n)    if (geluid) play_track(track, n, 64)

/* ---- _DATA 0x45c3c-0x45d61 ------------------------------------------------------------------- */

/* the ten number buttons, 1..9 and 0: animation and place */
int buttonanim[10] = { 33, 34, 35, 36, 37, 38, 39, 40, 41, 42 };                 /* 0x45c3c */
int buttonxpos[10] = { 17, 105, 193, 281, 369, 61, 149, 237, 325, 413 };         /* 0x45c64 */
int buttonypos[10] = { 351, 351, 351, 351, 351, 416, 416, 416, 416, 416 };       /* 0x45c8c */

/* the same for the numeric keypad, scan codes 0x47..0x52; 0 = a key that is not a digit */
int numbuttonanim[12] = { 39, 40, 41, 0, 36, 37, 38, 0, 33, 34, 35, 42 };        /* 0x45cb4 */
int numbuttonxpos[12] = { 149, 237, 325, 0, 281, 369, 61, 0, 17, 105, 193, 413 };
int numbuttonypos[12] = { 416, 416, 416, 0, 351, 351, 416, 0, 351, 351, 351, 416 };

unsigned char color1 = 2;               /* 0x45d44: the cursor's */
unsigned char color2 = 3;               /* 0x45d45: the field's */
int  nmbofusedfields = 0;               /* 0x45d46 */
char nummertab[12] = { 0, 0, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0' }; /* 0x45d4a */
char nummertab1[12] = { '7', '8', '9', 0, '4', '5', '6', 0, '1', '2', '3', '0' };  /* 0x45d56 */

/* ---- _BSS ------------------------------------------------------------------------------------ */

extern struct field form[20];           /* 0x5c10c */

/* ---- 0x17f7b -------------------------------------------------------------------------------- */

void setboxcolor(unsigned char c)
{
    color2 = c;
}

/* ---- 0x17f81 -------------------------------------------------------------------------------- */

void setcursorcolor(unsigned char c)
{
    color1 = c;
}

/* ---- 0x17f87 -------------------------------------------------------------------------------- */

int getfreefield(void)
{
    int i = 0;

    while (i < 20 && form[i].x != -1)
        i++;
    if (i == 20)
        return -1;
    return i;
}

/* ---- 0x17fb2 -------------------------------------------------------------------------------- */

/* the '?'s in s become spaces */
void addtoform(int x, int y, char *s, int *result)
{
    struct ascii_set *set = get_current_ascii_set();
    int n = strlen(s);
    int i = 0;
    int field, len;

    while (i != n) {
        field = getfreefield();
        len = 0;
        while (*s != '?' && i != n) {
            i++;
            s++;
        }
        if (i != n)
            form[field].x = x + i * set->xsize;
        while (*s == '?' && i != n) {
            i++;
            len++;
            *s++ = ' ';
        }
        if (i != n || len) {
            form[field].type = 1;
            form[field].maxlen = len;
            form[field].result = result;
            form[field].y = y;
            nmbofusedfields++;
        }
    }
}

/* ---- 0x18062 -------------------------------------------------------------------------------- */

void clearform(void)
{
    int i;

    for (i = 0; i < 20; i++) {
        form[i].x = -1;
        form[i].y = -1;
        form[i].maxlen = -1;
        form[i].result = NULL;
        strcpy(form[i].text, "");
    }
    nmbofusedfields = 0;
}

/* ---- 0x180af -------------------------------------------------------------------------------- */

/* takes the cursor off place old (when it moved) and draws it at pos */
void showcursor(int field, int pos, int old)
{
    char s[2] = " ";
    struct ascii_set *set = get_current_ascii_set();
    int len = strlen(form[field].text);

    if (old != pos && old != form[field].maxlen) {
        if (len && len > old)
            s[0] = form[field].text[old];
        SET_ASCII_BK_COLOR(color2);
        pixel_printf(form[field].x + old * set->xsize, form[field].y, s);
    }
    if (pos < form[field].maxlen) {
        s[0] = '_';
        if (len && len > pos)
            s[0] = form[field].text[pos];
        SET_ASCII_BK_COLOR(color1);
        pixel_printf(form[field].x + pos * set->xsize, form[field].y, s);
        SET_ASCII_BK_COLOR(color2);
    }
}

/* ---- 0x181de -------------------------------------------------------------------------------- */

/* leaves field old, storing its number, and enters field new; returns the cursor's place */
int setactivefield(int new, int old)
{
    char s[12];
    int n;

    if (old != new) {
        n = strlen(form[old].text);
        strcpy(s, form[old].text);
        for (; n < form[old].maxlen; n++)
            strcat(s, " ");
        SET_ASCII_BK_COLOR(color2);
        pixel_printf(form[old].x, form[old].y, s);
        *form[old].result = atoi(form[old].text);
    }
    n = strlen(form[new].text);
    strcpy(s, form[new].text);
    for (; n < form[new].maxlen; n++)
        strcat(s, " ");
    SET_ASCII_BK_COLOR(color2);
    pixel_printf(form[new].x, form[new].y, s);
    showcursor(new, strlen(form[new].text), strlen(form[new].text));
    return strlen(form[new].text);
}

/* ---- 0x1838d -------------------------------------------------------------------------------- */

void draweditblocks(int active)
{
    char s[12];
    int n, i;

    for (i = 0; i < nmbofusedfields; i++) {
        n = strlen(form[i].text);
        strcpy(s, form[i].text);
        for (; n < form[i].maxlen; n++)
            strcat(s, " ");
        if (i == active)
            SET_ASCII_BK_COLOR(color1);
        else
            SET_ASCII_BK_COLOR(color2);
        pixel_printf(form[i].x, form[i].y, s);
    }
}

/* ---- 0x1847e -------------------------------------------------------------------------------- */

/* keys by scan code: 0x1f S (stop), 0x23 H (help), 0x1c Enter, 0x18 O (OK), 0x0f Tab, 0x0e
   Backspace, 0x14 T (terug) */
/* differs: 4 rows, one cause in two places. The game loads old (EBX = pos) before the pixel_printf in
   the two digit loops (0x1872b, 0x18894); here it comes after it. Same length. The locals' order and
   the one `old` for both the digit loops and Tab are needed: a variable each gives 1,547 bytes.
   Tried (2026-12-23): `old = pos` at every place before the call, 5 spellings of the increment, 9
   conventions and prototypes for pixel_printf. Taking the address of pos does put the load right, but
   then pos gets another stack slot in all of about 500 declaration orders (55 rows or more).
   Also no help: `int pos[1]` (still 4 rows, in 4 of 330 orders); 288 impossible tests around the call
   (4 rows or more); pos[1] or &pos with a hidden use of the address: the load is right, but the
   length is not (53 rows or more in 312 orders). */
void handleform(void)
{
    int i;
    struct ascii_set *set;
    int field, old;
    int bk;
    char s[2] = " ";
    int fg, pos;

    set = get_current_ascii_set();
    fg = get_ascii_fg_color();
    bk = get_ascii_bk_color();
    field = 0;
    pos = 0;
    draweditblocks(0);
    pos = setactivefield(0, 0);
    for (;;) {
        handle_mouse();
        if (KEYISPRESSED(0x1f)) {
            *form[field].result = -1;
            break;
        }
        KEYISPRESSED(0x44);
        if (KEYISPRESSED(0x23)) {
            *form[field].result = -2;
            STOP_SOUND(0);
            handlebuttondown(17, 564, 3);
            break;
        }
        if (KEYISPRESSED(0x1c) || KEYISPRESSED(0x18)) {
            if (strlen(form[field].text)) {
                STOP_SOUND(0);
                PLAY_SOUND(0, 7);
                handlebuttondown(18, 502, 424);
                *form[field].result = atoi(form[field].text);
                handlebuttonup(18, 502, 424);
                break;
            }
            STOP_SOUND(0);
            PLAY_SOUND(0, 2);
            while (KEYISPRESSED(0x1c) || KEYISPRESSED(0x18))
                ;
        }
        for (i = 2; i < 12; i++) {
            if (KEYISPRESSED(i)) {
                if (pos < form[field].maxlen) {
                    STOP_SOUND(0);
                    PLAY_SOUND(0, 0);
                    handlebuttondown(buttonanim[i - 2], buttonxpos[i - 2], buttonypos[i - 2]);
                    s[0] = nummertab[i];
                    strcat(form[field].text, s);
                    old = pos;
                    pixel_printf(form[field].x, form[field].y, form[field].text);
                    pos++;
                    showcursor(field, pos, old);
                    handlebuttonup(buttonanim[i - 2], buttonxpos[i - 2], buttonypos[i - 2]);
                } else {
                    STOP_SOUND(0);
                    PLAY_SOUND(0, 2);
                }
                while (KEYISPRESSED(i))
                    ;
            }
        }
        for (i = 0x47; i < 0x53; i++) {
            if (KEYISPRESSED(i) && nummertab1[i - 0x47]) {
                if (pos < form[field].maxlen) {
                    STOP_SOUND(0);
                    PLAY_SOUND(0, 0);
                    handlebuttondown(numbuttonanim[i - 0x47], numbuttonxpos[i - 0x47], numbuttonypos[i - 0x47]);
                    s[0] = nummertab1[i - 0x47];
                    strcat(form[field].text, s);
                    old = pos;
                    pixel_printf(form[field].x, form[field].y, form[field].text);
                    pos++;
                    showcursor(field, pos, old);
                    handlebuttonup(numbuttonanim[i - 0x47], numbuttonxpos[i - 0x47], numbuttonypos[i - 0x47]);
                } else {
                    STOP_SOUND(0);
                    PLAY_SOUND(0, 2);
                }
                while (KEYISPRESSED(i))
                    ;
            }
        }
        if (KEYISPRESSED(0x0f)) {
            old = field;
            field++;
            if (field == nmbofusedfields)
                field = 0;
            pos = setactivefield(field, old);
            while (KEYISPRESSED(0x0f))
                ;
        }
        if (KEYISPRESSED(0x0e) || KEYISPRESSED(0x14)) {
            if (pos > 0) {
                STOP_SOUND(0);
                STOP_SOUND(1);
                PLAY_SOUND(0, 7);
                PLAY_SOUND(1, 6);
                handlebuttondown(19, 502, 368);
                pos--;
                form[field].text[pos] = 0;
                pixel_printf(form[field].x + pos * set->xsize, form[field].y, " ");
                showcursor(field, pos, pos + 1);
                handlebuttonup(19, 502, 368);
            } else {
                STOP_SOUND(0);
                PLAY_SOUND(0, 2);
            }
            while (KEYISPRESSED(0x0e) || KEYISPRESSED(0x14))
                ;
        }
    }
    SET_ASCII_FG_COLOR(fg);
    SET_ASCII_BK_COLOR(bk);
}
