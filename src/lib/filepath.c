/* filepath.c - Davilex WINLIB (C:\PROTMOD\WINLIB\mgl2\fg2\filepath.c): which drive the game's
   data files are on. All four functions the siblings' debug info (RKLEUR, topo, REKEN) names for
   filepath.c, in address order: get_cd_drive 0x217b9, is_cdrom_drive 0x217bf, locate_cd_rom 0x21815 (RRR's own variant, rrr_libmap's `unknown` row) and
   file_path 0x218e4, then the module's _DATA. REKEN writes the
   names with WCC's register-call decoration (`is_cdrom_drive_`), so the C names have none. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

/* SPECULATIVE names: REKEN's debug info names filepath.c's globals `_cd_drive` and `_cd_directory`;
   in RRR.EXE the davilex-diff function 0x21815-0x218e3 writes a byte at 0x7f96c (get_cd_drive
   stores the drive letter) and a pointer at 0x60038 (0x21845 stores the CONST 0x52bf3), and
   file_path 0x21959/0x2195f reads them back as _makepath's drive and dir. */
static char cd_drive[2];                    /* 0x7f96c; its size is not known (1 to 4) */
/* filepath.c's _DATA, 0x60038-0x60044: the siblings' `_cd_directory`, then two message pointers of
   RRR's own (their names are SPECULATIVE) that locate_cd_rom prints. */
char *cd_directory = "";                                    /* 0x60038 */
#ifndef REKEN
char *cd_not_found_msg = "CD-ROM drive niet gevonden!\n";   /* 0x6003c */
char *cd_wrong_msg = "Incorrecte CD-ROM gevonden!\n";       /* 0x60040 */
#endif

extern int access(const char *path, int mode);  /* 0x2e967, clib */
extern void exit(int status);                   /* 0x20cf1, clib (a register call) */

extern void debugmsg(const char *fmt, ...);  /* 0x1f063, WINLIB rctools.c; cdecl (pushed args) */

/* Both INT 2Fh multiplex calls are ONE inline aux taking the drive number in EDI: nothing in
   RRR.EXE's own C range does an `int`, so WINLIB does it here (0x217e8-0x217fe). `parm [edi]` is
   what puts the `sub edi,0x41` before the first INT 2F, and the aux body's own `or eax,eax` is the
   test WCC would have written as `test eax,eax`. The label names are ours. */
unsigned int check_cdrom(int drive);
#pragma aux check_cdrom = \
    "mov eax, 0x1500" \
    "xor ebx, ebx" \
    "int 0x2f" \
    "mov eax, ebx" \
    "or eax, eax" \
    "je not_inst" \
    "mov eax, 0x150b" \
    "mov ecx, edi" \
    "int 0x2f" \
    "jmp done" \
    "not_inst:" \
    "mov eax, -1" \
    "done:" \
    parm [edi] \
    value [eax] \
    modify [ebx ecx edx];

/* 0x217b9 (RKLEUR/topo/REKEN filepath.c get_cd_drive_, first in the module). */
char get_cd_drive(void)
{
    return cd_drive[0];
}

/* MATCH 2026-12-13: one aux for both INT 2F calls (above) and ctype.h's isalpha, which is the
   `_IsTable[(unsigned char)(d + 1)] & 0xc0` test the bytes show. Was 5 rows with two auxes and the
   table test written out (src/nearmiss.txt).
   short: locate_cd_rom tests the result with `cmp ax,1` (0x21884); the function's own bytes are
   the same either way. */
short is_cdrom_drive(unsigned char drive)
{
    unsigned char d = toupper(drive);

    if (!isalpha(d))
        return 0;
    if (check_cdrom(d - 'A') <= 0)
        return 0;
    return 1;
}

/* 0x21815, locate_cd_rom_ (the siblings' third filepath.c function; RRR's own variant). Finds the
   drive holding dir\name: NOCD in the environment names it, otherwise drives C to Y are tried with
   access(). No CD-ROM drive, or the file not on the first one, ends the program. The `return`
   after the first exit(1) is what lets WCC share one printf/exit tail between the two messages
   (0x218b1 `push [cd_wrong_msg]; jmp 0x218c6`); without it the loop's copy is not merged
   (21 rows), and an if/else around the access() test matches as well. */
void locate_cd_rom(char *dir, char *name)
{
    char path[144];
    unsigned char d;

    if (dir) {
        cd_directory = dir;
        sprintf(path, "x:%s\\%s", dir, name);
    } else {
        cd_directory = "\\";
        sprintf(path, "x:\\%s", name);
    }
    if (getenv("NOCD")) {
        cd_drive[0] = *getenv("NOCD");
        return;
    }
    for (d = 'C'; d < 'Z'; d++) {
        if (is_cdrom_drive(d) == 1) {
            cd_drive[0] = d;
            path[0] = d;
            debugmsg("cdromcheckname=%s\n", path);
            if (!access(path, 0))
                return;
#ifdef REKEN
            printf("Incorrecte CD-ROM gevonden!\n");
#else
            printf("%s\n", cd_wrong_msg);
#endif
            exit(1);
            return;
        }
    }
#ifdef REKEN
    printf("CD-ROM drive niet gevonden!\n");
#else
    printf("%s\n", cd_not_found_msg);
#endif
    exit(1);
}

char *file_path(char *path, const char *name)
{
    char drive[_MAX_DRIVE], dir[_MAX_DIR], fname[_MAX_FNAME], ext[_MAX_EXT];
    FILE *fp;

    _splitpath(name, drive, dir, fname, ext);
    _makepath(path, "", "", fname, ext);
    debugmsg("path=%s\n", path);
    fp = fopen(path, "r");
    if (!fp) {
        _makepath(path, cd_drive, cd_directory, fname, ext);
        debugmsg("failed goto path=%s\n", path);
    } else if (fp) {
        fclose(fp);
    }
    return path;
}
