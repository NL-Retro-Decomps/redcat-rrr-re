/* module3.c: C:\WORK\REKENM\PROG\module3.c, 0x137d6-0x14fe3: a memory game. Every sum is on one card and
   its answer on another; first turn a sum, then the answer that goes with it. */

#include "reken.h"

/* ---- _DATA 0x4550c-0x457cb ------------------------------------------------------------------- */

static struct button m3_buttons[] = {          /* 0x4550c */
    { 1, 5, 0x39, 1 },                       /* the cards (space); initmodule3 sets the area */
    { 1, 5, 0x23, 1, 564, 3, 632, 33 },      /* H: help */
    { 1, 5, 0x1f, 1,  10, 6,  78, 35 },      /* S: stop */
    { 0 }
};

/* the ranges of the numbers, per currentgroep (groep 6, 7, 8, 3, 4, 5) */
struct bereik {
    int van, tot;
};
struct bereik m3optellen[6]  = { { 10, 30 }, { 10, 30 }, { 10, 30 }, { 1, 5 }, { 1, 10 }, { 1, 20 } };  /* 0x45564 */
struct bereik m3aftrekken[6] = { { 10, 30 }, { 10, 30 }, { 10, 30 }, { 1, 5 }, { 1, 10 }, { 1, 20 } };  /* 0x45594 */

struct bereik2 {
    int van1, tot1;
    int van2, tot2;
};
struct bereik2 m3maal[6] = {            /* 0x455c4 */
    { 1, 10, 10, 20 }, { 1, 10, 10, 20 }, { 1, 10, 10, 20 },
    { 1, 10,  1, 10 }, { 1, 10,  1, 10 }, { 1, 10,  1, 20 }
};
struct bereik2 m3delen[6] = {           /* 0x45624 */
    { 1,  6, 2, 10 }, { 1,  6, 2, 10 }, { 1, 6, 2, 10 },
    { 1, 10, 2,  5 }, { 1, 10, 2,  5 }, { 1, 6, 2,  8 }
};

/* the kinds of sum per currentgroep: 0 x, 1 :, 2 +, 3 -, -1 none */
int m3operatortabel[6][4] = {           /* 0x45684 */
    { 0, 1, 2, 3 }, { 0, 1, 2, 3 }, { 0, 1, 2, 3 },
    { 2, 3, -1, -1 }, { 0, 2, 3, -1 }, { 0, 1, 2, 3 }
};

/* how the cards lie, per currentgroep */
struct kaarten {
    int onrow, oncol;
    int x, y;
    int breedte, hoogte;
    int xspace, yspace;
} kaartentab[6] = {                     /* 0x456e4 */
    { 4, 5, 36,  70, 102, 67, 12, 12 },
    { 5, 6,  5,  55, 102, 67,  2,  2 },
    { 5, 6,  5,  55, 102, 67,  2,  2 },
    { 3, 4, 94, 102, 102, 67, 14, 12 },
    { 4, 4, 36, 102, 102, 67, 14, 12 },
    { 4, 5, 36,  70, 102, 67, 12, 12 }
};

/* the row of kaartentab in use */
int kaartjesonrow = 0;                  /* 0x457a4 */
int kaartjesoncol = 0;
int nmbofm3sommen = 0;                  /* 0x457ac: the number of cards, two per sum */
int kaartfirstxpos = 0;
int kaartfirstypos = 0;
int kaartbreedte = 0;
int kaarthoogte = 0;
int xspacekaarten = 2;
int yspacekaarten = 2;
int helpmode = 0;                       /* 0x457c8: the help is playing; it turns cards of its own */

/* ---- _BSS 0x53c88-0x5bcf3 -------------------------------------------------------------------- */

struct kaartje {
    char text[50];                      /* +0: the sum */
    int  antwoord;                      /* +0x32 */
    int  soort;                         /* +0x36: 0 = sum, 1 = answer, -1 = gone */
};

int  m3omgekeerd;                       /* 0x5bcf0: pairs turned */
int  m3goed;                            /* 0x5bcec */
int  kaartjesover;                      /* 0x5bce8: number of places in kaartjestabel */
struct kaartje backup_memory[100];      /* 0x5a640 */
struct kaartje memory[100];             /* 0x58f98 */
int  selectedkaartjes[2];               /* 0x58f90: the turned cards, -1 = none */
int  selectedxposkaartjes[2];           /* 0x58f88 */
char sommen3[100][100];                 /* 0x56878 */
int  selectedyposkaartjes[2];           /* 0x56870 */
int  somantwoord3[100];                 /* 0x566e0 */
int  backup_selectedkaartjes[2];        /* 0x566d8 */
int  getal3[4];                         /* 0x566c8 */
int  backup_somantwoord3[100];          /* 0x56538 */
char backup_sommen3[100][100];          /* 0x53e28 */
int  backup_selectedxposkaartjes[2];    /* 0x53e20 */
int  kaartjestabel[100];                /* 0x53c90: the places that have no card yet */
int  backup_selectedyposkaartjes[2];    /* 0x53c88 */

/* the screen position of the card in column x, row y */
#define KAARTX(x)   (kaartfirstxpos + (x) * (kaartbreedte + xspacekaarten))
#define KAARTY(y)   (kaartfirstypos + (y) * (kaarthoogte + yspacekaarten))

/* 0x137d6 */
int getrandm3(short van, short tot)
{
    return rand() % (tot - van) + van;
}

/* 0x137fa: sum n; the first argument is not used (always 2) */
void genereeroptelsomm3(int aantal, unsigned char n, unsigned char groep)
{
    getal3[0] = getrandm3(m3optellen[groep].van, m3optellen[groep].tot);
    getal3[1] = getrandm3(m3optellen[groep].van, m3optellen[groep].tot);
    sprintf(sommen3[n], "%d + %d", getal3[0], getal3[1]);
    somantwoord3[n] = getal3[0] + getal3[1];
}

/* 0x13869 */
void genereermaalsomm3(int aantal, unsigned char n, unsigned char groep)
{
    getal3[0] = getrandm3(m3maal[groep].van1, m3maal[groep].tot1);
    getal3[1] = getrandm3(m3maal[groep].van2, m3maal[groep].tot2);
    sprintf(sommen3[n], "%d x %d", getal3[0], getal3[1]);
    somantwoord3[n] = getal3[0] * getal3[1];
}

/* 0x138ce */
void genereerdeelsomm3(int aantal, unsigned char n, unsigned char groep)
{
    getal3[1] = getrandm3(m3delen[groep].van1, m3delen[groep].tot1);
    getal3[0] = getrandm3(m3delen[groep].van2, m3delen[groep].tot2) * getal3[1];
    sprintf(sommen3[n], "%d : %d", getal3[0], getal3[1]);
    somantwoord3[n] = getal3[0] / getal3[1];
}

/* 0x13945. The impossible n < 0 leaves no test in the game, but does set its registers (0x139c1, 0x139cd);
   what the author wrote there is not known */
void genereerminussomm3(int aantal, unsigned char n, unsigned char groep)
{
    getal3[0] = getrandm3(m3aftrekken[groep].van, m3aftrekken[groep].tot);
    getal3[1] = getrandm3(m3aftrekken[groep].van, m3aftrekken[groep].tot);
    if (getal3[0] == getal3[1]) {
        if (getal3[1] == m3aftrekken[groep].tot)
            getal3[0]--;
        else
            getal3[0]++;
    }
    if (getal3[0] > getal3[1]) {
        sprintf(sommen3[n], "%d - %d", getal3[0], getal3[1]);
        somantwoord3[n] = getal3[0] - getal3[1];
        if (n < 0)                      /* never: n is unsigned */
            somantwoord3[n] = n;
    } else {
        sprintf(sommen3[n], "%d - %d", getal3[1], getal3[0]);
        somantwoord3[n] = getal3[1] - getal3[0];
    }
}

/* 0x13a16: a card that may not be turned now goes in and out */
void pushkaartje(int x, int y, int soort)
{
    int i;

    SET_MOUSE_OFF();
    for (i = 0; i < 5; i++) {
        switch (soort) {
        case 0:
            restorecenter_teken_frame(6, i, KAARTX(x) + kaartbreedte / 2, KAARTY(y) + kaarthoogte / 2);
            break;
        case 1:
            restorecenter_teken_frame(11, i, KAARTX(x) + kaartbreedte / 2, KAARTY(y) + kaarthoogte / 2);
            break;
        }
        xvga_do_screen_update();
        WAITMILLISEC(5);
    }
    SET_MOUSE_ON();
}

/* 0x13abb: turn a card and write its sum or answer on it */
void turnkaartje(int x, int y, int soort)
{
    int i;
    int dy, dx;
    char s[50];

    if (!helpmode)
        SET_MOUSE_OFF();
    for (i = 0; i < 7; i++) {
        switch (soort) {
        case 0:
            restorecenter_teken_frame(5, i, KAARTX(x) + kaartbreedte / 2, KAARTY(y) + kaarthoogte / 2);
            break;
        case 1:
            restorecenter_teken_frame(10, i, KAARTX(x) + kaartbreedte / 2, KAARTY(y) + kaarthoogte / 2);
            break;
        }
        xvga_do_screen_update();
        WAITMILLISEC(5);
    }
    switch (soort) {
    case 0:
        strcpy(s, memory[y * kaartjesonrow + x].text);
        dx = centerxstring(s, kaartbreedte);
        dy = centerystring(kaarthoogte) + 1;
        buffer_printf(xvga_screen, scr_x_size, scr_y_size, KAARTX(x) + dx, KAARTY(y) + dy, "%s", s);
        break;
    case 1:
        itoa(memory[y * kaartjesonrow + x].antwoord, s, 10);
        dx = centerxstring(s, kaartbreedte);
        dy = centerystring(kaarthoogte) + 1;
        buffer_printf(xvga_screen, scr_x_size, scr_y_size, KAARTX(x) + dx, KAARTY(y) + dy, "%s", s);
        break;
    }
    xvga_do_screen_update();
    if (!helpmode)
        SET_MOUSE_ON();
}

/* 0x13c68: take all cards away; nothing calls it */
void wisallekaartjes(void)
{
    int i, x, y;

    for (i = 0; i < 8; i++) {
        for (y = 0; y < kaartjesoncol; y++)
            for (x = 0; x < kaartjesonrow; x++)
                if (memory[y * kaartjesonrow + x].soort != -1)
                    restorecenter_teken_frame(7, i, KAARTX(x) + kaartbreedte / 2, KAARTY(y) + kaarthoogte / 2);
        xvga_do_screen_update();
        WAITMILLISEC(5);
    }
    for (y = 0; y < kaartjesoncol; y++)
        for (x = 0; x < kaartjesonrow; x++)
            if (memory[y * kaartjesonrow + x].soort != -1)
                wis_frame(7, 0, KAARTX(x) + kaartbreedte, KAARTY(y) + kaarthoogte);
    xvga_do_screen_update();
}

/* 0x13d95: the two turned cards disappear (0) or turn back (1) */
void wiskaartjes(int soort)
{
    int x1 = selectedxposkaartjes[0];
    int x2 = selectedxposkaartjes[1];
    int y2 = selectedyposkaartjes[1];
    int y1 = selectedyposkaartjes[0];
    int i;

    if (geluid)
        while (!check_track(0))
            ;
    switch (soort) {
    case 0:
        if (geluid && !helpmode)
            play_track(1, 4, 64);
        for (i = 0; i < 8; i++) {
            restorecenter_teken_frame(7, i, KAARTX(x1) + kaartbreedte / 2, KAARTY(y1) + kaarthoogte / 2);
            restorecenter_teken_frame(7, i, KAARTX(x2) + kaartbreedte / 2, KAARTY(y2) + kaarthoogte / 2);
            xvga_do_screen_update();
            WAITMILLISEC(5);
        }
        wis_frame(5, 0, KAARTX(x1), KAARTY(y1));
        wis_frame(5, 0, KAARTX(x2), KAARTY(y2));
        break;
    case 1:
        if (geluid && !helpmode)
            play_track(1, 5, 64);
        for (i = 0; i < 4; i++) {
            switch (memory[selectedkaartjes[0]].soort) {
            case 0:
                restorecenter_teken_frame(8, i, KAARTX(x1) + kaartbreedte / 2, KAARTY(y1) + kaarthoogte / 2);
                restorecenter_teken_frame(9, i, KAARTX(x2) + kaartbreedte / 2, KAARTY(y2) + kaarthoogte / 2);
                break;
            case 1:
                restorecenter_teken_frame(9, i, KAARTX(x1) + kaartbreedte / 2, KAARTY(y1) + kaarthoogte / 2);
                restorecenter_teken_frame(8, i, KAARTX(x2) + kaartbreedte / 2, KAARTY(y2) + kaarthoogte / 2);
                break;
            }
            xvga_do_screen_update();
            WAITMILLISEC(40);
        }
        break;
    }
    xvga_do_screen_update();
    if (!helpmode)
        SET_MOUSE_ON();
}

/* 0x1410a: draw all cards, the turned ones with their text */
void showkaartjes(void)
{
    int dx, x, y, dy;
    char s[50];

    if (!helpmode)
        SET_MOUSE_OFF();
    SET_CURRENT_ASCII_SET(set1);
    for (y = 0; y < kaartjesoncol; y++)
        for (x = 0; x < kaartjesonrow; x++) {
            if (y * kaartjesonrow + x == selectedkaartjes[0] || y * kaartjesonrow + x == selectedkaartjes[1]) {
                switch (memory[y * kaartjesonrow + x].soort) {
                case 0:
                    teken_frame(5, 6, KAARTX(x), KAARTY(y));
                    strcpy(s, memory[y * kaartjesonrow + x].text);
                    dx = centerxstring(s, kaartbreedte);
                    dy = centerystring(kaarthoogte) + 1;
                    buffer_printf(xvga_screen, scr_x_size, scr_y_size, KAARTX(x) + dx, KAARTY(y) + dy, "%s", s);
                    break;
                case 1:
                    teken_frame(10, 6, KAARTX(x), KAARTY(y));
                    itoa(memory[y * kaartjesonrow + x].antwoord, s, 10);
                    dx = centerxstring(s, kaartbreedte);
                    dy = centerystring(kaarthoogte) + 1;
                    buffer_printf(xvga_screen, scr_x_size, scr_y_size, KAARTX(x) + dx, KAARTY(y) + dy, "%s", s);
                    break;
                case 2:                 /* no card has this */
                    break;
                }
            } else if (memory[y * kaartjesonrow + x].soort != -1) {
                switch (memory[y * kaartjesonrow + x].soort) {
                case 0:
                    teken_frame(5, 0, KAARTX(x), KAARTY(y));
                    break;
                case 1:
                    teken_frame(10, 0, KAARTX(x), KAARTY(y));
                    break;
                }
            }
        }
    handlestatus();
    xvga_do_screen_update();
    if (!helpmode)
        SET_MOUSE_ON();
}

/* 0x1434c */
void removekaartjeuittabel(int n)
{
    int i;

    for (i = n; i < kaartjesover; i++)
        kaartjestabel[i] = kaartjestabel[i + 1];
    kaartjesover--;
}

/* 0x14378: deal n cards: every sum and its answer to a random free place */
void randomoverkaartjes(int n)
{
    int i, k;

    kaartjesover = n;
    for (i = 0; i < kaartjesover; i++)
        kaartjestabel[i] = i;
    for (i = 0; i < n / 2; i++) {
        k = rand() % kaartjesover;
        strcpy(memory[kaartjestabel[k]].text, sommen3[i]);
        memory[kaartjestabel[k]].antwoord = somantwoord3[i];
        memory[kaartjestabel[k]].soort = 0;
        removekaartjeuittabel(k);
        k = rand() % kaartjesover;
        strcpy(memory[kaartjestabel[k]].text, sommen3[i]);
        memory[kaartjestabel[k]].antwoord = somantwoord3[i];
        memory[kaartjestabel[k]].soort = 1;
        removekaartjeuittabel(k);
    }
}

/* 0x14492: put the game aside and deal the cards of the help. The last loop copies three of the two
   selected cards. */
void backupmemory(void)
{
    int i;

    helpmode = 1;
    for (i = 0; i < 100; i++) {
        strcpy(backup_memory[i].text, memory[i].text);
        backup_memory[i].soort = memory[i].soort;
        backup_memory[i].antwoord = memory[i].antwoord;
        backup_somantwoord3[i] = somantwoord3[i];
    }
    for (i = 0; i < 100; i++)
        strcpy(backup_sommen3[i], sommen3[i]);
#ifdef PORT
#define SELECTED 2
#else
#define SELECTED 3
#endif
    for (i = 0; i < SELECTED; i++) {
        backup_selectedkaartjes[i] = selectedkaartjes[i];
        backup_selectedxposkaartjes[i] = selectedxposkaartjes[i];
        backup_selectedyposkaartjes[i] = selectedyposkaartjes[i];
    }
    for (i = 0; i < nmbofm3sommen; i += 2) {
        memory[i].soort = 0;
        memory[i + 1].soort = 1;
    }
    strcpy(sommen3[0], "2 + 3");
    somantwoord3[0] = 5;
    strcpy(memory[0].text, sommen3[0]);
    memory[0].antwoord = somantwoord3[0];
    strcpy(sommen3[3], "8");
    somantwoord3[3] = 8;
    strcpy(memory[3].text, sommen3[3]);
    memory[3].antwoord = somantwoord3[3];
    strcpy(sommen3[2], "4 + 4");
    somantwoord3[2] = 8;
    strcpy(memory[2].text, sommen3[2]);
    memory[2].antwoord = somantwoord3[2];
    selectedkaartjes[0] = -1;
    selectedkaartjes[1] = -1;
    showkaartjes();
}

/* 0x14683 */
void restorememory(void)
{
    int i;

    restorebackground(kaartfirstxpos, kaartfirstypos, kaartjesonrow * (kaartbreedte + xspacekaarten),
                      kaartjesoncol * (kaarthoogte + yspacekaarten));
    for (i = 0; i < 100; i++) {
        strcpy(memory[i].text, backup_memory[i].text);
        memory[i].soort = backup_memory[i].soort;
        memory[i].antwoord = backup_memory[i].antwoord;
        somantwoord3[i] = backup_somantwoord3[i];
    }
    for (i = 0; i < 100; i++)
        strcpy(sommen3[i], backup_sommen3[i]);
    for (i = 0; i < 2; i++) {
        selectedkaartjes[i] = backup_selectedkaartjes[i];
        selectedxposkaartjes[i] = backup_selectedxposkaartjes[i];
        selectedyposkaartjes[i] = backup_selectedyposkaartjes[i];
    }
    showkaartjes();
    helpmode = 0;
}

/* 0x147a9: a wrong pair (cards 0 and 3), then a good one (2 and 3) */
void playmodule3help(void)
{
    if (playsample(51, 1)) return;
    if (playsample(52, 1)) return;
    if (playsample(53, 1)) return;
    if (playsample(54, 1)) return;
    if (playsample(55, 1)) return;
    if (playsample(56, 1)) return;
    selectedxposkaartjes[0] = 0;
    selectedyposkaartjes[0] = 0;
    selectedxposkaartjes[1] = 3;
    selectedyposkaartjes[1] = 0;
    selectedkaartjes[0] = 0;
    selectedkaartjes[1] = 3;
    turnkaartje(0, 0, memory[0].soort);
    if (playsample(57, 1)) return;
    turnkaartje(3, 0, memory[3].soort);
    if (playsample(58, 1)) return;
    wiskaartjes(1);
    if (playsample(59, 1)) return;
    if (playsample(60, 1)) return;
    selectedxposkaartjes[0] = 2;
    selectedyposkaartjes[0] = 0;
    selectedkaartjes[0] = 2;
    turnkaartje(2, 0, memory[2 * kaartjesonrow].soort);
    if (playsample(61, 1)) return;
    if (playsample(62, 1)) return;
    turnkaartje(3, 0, memory[3].soort);
    if (playsample(63, 1)) return;
    wiskaartjes(0);
}

/* 0x14967: until all cards are gone, Enter (0x1c) or S (0x1f) */
void handlemodule3(void)
{
    int aantal;
    unsigned char klaar = 0;
    int over;
    int y;
    int x;

    selectedkaartjes[0] = -1;
    selectedkaartjes[1] = -1;
    over = nmbofm3sommen;
    showkaartjes();
    SET_MOUSE_OFF();
    bepaalprijs();
    SET_MOUSE_ON();
    aantal = 0;
    while (over) {
        handle_mouse();
        KEYISPRESSED(0x44);
        if (KEYISPRESSED(0x23)) {
            if (geluid)
                stop_track_fx(0);
            while (KEYISPRESSED(0x23))
                ;
            handlebuttondown(17, 564, 3);
            SET_MOUSE_OFF();
            backupmemory();
            playmodule3help();
            restorememory();
            handlebuttonup(17, 564, 3);
            showtitel();
            xvga_do_screen_update();
            SET_MOUSE_ON();
        }
        if (KEYISPRESSED(0x39)) {
            x = (xvga_mx - kaartfirstxpos) / (kaartbreedte + xspacekaarten);
            y = (xvga_my - kaartfirstypos) / (kaarthoogte + yspacekaarten);
#ifdef PORT     /* below the last row the original takes a card that is not there, and stops with a fatal error */
            if (x < kaartjesonrow && y < kaartjesoncol)
#endif
            if (KAARTX(x) + kaartbreedte > xvga_mx && KAARTY(y) + kaarthoogte > xvga_my) {
                if (selectedkaartjes[0] == -1 && memory[y * kaartjesonrow + x].soort != -1) {
                    if (memory[y * kaartjesonrow + x].soort == 0) {
                        selectedkaartjes[0] = y * kaartjesonrow + x;
                        selectedxposkaartjes[0] = x;
                        selectedyposkaartjes[0] = y;
                        if (geluid)
                            stop_track_fx(0);
                        if (geluid)
                            play_track(0, 0, 64);
                        turnkaartje(x, y, memory[selectedkaartjes[0]].soort);
                        aantal++;
                    } else {
                        if (geluid)
                            play_track(1, 2, 64);
                        pushkaartje(x, y, memory[y * kaartjesonrow + x].soort);
                    }
                } else if (selectedkaartjes[0] != x + y * kaartjesonrow && selectedkaartjes[1] == -1
                           && memory[y * kaartjesonrow + x].soort != -1) {
                    if (memory[selectedkaartjes[0]].soort != memory[y * kaartjesonrow + x].soort) {
                        selectedkaartjes[1] = y * kaartjesonrow + x;
                        selectedxposkaartjes[1] = x;
                        selectedyposkaartjes[1] = y;
                        if (geluid)
                            play_track(1, 0, 64);
                        turnkaartje(x, y, memory[selectedkaartjes[1]].soort);
                        aantal++;
                    } else {
                        if (geluid)
                            play_track(1, 2, 64);
                        pushkaartje(x, y, memory[y * kaartjesonrow + x].soort);
                    }
                }
            }
            if (aantal == 2) {
                SET_MOUSE_OFF();
                if ((memory[selectedkaartjes[1]].soort == 1 && memory[selectedkaartjes[0]].soort == 0)
                    || (memory[selectedkaartjes[1]].soort == 0 && memory[selectedkaartjes[0]].soort == 1)) {
                    m3omgekeerd++;
                    if (memory[selectedkaartjes[1]].antwoord == memory[selectedkaartjes[0]].antwoord) {
                        m3goed++;
                        memory[selectedkaartjes[1]].soort = -1;
                        memory[selectedkaartjes[0]].soort = -1;
                        goedantwoord();
                        over -= 2;
                        wiskaartjes(0);
                        if (over) {
                            SET_MOUSE_OFF();
                            bepaalprijs();
                            SET_MOUSE_ON();
                        }
                    } else {
                        foutantwoord();
                        WAITMILLISEC(1000);
                        wiskaartjes(1);
                    }
                } else {
                    foutantwoord();
                    WAITMILLISEC(1000);
                    wiskaartjes(1);
                }
                selectedkaartjes[1] = -1;
                selectedkaartjes[0] = -1;
                aantal = 0;
            }
            while (KEYISPRESSED(0x39))
                ;
        }
        if (KEYISPRESSED(0x1c))
            break;
        if (KEYISPRESSED(0x1f)) {
            klaar = 2;
            break;
        }
    }
    if (klaar == 2)
        DO_USER_EXIT(42);
}

/* 0x14d5a: as many of each kind of sum, rounded up */
void genereermodule3som(void)
{
    int i, j, k;
    int n = 0;
    int helft, per;
    int soort;

    m3omgekeerd = m3goed = 0;
    for (i = 0; i < 4; i++)
        if (m3operatortabel[currentgroep][i] != -1)
            n++;
    helft = nmbofm3sommen / 2;
    per = helft / n;
    if (per * n < helft)
        per++;
    k = 0;
    for (i = 0; i < n; i++) {
        soort = m3operatortabel[currentgroep][i];
        for (j = 0; j < per; j++) {
            switch (soort) {
            case 0:
                genereermaalsomm3(2, k, currentgroep);
                break;
            case 1:
                genereerdeelsomm3(2, k, currentgroep);
                break;
            case 2:
                genereeroptelsomm3(2, k, currentgroep);
                break;
            case 3:
                genereerminussomm3(2, k, currentgroep);
                break;
            }
            k++;
        }
    }
    randomoverkaartjes(nmbofm3sommen);
    handlemodule3();
    save_somdata(overdracht.names[0], currentmodule - 1, m3omgekeerd, m3goed);
}

/* 0x14e91 */
void initmodule3(void)
{
    currentmodule = 3;
    load_pcx_file("module3.pcx", 15);
    drawmainbuttons();
    xvga_store_screen();
    restorecenter_teken_frame(12, 0, 577, 90);
    setboxcolor(0xa2);
    setcursorcolor(0xa9);
    kaartjesonrow = kaartentab[currentgroep].onrow;
    kaartjesoncol = kaartentab[currentgroep].oncol;
    nmbofm3sommen = kaartjesonrow * kaartjesoncol;
    kaartfirstxpos = kaartentab[currentgroep].x;
    kaartfirstypos = kaartentab[currentgroep].y;
    kaartbreedte = kaartentab[currentgroep].breedte;
    kaarthoogte = kaartentab[currentgroep].hoogte;
    xspacekaarten = kaartentab[currentgroep].xspace;
    yspacekaarten = kaartentab[currentgroep].yspace;
    m3_buttons[0].x1 = kaartfirstxpos;
    m3_buttons[0].y1 = kaartfirstypos;
    m3_buttons[0].x2 = kaartfirstxpos + kaartjesonrow * (kaartbreedte + xspacekaarten);
    m3_buttons[0].y2 = kaartfirstypos + kaartjesoncol * (kaarthoogte + yspacekaarten);
    handlestatus();
    xvga_do_screen_update();
    SET_MOUSE_OFF();
    playintrosamples();
    SET_MOUSE_ON();
    ACTIVATE_BUTTONS(m3_buttons);
}
