/* infio.c: C:\WORK\REKENM\PROG\infio.c, 0x10a92-0x10dd7: RRRIO.INF, the block of settings and scores
   REKEN and RRR hand each other, and which exercise module or race comes next. RRR.EXE has its own
   copy (src/rrrio.c); here load_overdracht clears unused08 too and leaves race_done alone when the file
   is good, and do_get_next_module does not turn module 4 into 3 for groep 3 (main() does that). */

#include "reken.h"

/* 0x44f5c: the map per [world][stage], 0 = no race */
static int tracks[6][5] = {
    {  1,  2,  0,  3,  0 }, {  4,  0,  5,  6,  0 }, {  7,  8,  9, 10,  0 },
    { 11, 12,  0, 13, 14 }, { 15,  0, 16, 17, 18 }, { 19, 20, 21, 22, 23 }
};

/* 0x44fd4 */
char *somnaam[5] = {
    "Handig rekenen    ", "Wat is waar?      ", "Memory            ", "Grote getallenspel",
    "                  "
};

/* 0x44fe8 */
char *racenames[6] = {
    "De Welkomstrace   ", "De Rotsvlakte     ", "De Snelweg        ", "De Puzzelkloof    ",
    "De Cactusvallei   ", "De Laatste Kans   "
};

/* 0x45000: which exercise modules are on, per [world][module - 1] */
static int som_tabel[6][4] = {
    { 1, 0, 1, 0 }, { 0, 1, 1, 0 }, { 1, 1, 1, 0 },
    { 1, 0, 1, 1 }, { 0, 1, 1, 1 }, { 1, 1, 1, 1 }
};

/* ---- 0x10a92 -------------------------------------------------------------------------------- */

struct overdracht overdracht;           /* 0x534f4 */

void save_overdracht(void)
{
    FILE *f = fopen("RRRIO.INF", "wb");
    fwrite(&overdracht, 0x228, 1, f);
    fclose(f);
}

/* ---- 0x10ac9 -------------------------------------------------------------------------------- */

int load_overdracht(void)
{
    FILE *f;
    int i;

    f = fopen("RRRIO.INF", "rb");
    if (f != NULL) {
        fread(&overdracht, 0x228, 1, f);
        if (overdracht.version == 3) {
            fclose(f);
            return 1;
        }
    }
    overdracht.version = 3;
    overdracht.damage = 100;
    overdracht.unused08 = 0;
    overdracht.boosts = 5;
    overdracht.unused10 = 0;
    overdracht.rockets = 10;
    overdracht.unused18 = 0;
    overdracht.unused1c = 0;
    overdracht.fuel = 75;
    overdracht.stage = 0;
    overdracht.groep = 6;
    overdracht.world = 0;
    overdracht.sound = 3;
    overdracht.joystick = 0;
    overdracht.joy[0] = -1;
    overdracht.joy[1] = -1;
    overdracht.joy[4] = -1;
    overdracht.joy[5] = -1;
    overdracht.joy[2] = -1;
    overdracht.joy[3] = -1;
    overdracht.keys[0] = 0x1c;
    overdracht.keys[1] = 0x36;
    overdracht.keys[2] = 0x4b;
    overdracht.keys[3] = 0x4d;
    overdracht.keys[4] = 0x48;
    overdracht.keys[5] = 0x50;
    for (i = 0; i < 4; i++)
        overdracht.names[i][0] = 0;
    overdracht.race_done = 0;
    overdracht.start_order[0] = 0;
    overdracht.start_order[1] = 2;
    overdracht.start_order[2] = 4;
    overdracht.waypoints[0] = 0;
    overdracht.waypoints[1] = 0;
    overdracht.waypoints[2] = 0;
    overdracht.points[0] = 0;
    overdracht.points[1] = 0;
    overdracht.points[2] = 0;
    overdracht.joy_rocket = 0;
    overdracht.joy_boost = 0;
    save_overdracht();
    return 0;
}

/* ---- 0x10cad -------------------------------------------------------------------------------- */

int do_get_next_module(int set, int world, int groep)
{
    int i;

    if (set || world == -1)
        world = overdracht.world;
    if (set || groep == -1)
        groep = overdracht.groep;
    i = overdracht.stage;
    if (!overdracht.race_done && i > 0)
        return i;
    do
        i++;
    while (i <= 4 && som_tabel[world][i - 1] == 0);
    if (i > 4 || i < 1)
        return -1;
    if (set)
        overdracht.stage = i;
    return i;
}


/* ---- 0x10d19 -------------------------------------------------------------------------------- */

int get_next_module(void)
{
    return do_get_next_module(1, -1, -1);
}


/* ---- 0x10d2f -------------------------------------------------------------------------------- */

int peek_next_module(int world, int groep)
{
    return do_get_next_module(0, world, groep);
}


/* ---- 0x10d3d -------------------------------------------------------------------------------- */

int get_current_track(void)
{
    return tracks[overdracht.world][overdracht.stage] - 1;
}

/* ---- 0x10d60 -------------------------------------------------------------------------------- */

/* the spelling matters: a `for (i = stage; i < 5; i++) if (...) break;` is rotated by -ol and
   tests at the bottom; the game tests at the top */
int last_track(void)
{
    int i = overdracht.stage;
    while (i <= 4 && tracks[overdracht.world][i] == 0)
        i++;
    return i == 4;
}

/* ---- 0x10d9e -------------------------------------------------------------------------------- */

int first_track(void)
{
    int i = overdracht.stage;
    while (i > 0 && tracks[overdracht.world - 1][i] != 0)
        i--;
    return i == overdracht.stage;
}
