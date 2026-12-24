/* What the original source (src/) expects of Watcom C/C++ 10.5 and DOS, for a modern compiler.
   CMake puts this in front of every original file (-include), so src/ itself stays as it is.
   The other half is dospc.c (the PC's hardware) and dosfile.c (files and the C library). */
#ifndef RC_WATCOM_H
#define RC_WATCOM_H

/* The real headers first, with the compiler's own struct layout and `long`. */
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "dostypes.h"

/* ---- files: one struct of our own, because the game copies FILEs and compares their _handle ---- */
struct dos_file *dos_fopen(const char *name, const char *mode);
int  dos_fclose(struct dos_file *f);
size_t dos_fread(void *p, size_t size, size_t n, struct dos_file *f);
size_t dos_fwrite(const void *p, size_t size, size_t n, struct dos_file *f);
int  dos_fseek(struct dos_file *f, int off, int whence);
int  dos_fgetc(struct dos_file *f);
int  dos_fprintf(struct dos_file *f, const char *fmt, ...);
int  dos_filelength(int handle);
int  dos_access(const char *name, int mode);
int  dos_mkdir(const char *name);
int  dos_read(int handle, void *p, int n);
#undef ferror
#undef rewind
#define FILE        struct dos_file
#define fopen       dos_fopen
#define fclose      dos_fclose
#define fread       dos_fread
#define fwrite      dos_fwrite
#define fseek       dos_fseek
#define fgetc       dos_fgetc
#define fprintf     dos_fprintf
#define filelength  dos_filelength
#define access      dos_access
#define mkdir       dos_mkdir
#define read(h, p, n) dos_read(h, p, n)
#define ferror(f)   ((f)->err)
#define rewind(f)   ((void)dos_fseek(f, 0, SEEK_SET))

/* ---- the rest of the C library ---- */
#define _MAX_PATH   144
#define _MAX_DRIVE  3
#define _MAX_DIR    130
#define _MAX_FNAME  9
#define _MAX_EXT    5
#define _doserrno   errno
#define sys_errlist dos_errlist
extern const char *dos_errlist[];
int  stricmp(const char *a, const char *b);
/* the games copy strings onto themselves and onto a part of themselves, front to back */
static inline char *dos_strcpy(char *d, const char *s)
{
    char *p = d;

    while ((*p++ = *s++) != 0)
        ;
    return d;
}
#define strcpy(d, s) dos_strcpy(d, s)
char *itoa(int v, char *s, int base);
void _splitpath(const char *path, char *drive, char *dir, char *fname, char *ext);
void _makepath(char *path, const char *drive, const char *dir, const char *fname, const char *ext);
struct tm *_localtime(const time_t *t, struct tm *tm);
char *dos_getenv(const char *name);
void dos_exit(int code);
int  dos_rand(void);
void dos_srand(unsigned seed);
int  dos_clock(void);
#define getenv      dos_getenv
#define exit        dos_exit
#define rand        dos_rand
#define srand       dos_srand
#define clock       dos_clock

#define _A_SUBDIR   0x10
#define _A_ARCH     0x20
unsigned _dos_findfirst(const char *pattern, unsigned attrib, struct find_t *f);
unsigned _dos_findnext(struct find_t *f);

/* ---- the PC ---- */
unsigned inp(int port);
unsigned outp(int port, int value);
typedef void (*dos_vect)();
dos_vect _dos_getvect(int n);
void _dos_setvect(int n, dos_vect v);
int  dos_kbhit(void);
int  _bios_keybrd(int service);
#define _KEYBRD_READ    0
#define kbhit           dos_kbhit
#define _chain_intr(v)  ((void)0)       /* only taken for an interrupt that is not the card's */
#define putch(c)        ((void)(c))

/* The game waits in loops like `while (!check_track(0));` and `while (KEYISPRESSED(2));`, which
   reach nothing of ours. So its calls of these two go through dospc.c, which keeps the PC running;
   only the files that define them (dma6.c, int9v2.c: RC_HARDWARE) keep the names. */
#ifndef RC_HARDWARE
#define track_busyp  dos_track_busyp
#define KEYISPRESSED dos_keyispressed
#endif

/* ---- the language ---- */
#define button_id intptr_t              /* a number or a pointer (src/lib/rcbutton.c) */
#define PORT 1
#define __pascal
#define _pascal
#define __cdecl
#define __interrupt
#define __far
#define far
#define jn rc_jn                        /* a table of rctools.c, a function of math.h */
#define wait4 rc_wait4                  /* a variable of the race, a function of Unix */
#pragma pack(1)
#define long int                        /* 32 bits, also where a long has 64 */

#endif
