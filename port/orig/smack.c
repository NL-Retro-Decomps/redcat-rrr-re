/* RAD's Smacker player as src/lib/smacker.c calls it, on the port's own decoder (src/smacker.c). The original's
   library is not decompiled: what its calls do is read off the wrapper that uses them. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "dospc.h"
#include "../src/smacker.h"

typedef uint32_t u32;

struct dos_file;                                /* src/lib/fileio.c */
struct dos_file *xvga_src_fopen(char *name);
int  xvga_src_filelength(struct dos_file *f);
void xvga_src_fclose(struct dos_file *f);
size_t dos_fread(void *p, size_t size, size_t n, struct dos_file *f);

/* the part of RAD's Smack the wrapper reads, laid out as src/lib/smacker.c has it */
#pragma pack(push, 1)
typedef struct {
    u32 Version, Width, Height, Frames;
    u32 rest[22];
    u32 NewPalette;
    unsigned char Palette[772];
    u32 PalType;
    u32 LastRectx, LastRecty, LastRectw, LastRecth;
} Smack;
#pragma pack(pop)

typedef struct {
    Smack smk;                  /* first: the game holds a pointer to it */
    smk *film;
    unsigned char *file, *out;
    u32 pitch;
    int drawn;                  /* a frame the game has not been given the rectangle of */
    int frame;
    int waited;                 /* this frame's wait is over */
    u32 period, due;            /* hundredths of a ms; due -1: not set yet */
} player;

/* decode the next frame: its palette is there before the game asks for its picture */
static void next_frame(player *p)
{
    const uint8_t *pal;
    unsigned char dac[768];
    int i;

    if (smk_next(p->film) != 0)
        return;
    pal = smk_palette(p->film);
    for (i = 0; i < 768; i++)
        dac[i] = pal[i] >> 2;                   /* as xvga_set_palette takes them */
    p->smk.NewPalette = p->frame == 0 || memcmp(dac, p->smk.Palette, sizeof dac) != 0;
    memcpy(p->smk.Palette, dac, sizeof dac);
}

Smack *SMACKOPEN(char *name, u32 flags, u32 extrabuf)
{
    struct dos_file *f = xvga_src_fopen(name);
    player *p;
    int size;

    if (!f)
        return NULL;
    size = xvga_src_filelength(f);
    p = calloc(1, sizeof *p);
    if (p && size > 0 && (p->file = malloc((size_t)size)) != NULL
        && dos_fread(p->file, (size_t)size, 1, f) == 1)
        p->film = smk_open(p->file, (size_t)size);
    xvga_src_fclose(f);
    if (!p || !p->film) {
        if (p)
            free(p->file);
        free(p);
        return NULL;
    }
    p->smk.Width = (u32)smk_width(p->film);
    p->smk.Height = (u32)smk_height(p->film);
    p->smk.Frames = (u32)smk_frames(p->film);
    p->period = (u32)(smk_frame_ms(p->film) * 100 + 0.5);
    p->due = (u32)-1;
    next_frame(p);
    return &p->smk;
}

/* the game's films play in their own palette (flag 2 of the wrapper): nothing to remap */
void SMACKCOLORREMAP(Smack *s, void *pal, u32 n, u32 type) { }

void SMACKTOBUFFER(Smack *s, u32 left, u32 top, u32 pitch, u32 height, void *buf, u32 flags)
{
    player *p = (player *)s;

    p->pitch = pitch;
    p->out = (unsigned char *)buf + top * pitch + left;
}

u32 SMACKDOFRAME(Smack *s)
{
    player *p = (player *)s;
    const uint8_t *from = smk_pixels(p->film);
    u32 y;

    for (y = 0; y < s->Height; y++)
        memcpy(p->out + y * p->pitch, from + y * s->Width, s->Width);
    p->drawn = 1;
    return 0;
}

/* RAD gives the changed parts one by one; here it is the whole picture, once */
u32 SMACKTOBUFFERRECT(Smack *s, u32 color)
{
    player *p = (player *)s;

    if (!p->drawn)
        return 0;
    p->drawn = 0;
    s->LastRectx = s->LastRecty = 0;
    s->LastRectw = s->Width;
    s->LastRecth = s->Height;
    return 1;
}

void SMACKNEXTFRAME(Smack *s)
{
    player *p = (player *)s;

    p->frame++;
    p->waited = 0;
    next_frame(p);
}

/* RAD's clock (DEFSMACKTIMERREAD, RRR.EXE 0x35ef0): the BIOS ticks, in ms */
static u32 timer_read(void)
{
    return (u32)(dospc_ms() / 54.9254) * 2742 / 50;
}

/* 1 as long as it is too early for the next frame. As RRR.EXE 0x2ed30 does it: a frame is due a period after
   the tick the one before it came at, so a film of 15 frames a second gets two ticks, 110 ms, a frame. */
u32 SMACKWAIT(Smack *s)
{
    player *p = (player *)s;
    u32 now, due;

    if (p->waited)
        return 0;
    now = timer_read() * 100;
    if (p->due == (u32)-1)
        p->due = now + p->period;
    else if (now >= p->due) {
        due = p->due + p->period;
        p->due = now - due > p->period ? now + p->period : due;         /* unsigned: also when due is still to come */
        p->waited = p->period != 0;
        return 0;
    }
    dospc_wait(1);
    return 1;
}

void SMACKCLOSE(Smack *s)
{
    player *p = (player *)s;

    if (!p)
        return;
    smk_close(p->film);
    free(p->file);
    free(p);
}
