/* logic.c: C:\WORK\REKENM\PROG\logic.c, 0x18c17-0x19cb5: the status shown beside the sums (fuel, damage,
   boosts, rockets), prizes, the RedCat head's reactions and the spoken texts. */

#include "reken.h"

extern int add_stereo_sound_fx(int sample, int vol, int stereo, int left, int right);    /* 0x1d244, sndbuf.c */

/* a number of the status: its place and value */
struct item {
    int x0, y0;                         /* on module 3's screen */
    int x1, y1;                         /* on the others */
    int value;                          /* +0x10 */
};

/* an animation and its two versions */
struct animitem {
    int x0, y0;                         /* +0: on module 3's screen */
    int x1, y1;                         /* +8: on the others */
    int count;                          /* +0x10: steps to play */
    int anim0;                          /* +0x14: module 3's animation */
    int anim1;                          /* +0x18: the others' */
};

/* a list of samples (tracks), 0x54 bytes */
struct samples {
    int count;
    int tracks[20];
};

void showbenzine(struct item *s);

/* ---- _DATA 0x467f0-0x46cbb ------------------------------------------------------------------- */

struct animitem redcathoofdnee = { 577,  90,  51,  83,  16, 14, 15 };    /* 0x467f0: shakes no */
struct animitem redcathoofdja  = { 577,  90,  51,  83,  16, 12, 13 };    /* 0x4680c: nods yes */
struct animitem bonusrocket    = { 568, 224, 230, 100,  20, 44, 45 };    /* 0x46828 */
struct animitem bonusboost     = { 568, 224, 230, 100,  20, 46, 47 };    /* 0x46844 */
struct animitem bonusrepair    = { 568, 224, 230, 100,  20, 48, 49 };    /* 0x46860 */
struct animitem bonusauto      = { 568, 224, 230, 100,  20, 50, 51 };    /* 0x4687c */
struct animitem bonusbenzine5  = { 568, 224, 230, 100,  20, 52, 53 };    /* 0x46898 */
struct animitem bonusbenzine10 = { 568, 224, 230, 100,  20, 54, 55 };    /* 0x468b4 */
struct animitem bonusbenzine15 = { 568, 224, 230, 100,  20, 56, 57 };    /* 0x468d0 */

struct item damage  = { 612, 188, 114,  48, 100 };      /* 0x468ec: 100 = whole */
struct item sboost  = { 600, 280, 385,  79,   2 };      /* 0x46900 */
struct item nrocket = { 600, 316, 385, 125,   2 };      /* 0x46914 */
struct item benzine = { 539, 149,  10, 125, 100 };      /* 0x46928 */

struct samples introsample[4] = {                       /* 0x4693c: per module */
    { 4, { 3, 4, 5, 6 } },
    { 5, { 15, 16, 17, 18, 19 } },
    { 4, { 51, 52, 53, 54 } },
    { 4, { 26, 27, 28, 29, 30 } }
};
struct samples bonussample[4] = {                       /* 0x46a8c: boost, rocket, car, repair */
    { 2, { 73, 81 } },
    { 2, { 67, 75 } },
    { 2, { 68, 78 } },
    { 2, { 69, 76 } }
};
struct samples goedsample = { 3, { 10, 11, 12 } };      /* 0x46bdc */
struct samples foutsample = { 3, { 13, 14, 15 } };      /* 0x46c30 */

unsigned char currentgroep = 0;         /* 0x46c84: 0, 1, 2 = groep 6, 7, 8; 3, 4, 5 = groep 3, 4, 5 */
unsigned char currentmodule = 3;        /* 0x46c85: 1..4 */
unsigned char currentbonus = 0;         /* 0x46c86: 0 boosts, 1 rockets, 2 new car, 3 repair, 4-6 fuel */
unsigned char geluid = 0;               /* 0x46c87 */
int           frame = 0;                /* 0x46c88: showhelpmode's */

/* which prize: 16 equal chances */
unsigned char bonustable[16]  = { 5, 6, 5, 1, 4, 0, 6, 1, 6, 4, 5, 6, 0, 1, 1, 1 };     /* 0x46c8c */
unsigned char bonustable1[16] = { 5, 6, 5, 5, 4, 6, 6, 6, 6, 5, 5, 6, 4, 5, 6, 5 };     /* 0x46c9c: not used */
unsigned char bonustable2[16] = { 3, 6, 3, 5, 3, 6, 6, 6, 1, 3, 5, 3, 3, 5, 6, 3 };     /* 0x46cac */

/* ---- _BSS, not laid out here ----------------------------------------------------------------- */

char spelernaam[200];               /* 0x5c5bc */

/* 0x18c17 */
void showdamage(struct item *s)
{
    int d = s->value / 10 - 1;
    if (d > 9) d = 9;
    if (d < 0) d = 0;
    switch (currentmodule) {
    case 3:
        teken_frame(4, d, s->x0, s->y0);
        break;
    case 1:
    case 2:
    case 4:
        teken_frame(4, d, s->x1, s->y1);
        break;
    }
}

/* 0x18c78; its first block is at 0x18dad: Watcom moved it next to handlestatus, which ends by calling it */
void showbenzine(struct item *s)
{
    int v, hundreds, tens, ones;

    v = s->value;
    hundreds = v / 100;
    v -= hundreds * 100;
    tens = v / 10;
    ones = v - tens * 10;
    switch (currentmodule) {
    case 3:
        teken_frame(2, hundreds, s->x0, s->y0);
        teken_frame(2, tens, s->x0 + 0x15, s->y0 - 1);
        teken_frame(2, ones, s->x0 + 0x2b, s->y0 - 2);
        break;
    case 1:
    case 2:
    case 4:
        teken_frame(3, hundreds, s->x1, s->y1);
        teken_frame(3, tens, s->x1 + 0x16, s->y1);
        teken_frame(3, ones, s->x1 + 0x2c, s->y1);
        break;
    }
}

/* 0x18d03 */
void showstatus(struct item *s)
{
    int tens = s->value / 10;
    int ones = s->value - tens * 10;
    switch (currentmodule) {
    case 3:
        teken_frame(1, tens, s->x0, s->y0);
        teken_frame(1, ones, s->x0 + 0x11, s->y0);
        break;
    case 1:
    case 2:
    case 4:
        teken_frame(1, tens, s->x1, s->y1);
        teken_frame(1, ones, s->x1 + 0x11, s->y1);
        break;
    }
}

/* 0x18d8a */
void handlestatus(void)
{
    showstatus(&sboost);
    showstatus(&nrocket);
    showdamage(&damage);
    showbenzine(&benzine);
}

/* 0x18e0b */
void playanim(struct animitem *s)
{
    int i;
    for (i = 0; i < s->count; i++) {
        switch (currentmodule) {
        case 3:
            restorecenter_teken_frame(s->anim0, i, s->x0, s->y0);
            break;
        case 1:
        case 2:
        case 4:
            restorecenter_teken_frame(s->anim1, i, s->x1, s->y1);
            break;
        }
        xvga_do_screen_update();
        WAITMILLISEC(10);
    }
}

/* 0x18e7f: picks the prize for a good answer and shows it */
void bepaalprijs(void)
{
    int r;

    if (damage.value == 100)
        currentbonus = bonustable[rand() % 16];
    if (benzine.value < 60 || damage.value != 100)
        currentbonus = bonustable2[rand() % 16];
    if (damage.value == 0)
        currentbonus = 2;
    if (currentbonus == 3 && damage.value == 100)
        currentbonus = rand() % 2;
    if (currentbonus == 2 && damage.value == 100)
        currentbonus = rand() % 2;
    if (currentbonus == 1 && nrocket.value == 99)
        currentbonus = 0;
    if (currentbonus == 0 && sboost.value == 99)
        currentbonus = 1;
    if (geluid)
        stop_track_fx(0);
    switch (currentbonus) {
    case 0:
        r = rand() % bonussample[0].count;
        if (geluid)
            play_track(0, bonussample[0].tracks[r] + 0x12, 0x40);
        playanim(&bonusboost);
        break;
    case 1:
        r = rand() % bonussample[1].count;
        if (geluid)
            play_track(0, bonussample[1].tracks[r] + 0x12, 0x40);
        playanim(&bonusrocket);
        break;
    case 2:
        r = rand() % bonussample[2].count;
        if (geluid)
            play_track(0, bonussample[2].tracks[r] + 0x12, 0x40);
        playanim(&bonusauto);
        break;
    case 3:
        r = rand() % bonussample[3].count;
        if (geluid)
            play_track(0, bonussample[3].tracks[r] + 0x12, 0x40);
        playanim(&bonusrepair);
        break;
    case 4:
        if (geluid)
            play_track(0, 16, 0x40);
        playanim(&bonusbenzine5);
        break;
    case 5:
        if (geluid)
            play_track(0, 17, 0x40);
        playanim(&bonusbenzine10);
        break;
    case 6:
        if (geluid)
            play_track(0, 18, 0x40);
        playanim(&bonusbenzine15);
        break;
    }
}

/* 0x1910f: a good answer: RedCat nods and the prize is added */
void goedantwoord(void)
{
    int r, i;

    if (geluid) {
        while (!check_track(1))
            ;
        if (geluid)
            stop_track_fx(0);
    }
    r = rand() % goedsample.count;
    if (geluid)
        play_track(0, goedsample.tracks[r], 0x40);
    playanim(&redcathoofdja);
    if (geluid)
        while (!check_track(0))
            ;
    switch (currentbonus) {
    case 2:
        if (damage.value < 100)
            if (geluid)
                play_track(0, 9, 0x40);
        damage.value = 100;
        showdamage(&damage);
        xvga_do_screen_update();
        break;
    case 0:
        if (sboost.value < 99)
            if (geluid)
                play_track(0, 9, 0x40);
        for (i = 0; i < 5; i++)
            if (sboost.value < 99) {
                sboost.value++;
                showstatus(&sboost);
                xvga_do_screen_update();
                if (geluid)
                    play_track(1, 8, 0x40);
                WAITMILLISEC(200);
            }
        break;
    case 1:
        if (nrocket.value < 99)
            if (geluid)
                play_track(0, 9, 0x40);
        for (i = 0; i < 5; i++)
            if (nrocket.value < 99) {
                nrocket.value++;
                showstatus(&nrocket);
                xvga_do_screen_update();
                if (geluid)
                    play_track(1, 8, 0x40);
                WAITMILLISEC(200);
            }
        break;
    case 3:
        if (damage.value < 100)
            if (geluid)
                play_track(0, 9, 0x40);
        if (damage.value < 100) {
            damage.value += 30;
            if (damage.value > 100)
                damage.value = 100;
            showdamage(&damage);
            xvga_do_screen_update();
            if (geluid)
                play_track(1, 1, 0x40);
            WAITMILLISEC(200);
        }
        break;
    case 4:
        for (i = 0; i < 5; i++)
            if (benzine.value < 150) {
                benzine.value++;
                showbenzine(&benzine);
                xvga_do_screen_update();
                if (geluid)
                    add_stereo_sound_fx(1, 0x40, 0, 0xff, 0xff);
                WAITMILLISEC(200);
            }
        break;
    case 5:
        for (i = 0; i < 10; i++)
            if (benzine.value < 150) {
                benzine.value++;
                showbenzine(&benzine);
                xvga_do_screen_update();
                if (geluid)
                    add_stereo_sound_fx(1, 0x40, 0, 0xff, 0xff);
                WAITMILLISEC(200);
            }
        break;
    case 6:
        for (i = 0; i < 15; i++)
            if (benzine.value < 150) {
                benzine.value++;
                showbenzine(&benzine);
                xvga_do_screen_update();
                if (geluid)
                    add_stereo_sound_fx(1, 0x40, 0, 0xff, 0xff);
                WAITMILLISEC(200);
            }
        break;
    }
    if (geluid)
        while (!check_track(0))
            ;
}

/* 0x19471 */
void foutantwoord(void)
{
    int r;
    if (geluid) {
        while (!check_track(1))
            ;
        if (geluid)
            stop_track_fx(0);
    }
    r = rand() % foutsample.count;
    if (geluid)
        play_track(0, foutsample.tracks[r], 0x40);
    playanim(&redcathoofdnee);
    if (geluid)
        while (!check_track(0))
            ;
}

/* 0x194e7 */
int centerxstring(char *s, int width)
{
    struct ascii_set *set = get_current_ascii_set();
    if (width <= strlen(s) * set->xsize)
        return 0;
    return (width - strlen(s) * set->xsize) >> 1;
}

/* 0x1953f */
int centerystring(int y)
{
    return (y - get_current_ascii_set()->ysize) / 2;
}

/* 0x1955b */
void showsommenleft(int n)
{
    SET_CURRENT_ASCII_SET(set2);
    SET_ASCII_BK_COLOR(0);
    buffer_printf(xvga_screen, scr_x_size, scr_y_size, 0x240, 0x86, "%d ", n);
    SET_CURRENT_ASCII_SET(set3);
    SET_ASCII_BK_COLOR(0xff);
}

/* 0x195e3: the fixed parts of a module's screen, with the pupil's groep and name */
void drawmainbuttons(void)
{
    int groep = 0;

    SET_CURRENT_ASCII_SET(set2);
    switch (currentgroep) {
    case 3:
        groep = 3;
        break;
    case 4:
        groep = 4;
        break;
    case 5:
        groep = 5;
        break;
    case 0:
        groep = 6;
        break;
    case 1:
        groep = 7;
        break;
    case 2:
        groep = 8;
        break;
    }
    switch (currentmodule) {
    case 1:
        teken_frame(18, 0, 502, 424);
        teken_frame(19, 0, 502, 368);
        teken_frame(43, 0, 183, 10);
        buffer_printf(xvga_screen, scr_x_size, scr_y_size, 520, 105, "%d", groep);
        buffer_printf(xvga_screen, scr_x_size, scr_y_size, 520, 76, "%s", spelernaam);
        break;
    case 2:
        teken_frame(43, 1, 183, 10);
        if (currentgroep == 3 || currentgroep == 4 || currentgroep == 5)
            teken_frame(22, 0, 452, 226);
        buffer_printf(xvga_screen, scr_x_size, scr_y_size, 520, 105, "%d", groep);
        buffer_printf(xvga_screen, scr_x_size, scr_y_size, 520, 76, "%s", spelernaam);
        break;
    case 3:
        teken_frame(43, 2, 183, 10);
        buffer_printf(xvga_screen, scr_x_size, scr_y_size, centerxstring("1", 98) + 537, 420, "%d", groep);
        buffer_printf(xvga_screen, scr_x_size, scr_y_size, centerxstring(spelernaam, 98) + 537, 370, "%s", spelernaam);
        break;
    case 4:
        teken_frame(19, 0, 503, 368);
        teken_frame(20, 0, 503, 424);
        teken_frame(43, 3, 183, 10);
        buffer_printf(xvga_screen, scr_x_size, scr_y_size, 520, 105, "%d", groep);
        buffer_printf(xvga_screen, scr_x_size, scr_y_size, 520, 76, "%s", spelernaam);
        break;
    }
    SET_CURRENT_ASCII_SET(set3);
}

/* 0x19842 */
void handlebuttondown(int anim, int x, int y)
{
    teken_frame(anim, 1, x, y);
    xvga_do_screen_update();
    WAITMILLISEC(0x96);
}

/* 0x19862 */
void handlebuttonup(int anim, int x, int y)
{
    teken_frame(anim, 0, x, y);
    xvga_do_screen_update();
}

/* 0x19875 */
void resetstatus(void)
{
    benzine.value = 0x64;
    damage.value = 0x64;
    nrocket.value = 2;
    sboost.value = 2;
    geluid = sound_ok() != 0;
}

/* 0x198c7 */
void loadstatus(void)
{
    if (load_overdracht()) {
        benzine.value = overdracht.fuel;
        damage.value = overdracht.damage;
        if (damage.value < 0)
            damage.value = 0;
        nrocket.value = overdracht.rockets;
        sboost.value = overdracht.boosts;
        currentgroep = overdracht.groep;
        switch (currentgroep) {
        case 6: currentgroep = 0; break;
        case 7: currentgroep = 1; break;
        case 8: currentgroep = 2; break;
        case 3: currentgroep = 3; break;
        case 4: currentgroep = 4; break;
        case 5: currentgroep = 5; break;
        }
        strncpy(spelernaam, overdracht.names[0], 11);
        currentmodule = overdracht.stage;
        if (sound_ok())
            geluid = overdracht.sound;
        else
            geluid = 0;
        return;
    }
    strncpy(spelernaam, "  ", 11);
    resetstatus();
}

/* 0x199cf */
void savestatus(void)
{
    overdracht.fuel = benzine.value;
    overdracht.damage = damage.value;
    overdracht.rockets = nrocket.value;
    overdracht.boosts = sboost.value;
    switch (currentgroep) {
    case 0: currentgroep = 6; break;
    case 1: currentgroep = 7; break;
    case 2: currentgroep = 8; break;
    case 3: currentgroep = 3; break;
    case 4: currentgroep = 4; break;
    case 5: currentgroep = 5; break;
    }
    overdracht.groep = currentgroep;
    save_overdracht();
}

/* 0x19a50 */
void playintrosamples(void)
{
    int stopped = 0;
    if (geluid) {
        int i;
        for (i = 0; i < introsample[currentmodule - 1].count; i++) {
            play_track(0, introsample[currentmodule - 1].tracks[i] + 0x12, 0x40);
            while (!check_track(0)) {
                if (KEYISPRESSED(1) || KEYISPRESSED(0x1c) || KEYISPRESSED(0x1f)) {
                    stopped = 1;
                    break;
                }
            }
            if (stopped == 1)
                break;
        }
    }
    if (geluid)
        stop_track_fx(0);
}

/* 0x19af7 */
void showtitel(void)
{
    switch (currentmodule) {
    case 1: teken_frame(0x2b, 0, 0xb7, 0xa); break;
    case 2: teken_frame(0x2b, 1, 0xb7, 0xa); break;
    case 3: teken_frame(0x2b, 2, 0xb7, 0xa); break;
    case 4: teken_frame(0x2b, 3, 0xb7, 0xa); break;
    }
}

/* 0x19b77 */
void showhelpmode(int n)
{
    if (n < 0x32) {
        switch (currentmodule) {
        case 1: teken_frame(0x2b, 0, 0xb7, 0xa); break;
        case 2: teken_frame(0x2b, 1, 0xb7, 0xa); break;
        case 3: teken_frame(0x2b, 2, 0xb7, 0xa); break;
        case 4: teken_frame(0x2b, 3, 0xb7, 0xa); break;
        }
    } else {
        teken_frame(0x3a, 0, 0xb7, 0xa);
    }
    xvga_do_screen_update();
}

/* 0x19c04 */
int playsample(int n, int times)
{
    int stopped = 0;
    int i;

    n += 0x12;
    if (geluid) {
        for (i = 0; i < times; i++) {
            play_track(0, n, 0x40);
            while (!check_track(0)) {
                if (KEYISPRESSED(1) || KEYISPRESSED(0x1c) || KEYISPRESSED(0x1f)) {
                    stopped = 1;
                    break;
                }
                showhelpmode(frame);
                if (++frame == 0x64)
                    frame = 0;
            }
            if (stopped == 1)
                break;
        }
    }
    if (geluid)
        stop_track_fx(0);
    return stopped;
}