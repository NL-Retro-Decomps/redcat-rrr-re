/* module1.c: C:\WORK\REKENM\PROG\module1.c, 0x110e2-0x11fcb: "Handig rekenen", sums that go quicker
   by splitting or swapping numbers. */

#include "reken.h"

/* ---- _DATA 0x45060-0x453fb ------------------------------------------------------------------- */

static struct button m1_buttons[] = {          /* 0x45060 */
    { 1, 5, 0x0b, 1, 413, 416, 469, 472 },   /* the digits: 0 */
    { 1, 5, 0x02, 1,  17, 351,  73, 407 },   /* 1 */
    { 1, 5, 0x03, 1, 105, 351, 161, 407 },
    { 1, 5, 0x04, 1, 193, 351, 249, 407 },
    { 1, 5, 0x05, 1, 281, 351, 337, 407 },
    { 1, 5, 0x06, 1, 369, 351, 425, 407 },
    { 1, 5, 0x07, 1,  61, 416, 117, 472 },
    { 1, 5, 0x08, 1, 149, 416, 205, 472 },
    { 1, 5, 0x09, 1, 237, 416, 293, 472 },
    { 1, 5, 0x0a, 1, 325, 416, 381, 472 },   /* 9 */
    { 1, 5, 0x23, 1, 564,   3, 632,  33 },   /* H: help */
    { 1, 5, 0x0e, 1, 502, 368, 634, 416 },   /* Backspace */
    { 1, 5, 0x1c, 1, 502, 424, 634, 472 },   /* Enter */
    { 1, 5, 0x1f, 1,  10,   6,  78,  35 },   /* S: stop */
    { 0 }
};

short plusmintab[2]    = { 1, -1 };                             /* 0x451aa */
short maaltab[8]       = { 5, 10, 15, 100, 100, 100, 100, 100 };    /* 0x451ae */
short maaltabdelen[10] = { 5, 10, 5, 10, 5, 10, 5, 10, 5, 10 }; /* 0x451be */
short maaltabminus[6]  = { 10, 100, 100, 100, 100, 100 };       /* 0x451d2 */

/* per currentgroep (groep 6, 7, 8, 3, 4, 5): the ranges of the two numbers and how many entries of the table above to use */
struct minus {
    int van1, tot1;
    int van2, tot2;
    unsigned char n;
    unsigned char rest;                 /* +0x11: the second number is moved by less than this */
} m1minus[6] = {                        /* 0x451de */
    { 2, 10, 2, 10, 2, 0 },
    { 1, 30, 1, 30, 2, 2 },
    { 1, 30, 1, 30, 3, 4 },
    { 3, 10, 3, 10, 1, 1 },
    { 3, 10, 3, 10, 1, 1 },
    { 3, 30, 3, 30, 1, 1 }
};

struct delen {
    int van1, tot1;
    int van2, tot2;
    unsigned char n;
} m1delen[6] = {                        /* 0x4524a */
    { 1,  6, 2, 10, 2 },
    { 8, 20, 4, 20, 3 },
    { 8, 20, 4, 20, 3 },
    { 1,  4, 1,  5, 1 },
    { 1,  4, 1,  5, 1 },
    { 2,  8, 2,  6, 1 }
};

struct optellen {
    int van, tot;
    unsigned char n;
} m1optellen[12] = {                    /* 0x452b0: two per currentgroep */
    {  3,  10, 2 }, { 20,  90, 2 },
    {  3,  20, 2 }, { 20, 200, 2 },
    {  8,  30, 2 }, { 20, 200, 3 },
    {  2,   6, 1 }, {  1,   6, 1 },
    {  2,  10, 1 }, {  1,  10, 1 },
    {  2,  30, 1 }, {  1,  30, 1 }
};

struct maal {
    int van1, tot1;
    int van2, tot2;
    unsigned char n;
    unsigned char rest;                 /* never read; named after m1minus's */
} m1maal[6] = {                         /* 0x4531c */
    { 2, 10, 2, 50, 2, 2 },
    { 2,  8, 1, 40, 2, 4 },
    { 2,  8, 1, 40, 3, 1 },
    { 1, 10, 1, 10, 1, 1 },
    { 1, 10, 1, 10, 1, 1 },
    { 3, 16, 1, 10, 1, 1 }
};

unsigned char maalrandomtabel[20] = {   /* 0x45388 */
    2, 3, 2, 4, 6, 5, 7, 8, 9, 4, 5, 6, 2, 5, 6, 3, 2, 4, 5, 3
};

/* the kinds of sum per currentgroep: 0 x, 1 :, 2 +, 3 -; -1 = none */
int m1operatortabel[6][4] = {           /* 0x4539c */
    { 0, 1, 2, 3 },
    { 0, 1, 2, 3 },
    { 0, 1, 2, 3 },
    { 2, 3, -1, -1 },
    { 0, 2, 3, -1 },
    { 0, 1, 2, 3 }
};

/* ---- _BSS, not laid out here ----------------------------------------------------------------- */

char m1string[200];              /* 0x5371c: the sum */
int  m1antwoord;                 /* 0x537e4: its answer */
int  m1goed;                     /* 0x537e8: good answers */

/* The sums below draw two or three random numbers in one expression. C leaves the order open, and it
   decides which sum comes out; these fix the one Watcom's code has: EERST_L draws its left operand
   first, EERST_R and MIN_R (a - b) their right one. Checked by port/tools/check_reken.py. */
#ifdef PORT
static int trek, trek2;
#define EERST_L(a, b)   (trek = (a), trek * (b))
#define EERST_R(a, b)   (trek = (b), (a) * trek)
#define MIN_R(a, b)     (trek2 = (b), (a) - trek2)
#else
#define EERST_L(a, b)   (a) * (b)
#define EERST_R(a, b)   (a) * (b)
#define MIN_R(a, b)     (a) - (b)
#endif

/* ---- 0x110e2 -------------------------------------------------------------------------------- */

void m1drawgamebuttons(void)
{
    teken_frame(42, 0, 413, 416);
    teken_frame(33, 0, 17, 351);
    teken_frame(34, 0, 105, 351);
    teken_frame(35, 0, 193, 351);
    teken_frame(36, 0, 281, 351);
    teken_frame(37, 0, 369, 351);
    teken_frame(38, 0, 61, 416);
    teken_frame(39, 0, 149, 416);
    teken_frame(40, 0, 237, 416);
    teken_frame(41, 0, 325, 416);
    teken_frame(32, 0, 8, 168);
}

/* 0x111db */
void m1redrawbuttons(void)
{
    teken_frame(32, 0, 8, 168);
}

/* 0x111e0: van up to tot - 1 */
int getrand(short van, short tot)
{
    return rand() % (tot - van) + van;
}

/* 0x1122e */
void genereeroptelsom(unsigned char soort)
{
    int getal[4];

    soort += soort;
    switch (soort / 2) {
    case 3:
    case 4:
    case 5:
        getal[0] = getrand(m1optellen[soort].van, m1optellen[soort].tot);
        getal[1] = getrand(m1optellen[soort + 1].van, m1optellen[soort + 1].tot);
        sprintf(m1string, "%d + %d = ", getal[0], getal[1]);
        m1antwoord = getal[0] + getal[1];
        break;
    case 0:
    case 1:
    case 2:
        switch (rand() % 2) {
        case 0:
            getal[0] = EERST_R(getrand(m1optellen[soort].van, m1optellen[soort].tot), maaltab[rand() % m1optellen[soort].n]);
            getal[2] = EERST_R(getrand(m1optellen[soort].van, m1optellen[soort].tot), maaltab[rand() % m1optellen[soort].n]);
            getal[3] = getal[0] - (rand() % (getal[0] - 5) + 2);
            getal[0] = abs(getal[3] - getal[0]);
            getal[1] = getal[2] - (rand() % (getal[2] - 5) + 2);
            getal[2] = abs(getal[1] - getal[2]);
            switch (rand() % 4) {
            case 0:
                sprintf(m1string, "%d + %d + %d + %d = ", getal[0], getal[1], getal[2], getal[3]);
                break;
            case 1:
                sprintf(m1string, "%d + %d + %d + %d = ", getal[1], getal[0], getal[3], getal[2]);
                break;
            case 2:
                sprintf(m1string, "%d + %d + %d + %d = ", getal[2], getal[3], getal[1], getal[0]);
                break;
            case 3:
                sprintf(m1string, "%d + %d + %d + %d = ", getal[3], getal[2], getal[0], getal[1]);
                break;
            }
            m1antwoord = getal[0] + getal[1] + getal[2] + getal[3];
            break;
        case 1:
            getal[0] = EERST_L(maaltab[rand() % m1optellen[soort + 1].n], getrand(m1optellen[soort + 1].van, m1optellen[soort + 1].tot));
            getal[1] = getal[0] - (rand() % (getal[0] - 5) + 2);
            getal[3] = abs(getal[0] - getal[1]);
            sprintf(m1string, "%d + %d = ", getal[3], getal[1]);
            m1antwoord = getal[3] + getal[1];
            break;
        }
        break;
    }
}

/* 0x11496 */
void genereermaalsom(unsigned char soort)
{
    int getal[2];

    switch (soort) {
    case 4:
    case 5:
        getal[0] = getrand(m1maal[soort].van1, m1maal[soort].tot1);
        getal[1] = getrand(m1maal[soort].van2, m1maal[soort].tot2);
        if (getal[1] <= 0) getal[1] = 1;
        sprintf(m1string, "%d x %d = ", getal[0], getal[1]);
        m1antwoord = getal[0] * getal[1];
        break;
    case 0:
        getal[0] = maalrandomtabel[rand() % 20];
        getal[1] = EERST_L(maaltab[rand() % m1maal[soort].n], getrand(m1maal[soort].van2, m1maal[soort].tot2));
        sprintf(m1string, "%d x %d = ", getal[0], getal[1]);
        m1antwoord = getal[0] * getal[1];
        break;
    case 1:
        getal[0] = getrand(m1maal[soort].van1, m1maal[soort].tot1) + getrand(m1maal[soort].van1, m1maal[soort].tot1);
        getal[1] = EERST_L(maaltab[rand() % m1maal[soort].n], getrand(m1maal[soort].van2, m1maal[soort].tot2));
        sprintf(m1string, "%d x %d = ", getal[0], getal[1]);
        m1antwoord = getal[0] * getal[1];
        break;
    case 2:
        getal[0] = getrand(m1maal[soort].van1, m1maal[soort].tot1) + getrand(m1maal[soort].van1, m1maal[soort].tot1);
        getal[1] = EERST_L(maaltab[rand() % m1maal[soort].n], getrand(m1maal[soort].van2, m1maal[soort].tot2));
        sprintf(m1string, "%d x %d = ", getal[0], getal[1]);
        m1antwoord = getal[0] * getal[1];
        break;
    }
}

/* 0x11619 */
void genereerdeelsom(unsigned char soort)
{
    int a, b, c;

    switch (soort) {
    case 4:
    case 5:
        a = getrand(m1delen[soort].van1, m1delen[soort].tot1);
        b = getrand(m1delen[soort].van2, m1delen[soort].tot2);
        c = a * b;
        sprintf(m1string, "%d : %d = ", c, b);
        m1antwoord = c / b;
        break;
    case 0:
        a = getrand(m1delen[soort].van1, m1delen[soort].tot1);
        b = getrand(m1delen[soort].van2, m1delen[soort].tot2);
        c = a * b * maaltabdelen[rand() % m1delen[soort].n];
        sprintf(m1string, "%d : %d = ", c, b);
        m1antwoord = c / b;
        break;
    case 1:
    case 2:
        a = getrand(m1delen[soort].van1, m1delen[soort].tot1);
        b = EERST_R(getrand(m1delen[soort].van2, m1delen[soort].tot2), maaltabdelen[rand() % m1delen[soort].n + 1]);
        c = a * b;
        sprintf(m1string, "%d : %d = ", c, b);
        m1antwoord = c / b;
        break;
    }
}

/* 0x1179e. The first number's correction is multiplied by 0: the original calls rand() twice and drops
   the result (0x118b6, 0x1198d) */
void genereerminussom(unsigned char soort)
{
    int getal[2];
    int pm[2];

    switch (soort) {
    case 3:
    case 4:
    case 5:
        getal[0] = getrand(m1minus[soort].van1, m1minus[soort].tot1);
        getal[1] = getrand(m1minus[soort].van2, m1minus[soort].tot2);
        if (getal[0] == getal[1]) getal[1] -= rand() % 2 + 1;
        if (getal[0] > getal[1]) {
            sprintf(m1string, "%d - %d = ", getal[0], getal[1]);
            m1antwoord = getal[0] - getal[1];
        } else {
            sprintf(m1string, "%d - %d = ", getal[1], getal[0]);
            m1antwoord = getal[1] - getal[0];
        }
        break;
    case 0:
        getal[0] = EERST_L(maaltabminus[rand() % m1minus[soort].n], getrand(m1minus[soort].van1, m1minus[soort].tot1));
        getal[1] = EERST_R(getrand(m1minus[soort].van2, m1minus[soort].tot2), maaltabminus[rand() % m1minus[soort].n]);
        if (getal[0] == getal[1]) getal[1] += 5;
        if (getal[0] > getal[1]) {
            sprintf(m1string, "%d - %d = ", getal[0], getal[1]);
            m1antwoord = getal[0] - getal[1];
        } else {
            sprintf(m1string, "%d - %d = ", getal[1], getal[0]);
            m1antwoord = getal[1] - getal[0];
        }
        break;
    case 1:
        getal[0] = MIN_R(EERST_L(maaltabminus[rand() % m1minus[soort].n], getrand(m1minus[soort].van1, m1minus[soort].tot1)),
                         EERST_L(rand() % m1minus[soort].rest, plusmintab[rand() % 2]) * 0);
        getal[1] = MIN_R(EERST_R(getrand(m1minus[soort].van2, m1minus[soort].tot2), maaltabminus[rand() % m1minus[soort].n]),
                         EERST_L(EERST_L(rand() % m1minus[soort].rest, plusmintab[rand() % 2]), rand() % 2));
        if (getal[0] == getal[1]) getal[1] -= 5;
        if (getal[0] > getal[1]) {
            sprintf(m1string, "%d - %d = ", getal[0], getal[1]);
            m1antwoord = getal[0] - getal[1];
        } else {
            sprintf(m1string, "%d - %d = ", getal[1], getal[0]);
            m1antwoord = getal[1] - getal[0];
        }
        break;
    case 2:
        getal[0] = MIN_R(EERST_L(maaltabminus[rand() % m1minus[soort].n + 1], getrand(m1minus[soort].van1, m1minus[soort].tot1)),
                         EERST_L(rand() % m1minus[soort].rest, plusmintab[rand() % 2]) * 0);
        getal[1] = MIN_R(EERST_R(getrand(m1minus[soort].van2, m1minus[soort].tot2), maaltabminus[rand() % m1minus[soort].n]),
                         EERST_L(rand() % m1minus[soort].rest, plusmintab[rand() % 2]));
        if (getal[0] == getal[1]) getal[1] -= 5;
        if (getal[0] > getal[1]) {
            sprintf(m1string, "%d - %d = ", getal[0], getal[1]);
            m1antwoord = getal[0] - getal[1];
        } else {
            sprintf(m1string, "%d - %d = ", getal[1], getal[0]);
            m1antwoord = getal[1] - getal[0];
        }
        break;
    }
}

/* 0x11a6a: the spoken help; Stop, Enter or S ends it */
void playmodule1help(void)
{
    if (playsample(3, 1)) return;
    if (playsample(4, 1)) return;
    if (playsample(5, 1)) return;
    if (playsample(6, 1)) return;
    teken_frame(32, 0, 8, 168);
    buffer_printf(xvga_screen, scr_x_size, scr_y_size, centerxstring("2 + 7 + 8 + 3 = ?", 624) + 8,
                  centerystring(168) + 168, "2 + 7 + 8 + 3 = ?");
    xvga_do_screen_update();
    if (playsample(7, 1)) return;
    if (playsample(8, 1)) return;
    if (playsample(9, 1)) return;
    if (playsample(10, 1)) return;
    teken_frame(32, 0, 8, 168);
    buffer_printf(xvga_screen, scr_x_size, scr_y_size, centerxstring("2 + 8  +  7 + 3 = ?", 624) + 8,
                  centerystring(168) + 168, "2 + 8 = ?    7 + 3 = ?");
    xvga_do_screen_update();
    if (playsample(11, 1)) return;
    teken_frame(32, 0, 8, 168);
    buffer_printf(xvga_screen, scr_x_size, scr_y_size, centerxstring("10 + 10 = ?", 624) + 8,
                  centerystring(168) + 168, "10 + 10 = ?");
    xvga_do_screen_update();
    if (playsample(12, 1)) return;
    if (playsample(13, 1)) return;
    teken_frame(32, 0, 8, 168);
    buffer_printf(xvga_screen, scr_x_size, scr_y_size, centerxstring("10 + 10 = 20", 624) + 8,
                  centerystring(168) + 168, "10 + 10 = 20");
    xvga_do_screen_update();
    playsample(14, 1);
}

/* 0x11cfd: asks the sum in m1string; n = sums left */
void handlemodule1(int n)
{
    char s[40];
    int antwoord;
    int x, y;
    int klaar = 0;
    unsigned i;

    SET_MOUSE_OFF();
    showsommenleft(n);
    m1redrawbuttons();
    bepaalprijs();
    xvga_do_screen_update();
    get_current_ascii_set();
    clearform();
    itoa(m1antwoord, s, 10);
    for (i = 0; i < strlen(s); i++)
        strcat(m1string, "?");
    while (!klaar) {
        x = centerxstring(m1string, 624) + 8;
        y = centerystring(168) + 168;
        addtoform(x, y, m1string, &antwoord);
        pixel_printf(x, y, "%s", m1string);
        SET_MOUSE_ON();
        handleform();
        SET_MOUSE_OFF();
        if (antwoord == -2) {
            teken_frame(32, 0, 8, 168);
            xvga_do_screen_update();
            playmodule1help();
            teken_frame(32, 0, 8, 168);
            handlebuttondown(17, 564, 3);
            showtitel();
            xvga_do_screen_update();
        } else
            klaar = 1;
    }
    if (antwoord == -1)
        DO_USER_EXIT(42);
    if (antwoord == m1antwoord) {
        goedantwoord();
        m1goed++;
    } else
        foutantwoord();
    xvga_do_screen_update();
    SET_MOUSE_ON();
}

/* 0x11ea2: eight sums */
void genereermodule1som(void)
{
    int i, n;

    m1goed = n = 0;
    for (i = 0; i < 4; i++)
        if (m1operatortabel[currentgroep][i] != -1)
            n++;
    for (i = 8; i; i--) {
        switch (m1operatortabel[currentgroep][rand() % n]) {
        case 2:
            genereeroptelsom(currentgroep);
            break;
        case 3:
            genereerminussom(currentgroep);
            break;
        case 1:
            genereerdeelsom(currentgroep);
            break;
        case 0:
            genereermaalsom(currentgroep);
            break;
        }
        handlemodule1(i);
    }
    save_somdata(overdracht.names[0], currentmodule - 1, 8, m1goed);
    SET_MOUSE_ON();
}

/* 0x11f49 */
void initmodule1(void)
{
    load_pcx_file("mod_124.pcx", 15);
    xvga_store_screen();
    currentmodule = 1;
    restorecenter_teken_frame(13, 0, 51, 83);
    m1drawgamebuttons();
    drawmainbuttons();
    handlestatus();
    showsommenleft(8);
    xvga_do_screen_update();
    SET_MOUSE_OFF();
    playintrosamples();
    SET_MOUSE_ON();
    setboxcolor(0x36);
    setcursorcolor(0x90);
    ACTIVATE_BUTTONS(m1_buttons);
}
