/* fileio.c - Davilex WINLIB (C:\PROTMOD\WINLIB\mgl2\fg2\fileio.c; Stedentocht's copy is D:\doslib\
   fileio.c): the image data read through one resource file. RRR.EXE links two modules called
   fileio.c - this one, 0x22ab5-0x22ec9, and SOUNDLIB's (src/lib/sfileio.c), 0x22ec9-0x23227. This one
   is 0x414 bytes, the size of Stedentocht's topo.exe D:\doslib\fileio.c, whose debug info names its six
   functions in this order: init_fileio_, xvga_src_fseek_, xvga_src_filelength_, xvga_src_fopen_,
   xvga_src_fclose_, exit_fileio_ (docs/research/discoveries.md "Sibling Davilex titles"; rrr_libmap.tsv
   gives xvga_src_fseek and xvga_src_filelength as RKLEUR byte matches, xvga_src_fopen and
   xvga_src_fclose as topo's). Register calls (-3r), the arguments in EAX, EDX, EBX, ECX.
   The resource file `res_fp` holds a word count and then 24-byte entries (a 20-byte name and the
   dword offset of that file in the data file `data_fp`); xvga_src_fopen finds a name there and hands
   out data_fp, positioned at the file's start, with begin/end kept for the seeks. Without
   init_fileio the files are opened from disk. */
#include <stdio.h>
#include <string.h>
#include <io.h>
#ifndef REKEN                   /* only for the symbol count: it gives RRR.EXE's _BSS order */
#include <malloc.h>
#endif

static FILE *data_fp;           /* 0x7fc98 */
static FILE *res_fp;            /* 0x7fc9c */
/* The module's globals, named and ordered as topo's D:\doslib\fileio.c debug info gives them
   (`_fileopened` in the initialised data, then `_file_begin_pos`, `_file_end_pos`, `_data_fp`,
   `_res_fp`, `_files` in a 0x14-byte run): RRR's code uses the word at 0x6006c and the run at
   0x7fc90 in the same roles (CONFIRMED by use: init_fileio stores the first fopen, which it reads the
   count from, in 0x7fc9c and the count in 0x7fca0). */
static short fileopened = 0;    /* 0x6006c */

/* REKEN.EXE has an older version: a big buffer for the data file, no debugmsg calls when all goes well, a seek
   that copies data_fp's FILE into the caller's, and no opening from disk without a resource file. */
#ifdef REKEN
#define LINE(rrr, reken) reken
extern int setvbuffersize(FILE *f, int size);
#else
#define LINE(rrr, reken) rrr
#endif

extern void fatal_exit(char *fmt, ...);         /* 0x1be78, rctools.c */
extern void debugmsg(const char *fmt, ...);   /* 0x1f063, rctools.c */

static long  file_begin_pos;    /* 0x7fc90 */
static long  file_end_pos;      /* 0x7fc94 */
static short files;             /* 0x7fca0 */
/* 0x22ab5. Open the resource and data files; 1000 when already open or when one does not open. */
int init_fileio(char *res, char *data)
{
    if (fileopened) {
        fatal_exit("%s(%d) : resource files already opened", "fileio.c", 18);
        return 1000;
    }
    if ((res_fp = fopen(res, "rb")) == NULL) {
        fatal_exit("%s(%d) : could not open <%s>", "fileio.c", 25, res);
        return 1000;
    }
    fileopened++;
    fread(&files, 2, 1, res_fp);
    if ((data_fp = fopen(data, "rb")) == NULL) {
        fatal_exit("%s(%d) : could not open <%s>", "fileio.c", 33, data);
        return 1000;
    }
    fileopened++;
#ifdef REKEN
    setvbuffersize(data_fp, 0x8000);
#endif
    return 0;
}

/* 0x22b58. fseek within the current file of data_fp; any other file is seeked as itself.
   The literal at 0x52fd9 has no reference in the game: it belongs to a check on fp that WCC drops, because fp has
   just been used. The check also changes the registers, so it replaces the volatile cast this function needed
   before (2026-12-23). Its line number, 50, is a guess. The dead `pos = 65;` in the SEEK_SET error arm is still
   a stand-in: no store is emitted, but it puts fp in ECX and offset in ESI (0x22b5a/0x22b5c). */
#ifndef REKEN
int xvga_src_fseek(FILE *fp, long offset, short whence)
{
    long pos;

    if (fp->_handle != data_fp->_handle) {
        debugmsg("no copy\n");
        return fseek(fp, offset, whence);
    }
    if (!fp)     /* WCC drops the test, fp has just been used; the string stays */
        fatal_exit("%s(%d) : null ptr assignment !", "fileio.c", 50);
    pos = file_begin_pos + offset;
    switch (whence) {
    case SEEK_CUR:
        return fseek(data_fp, pos, SEEK_SET);
    case SEEK_SET:
        if (pos > file_end_pos || pos < file_begin_pos) {
            pos = 65;   /* dead: WCC folds it into the call's argument, see above */
            fatal_exit("%s(%d) : fseeking past end or begin of file!", "fileio.c", 65);
            return 1001;
        }
        return fseek(data_fp, pos, SEEK_SET);
    case SEEK_END:
        if (file_end_pos + offset > file_end_pos) {
            fatal_exit("%s(%d) : fseeking past end file! (%d,%d,%d)", "fileio.c", 74, file_begin_pos, file_end_pos, offset);
            return 1001;
        }
        return fseek(data_fp, file_end_pos + offset, SEEK_SET);
    }
    return 0;
}
#else
/* REKEN 0x200d6. The literal without a reference (0x41fec) is explained by a check on fp behind the copy: WCC knows
   fp is not NULL after `*fp =` and drops the call, but keeps the string. The line number 50 is a guess, it leaves
   no trace. */
int xvga_src_fseek(FILE *fp, long offset, short whence)
{
    long pos;

    if (fp->_handle != data_fp->_handle)
        return fseek(fp, offset, whence);
    *fp = *data_fp;
    if (!fp)
        fatal_exit("%s(%d) : null ptr assignment !", "fileio.c", 50);
    pos = file_begin_pos + offset;
    switch (whence) {
    case SEEK_CUR:
        return fseek(fp, pos, SEEK_SET);
    case SEEK_SET:
        if (pos > file_end_pos || pos < file_begin_pos) {
            fatal_exit("%s(%d) : fseeking past end or begin of file!", "fileio.c", 65);
            return 1001;
        }
        return fseek(fp, pos, SEEK_SET);
    case SEEK_END:
        return fseek(fp, file_end_pos + offset, SEEK_SET);
    }
    return 0;
}
#endif

/* 0x22c2a. */
long xvga_src_filelength(FILE *fp)
{
    if (!fileopened)
        fatal_exit("%s(%d) : attempt at reading unopened file length", "fileio.c", LINE(90, 84));
    if (fp->_handle == data_fp->_handle)
        return file_end_pos - file_begin_pos;
    return filelength(fp->_handle);
}

/* 0x22c71. */
FILE *xvga_src_fopen(char *name)
{
    char entry[20];
    short i;
    FILE *f;

#ifdef REKEN
    if (!fileopened)
        fatal_exit("%s(%d) : attempt at opening file from unopened resource file", "fileio.c", 104);
#else
    if (!fileopened) {
        if ((f = fopen(name, "rb")) == NULL) {
            debugmsg(" %s(%d)  : file open failed [%s]\n", "fileio.c", 114, name);
            return NULL;
        }
        debugmsg(" %s(%d)  : file open succeeded [%s]\n", "fileio.c", 117, name);
        return f;
    }
#endif
    rewind(res_fp);
    fread(&files, 2, 1, res_fp);
    for (i = 0; i < files; i++) {
        fread(entry, 20, 1, res_fp);
        fread(&file_begin_pos, 1, 4, res_fp);
        if (stricmp(entry, name) == 0) {
            if (i < files - 1) {
                fread(entry, 20, 1, res_fp);
                fread(&file_end_pos, 1, 4, res_fp);
            } else
                file_end_pos = filelength(data_fp->_handle);
            break;
        }
    }
    if (i == files) {
        if ((f = fopen(name, LINE("rb", "rb+"))) == NULL) {
            debugmsg(" %s(%d)  : file open failed [%s]\n", "fileio.c", LINE(143, 128), name);
            return NULL;
        }
        debugmsg(" %s(%d)  : file open succeeded [%s]\n", "fileio.c", LINE(146, 131), name);
        return f;
    }
#ifdef REKEN
    fseek(data_fp, file_begin_pos, SEEK_SET);
#else
    debugmsg(" %s(%d)  : file open succeeded [%s] %d/%d pos %d %d %d\n", "fileio.c", 160, name, i, files,
             file_begin_pos, data_fp->_handle, fseek(data_fp, file_begin_pos, SEEK_SET));
#endif
    return data_fp;
}

/* 0x22e32. Closing the data file only copies the FILE back (0x22e66 `rep movsd` + `movsw`, 26 bytes).
   MATCH 2026-12-18: fclose(fp) is written in both else arms. The copy under `!fileopened` needs no
   `mov eax,esi` (EAX still holds fp), so after WCC merges the two calls that path jumps straight to
   the call (0x22e3f `je 0x22e70`); one shared else gives `je 0x22e6e`. An early
   `if (!fileopened) { fclose(fp); return; }` compiles to the same bytes. */
void xvga_src_fclose(FILE *fp)
{
#ifdef REKEN
    if (fp->_handle != data_fp->_handle)
        fclose(fp);
#else
    if (fileopened) {
        if (fp->_handle == data_fp->_handle) {
            debugmsg("closing copying..\n");
            *data_fp = *fp;
        } else
            fclose(fp);
    } else
        fclose(fp);
#endif
}

/* 0x22e79. The two messages get only their format, no file or line (0x22e8f, 0x22eb2: one push). */
void exit_fileio(void)
{
    if (fileopened > 0)
        fclose(res_fp);
    else
        fatal_exit("%s(%d) : closing unopened file?");
    if (fileopened > 1)
        fclose(data_fp);
    else
        fatal_exit("%s(%d) : closing unopened file?");
    fileopened = 0;
}
