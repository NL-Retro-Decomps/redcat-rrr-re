/* logic.c -- the game-logic half of REKEN.EXE (QUEUE.md Q8).
 *
 * Every function below is byte-matched against REKEN.EXE with
 * src/reken/check.sh (Watcom C/C++ 10.5, -bt=dos -3r -s -ox). Function
 * addresses and data symbols come from
 * reverse-engineering/analysis/reken_names.txt. The data globals
 * (damage, sboost, ...) live in the EXE's _DATA segment; they are only
 * referenced here, never defined, exactly as main.c treats currentmodule.
 */

#include "reken.h"

/* ---- pieces not declared in reken.h ---- */
int       rand(void);                       /* 0x22bd2  Watcom CRT LCG           */
unsigned  strlen(char *s);                  /* inlined by wcc to repne scasb     */
int       buffer_printf(char *buf, int w, int h, int x, int y, char *fmt, ...); /* 0x1ea52 cdecl */
void      xvga_do_screen_update(void);      /* 0x1de84                            */
int       stop_track_fx(int track);         /* 0x1b69e  dma6.c                   */
void      __pascal WAITMILLISEC(int ms);    /* 0x249f3  beep.c                   */
int       __pascal KEYISPRESSED(short key); /* 0x24b36  int9v2.c                 */
extern short scr_y_size;                    /* 0x66c4a  rctools.c                */
extern char set2[], set3[];                 /* 0x442c9 / 0x447e6  main.c         */

struct asciset {                            /* ascii header; only the sizes used */
    char  pad[0x418];
    short xsize;                            /* +0x418 */
    short ysize;                            /* +0x41a */
};
struct asciset *get_current_ascii_set(void);   /* 0x217d6  rcascii.c */

/* ---- logic.c data ---- */
extern unsigned char geluid;                /* 0x46c87 */

struct item {                               /* 0x14 bytes: damage sboost nrocket benzine */
    int x0, y0;                             /* +0x00 +0x04  module 3 spot    */
    int x1, y1;                             /* +0x08 +0x0c  module 1/2/4 spot */
    int value;                              /* +0x10 */
};
extern struct item damage, sboost, nrocket, benzine; /* 0x468ec 0x46900 0x46914 0x46928 */

struct animitem {                           /* 0x1c bytes: redcathoofd* bonus*  */
    int x0, y0;                             /* +0x00 +0x04 */
    int x1, y1;                             /* +0x08 +0x0c */
    int count;                              /* +0x10  steps to play */
    int anim0;                              /* +0x14  module 3 animation */
    int anim1;                              /* +0x18  module 1/2/4 animation */
};
extern struct animitem redcathoofdnee;      /* 0x467f0 */

extern int foutsample[];                    /* 0x46c30  [0]=count, [1..]=samples */
extern char spelernaam[];                   /* 0x5c5bc */
extern int frame;                           /* 0x46c88 */
char *strncpy(char *, const char *, int);   /* 0x24bfa  CRT strncpy, register convention */

struct introsample_entry {                  /* 0x54 bytes: count + track ids */
    int count;
    int tracks[20];
};
extern struct introsample_entry introsample[];   /* 0x4693c */

void showbenzine(struct item *s);           /* 0x18dad, called by handlestatus above it */

/* ---- functions, in address order ---- */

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

/* 0x18dad */
void showbenzine(struct item *s)
{
    int hundreds = s->value / 100;
    int rem = s->value - hundreds * 100;
    int tens = rem / 10;
    int ones = rem - tens * 10;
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
    r = rand() % foutsample[0];
    if (geluid)
        play_track(0, foutsample[1 + r], 0x40);
    playanim(&redcathoofdnee);
    if (geluid)
        while (!check_track(0))
            ;
}

/* 0x194e7 */
int centerxstring(char *s, int width)
{
    struct asciset *set = get_current_ascii_set();
    if (width > strlen(s) * set->xsize)
        return (width - strlen(s) * set->xsize) >> 1;
    return 0;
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
        case 3: currentgroep = 0; break;
        case 4: currentgroep = 1; break;
        case 5: currentgroep = 2; break;
        case 6: currentgroep = 3; break;
        case 7: currentgroep = 4; break;
        case 8: currentgroep = 5; break;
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
            if (stopped)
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
    if (n >= 0x32) {
        teken_frame(0x3a, 0, 0xb7, 0xa);
    } else {
        switch (currentmodule) {
        case 1: teken_frame(0x2b, 0, 0xb7, 0xa); break;
        case 2: teken_frame(0x2b, 1, 0xb7, 0xa); break;
        case 3: teken_frame(0x2b, 2, 0xb7, 0xa); break;
        case 4: teken_frame(0x2b, 3, 0xb7, 0xa); break;
        }
    }
    xvga_do_screen_update();
}

/* 0x19c04 */
int playsample(int n, int times)
{
    int stopped = 0;
    int i;
    if (geluid) {
        for (i = 0; i < times; i++) {
            play_track(0, n + 0x12, 0x40);
            while (!check_track(0)) {
                if (KEYISPRESSED(1) || KEYISPRESSED(0x1c) || KEYISPRESSED(0x1f)) {
                    stopped = 1;
                    break;
                }
                showhelpmode(frame);
                if (++frame == 0x64)
                    frame = 0;
            }
            if (stopped)
                break;
        }
    }
    if (geluid)
        stop_track_fx(0);
    return stopped;
}