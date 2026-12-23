/* module2.c: C:\WORK\REKENM\PROG\module2.c, 0x11fcc-0x137d6: three boxes with a sum; choose the one that
   fits the answer (groep 3, 4, 5) or the one that is right (groep 6, 7, 8). */

#include "reken.h"

/* ---- _DATA 0x453fc-0x4550b ------------------------------------------------------------------- */

static struct button m2_buttons[] = {          /* 0x453fc: initmodule2 sets x1 and x2 of the boxes */
    { 1, 5, 0x02, 1,  61, 207, 403, 248 },   /* 1, 2, 3: the boxes */
    { 1, 5, 0x03, 1,  61, 296, 403, 337 },
    { 1, 5, 0x04, 1,  61, 384, 403, 425 },
    { 1, 5, 0x23, 1, 564,   3, 632,  33 },   /* H: help */
    { 1, 5, 0x1f, 1,  10,   4,  78,  33 },   /* S: stop */
    { 0 }
};

/* the range of the answer, per currentgroep (groep 6, 7, 8, 3, 4, 5) */
struct oplossing {
    unsigned van, tot;
} m2somoplossing[6] = {                 /* 0x45480 */
    { 15, 50 }, { 15, 100 }, { 15, 150 }, { 2, 9 }, { 2, 9 }, { 2, 9 }
};

/* per currentgroep five choices for the kinds of the three sums: 0 x, 1 :, 2 +, 3 - */
unsigned char operatortabel[6 * 5 * 3] = {      /* 0x454b0 */
    0, 1, 2,  1, 0, 3,  3, 1, 0,  2, 1, 3,  2, 0, 3,
    0, 1, 2,  1, 0, 3,  3, 1, 0,  2, 1, 3,  3, 0, 2,
    0, 1, 2,  1, 0, 3,  3, 1, 0,  2, 1, 3,  3, 0, 2,
    2, 3, 2,  3, 2, 3,  2, 3, 2,  3, 3, 2,  3, 2, 2,
    0, 2, 3,  2, 0, 3,  3, 0, 2,  2, 0, 3,  3, 0, 2,
    0, 1, 2,  1, 0, 3,  3, 1, 0,  2, 1, 3,  3, 0, 2
};

/* ---- _BSS, not laid out here ----------------------------------------------------------------- */

char sommen[10][100];            /* 0x537ec: [0] = the right one */
int  getal[4];                   /* 0x53bd4 */
int  somantwoord[10];            /* 0x53be4 */
char m2string[100];                    /* 0x53c0c: never used */
int  oldm2antwoord;              /* 0x53c70: never set, so always 0 */
int  m2button1xpos;              /* 0x53c74 */
int  m2goed;                     /* 0x53c78 */
int  m2button3xpos;              /* 0x53c7c */
int  m2antwoord;                 /* 0x53c80: the box with the right sum */
int  m2button2xpos;              /* 0x53c84 */

/* 0x11fcc */
void m2drawgamebuttons(void)
{
    restorecenter_teken_frame(28, 0, m2button1xpos + 182, 227);
    restorecenter_teken_frame(29, 0, m2button2xpos + 182, 316);
    restorecenter_teken_frame(30, 0, m2button3xpos + 182, 404);
}

/* 0x1202a */
int getrandm2(short van, short tot)
{
    return rand() % (tot - van) + van;
}

/* 0x12068: sum n with an answer near somantwoord[0]; the first argument is not used (always 2) */
void genereeroptelsomm2(int aantal, unsigned char n, unsigned char groep)
{
    debugmsg("Optelsom, antwoord: %d \n", somantwoord[0]);
    switch (groep) {
    case 3:
    case 4:
    case 5:
        getal[0] = rand() % somantwoord[0] + 1;
        debugmsg("getal 0: %d", getal[0]);
        getal[1] = abs(somantwoord[0] - getal[0] + rand() % 3 + 1);
        debugmsg("  getal 1: %d\n", getal[1]);
        sprintf(sommen[n], "%d + %d", getal[0], getal[1]);
        somantwoord[n] = getal[0] + getal[1];
        break;
    case 0:
    case 1:
    case 2:
        getal[0] = abs(somantwoord[0] / 2 - (rand() % 4 + 1));
        debugmsg("getal 0: %d", getal[0]);
        getal[1] = abs(somantwoord[0] / 2 - (rand() % 4 + 1));
        debugmsg("  getal 1: %d\n", getal[1]);
        sprintf(sommen[n], "%d + %d", getal[0], getal[1]);
        somantwoord[n] = getal[0] + getal[1];
        break;
    }
}

/* 0x121d9: two numbers whose product is at most marge away from antwoord, but not equal to it */
void rwm_do_getal_maalsomm2(int *g0, int *g1, int antwoord, int marge)
{
    int i, a, b, d;

    for (i = 0; i < 4000; i++) {
        a = getrandm2(m2somoplossing[currentgroep].van, m2somoplossing[currentgroep].tot);
        b = getrandm2(m2somoplossing[currentgroep].van, m2somoplossing[currentgroep].tot);
        d = abs(a * b - antwoord);
        if (d != 0 && d <= marge) {
            *g0 = a;
            *g1 = b;
            return;
        }
    }
    *g0 = a + 1;
    *g1 = b;
}

/* 0x12288 */
void genereermaalsomm2(int aantal, unsigned char n, unsigned char groep)
{
    debugmsg("Maalsom, antwoord: %d \n", somantwoord[0]);
    switch (groep) {
    case 3:
    case 4:
    case 5:
        rwm_do_getal_maalsomm2(&getal[0], &getal[1], somantwoord[0], 1);
        debugmsg("getal 0: %d", getal[0]);
        debugmsg("  getal 1: %d\n", getal[1]);
        sprintf(sommen[n], "%d x %d", getal[0], getal[1]);
        somantwoord[n] = getal[0] * getal[1];
        break;
    case 0:
    case 1:
    case 2:
        getal[0] = rand() % 20 + 1;
        debugmsg("getal 0: %d", getal[0]);
        getal[1] = somantwoord[0] / getal[0];
        debugmsg("  getal 1: %d\n", getal[1]);
        if (getal[1] < 5)
            getal[1] += rand() % 4 + 1;
        else
            getal[1] -= rand() % 4 + 1;
        sprintf(sommen[n], "%d x %d", getal[0], getal[1]);
        somantwoord[n] = getal[0] * getal[1];
        break;
    }
}

/* 0x123be */
int inside_range(int x, int van, int tot)
{
    if (x <= tot && x >= van)
        return 1;
    return 0;
}

/* 0x123cf: a division whose answer is at most marge away from antwoord, but not equal to it */
void rwm_do_getal_deelsomm2(int *g0, int *g1, int antwoord, int marge)
{
    int van, tot, bereik;
    int i, q, a, b;

    van = antwoord - marge;
    tot = antwoord + marge;
    if (van < m2somoplossing[currentgroep].van)
        van = m2somoplossing[currentgroep].van;
    if (tot > m2somoplossing[currentgroep].tot)
        tot = m2somoplossing[currentgroep].tot;
    bereik = tot - van;
#ifdef PORT     /* the original divides by zero on an empty range and hangs on one with only antwoord */
    if (!(bereik == 0 || (abs(bereik) == 1 && van == antwoord)))
#endif
    for (i = 0; i < 4000; i++) {
        do
            q = van + rand() % bereik;
        while (q == antwoord);
        b = getrandm2(m2somoplossing[currentgroep].van, m2somoplossing[currentgroep].tot);
        a = q * b;
        if (q != antwoord && inside_range(a, m2somoplossing[currentgroep].van, m2somoplossing[currentgroep].tot)) {
            *g1 = b;
            *g0 = a;
            return;
        }
    }
    *g0 = 8;
    *g1 = 2;
    if (antwoord == 4) {
        *g0 = 9;
        *g1 = 3;
    }
}

/* 0x124ec */
void genereerdeelsomm2(int aantal, unsigned char n, unsigned char groep)
{
    debugmsg("Deelsom, antwoord: %d \n", somantwoord[0]);
    switch (groep) {
    case 3:
    case 4:
    case 5:
        rwm_do_getal_deelsomm2(&getal[0], &getal[1], somantwoord[0], 2);
        debugmsg("getal 0: %d", getal[0]);
        debugmsg("  getal 1: %d\n", getal[1]);
        sprintf(sommen[n], "%d : %d", getal[0], getal[1]);
        somantwoord[n] = getal[0] / getal[1];
        break;
    case 0:
    case 1:
    case 2:
        getal[1] = rand() % 6 + 1;
        debugmsg("  getal 1: %d\n", getal[1]);
        getal[0] = abs(somantwoord[0] - (rand() % 4 + 1)) * getal[1];
        debugmsg("getal 0: %d", getal[0]);
        sprintf(sommen[n], "%d : %d", getal[0], getal[1]);
        somantwoord[n] = getal[0] / getal[1];
        break;
    }
}

/* 0x12614 */
void genereerminussomm2(int aantal, unsigned char n, unsigned char groep)
{
    debugmsg("Minsom, antwoord: %d \n", somantwoord[0]);
    switch (groep) {
    case 3:
    case 4:
    case 5:
        getal[0] = rand() % somantwoord[0] + 1;
        debugmsg("getal 0: %d", getal[0]);
        getal[1] = abs(rand() % 3 + (somantwoord[0] - getal[0]) + 1);
        debugmsg("  getal 1: %d\n", getal[1]);
        if (getal[0] == getal[1])
            getal[0]++;
        if (getal[0] > getal[1]) {
            if (n && getal[0] - getal[1] == somantwoord[0])
                getal[0]++;
            sprintf(sommen[n], "%d - %d", getal[0], getal[1]);
            somantwoord[n] = getal[0] - getal[1];
        } else {
            if (n && getal[1] - getal[0] == somantwoord[0])
                getal[1]++;
            sprintf(sommen[n], "%d - %d", getal[1], getal[0]);
            somantwoord[n] = getal[1] - getal[0];
        }
        break;
    case 0:
    case 1:
    case 2:
        getal[0] = abs(somantwoord[0] - (rand() % 4 + 1));
        debugmsg("  getal 0: %d", getal[1]);        /* sic: 1 */
        getal[1] = rand() % 100 + 20;
        debugmsg("  getal 1: %d\n", getal[1]);
        getal[0] += getal[1];
        if (getal[0] == getal[1])
            getal[0] -= 5;
        if (getal[0] > getal[1]) {
            sprintf(sommen[n], "%d - %d", getal[0], getal[1]);
            somantwoord[n] = getal[0] - getal[1];
        } else {
            sprintf(sommen[n], "%d - %d", getal[1], getal[0]);
            somantwoord[n] = getal[1] - getal[0];
        }
        break;
    }
}

/* 0x12844: three sums; the first one also sets the answer that the others come near to */
void genereergetallen(unsigned char groep)
{
    int i, k;

    getal[0] = getrandm2(m2somoplossing[groep].van, m2somoplossing[groep].tot);
    getal[1] = getrandm2(m2somoplossing[groep].van, m2somoplossing[groep].tot);
    somantwoord[0] = getrandm2(m2somoplossing[groep].van, m2somoplossing[groep].tot);
    debugmsg("Init\n");
    debugmsg("getal 0: %d 1: %d antwoord: %d \n", getal[0], getal[1], somantwoord[0]);
    k = rand() % 5;
    for (i = 0; i < 3; i++) {
        switch (operatortabel[k * 3 + i + groep * 15]) {
        case 2:
            genereeroptelsomm2(2, i, groep);
            break;
        case 0:
            genereermaalsomm2(2, i, groep);
            break;
        case 1:
            genereerdeelsomm2(2, i, groep);
            break;
        case 3:
            genereerminussomm2(2, i, groep);
            break;
        }
    }
}

/* 0x1294b */
void showmultiboxen(void)
{
    int i;

    SET_MOUSE_OFF();
    for (i = 5; i >= 0; i--) {
        restorecenter_teken_frame(28, i, m2button1xpos + 182, 227);
        restorecenter_teken_frame(29, i, m2button2xpos + 182, 316);
        restorecenter_teken_frame(30, i, m2button3xpos + 182, 404);
        xvga_do_screen_update();
        WAITMILLISEC(5);
    }
}

/* 0x129c6: take away the box with the right sum */
void erasegoedemultibox(void)
{
    int i;

    for (i = 0; i < 7; i++) {
        switch (m2antwoord) {
        case 0:
            if (i != 6)
                restorecenter_teken_frame(28, i, m2button1xpos + 182, 227);
            else
                wis_frame(28, 0, m2button1xpos, 207);
            break;
        case 1:
            if (i != 6)
                restorecenter_teken_frame(29, i, m2button2xpos + 182, 316);
            else
                wis_frame(29, 0, m2button2xpos, 296);
            break;
        case 2:
            if (i != 6)
                restorecenter_teken_frame(30, i, m2button3xpos + 182, 404);
            else
                wis_frame(30, 0, m2button3xpos, 384);
            break;
        }
        xvga_do_screen_update();
        WAITMILLISEC(5);
    }
}

/* 0x12a96 */
void eraseallmultiboxen(void)
{
    int i;

    SET_MOUSE_OFF();
    for (i = 0; i < 6; i++) {
        restorecenter_teken_frame(28, i, m2button1xpos + 182, 227);
        restorecenter_teken_frame(29, i, m2button2xpos + 182, 316);
        restorecenter_teken_frame(30, i, m2button3xpos + 182, 404);
        xvga_do_screen_update();
        WAITMILLISEC(5);
    }
    wis_frame(28, 0, m2button1xpos, 207);
    wis_frame(29, 0, m2button2xpos, 296);
    wis_frame(30, 0, m2button3xpos, 384);
    xvga_do_screen_update();
}

/* 0x12b59: take away the two boxes with a wrong sum */
void erasemultiboxen(void)
{
    int i;

    SET_MOUSE_OFF();
    for (i = 0; i < 7; i++) {
        switch (m2antwoord) {
        case 0:
            if (i != 6) {
                restorecenter_teken_frame(29, i, m2button2xpos + 182, 316);
                restorecenter_teken_frame(30, i, m2button3xpos + 182, 404);
            } else {
                wis_frame(29, 0, m2button2xpos, 296);
                wis_frame(30, 0, m2button3xpos, 384);
            }
            break;
        case 1:
            if (i != 6) {
                restorecenter_teken_frame(28, i, m2button1xpos + 182, 227);
                restorecenter_teken_frame(30, i, m2button3xpos + 182, 404);
            } else {
                wis_frame(28, 0, m2button1xpos, 207);
                wis_frame(30, 0, m2button3xpos, 384);
            }
            break;
        case 2:
            if (i != 6) {
                restorecenter_teken_frame(28, i, m2button1xpos + 182, 227);
                restorecenter_teken_frame(29, i, m2button2xpos + 182, 316);
            } else {
                wis_frame(28, 0, m2button1xpos, 207);
                wis_frame(29, 0, m2button2xpos, 296);
            }
            break;
        }
        xvga_do_screen_update();
        WAITMILLISEC(5);
    }
}

/* text s in a box, centred as text t */
#define BOX1(t, s)  buffer_printf(xvga_screen, scr_x_size, scr_y_size, \
                        m2button1xpos + 22 + centerxstring(t, 342), centerystring(41) + 208, s)
#define BOX2(t, s)  buffer_printf(xvga_screen, scr_x_size, scr_y_size, \
                        m2button2xpos + 22 + centerxstring(t, 342), centerystring(41) + 297, s)
#define BOX3(t, s)  buffer_printf(xvga_screen, scr_x_size, scr_y_size, \
                        m2button3xpos + 22 + centerxstring(t, 342), centerystring(41) + 385, s)

/* 0x12ca2 */
void playmodule2help(void)
{
    restorebackground(10, 202, 620, 230);
    if (playsample(15, 1)) return;
    if (playsample(16, 1)) return;
    if (playsample(17, 1)) return;
    if (playsample(18, 1)) return;
    if (playsample(19, 1)) return;
    if (playsample(20, 1)) return;
    showmultiboxen();
    BOX1("4 + 3 = 6", "4 + 3 = 6");
    BOX2("2 * 4 = 7", "2 x 4 = 7");
    BOX3("8 : 2 = 4", "8 : 2 = 4");
    xvga_do_screen_update();
    if (playsample(21, 1)) return;
    if (playsample(22, 1)) return;
    if (playsample(23, 1)) return;
    m2antwoord = 0;
    erasegoedemultibox();
    if (playsample(24, 1)) return;
    m2antwoord = 1;
    erasegoedemultibox();
    if (playsample(25, 1)) return;
    m2antwoord = 2;
    erasegoedemultibox();
}

#define SOM1(k)     buffer_printf(xvga_screen, scr_x_size, scr_y_size, \
                        m2button1xpos + 22 + centerxstring(sommen[k], 342), centerystring(41) + 208, "%s", sommen[k])
#define SOM2(k)     buffer_printf(xvga_screen, scr_x_size, scr_y_size, \
                        m2button2xpos + 22 + centerxstring(sommen[k], 342), centerystring(41) + 297, "%s", sommen[k])
#define SOM3(k)     buffer_printf(xvga_screen, scr_x_size, scr_y_size, \
                        m2button3xpos + 22 + centerxstring(sommen[k], 342), centerystring(41) + 385, "%s", sommen[k])

/* 0x12ee0: the right sum goes in box m2antwoord */
void showsommenopboxen(void)
{
    switch (m2antwoord) {
    case 0:
        SOM1(0);
        SOM2(1);
        SOM3(2);
        break;
    case 1:
        SOM1(1);
        SOM2(0);
        SOM3(2);
        break;
    case 2:
        SOM1(2);
        SOM2(1);
        SOM3(0);
        break;
    }
}

/* 0x13189: the answer in its own box, for groep 3, 4 and 5 */
void showantwoord(void)
{
    char s[100];

    if (currentgroep == 3 || currentgroep == 4 || currentgroep == 5) {
        sprintf(s, "%d", somantwoord[0]);
        teken_frame(22, 0, 452, 226);
        buffer_printf(xvga_screen, scr_x_size, scr_y_size, centerxstring(s, 132) + 452,
                      centerystring(144) + 267, "%s", s);
    }
}

/* 0x13229 */
void handlemodule2(int n)
{
    char s[100];
    int keus;
    int x1, x2, x3;

    SET_MOUSE_OFF();
    showsommenleft(n);
    bepaalprijs();
    showmultiboxen();
    m2antwoord = rand() % 3;
    SET_CURRENT_ASCII_SET(set3);
    if (currentgroep == 3 || currentgroep == 4 || currentgroep == 5) {
        sprintf(s, "%d", somantwoord[0]);
        teken_frame(22, 0, 452, 226);
        buffer_printf(xvga_screen, scr_x_size, scr_y_size, centerxstring(s, 132) + 452,
                      centerystring(144) + 267, "%s", s);
    } else {
        sprintf(s, " = %2d", somantwoord[0]);
        strcat(sommen[0], s);
        strcat(sommen[1], s);
        strcat(sommen[2], s);
    }
    showsommenopboxen();
    xvga_do_screen_update();
    SET_MOUSE_ON();
    while (1) {
        handle_mouse();
        KEYISPRESSED(0x44);
        if (KEYISPRESSED(2)) {
            keus = 0;
            if (geluid)
                stop_track_fx(0);
            if (keus != m2antwoord && geluid)
                play_track(0, 2, 64);
            else if (geluid)
                play_track(0, 0, 64);
            while (KEYISPRESSED(2))
                ;
            break;
        }
        if (KEYISPRESSED(3)) {
            keus = 1;
            if (geluid)
                stop_track_fx(0);
            if (keus != m2antwoord && geluid)
                play_track(0, 2, 64);
            else if (geluid)
                play_track(0, 0, 64);
            while (KEYISPRESSED(3))
                ;
            break;
        }
        if (KEYISPRESSED(4)) {
            keus = 2;
            if (geluid)
                stop_track_fx(0);
            if (keus != m2antwoord && geluid)
                play_track(0, 2, 64);
            else if (geluid)
                play_track(0, 0, 64);
            while (KEYISPRESSED(4))
                ;
            break;
        }
        if (KEYISPRESSED(0x1f)) {
            keus = -1;
            while (KEYISPRESSED(0x1f))
                ;
            break;
        }
        if (KEYISPRESSED(0x23)) {
            if (geluid)
                stop_track_fx(0);
            handlebuttondown(17, 564, 3);
            while (KEYISPRESSED(0x23))
                ;
            eraseallmultiboxen();
            x1 = m2button1xpos;
            x2 = m2button2xpos;
            x3 = m2button3xpos;
            m2button1xpos = 131;
            m2button2xpos = 131;
            m2button3xpos = 131;
            playmodule2help();
            m2button1xpos = x1;
            m2button2xpos = x2;
            m2button3xpos = x3;
            m2antwoord = oldm2antwoord;
            restorebackground(10, 202, 620, 230);
            showantwoord();
            showmultiboxen();
            showsommenopboxen();
            handlebuttonup(17, 564, 3);
            showtitel();
            xvga_do_screen_update();
            SET_MOUSE_ON();
        }
    }
    SET_MOUSE_OFF();
    if (keus == -1)
        DO_USER_EXIT(42);
    erasemultiboxen();
    if (keus == m2antwoord) {
        goedantwoord();
        m2goed++;
    } else
        foutantwoord();
    WAITMILLISEC(1000);
    erasegoedemultibox();
    xvga_do_screen_update();
    SET_MOUSE_ON();
}

/* 0x13630: eight sums */
void genereermodule2som(void)
{
    int i;

    m2goed = 0;
    for (i = 8; i; i--) {
        genereergetallen(currentgroep);
        handlemodule2(i);
    }
    save_somdata(overdracht.names[0], currentmodule - 1, 8, m2goed);
}

/* 0x13679: the boxes stand more to the left when the answer has a box of its own */
void initmodule2(void)
{
    load_pcx_file("mod_124.pcx", 15);
    xvga_store_screen();
    currentmodule = 2;
    restorecenter_teken_frame(13, 0, 51, 83);
    drawmainbuttons();
    handlestatus();
    showsommenleft(8);
    xvga_do_screen_update();
    SET_MOUSE_OFF();
    playintrosamples();
    SET_MOUSE_ON();
    setboxcolor(0xa2);
    setcursorcolor(0xa9);
    if (currentgroep == 3 || currentgroep == 4 || currentgroep == 5) {
        m2button1xpos = 61;
        m2_buttons[0].x1 = m2button1xpos;
        m2_buttons[0].x2 = m2button1xpos + 342;
        m2button2xpos = 61;
        m2_buttons[1].x1 = m2button2xpos;
        m2_buttons[1].x2 = m2button2xpos + 342;
        m2button3xpos = 61;
        m2_buttons[2].x1 = m2button2xpos;
        m2_buttons[2].x2 = m2button2xpos + 342;
    } else {
        m2button1xpos = 131;
        m2_buttons[0].x1 = m2button1xpos;
        m2_buttons[0].x2 = m2button1xpos + 342;
        m2button2xpos = 131;
        m2_buttons[1].x1 = m2button2xpos;
        m2_buttons[1].x2 = m2button2xpos + 342;
        m2button3xpos = 131;
        m2_buttons[2].x1 = m2button2xpos;
        m2_buttons[2].x2 = m2button2xpos + 342;
    }
    ACTIVATE_BUTTONS(m2_buttons);
}
