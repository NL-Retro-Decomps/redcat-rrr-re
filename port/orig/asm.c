/* The original's assembly and inline machine code, in C. */

/* src/lib/cpy.asm: a w x h picture to dst, a buffer `pitch` wide; colour 0xff is transparent */
void trans_cpy(unsigned char *dst, unsigned char *src, int w, int h, int skip, int pitch)
{
    int x;

    if (w <= 0)
        return;
    for (; h > 0; h--, src += w + skip, dst += pitch)
        for (x = 0; x < w; x++)
            if (src[x] != 0xff)
                dst[x] = src[x];
}

/* src/cpy732.asm: a w x h picture to x, y of a buffer `pitch` wide. A row or a pixel too many is the original's. */
void BLT_SPRITE(void *dst, unsigned char *src, int x, int y, int w, int h, int skip, int pitch)
{
    unsigned char *to = (unsigned char *)dst + y * pitch + x;
    int n;

    if (w == 0)
        return;
    do {
        n = w;
        do {
            if (*src != 0xff)
                *to = *src;
            src++;
            to++;
        } while (--n > 0);
        to += pitch - w;
        src += skip;
    } while (--h > 0);
}

/* src/trans.asm: the same, each pixel mixed with the one below it by a table */
void TRANS_ASM(void *dst, unsigned char *src, unsigned char *trans, int x, int y, int w, int h, int skip, int pitch)
{
    unsigned char *to = (unsigned char *)dst + y * pitch + x;
    int n;

    if (w <= 0 || h <= 0)
        return;
    do {
        for (n = w; n > 0; n--, src++, to++)
            if (*src != 0xff)
                *to = trans[*to << 8 | *src];
        to += pitch - w;
        src += skip;
    } while (--h > 0);
}

/* #pragma aux functions */
int fixmul(int a, int b) { return (int)((int64_t)a * b >> 16); }                /* rrr.h: 16.16 */
int fixdiv(int a, int b) { return (int)(((int64_t)a << 16) / b); }
void set_edi(char *p) { }                       /* rctools.c: only loads a register */
int check_cdrom(int drive) { return 1; }        /* filepath.c: is this drive a CD-ROM? */
unsigned mono_pass(unsigned v) { return v; }    /* dma6.c */
