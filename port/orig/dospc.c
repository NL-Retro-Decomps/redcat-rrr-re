/* The PC the original programs run on: the clock, the keyboard and Sound Blaster at the level of
   their ports and interrupts, and the few Fastgraph and DOS extender functions the game's
   libraries call. The original keyboard handler (src/lib/int9v2.c) and sound mixer
   (src/lib/dma6.c) run on it unchanged.

   A test script (--test) replaces window, sound and clock: time then only passes while the game
   waits, so a run gives the same pictures every time. Commands, separated by spaces:
     wait:MS   key:SCANCODE   down:SCANCODE   up:SCANCODE   click:X:Y   move:X:Y   shot:FILE.ppm   quit */
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include "dospc.h"

#define W 640
#define H 480
#define PUMP_MS     8           /* between two looks at the events */
#define KEY_MS      80          /* how long a test script holds a key */
#define TAP_MS      60          /* the shortest a key is down */
#define SCREEN_MS   10          /* what copying a whole screen to the video card takes: an animation
                                   then runs a frame a clock tick, as REKEN.EXE does in DOSBox-X
                                   (docs/research/discoveries.md; from 55 on it would be every two) */

#define KBHIT_CALLS 4           /* how often the name's field looks for a key each ms */

typedef void (*vect)();

static struct dospc_options opt;
static SDL_Window *win;
static SDL_Renderer *ren;
static SDL_Texture *tex;
static SDL_AudioDeviceID audio;

static unsigned char screen[W * H];     /* the video card's memory */
static int video_mode = 25, screen_w = W, screen_h = H;
static Uint32 dac[256];
static int dirty;
static unsigned test_ms;                /* the test script's clock */
static unsigned last_pump;

static void bios_int9(void);
static vect vectors[256] = { [9] = bios_int9 };

/* ---- time ------------------------------------------------------------------------------------ */

static unsigned now_ms(void)
{
    return opt.test ? test_ms : SDL_GetTicks();
}

static void idle(int ms)
{
    if (opt.test)
        test_ms += (unsigned)ms;
    else
        SDL_Delay((Uint32)ms);
    dospc_poll();
}

unsigned dospc_ms(void)
{
    return now_ms();
}

void dospc_wait(int ms)
{
    idle(ms);
}

/* Watcom's clock(): hundredths of a second from DOS, whose time moves with the BIOS tick,
   18.2 a second (docs/research/discoveries.md) */
int dos_clock(void)
{
    double ticks;

    idle(1);
    ticks = (double)(int)(now_ms() / 54.9254);
    return (int)(ticks * 5.49254);
}

/* ---- the keyboard: scan codes at port 0x60, interrupt 9 -------------------------------------- */

static int scan_code;
static struct { unsigned char code; } key_queue[64];
static int keys_queued;

static void queue_key(int scan, int down)
{
    if (scan && keys_queued < 64)
        key_queue[keys_queued++].code = (unsigned char)(down ? scan : scan | 0x80);
}

#ifdef __EMSCRIPTEN__
/* the page's buttons for a touch screen (web/touch.js) */
EMSCRIPTEN_KEEPALIVE void dospc_key(int scan, int down)
{
    if (scan > 0 && scan < 0x80)
        queue_key(scan, down);
}
#endif

/* A key that goes down and up at once (a touch keyboard, a test) would not be seen by a game that is busy with an
   animation: its release waits until it has been down for TAP_MS. */
static void send_keys(void)
{
    static unsigned since[128];
    static char is_down[128];
    int i, left;

    for (i = 0; i < keys_queued; i++) {
        int code = key_queue[i].code;

        if (code & 0x80) {
            if (is_down[code & 0x7f] && now_ms() - since[code & 0x7f] < TAP_MS)
                break;
            is_down[code & 0x7f] = 0;
        } else if (!is_down[code]) {
            is_down[code] = 1;
            since[code] = now_ms();
        }
        scan_code = code;
        if (vectors[9])
            vectors[9]();
    }
    left = keys_queued - i;
    memmove(key_queue, key_queue + i, (size_t)left * sizeof key_queue[0]);
    keys_queued = left;
}

/* The BIOS's own interrupt 9: keys of a US keyboard into a buffer, for the program that lets
   its handler call this one (int9v2.c's USE_KEYBUFFER) */
static int bios_key[16], bios_keys;

static void bios_int9(void)
{
    static const char plain[] = "\0\33" "1234567890-=\b\tqwertyuiop[]\r\0asdfghjkl;'`\0\\zxcvbnm,./\0*\0 ";
    static const char shifted[] = "\0\33" "!@#$%^&*()_+\b\tQWERTYUIOP{}\r\0ASDFGHJKL:\"~\0|ZXCVBNM<>?\0*\0 ";
    static int shift, caps, control, alt;
    int code = scan_code & 0x7f, down = !(scan_code & 0x80), c = 0;

    switch (code) {
    case 42: shift = down ? shift | 1 : shift & ~1; return;
    case 54: shift = down ? shift | 2 : shift & ~2; return;
    case 29: control = down; return;
    case 56: alt = down; return;
    case 58: caps ^= down; return;
    }
    if (!down || bios_keys == 16)
        return;
    if (code < (int)sizeof plain - 1 && !alt) {
        c = shift ? shifted[code] : plain[code];
        if (caps && ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')))
            c ^= 32;
        if (code == 15 && shift)
            c = 0;
        if (control)
            c &= 31;
    } else if (code == 74 || code == 78)
        c = code == 74 ? '-' : '+';
    bios_key[bios_keys++] = code << 8 | c;
}

int dos_kbhit(void)
{
    static int calls;

    if (++calls % KBHIT_CALLS == 0)
        idle(1);
    return bios_keys > 0;
}

int _bios_keybrd(int service)
{
    int k;

    while (!bios_keys)
        idle(1);
    k = bios_key[0];
    memmove(bios_key, bios_key + 1, (size_t)--bios_keys * sizeof bios_key[0]);
    return k;
}

/* PC scan codes of the SDL keys */
static int pc_scan(SDL_Scancode c)
{
    static const char letters[] = {
        30, 48, 46, 32, 18, 33, 34, 35, 23, 36, 37, 38, 50,   /* a..m */
        49, 24, 25, 16, 19, 31, 20, 22, 47, 17, 45, 21, 44,   /* n..z */
    };

    if (c >= SDL_SCANCODE_A && c <= SDL_SCANCODE_Z)
        return letters[c - SDL_SCANCODE_A];
    if (c >= SDL_SCANCODE_1 && c <= SDL_SCANCODE_0)
        return 2 + (int)(c - SDL_SCANCODE_1);
    if (c >= SDL_SCANCODE_F1 && c <= SDL_SCANCODE_F10)
        return 59 + (int)(c - SDL_SCANCODE_F1);
    switch (c) {
    case SDL_SCANCODE_ESCAPE: return 1;
    case SDL_SCANCODE_MINUS: return 12;
    case SDL_SCANCODE_EQUALS: return 13;
    case SDL_SCANCODE_BACKSPACE: return 14;
    case SDL_SCANCODE_TAB: return 15;
    case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: return 28;
    case SDL_SCANCODE_LCTRL: case SDL_SCANCODE_RCTRL: return 29;
    case SDL_SCANCODE_LSHIFT: return 42;
    case SDL_SCANCODE_SLASH: case SDL_SCANCODE_KP_DIVIDE: return 53;
    case SDL_SCANCODE_RSHIFT: return 54;
    case SDL_SCANCODE_KP_MULTIPLY: return 55;
    case SDL_SCANCODE_LALT: case SDL_SCANCODE_RALT: return 56;
    case SDL_SCANCODE_SPACE: return 57;
    case SDL_SCANCODE_CAPSLOCK: return 58;
    case SDL_SCANCODE_HOME: case SDL_SCANCODE_KP_7: return 71;
    case SDL_SCANCODE_UP: case SDL_SCANCODE_KP_8: return 72;
    case SDL_SCANCODE_PAGEUP: case SDL_SCANCODE_KP_9: return 73;
    case SDL_SCANCODE_KP_MINUS: return 74;
    case SDL_SCANCODE_LEFT: case SDL_SCANCODE_KP_4: return 75;
    case SDL_SCANCODE_KP_5: return 76;
    case SDL_SCANCODE_RIGHT: case SDL_SCANCODE_KP_6: return 77;
    case SDL_SCANCODE_KP_PLUS: return 78;
    case SDL_SCANCODE_END: case SDL_SCANCODE_KP_1: return 79;
    case SDL_SCANCODE_DOWN: case SDL_SCANCODE_KP_2: return 80;
    case SDL_SCANCODE_PAGEDOWN: case SDL_SCANCODE_KP_3: return 81;
    case SDL_SCANCODE_INSERT: case SDL_SCANCODE_KP_0: return 82;
    case SDL_SCANCODE_DELETE: case SDL_SCANCODE_KP_PERIOD: return 83;
    default: return 0;
    }
}

/* ---- the Sound Blaster ----------------------------------------------------------------------- */

/* dma6.c's: the buffer the card plays over and over, in two halves. After each half the card
   interrupts, and the handler mixes that half anew. */
extern int dma_buffer_size;
static unsigned char *dma_block;        /* what realalloc() gave: dma6.c's only block */
static int dsp_command, dsp_args, dsp_arg[3];
static unsigned char dsp_out[4];
static int dsp_nout;
static int card_rate = 22050, card_stereo, card_vector, card_half;
static int card_plays;
static unsigned card_began;             /* without a sound device: since when, and how many bytes went out */
static double card_played;

static void dsp_answer(int v)
{
    if (dsp_nout < 4)
        dsp_out[dsp_nout++] = (unsigned char)v;
}

static void card_start(int stereo)
{
    SDL_AudioSpec want;

    card_stereo = stereo;
    card_half = 0;
    card_plays = 1;
    card_began = now_ms();
    card_played = 0;
    if (opt.test)
        return;
    if (audio)
        SDL_CloseAudioDevice(audio);
    SDL_zero(want);
    want.freq = card_rate;
    want.format = AUDIO_U8;
    want.channels = stereo ? 2 : 1;
    want.samples = 512;
    audio = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    if (audio)
        SDL_PauseAudioDevice(audio, 0);
    else
        fprintf(stderr, "no sound: %s\n", SDL_GetError());
}

static void dsp_write(int v)
{
    static const struct { unsigned char command, args; } takes[] = {
        { 0x14, 2 }, { 0x40, 1 }, { 0x41, 2 }, { 0x48, 2 }, { 0xc6, 3 },
    };
    size_t i;

    if (dsp_args == 0) {
        dsp_command = v;
        for (i = 0; i < sizeof takes / sizeof takes[0]; i++)
            if (takes[i].command == v) {
                dsp_args = -takes[i].args;
                return;
            }
        switch (v) {
        case 0x1c: card_start(0); break;
        case 0xd0:
            card_plays = 0;
            if (audio)
                SDL_ClearQueuedAudio(audio);
            break;
        case 0xe1: dsp_answer(4); dsp_answer(5); break;     /* an SB 16 */
        }
        return;
    }
    dsp_arg[-dsp_args - 1] = v;         /* the last one lands in [0] */
    if (++dsp_args)
        return;
    switch (dsp_command) {
    case 0x40: card_rate = 1000000 / (256 - dsp_arg[0]); break;
    case 0x41: card_rate = dsp_arg[1] << 8 | dsp_arg[0]; break;
    case 0xc6: card_start(dsp_arg[2] >> 5 & 1); break;
    }
}

static void card_half_done(void)
{
    int half = dma_buffer_size / 2;

    if (vectors[card_vector])
        vectors[card_vector]();
    if (audio)
        SDL_QueueAudio(audio, dma_block + card_half * half, (Uint32)half);
    card_half = !card_half;
}

static void run_card(void)
{
    static int busy;
    int half = dma_buffer_size / 2;

    if (!card_plays || !dma_block || half <= 0 || busy)
        return;
    busy = 1;
    if (audio) {
        while (SDL_GetQueuedAudioSize(audio) < (Uint32)half * 2)
            card_half_done();
    } else {                    /* a test, or no sound device: at the card's pace all the same */
        while ((now_ms() - card_began) * (double)(card_rate * (card_stereo ? 2 : 1)) >= card_played * 1000.0) {
            card_half_done();
            card_played += half;
        }
    }
    busy = 0;
}

void *realalloc(int size)
{
    free(dma_block);
    return dma_block = malloc((size_t)size);
}

void realfree(void *p)
{
    if (p == dma_block)
        dma_block = NULL;
    free(p);
}

/* any real-mode address will do, as long as the buffer stays within 64K */
unsigned RealPtr(void *p)
{
    return 0x20000000;
}

/* ---- ports and interrupts -------------------------------------------------------------------- */

#define IS_CARD(port) ((port) >= 0x210 && (port) < 0x290)

unsigned inp(int port)
{
    unsigned v = 0;

    if (port == 0x60)
        return (unsigned)scan_code;
    if (IS_CARD(port))
        switch (port & 15) {
        case 5: return 1;               /* mixer: the interrupt is the card's */
        case 10:
            if (dsp_nout) {
                v = dsp_out[0];
                memmove(dsp_out, dsp_out + 1, sizeof dsp_out - 1);
                dsp_nout--;
            }
            return v;
        case 12: return 0;              /* ready for a command */
        case 14: return dsp_nout ? 0x80 : 0;
        }
    return 0;
}

unsigned outp(int port, int value)
{
    value &= 0xff;
    if (IS_CARD(port))
        switch (port & 15) {
        case 6:
            if (value == 0) {           /* a reset */
                dsp_nout = dsp_args = 0;
                dsp_answer(0xaa);
            }
            break;
        case 12: dsp_write(value); break;
        }
    return (unsigned)value;
}

vect _dos_getvect(int n)
{
    return vectors[n & 255];
}

void _dos_setvect(int n, vect v)
{
    vectors[n & 255] = v;
    if (n != 9)
        card_vector = n & 255;
}

/* ---- the mouse (Fastgraph) ------------------------------------------------------------------- */

static int mouse_x = W / 2, mouse_y = H / 2;
static int mouse_min_x, mouse_max_x = W - 1, mouse_min_y, mouse_max_y = H - 1;
static struct { int down, count, x, y; } button[3];

static void mouse_to(int x, int y)
{
    mouse_x = x < mouse_min_x ? mouse_min_x : x > mouse_max_x ? mouse_max_x : x;
    mouse_y = y < mouse_min_y ? mouse_min_y : y > mouse_max_y ? mouse_max_y : y;
}

static void mouse_press(int n, int down)
{
    if (down) {
        button[n].count++;
        button[n].x = mouse_x;
        button[n].y = mouse_y;
    }
    button[n].down = down;
}

int fg_mouseini(void)
{
    return 2;
}

void fg_mousefin(void)
{
}

void fg_mouselim(int minx, int maxx, int miny, int maxy)
{
    mouse_min_x = minx;
    mouse_max_x = maxx;
    mouse_min_y = miny;
    mouse_max_y = maxy;
    mouse_to(mouse_x, mouse_y);
}

void fg_mousemov(int x, int y)
{
    mouse_to(x, y);
}

int fg_mousepos(int *x, int *y, int *buttons)
{
    dospc_poll();
    *x = mouse_x;
    *y = mouse_y;
    *buttons = button[1].down | button[2].down << 1;
    return 0;
}

/* the presses since the last call, and where the last one was */
int fg_mousebut(int n, int *count, int *x, int *y)
{
    *count = button[n].count;
    *x = button[n].x;
    *y = button[n].y;
    button[n].count = 0;
    return button[n].down;
}

/* ---- the screen (Fastgraph) ------------------------------------------------------------------ */

static unsigned char *vb_bits;          /* the one virtual buffer the libraries open */
static int vb_w, vb_h;

int fg_initpm(void) { return 0; }
int fg_svgainit(int method) { return 1; }
int fg_vbinit(void) { return 0; }

/* 0x13: 320x200, the intro's; every other mode the games set is 640x480 */
int fg_setmode(int mode)
{
    video_mode = mode;
    screen_w = mode == 0x13 ? 320 : W;
    screen_h = mode == 0x13 ? 200 : H;
    memset(screen, 0, sizeof screen);
    dirty = 1;
    return 0;
}

void fg_erase(void)
{
    memset(screen, 0, sizeof screen);
    dirty = 1;
}

int fg_vbdefine(unsigned char *bits, int w, int h)
{
    vb_bits = bits;
    vb_w = w;
    vb_h = h;
    return 1;
}

int fg_vbopen(int handle) { return 0; }
int fg_vbclose(void) { return 0; }

/* One picture of the race is one step of it, at whatever speed the PC has: here every one waits its turn. */
static void race_frame(void)
{
    static double due;
    double now = now_ms();

    if (now - due > 200 || now < due - 1000)
        due = now;                      /* the first one, or after a pause */
    due += 1000.0 / opt.fps;
    do
        idle((int)due > (int)now_ms() ? (int)due - (int)now_ms() : 0);
    while ((int)now_ms() < (int)due);
}

/* x, y is the bottom left corner on the screen */
void fg_vbpaste(int minx, int maxx, int miny, int maxy, int x, int y)
{
    static int area;
    int row;

    y -= maxy - miny;
    if (minx < 0) { x -= minx; minx = 0; }
    if (miny < 0) { y -= miny; miny = 0; }
    if (maxx >= vb_w) maxx = vb_w - 1;
    if (maxy >= vb_h) maxy = vb_h - 1;
    if (x + maxx - minx >= screen_w) maxx = minx + screen_w - 1 - x;
    if (y + maxy - miny >= screen_h) maxy = miny + screen_h - 1 - y;
    if (maxx < minx || maxy < miny || x < 0 || y < 0)
        return;
    for (row = miny; row <= maxy; row++)
        memcpy(screen + (y + row - miny) * screen_w + x, vb_bits + row * vb_w + minx, (size_t)(maxx - minx + 1));
    dirty = 1;
    if (opt.fps > 0 && maxx - minx >= 480 && maxx - minx < W - 1) {      /* new2io.c's view, and only that */
        race_frame();
        return;
    }
    area += (maxx - minx + 1) * (maxy - miny + 1) * SCREEN_MS;
    if (area >= W * H) {
        int ms = area / (W * H);

        area -= ms * W * H;
        idle(ms);
    }
}

/* Lines, in the buffer. As Fastgraph's DRAW.ASM (RRRMENU.EXE 0x1f485) does it: always downward, and a tie
   steps in both directions; another order puts pixels elsewhere. */
static int line_x, line_y, line_colour;

void fg_setcolor(int c) { line_colour = c; }

void fg_move(int x, int y)
{
    line_x = x;
    line_y = y;
}

static void line_dot(int x, int y)
{
    if (x >= 0 && x < vb_w && y >= 0 && y < vb_h)
        vb_bits[y * vb_w + x] = (unsigned char)line_colour;
}

void fg_draw(int x2, int y2)
{
    int x = line_x, y = line_y, ex = x2, ey = y2, dx, dy, sx, e, n;

    line_x = x2;
    line_y = y2;
    if (ey < y) {
        ex = x, ey = y;
        x = x2, y = y2;
    }
    dx = abs(ex - x);
    dy = ey - y;
    sx = ex < x ? -1 : 1;
    line_dot(x, y);
    if (dx >= dy) {
        e = 2 * dy - dx;
        for (n = dx; n > 0; n--) {
            if (e >= 0) {
                y++;
                e -= 2 * dx;
            }
            e += 2 * dy;
            x += sx;
            line_dot(x, y);
        }
    } else {
        e = 2 * dx - dy;
        for (n = dy; n > 0; n--) {
            if (e >= 0) {
                x += sx;
                e -= 2 * dy;
            }
            e += 2 * dx;
            y++;
            line_dot(x, y);
        }
    }
}

int fg_getmode(void) { return video_mode; }

/* ---- the joystick (Fastgraph) ---------------------------------------------------------------- */

static SDL_Joystick *stick[2];

/* 0 if there is one; only what SDL knows to be a game controller or a stick, since some systems
   have a mouse or keyboard among their joysticks */
int fg_initjoy(int n)
{
    int i, found = 0;

    if (opt.test || n < 1 || n > 2 || SDL_InitSubSystem(SDL_INIT_JOYSTICK) != 0)
        return -1;
    for (i = 0; i < SDL_NumJoysticks(); i++)
        if ((SDL_IsGameController(i) || SDL_JoystickGetDeviceType(i) != SDL_JOYSTICK_TYPE_UNKNOWN) && ++found == n)
            return (stick[n - 1] = SDL_JoystickOpen(i)) ? 0 : -1;
    return -1;
}

static int stick_axis(int n, int axis)
{
    idle(1);
    if (n < 1 || n > 2 || !stick[n - 1])
        return -1;
    return 10 + (SDL_JoystickGetAxis(stick[n - 1], axis) + 32768) / 256;
}

int fg_getxjoy(int n) { return stick_axis(n, 0); }
int fg_getyjoy(int n) { return stick_axis(n, 1); }

/* 1: the first button, 2: the second */
int fg_button(int n)
{
    dospc_poll();
    if (n < 1 || n > 2 || !stick[n - 1])
        return 0;
    return SDL_JoystickGetButton(stick[n - 1], 0) | SDL_JoystickGetButton(stick[n - 1], 1) << 1;
}

/* rgb: 6 bits a colour, as the VGA's DAC takes them */
void fg_setdacs(int colour, int n, unsigned char *rgb)
{
    int i;

#define SIX(v) ((Uint32)(((v) & 63) << 2 | ((v) & 63) >> 4))
    for (i = 0; i < n && colour + i < 256; i++)
        dac[colour + i] = 0xff000000u | SIX(rgb[i * 3]) << 16 | SIX(rgb[i * 3 + 1]) << 8 | SIX(rgb[i * 3 + 2]);
    dirty = 1;
}

void fg_getdacs(int colour, int n, unsigned char *rgb)
{
    int i;

    for (i = 0; i < n && colour + i < 256; i++) {
        rgb[i * 3] = (unsigned char)(dac[colour + i] >> 18 & 63);
        rgb[i * 3 + 1] = (unsigned char)(dac[colour + i] >> 10 & 63);
        rgb[i * 3 + 2] = (unsigned char)(dac[colour + i] >> 2 & 63);
    }
}

/* fg_stall(n) waits n of the units of which fg_measure() says how many fit in a clock tick */
int fg_measure(void)
{
    return 5500;
}

void fg_stall(int n)
{
    idle(n / 100 > 0 ? n / 100 : 1);
}

/* the game's own screenshot keys (Alt-F8): not supported */
void fg_makepcx(int x0, int x1, int y0, int y1, char *name) { }
void fg_makegif(int x0, int x1, int y0, int y1, char *name) { }

/* ---- what the game's waiting loops call ------------------------------------------------------- */

int KEYISPRESSED(short key);            /* int9v2.c */
int track_busyp(int track);             /* dma6.c */

int dos_keyispressed(int key)
{
    static int calls;

    if (++calls % 64 == 0)              /* about once a round of a screen's loop */
        idle(1);
    return KEYISPRESSED((short)key);
}

int dos_track_busyp(int track)
{
    int busy = track_busyp(track);

    if (busy)
        idle(1);
    return busy;
}

/* Watcom's rand() */
static unsigned seed = 1;

void dos_srand(unsigned s)
{
    seed = opt.seed >= 0 ? (unsigned)opt.seed : s;
}

int dos_rand(void)
{
    seed = seed * 0x41c64e6du + 0x3039;
    return (int)(seed >> 16 & 0x7fff);
}

/* the module player (tracker), which REKEN has but never starts */
short mod_stereo;
void mod_poll_song(int n) { }

/* gives a FILE a larger buffer (INTRO's /VBUF allows it): ours are in memory already */
void allow_vbuffer(int allowed) { }
int setvbuffersize(void *f, int size)
{
    return 0;
}

/* ---- the window ------------------------------------------------------------------------------ */

static void present(void)
{
    SDL_Rect used = { 0, 0, screen_w, screen_h };        /* it fills the window, as every mode did a monitor */
    Uint32 *p;
    void *pixels;
    int pitch, x, y;

    dirty = 0;
    if (!tex || SDL_LockTexture(tex, NULL, &pixels, &pitch) != 0)
        return;
    for (y = 0; y < screen_h; y++) {
        p = (Uint32 *)((char *)pixels + y * pitch);
        for (x = 0; x < screen_w; x++)
            p[x] = dac[screen[y * screen_w + x]] | 0xff000000u;
    }
    SDL_UnlockTexture(tex);
    SDL_RenderClear(ren);
    SDL_RenderCopy(ren, tex, &used, NULL);
    SDL_RenderPresent(ren);
}

static void write_ppm(const char *name)
{
    FILE *f = fopen(name, "wb");
    int i;

    if (!f) {
        perror(name);
        exit(2);
    }
    fprintf(f, "P6\n%d %d\n255\n", screen_w, screen_h);
    for (i = 0; i < screen_w * screen_h; i++) {
        Uint32 c = dac[screen[i]];

        fputc((int)(c >> 16 & 255), f);
        fputc((int)(c >> 8 & 255), f);
        fputc((int)(c & 255), f);
    }
    fclose(f);
}

static void run_script(void)
{
    static unsigned due, release_at;
    static int released = 1, held;
    char name[512];
    int a, b, n;

    if (!released && (int)(test_ms - release_at) >= 0) {
        queue_key(held, 0);
        released = 1;
    }
    while (released && (int)(test_ms - due) >= 0) {
        while (*opt.test == ' ')
            opt.test++;
        n = 0;
        if (!*opt.test)
            return;
        if (sscanf(opt.test, "wait:%d%n", &a, &n) == 1 && n)
            due += (unsigned)a;         /* not from test_ms: that may be past it already */
        else if (sscanf(opt.test, "key:%i%n", &a, &n) == 1 && n) {
            queue_key(held = a, 1);
            release_at = test_ms + KEY_MS;
            released = 0;
        } else if (sscanf(opt.test, "down:%i%n", &a, &n) == 1 && n)
            queue_key(a, 1);
        else if (sscanf(opt.test, "up:%i%n", &a, &n) == 1 && n)
            queue_key(a, 0);
        else if (sscanf(opt.test, "click:%d:%d%n", &a, &b, &n) == 2 && n) {
            mouse_to(a, b);
            mouse_press(1, 1);
            mouse_press(1, 0);
        } else if (sscanf(opt.test, "move:%d:%d%n", &a, &b, &n) == 2 && n)
            mouse_to(a, b);
        else if (sscanf(opt.test, "shot:%511s%n", name, &n) == 1 && n)
            write_ppm(name);
        else if (strncmp(opt.test, "quit", 4) == 0) {
            dospc_quit();
            exit(0);
        } else {
            fprintf(stderr, "test script: %s?\n", opt.test);
            exit(2);
        }
        opt.test += n;
    }
}

void dospc_poll(void)
{
    static int busy;
    SDL_Event e;

    if (busy)
        return;
    busy = 1;
    if (opt.test)
        run_script();
    if (now_ms() - last_pump >= PUMP_MS) {
        last_pump = now_ms();
        while (!opt.test && SDL_PollEvent(&e))
            switch (e.type) {
            case SDL_QUIT:              /* as the menu's Einde: motor.c then stops */
                dospc_quit();
                exit(255);
            case SDL_KEYDOWN:
                if (e.key.keysym.scancode == SDL_SCANCODE_F11 && !e.key.repeat) {
                    SDL_SetWindowFullscreen(win, SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN_DESKTOP
                                                     ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
                    dirty = 1;
                }
                /* fall through */
            case SDL_KEYUP:
                queue_key(pc_scan(e.key.keysym.scancode), e.type == SDL_KEYDOWN);
                break;
            case SDL_MOUSEMOTION:
                mouse_to(e.motion.x, e.motion.y);
                break;
            case SDL_MOUSEBUTTONDOWN:
            case SDL_MOUSEBUTTONUP:
                mouse_to(e.button.x, e.button.y);
                if (e.button.button == SDL_BUTTON_LEFT || e.button.button == SDL_BUTTON_RIGHT)
                    mouse_press(e.button.button == SDL_BUTTON_LEFT ? 1 : 2, e.type == SDL_MOUSEBUTTONDOWN);
                break;
            case SDL_WINDOWEVENT:
                dirty = 1;
                break;
            }
        send_keys();
        if (dirty && !opt.test)
            present();
    }
    run_card();
    busy = 0;
}

int dospc_init(const struct dospc_options *o)
{
    opt = *o;
    if (opt.test)
        return 0;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0 && SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL: %s\n", SDL_GetError());
        return -1;
    }
    win = SDL_CreateWindow(opt.title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                           W * opt.scale, H * opt.scale,
                           SDL_WINDOW_RESIZABLE | (opt.fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0));
    ren = win ? SDL_CreateRenderer(win, -1, 0) : NULL;
    tex = ren ? SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, W, H) : NULL;
    if (!tex) {
        fprintf(stderr, "SDL: %s\n", SDL_GetError());
        return -1;
    }
    SDL_RenderSetLogicalSize(ren, W, H);
    SDL_ShowCursor(SDL_DISABLE);
    return 0;
}

void dospc_quit(void)
{
    if (audio)
        SDL_CloseAudioDevice(audio);
    audio = 0;
    if (!opt.test)
        SDL_Quit();
}

/* The game's exit(): 40 is REKEN's "done", 42 no module */
void dos_exit(int code)
{
    if (opt.test)
        printf("exit %d at %u ms\n", code, test_ms);
    dospc_quit();
    exit(code & 255);
}
