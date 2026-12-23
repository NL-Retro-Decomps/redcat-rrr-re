/* somdata.c: C:\WORK\REKENM\PROG\somdata.c, 0x19cb6-0x1a1da: the pupil files NNNNNNNN.SMD, one per
   pupil with a record per exercise done (reverse-engineering/file-formats.md "Pupil files"). */

#include "reken.h"
#include <malloc.h>

/* a record of an .SMD file, 0x5b bytes, unaligned; save_somdata writes the first 27 of the new one */
#pragma pack(1)
struct som {
    int  module;                /* +0 */
    int  total;                 /* +4: sums asked */
    int  good;                  /* +8 */
    char datum[11];             /* +0xc: dd/mm/yyyy */
    int  groep;                 /* +0x17 */
    char rest[64];              /* +0x1b */
};
#pragma pack()

/* ---- _DATA 0x46cbc-0x46dca ------------------------------------------------------------------- */

static char        filename[255] = "";         /* 0x46cbc */
static int         number = -1;                /* 0x46dbb: the file's number */
static struct som *somdata = NULL;             /* 0x46dbf */
static int         aantal = 0;                 /* 0x46dc3: records in somdata */
static int         mod = 0;                    /* 0x46dc7: get_first_perc's module */

/* ---- _BSS, not laid out here ----------------------------------------------------------------- */

time_t    tijd;                  /* 0x5c688 */
char      datumstr[100];         /* 0x5c68c */
struct tm datum;                 /* 0x5c6f0 */
char      username[255];              /* 0x5c714: never used; 253, 254 or 255 bytes (not a multiple of 4) */

/* ---- 0x19cb6 -------------------------------------------------------------------------------- */

void get_date(void)
{
    time(&tijd);
    _localtime(&tijd, &datum);
    sprintf(datumstr, "%2.2d/%2.2d/%4d", datum.tm_mday, datum.tm_mon, datum.tm_year + 1900);
}

/* ---- 0x19cfb -------------------------------------------------------------------------------- */

/* finds the pupil's file and reads its records; when there is none, number becomes the last file's
   plus one */
int load_somdata(char *user)
{
    char name[256];
    struct find_t ft;
    FILE *f;
    char *p;

    if (_dos_findfirst("*.SMD", _A_ARCH, &ft) == 0) {
        do {
            f = fopen(ft.name, "rb");
            fread(name, 1, 255, f);
            if (stricmp(name, user) == 0) {
                strcpy(filename, ft.name);
                p = strchr(filename, '.');
                if (p)
                    *p = 0;
                number = atoi(filename);
                strcpy(ft.name, filename);
                fread(&aantal, 1, 4, f);
                if (somdata)
                    free(somdata);
                somdata = malloc(aantal * sizeof(struct som));
                if (somdata == NULL)
                    fatal_exit("%s (%d): Kan somdata niet inlezen!", "somdata.c", 48);
                fread(somdata, aantal, sizeof(struct som), f);
                fclose(f);
                return aantal;
            }
            fclose(f);
        } while (_dos_findnext(&ft) == 0);
    }
    strcpy(ft.name, filename);
    p = strchr(filename, '.');
    if (p)
        *p = 0;
    number = atoi(filename) + 1;
    filename[0] = 0;
    debugmsg("Kon naam %s niet vinden!\n", user);
    return 0;
}

/* ---- 0x19f07 -------------------------------------------------------------------------------- */

void save_somdata(char *user, int module, int total, int good)
{
    FILE *f;

    get_date();
    aantal = load_somdata(user);
    sprintf(filename, "%8.8d.SMD", number);
    f = fopen(filename, "wb");
    fwrite(user, 1, 255, f);
    aantal++;
    fwrite(&aantal, 1, 4, f);
    fwrite(somdata, aantal - 1, sizeof(struct som), f);
    fwrite(&module, 1, 4, f);
    fwrite(&total, 1, 4, f);
    fwrite(&good, 1, 4, f);
    fwrite(datumstr, 1, 11, f);
    fwrite(&overdracht.groep, 1, 4, f);
    fclose(f);
}

/* ---- 0x1a010 -------------------------------------------------------------------------------- */

/* percentage good over the first n records (all when n is 0); -1 without records */
int somdata_total_perc(int module, int n)
{
    int total = 0, good = 0;
    int max = aantal;
    int i;

    if (n > 0 && n < max)
        max = n;
    if (aantal == 0)
        return -1;
    for (i = 0; i < max; i++) {
        if (module == somdata[i].module) {
            good += somdata[i].good;
            total += somdata[i].total;
        }
    }
    if (total == 0)
        return 0;
    return good * 100 / total;
}

/* ---- 0x1a076 -------------------------------------------------------------------------------- */

/* the last record of the module; the loop never looks at record 0 */
int somdata_perc(int module)
{
    int i;

    for (i = aantal - 1; i > 0; i--) {
        if (module == somdata[i].module) {
            if (somdata[i].total == 0)
                return 0;
            return somdata[i].good * 100 / somdata[i].total;
        }
    }
    return -1;
}

/* ---- 0x1a0c0 -------------------------------------------------------------------------------- */

static int       start;                 /* 0x5c684: where get_next_perc goes on */

int get_first_perc(int module)
{
    int i;

    start = 0;
    mod = module;
    if (aantal <= 0)
        return -1;
    for (i = 0; i < aantal; i++) {
        if (module == somdata[i].module) {
            start = i + 1;
            if (somdata[i].total == 0)
                return 0;
            return somdata[i].good * 100 / somdata[i].total;
        }
    }
    return -1;
}

/* ---- 0x1a12d -------------------------------------------------------------------------------- */

int get_next_perc(void)
{
    int i;

    if (aantal == 0 || start >= aantal)
        return -1;
    for (i = start; i < aantal; i++) {
        if (somdata[i].module == mod) {
            start = i + 1;
            if (somdata[i].total == 0)
                return 0;
            return somdata[i].good * 100 / somdata[i].total;
        }
    }
    return -1;
}

/* ---- 0x1a19d -------------------------------------------------------------------------------- */

int module_count(void)
{
    int i, n = 0;

    if (aantal == 0)
        return 0;
    for (i = 0; i < aantal; i++)
        if (somdata[i].module == mod)
            n++;
    return n;
}
