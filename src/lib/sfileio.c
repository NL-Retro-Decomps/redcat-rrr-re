/* sfileio.c - Davilex SOUNDLIB (C:\PROTMOD\SOUNDLIB\wc32\mod\fileio.c): the sound samples read through
   one resource file. Its own name is fileio.c, like WINLIB's (src/lib/fileio.c); the file here has
   another name only so the two can sit side by side. RRR.EXE 0x22ec9-0x23227, 0x35e bytes, the size
   of Kleurboek's and Stedentocht's SOUNDLIB fileio.c, whose debug info names the six functions in this
   order: init_snd_fileio_, snd_src_fseek_, snd_src_filelength_, snd_src_fopen_, snd_src_fclose_,
   exit_snd_fileio_ (docs/research/discoveries.md "Sibling Davilex titles"). snd_src_fclose 0x231bf was
   first written as WINLIB's xvga_src_fclose because its 24 bytes equal REKEN's copy of that one; it
   is this module's (REKEN's own snd_src_fclose sits in dma6.c's call slot, rrr_names.txt).
   The same code as WINLIB's with three differences the bytes show: no "no copy" message and an `int`
   whence in snd_src_fseek, every seek on the caller's FILE, and "rb+" for the files opened from disk. */
#include <stdio.h>
#include <string.h>
#include <io.h>
#ifndef REKEN                   /* only for the symbol count: it gives RRR.EXE's _BSS order */
#include <malloc.h>
#endif

#ifdef REKEN
#define snd_res_fp res_fp
#define snd_data_fp data_fp
#endif

static FILE *snd_data_fp;       /* 0x7fcb0 */
static FILE *snd_res_fp;        /* 0x7fcac */
/* The module's globals, under the names of the debug info; statics of each module, so the same names as WINLIB
   fileio.c's do not clash. RRR: the word at 0x60070 and the run at 0x7fca4 (CONFIRMED by use). In REKEN.EXE's
   older version the last two FILE pointers have no snd_ in front. */
static short fileopened = 0;    /* 0x60070 */

/* The older version also has no messages when a file does not open, a big buffer for the data file, a seek that
   copies the FILE as WINLIB's does there, and no opening from disk without a resource file. */
#ifdef REKEN
#define LINE(rrr, reken) reken
#define NO_FILE(call) ((void)0)
extern int setvbuffersize(FILE *f, int size);
#else
#define LINE(rrr, reken) rrr
#define NO_FILE(call) call
#endif

extern void fatal_exit(char *fmt, ...);         /* 0x1be78, WINLIB rctools.c */
extern void debugmsg(const char *fmt, ...);   /* 0x1f063, WINLIB rctools.c */

static long  file_begin_pos;    /* 0x7fca4 */
static long  file_end_pos;      /* 0x7fca8 */
static short files;             /* 0x7fcb4 */
/* 0x22ec9. */
int init_snd_fileio(char *res, char *data)
{
    if (fileopened) {
        NO_FILE(fatal_exit("%s(%d) : resource files already opened", "fileio.c", 18));
        return 1000;
    }
    if ((snd_res_fp = fopen(res, "rb")) == NULL) {
        NO_FILE(fatal_exit("%s(%d) : could not open <%s>", "fileio.c", 25, res));
        return 1000;
    }
    fileopened++;
    fread(&files, 2, 1, snd_res_fp);
    if ((snd_data_fp = fopen(data, "rb")) == NULL) {
        NO_FILE(fatal_exit("%s(%d) : could not open <%s>", "fileio.c", 33, data));
        return 1000;
    }
    fileopened++;
#ifdef REKEN
    setvbuffersize(snd_data_fp, 0x8000);
#endif
    return 0;
}

/* 0x22f6c. */
#ifndef REKEN
int snd_src_fseek(FILE *fp, long offset, int whence)
{
    long pos;

    if (fp->_handle != snd_data_fp->_handle)
        return fseek(fp, offset, whence);
    if (!fp)     /* WCC drops the test, fp has just been used; the string (0x531ec) stays, as in fileio.c */
        fatal_exit("%s(%d) : null ptr assignment !", "fileio.c", 50);
    pos = file_begin_pos + offset;
    switch (whence) {
    case SEEK_CUR:
        return fseek(fp, pos, SEEK_SET);
    case SEEK_SET:
        if (pos > file_end_pos || pos < file_begin_pos) {
            fatal_exit("%s(%d) : fseeking past end or begin of file!", "fileio.c", 64);
            return 1001;
        }
        return fseek(fp, pos, SEEK_SET);
    case SEEK_END:
        return fseek(fp, offset + file_end_pos, SEEK_SET);
    }
    return 0;
}
#else
/* REKEN 0x211b7 */
int snd_src_fseek(FILE *fp, long offset, short whence)
{
    long pos;

    if (fp->_handle != snd_data_fp->_handle)
        return fseek(fp, offset, whence);
    *fp = *snd_data_fp;
    pos = file_begin_pos + offset;
    switch (whence) {
    case SEEK_CUR:
        return fseek(fp, pos, SEEK_SET);
    case SEEK_SET:
        if (pos > file_end_pos || pos < file_begin_pos)
            return 1001;
        return fseek(fp, pos, SEEK_SET);
    case SEEK_END:
        return fseek(fp, file_end_pos + offset, SEEK_SET);
    }
    return 0;
}
#endif

/* 0x22fea. */
long snd_src_filelength(FILE *fp)
{
#ifndef REKEN
    if (!fileopened)
        fatal_exit("%s(%d) : attempt at reading unopened file length", "fileio.c", 83);
#endif
    if (fp->_handle == snd_data_fp->_handle)
        return file_end_pos - file_begin_pos;
    return filelength(fp->_handle);
}

/* 0x23031. */
FILE *snd_src_fopen(char *name)
{
    char entry[20];
    short i;
    FILE *f;

#ifndef REKEN
    if (!fileopened) {
        if ((f = fopen(name, "rb+")) == NULL) {
            debugmsg(" %s(%d)  : file open failed [%s]\n", "fileio.c", 107, name);
            return NULL;
        }
        debugmsg(" %s(%d)  : file open succeeded [%s]\n", "fileio.c", 110, name);
        return f;
    }
#endif
    rewind(snd_res_fp);
    fread(&files, 2, 1, snd_res_fp);
    for (i = 0; i < files; i++) {
        fread(entry, 20, 1, snd_res_fp);
        fread(&file_begin_pos, 1, 4, snd_res_fp);
        if (stricmp(entry, name) == 0) {
            if (i < files - 1) {
                fread(entry, 20, 1, snd_res_fp);
                fread(&file_end_pos, 1, 4, snd_res_fp);
            } else
                file_end_pos = filelength(snd_data_fp->_handle);
            break;
        }
    }
    if (i == files) {
        if ((f = fopen(name, "rb+")) == NULL) {
            debugmsg(" %s(%d)  : file open failed [%s]\n", "fileio.c", LINE(136, 129), name);
            return NULL;
        }
        debugmsg(" %s(%d)  : file open succeeded [%s]\n", "fileio.c", LINE(139, 132), name);
        return f;
    }
    fseek(snd_data_fp, file_begin_pos, SEEK_SET);
    return snd_data_fp;
}

/* 0x231bf. 24 bytes, MATCH since 2026-11-30 (then under the name xvga_src_fclose). */
void snd_src_fclose(FILE *fp)
{
    if (fp->_handle != snd_data_fp->_handle)
        fclose(fp);
}

/* 0x231d7. */
void exit_snd_fileio(void)
{
    if (fileopened > 0)
        fclose(snd_res_fp);
#ifndef REKEN
    else
        fatal_exit("%s(%d) : closing unopened file?");
#endif
    if (fileopened > 1)
        fclose(snd_data_fp);
#ifndef REKEN
    else
        fatal_exit("%s(%d) : closing unopened file?");
#endif
    fileopened = 0;
}
