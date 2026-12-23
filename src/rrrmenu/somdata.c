/* somdata.c (its name is in the messages): 0x12ab8-0x12fef, the pupil files NNNNNNNN.SMD. REKEN.EXE's
   somdata.c, with two functions that differ. */

#include "rrrmenu.h"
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

/* ---- _DATA 0x45958-0x45a67 ------------------------------------------------------------------- */

static char        filename[255] = "";         /* 0x45958 */
static int         number = -1;                /* 0x45a57: the file's number */
static struct som *somdata = NULL;             /* 0x45a5b */
static int         aantal = 0;                 /* 0x45a5f: records in somdata */
static int         mod = 0;                    /* 0x45a63: get_first_perc's module */

/* ---- _BSS 0x52864-0x528f4 (REKEN.EXE's unused username is not here) -------------------------- */

time_t    tijd;
char      datumstr[100];
struct tm datum;

/* ---- 0x12ab8 -------------------------------------------------------------------------------- */

void get_date(void)
{
    time(&tijd);
    _localtime(&tijd, &datum);
    sprintf(datumstr, "%2.2d/%2.2d/%4d", datum.tm_mday, datum.tm_mon, datum.tm_year + 1900);
}

/* ---- 0x12afd -------------------------------------------------------------------------------- */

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

/* ---- 0x12d09 -------------------------------------------------------------------------------- */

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

/* ---- 0x12e12 -------------------------------------------------------------------------------- */

/* percentage good over the first n records of the module (all when n is 0); REKEN.EXE counts the others too; -1 without records */
int somdata_total_perc(int module, int n)
{
    int total = 0, good = 0;
    int max = aantal;
    int i, count;

    if (n > 0 && n < max)
        max = n;
    if (aantal == 0)
        return -1;
    count = 0;
    for (i = 0; i < aantal; i++) {
        if (somdata[i].module == module && count < max) {
            count++;
            good += somdata[i].good;
            total += somdata[i].total;
        }
    }
    if (total == 0)
        return 0;
    return good * 100 / total;
}

/* ---- 0x12e8d -------------------------------------------------------------------------------- */

/* the last record of the module; REKEN.EXE never looks at record 0 */
int somdata_perc(int module)
{
    int i;

    for (i = aantal - 1; i >= 0; i--) {
        if (module == somdata[i].module) {
            if (somdata[i].total == 0)
                return 0;
            return somdata[i].good * 100 / somdata[i].total;
        }
    }
    return -1;
}

/* ---- 0x12ed7 -------------------------------------------------------------------------------- */

static int       start;                 /* 0x52864: where get_next_perc goes on */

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

/* ---- 0x12f44 -------------------------------------------------------------------------------- */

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

/* ---- 0x12fb4 -------------------------------------------------------------------------------- */

int module_count(int module)
{
    int i, n = 0;

    if (aantal == 0)
        return 0;
    for (i = 0; i < aantal; i++)
        if (module == somdata[i].module)
            n++;
    return n;
}
