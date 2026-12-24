/* Files and C library functions as the original expects them. Reading looks in the save directory
   first and then in the game's, whatever the drive, directory or case the game asks for; writing
   always goes to the save directory. */
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include "dospc.h"
#include "dostypes.h"

#define MAX_FILES 32

static struct dos_file files[MAX_FILES];
static int lengths[MAX_FILES];
static const char *data_dir = ".", *save_dir = "";

const char *dos_errlist[256];

void dosfile_init(const char *data, const char *save)
{
    int i;

    data_dir = data;
    save_dir = save;
    for (i = 0; i < MAX_FILES; i++)
        files[i]._handle = -1;
    for (i = 0; i < 256; i++)
        dos_errlist[i] = "error";
}

/* the name without drive and directory */
static const char *base_name(const char *name)
{
    const char *p, *base = name;

    for (p = name; *p; p++)
        if (*p == '\\' || *p == '/' || *p == ':')
            base = p + 1;
    return base;
}

/* path of the file in dir, in any case; 0 if it is not there */
static int find_in(const char *dir, const char *name, char *path, size_t size)
{
    struct dirent *e;
    DIR *d;
    int found = 0;

    if (!*dir || !*name || !(d = opendir(dir)))
        return 0;
    while (!found && (e = readdir(d)))
        if (strcasecmp(e->d_name, name) == 0) {
            snprintf(path, size, "%s/%s", dir, e->d_name);
            found = 1;
        }
    closedir(d);
    return found;
}

/* sb.ins holds the sound card the PC had; ours is always the one in BLASTER (dos_getenv) */
static int find_file(const char *name, char *path, size_t size)
{
    name = base_name(name);
    if (strcasecmp(name, "sb.ins") == 0)
        return 0;
    return find_in(save_dir, name, path, size) || find_in(data_dir, name, path, size);
}

static int load(struct dos_file *f, const char *path)
{
    FILE *h = fopen(path, "rb");
    long n;

    if (!h)
        return 0;
    fseek(h, 0, SEEK_END);
    n = ftell(h);
    rewind(h);
    if (n < 0 || !(f->data = malloc((size_t)n + 1)) || fread(f->data, 1, (size_t)n, h) != (size_t)n) {
        fclose(h);
        free(f->data);
        f->data = NULL;
        return 0;
    }
    f->size = f->room = (int)n;
    fclose(h);
    return 1;
}

struct dos_file *dos_fopen(const char *name, const char *mode)
{
    struct dos_file *f;
    char path[1024];
    int i, found = find_file(name, path, sizeof path);

    for (i = 0; i < MAX_FILES && files[i]._handle != -1; i++)
        ;
    if (i == MAX_FILES) {
        errno = EMFILE;
        return NULL;
    }
    f = &files[i];
    memset(f, 0, sizeof *f);
    f->_handle = -1;
    if (mode[0] == 'r' && !(found && load(f, path))) {
        errno = ENOENT;
        return NULL;
    }
    if (mode[0] == 'a' && found)
        load(f, path);
    if (mode[0] != 'r' || strchr(mode, '+')) {
        f->writing = 1;
        f->pos = mode[0] == 'a' ? f->size : 0;
        if (*save_dir && !find_in(save_dir, base_name(name), f->path, sizeof f->path))
            snprintf(f->path, sizeof f->path, "%s/%s", save_dir, base_name(name));
    }
    f->_handle = i;
    lengths[i] = f->size;
    return f;
}

int dos_fclose(struct dos_file *f)
{
    int r = 0;

    if (!f || f->_handle == -1)
        return -1;
    if (f->writing && f->path[0]) {
        FILE *h = fopen(f->path, "wb");

        if (!h || fwrite(f->data, 1, (size_t)f->size, h) != (size_t)f->size)
            r = -1;
        if (h && fclose(h) != 0)
            r = -1;
        if (r)
            fprintf(stderr, "cannot write %s\n", f->path);
#ifdef __EMSCRIPTEN__
        EM_ASM(FS.syncfs(false, function (e) { if (e) console.log(e); }););     /* into IndexedDB */
#endif
    }
    free(f->data);
    f->data = NULL;
    f->_handle = -1;
    return r;
}

size_t dos_fread(void *p, size_t size, size_t n, struct dos_file *f)
{
    size_t want = size * n, left = (size_t)(f->size - f->pos);

    if (want > left)
        want = left;
    if (want)
        memcpy(p, f->data + f->pos, want);
    f->pos += (int)want;
    return size ? want / size : 0;
}

size_t dos_fwrite(const void *p, size_t size, size_t n, struct dos_file *f)
{
    size_t want = size * n;

    if (!f->writing) {
        f->err = 1;
        return 0;
    }
    if (f->pos + (int)want > f->room) {
        int room = (f->pos + (int)want) * 2 + 256;
        unsigned char *q = realloc(f->data, (size_t)room);

        if (!q) {
            f->err = 1;
            return 0;
        }
        f->data = q;
        f->room = room;
    }
    if (want)
        memcpy(f->data + f->pos, p, want);
    f->pos += (int)want;
    if (f->pos > f->size)
        f->size = f->pos;
    lengths[f->_handle] = f->size;
    return n;
}

int dos_fseek(struct dos_file *f, int off, int whence)
{
    int pos = off + (whence == SEEK_CUR ? f->pos : whence == SEEK_END ? f->size : 0);

    if (pos < 0 || pos > f->size)
        return -1;
    f->pos = pos;
    return 0;
}

int dos_fgetc(struct dos_file *f)
{
    return f->pos < f->size ? f->data[f->pos++] : EOF;
}

int dos_fprintf(struct dos_file *f, const char *fmt, ...)
{
    char s[1024];
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = vsnprintf(s, sizeof s, fmt, ap);
    va_end(ap);
    if (n >= (int)sizeof s)
        n = sizeof s - 1;
    if (n > 0)
        dos_fwrite(s, 1, (size_t)n, f);
    return n;
}

int dos_filelength(int handle)
{
    return handle >= 0 && handle < MAX_FILES ? lengths[handle] : -1;
}

/* what is left of an open file, by its handle */
int dos_read(int handle, void *p, int n)
{
    if (handle < 0 || handle >= MAX_FILES || files[handle]._handle == -1 || n < 0)
        return -1;
    return (int)dos_fread(p, 1, (size_t)n, &files[handle]);
}

int dos_access(const char *name, int mode)
{
    char path[1024];

    return find_file(name, path, sizeof path) ? 0 : -1;
}

int dos_mkdir(const char *name)
{
    return 0;
}

/* ---- directory search: only "*.EXT" in the save directory (the pupils' files) ---- */

static char found[256][13];
static int nfound;

static int by_name(const void *a, const void *b)
{
    return strcmp(a, b);
}

unsigned _dos_findnext(struct find_t *f)
{
    if (f->next >= nfound)
        return 18;              /* no more files */
    strcpy(f->name, found[f->next++]);
    return 0;
}

unsigned _dos_findfirst(const char *pattern, unsigned attrib, struct find_t *f)
{
    const char *ext = strrchr(pattern, '.');
    struct dirent *e;
    DIR *d;

    nfound = 0;
    f->next = 0;
    if (!ext || !*save_dir || !(d = opendir(save_dir)))
        return 2;
    while (nfound < 256 && (e = readdir(d))) {
        const char *p = strrchr(e->d_name, '.');

        if (p && strcasecmp(p, ext) == 0 && strlen(e->d_name) < sizeof found[0])
            strcpy(found[nfound++], e->d_name);
    }
    closedir(d);
    qsort(found, (size_t)nfound, sizeof found[0], by_name);
    return _dos_findnext(f);
}

/* ---- the C library ---- */

int stricmp(const char *a, const char *b)
{
    return strcasecmp(a, b);
}

char *itoa(int v, char *s, int base)
{
    sprintf(s, base == 16 ? "%x" : "%d", v);
    return s;
}

void _splitpath(const char *path, char *drive, char *dir, char *fname, char *ext)
{
    const char *base = base_name(path), *dot = strrchr(base, '.');

    drive[0] = 0;
    if (path[0] && path[1] == ':') {
        sprintf(drive, "%.2s", path);
        path += 2;
    }
    sprintf(dir, "%.*s", base > path ? (int)(base - path) : 0, path);
    if (!dot)
        dot = base + strlen(base);
    sprintf(fname, "%.*s", dot - base > 8 ? 8 : (int)(dot - base), base);
    sprintf(ext, "%.4s", dot);
}

void _makepath(char *path, const char *drive, const char *dir, const char *fname, const char *ext)
{
    size_t n = strlen(dir);

    sprintf(path, "%.1s%s%s%s%s%s%s", drive, *drive ? ":" : "", dir,
            n && dir[n - 1] != '\\' && dir[n - 1] != '/' ? "\\" : "", fname,
            *ext && *ext != '.' ? "." : "", ext);
}

struct tm *_localtime(const time_t *t, struct tm *tm)
{
    struct tm *p = localtime(t);

    if (p)
        *tm = *p;
    return tm;
}

/* The CD's drive (locate_cd_rom takes it from NOCD and then does not search) and the sound card */
char *dos_getenv(const char *name)
{
    static char drive[] = "D", card[] = "A220 I5 D1";

    if (strcmp(name, "NOCD") == 0)
        return drive;
    if (strcmp(name, "BLASTER") == 0)
        return card;
    return NULL;
}
