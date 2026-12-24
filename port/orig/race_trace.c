/* The race's log for tools/check_race.py: linked into rrr (target race_trace) between the game and dospc.c, it
   writes down every picture, colour, sound and film the game asks for and, at each picture of the race, the state
   of everything that moves. A simple driver follows the route of one of the others, so that a race gets finished; the keys
   are in the log, for the original to get the same ones.

     RACE_TRACE=<pictures at most>,<driver's seed>,<sound: 0 or 1>,<picture to write all of>,
                <picture to press Esc at>  race_trace <rrr's own arguments>
     RACE_TRACE=play[,<driver's seed>]  race_trace ...    no log, the game as it is with that driver */
#include "rrr.h"
#include "dospc.h"
#undef printf
#undef exit
#undef getenv

static unsigned crc_table[256];

static unsigned crc(const void *data, int n)
{
    const unsigned char *p = data;
    unsigned c = ~0u;
    int i, k;

    if (!crc_table[1])
        for (i = 0; i < 256; i++) {
            c = (unsigned)i;
            for (k = 0; k < 8; k++)
                c = c & 1 ? c >> 1 ^ 0xedb88320u : c >> 1;
            crc_table[i] = c;
        }
    c = ~0u;
    while (n-- > 0)
        c = c >> 8 ^ crc_table[(c ^ *p++) & 255];
    return ~c;
}

static int play, pictures, limit = 3000, sound, all = -1, quit = -1;
static unsigned dice = 1;

static int roll(int n)
{
    dice = dice * 1103515245u + 12345;
    return (int)(dice >> 16 & 0x7fff) % n;
}

static void setup(void)
{
    static int done;
    char *s = getenv("RACE_TRACE");

    if (!done && s && strncmp(s, "play", 4) == 0) {
        play = 1;
        sscanf(s + 4, ",%u", &dice);
    } else if (!done && s)
        sscanf(s, "%d,%u,%d,%d,%d", &limit, &dice, &sound, &all, &quit);
    done = 1;
}

/* everything without pointers, as the original has it in memory */
static void state(void)
{
    static short o[306 * 6], s[306 * 5];
    int i;

    for (i = 0; i < 306; i++) {
        memcpy(o + i * 6, &xvga_objects[i], 12);
        s[i * 5] = xvga_sprites[i].x;
        s[i * 5 + 1] = xvga_sprites[i].y;
        s[i * 5 + 2] = xvga_sprites[i].mode;
        s[i * 5 + 3] = xvga_sprites[i].w;
        s[i * 5 + 4] = xvga_sprites[i].h;
    }
    printf("S %d bodies %08x stats %08x order %08x objects %08x sprites %08x waypoints %d %d %d lap %d %d %d scroll %d %d"
           " crash %d %d %d", pictures, crc(bodies, 306 * sizeof *bodies), crc(stats, 3 * sizeof *stats), crc(order, 306 * sizeof *order),
           crc(o, sizeof o), crc(s, sizeof s), waypoint_index0, waypoint_index2, waypoint_index4, finished0, finished2,
           finished4, scroll_x, scroll_y, crash0, crash2, crash4);
    for (i = 0; i < 3; i++)
        printf(" | %d %d %d %d %d %d %d %d", bodies[i * 2].x, bodies[i * 2].y, bodies[i * 2].z, bodies[i * 2].speed,
               stats[i].heading, stats[i].fuel, stats[i].damage, stats[i].rockets);
    printf("\n");
    for (i = 0; pictures == all && i < 306; i++)
        printf("B %d anim %d frame %d: %d %d %d %d %d %d %d %d %d %d\n", i, xvga_objects[i].anim, xvga_objects[i].frame,
               bodies[i].x, bodies[i].y, bodies[i].z, bodies[i].vx, bodies[i].vy, bodies[i].vz, bodies[i].speed,
               bodies[i].order_bias, bodies[i].stats, bodies[i].timer);
}

static void drive(void)
{
    static const int scan[11] = { 0x48, 0x50, 0x4b, 0x4d, 0x1c, 0x36, 0x3b, 0x3c, 0x3d, 0x14, 0x01 };
    static struct waypoint *way;
    static int x, y, still, lost, dir, next = 1, count;
    int k[11] = { 0 }, dx, dy, i;

    if (!way) {
        way = roll(2) ? waypoint2 : waypoint4;
        count = way == waypoint2 ? waypoint_count2 : waypoint_count4;
    }
    for (;;) {
        dx = (way[next].x - bodies[0].x) >> 16;
        dy = (way[next].y - bodies[0].y) >> 16;
        if (next == count - 1 || abs(dx) + abs(dy) > 100)
            break;
        next++;
    }
    still = abs(bodies[0].x - x) + abs(bodies[0].y - y) < 0x10000 ? still + 1 : 0;
    x = bodies[0].x;
    y = bodies[0].y;
    if (still > 25 && !lost) {
        lost = 10 + roll(40);
        dir = roll(9);
    }
    if (lost) {
        lost--;
        dx = (dir % 3 - 1) * 100;
        dy = (dir / 3 - 1) * 100;
    }
    k[0] = dy < -12;
    k[1] = dy > 12;
    k[2] = dx < -12;
    k[3] = dx > 12;
    k[4] = roll(60) == 0;                       /* boost, rocket */
    k[5] = roll(40) == 0;
    if (roll(100) == 0)
        k[6 + roll(4)] = 1;                     /* F1-F3: who is in the picture; t: the horn */
    k[10] = pictures == quit;
    if (!play)
        printf("K");
    for (i = 0; i < 11; i++) {
        mouse_keys[scan[i]] = k[i];
        if (k[i] && !play)
            printf(" %d", scan[i]);
    }
    if (!play)
        printf("\n");
}

/* ---- the calls (--wrap in CMakeLists.txt) ----------------------------------------------------- */

/* the game leaves parts of its tables as they come: zero, as in the emulator */
void *__wrap_malloc(size_t n) { return calloc(1, n); }

void __real_fg_vbpaste(int x0, int x1, int y0, int y1, int x, int y);
void __wrap_fg_vbpaste(int x0, int x1, int y0, int y1, int x, int y)
{
    setup();
    if (play) {
        __real_fg_vbpaste(x0, x1, y0, y1, x, y);
        if (x1 - x0 >= 480 && x1 - x0 < 639)
            drive();
        return;
    }
    printf("P %d %d %d %d %d %d %08x\n", x0, x1, y0, y1, x, y, crc(xvga_screen, scr_x_size * scr_y_size));
    if (x1 - x0 >= 480 && x1 - x0 < 639) {
        state();
        if (++pictures >= limit) {
            printf("E limit\n");
            exit(0);
        }
        drive();
    }
}

void __real_fg_setdacs(int colour, int n, unsigned char *rgb);
void __wrap_fg_setdacs(int colour, int n, unsigned char *rgb)
{
    setup();
    if (play) {
        __real_fg_setdacs(colour, n, rgb);
        return;
    }
    printf("C %d %d %08x\n", colour, n, crc(rgb, n * 3));
}

int __real_main_sound_init(int argc, char **argv);
int __wrap_main_sound_init(int argc, char **argv)
{
    int i;

    setup();
    if (play)
        return __real_main_sound_init(argc, argv);
    for (i = 0; i < 4; i++)
        tracks[i] = -1;
    sound_install_ok = sound;
    max_tracks = 4;
    return sound ? 0 : -1;
}

/* a sound is over when the game has asked 40 times */
static int busy[4];

int __real_play_sound_fx(int track, int sample, unsigned char vol);
int __wrap_play_sound_fx(int track, int sample, unsigned char vol)
{
    if (play)
        return __real_play_sound_fx(track, sample, (unsigned char)vol);
    printf("T %d %d %d\n", track, sample, vol);
    busy[track] = 40;
    return 0;
}

int __real_dos_track_busyp(int track);
int __wrap_dos_track_busyp(int track)
{
    if (play)
        return __real_dos_track_busyp(track);
    return busy[track] > 0 && busy[track]-- > 0;
}

int __real_stop_track_fx(int track);
int __wrap_stop_track_fx(int track)
{
    if (play)
        return __real_stop_track_fx(track);
    printf("X %d\n", track);
    busy[track] = 0;
    return 0;
}

void __real_buffer_play_smack_sound_xy(void *buf, int x, int y, int w, int h, char *name, int flags, int track,
                                       int sample);
void __wrap_buffer_play_smack_sound_xy(void *buf, int x, int y, int w, int h, char *name, int flags, int track,
                                       int sample)
{
    if (play) {
        __real_buffer_play_smack_sound_xy(buf, x, y, w, h, name, flags, track, sample);
        return;
    }
    printf("F %d %d %d %d %s %d %d %d\n", x, y, w, h, name, flags, track, sample);
}

void __real_dos_exit(int code);
void __wrap_dos_exit(int code)
{
    if (play)
        __real_dos_exit(code);
    printf("E exit %d\n", code);
    printf("H %08x %08x\n", crc(&rrrio, sizeof rrrio), crc(high, sizeof high));
    dospc_quit();
    exit(0);
}
