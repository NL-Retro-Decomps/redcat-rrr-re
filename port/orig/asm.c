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

/* #pragma aux functions */
void set_edi(char *p) { }                       /* rctools.c: only loads a register */
int check_cdrom(int drive) { return 1; }        /* filepath.c: is this drive a CD-ROM? */
unsigned mono_pass(unsigned v) { return v; }    /* dma6.c */
