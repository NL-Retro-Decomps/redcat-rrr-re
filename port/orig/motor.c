/* motor: the game as MOTOR.EXE runs it. The programs do not call each other: each ends with a code that names
   the next one (MOTOR.EXE's dispatcher, file image 0x2ff). A program of its own each time, because the
   originals count on starting with clean variables.

     motor [--save dir] [--scale n] [--fullscreen] [--fps n] [--race n] <game data dir> [/NI] [the programs' own options]

   --race n: only that race, 1 to 23, in a save folder of its own (race/), so the pupil's record stays as it is.
   /NI: no intro. The other options go to every program, as MOTOR passes its own on. */
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <process.h>
#define mkdir(path, mode) _mkdir(path)
#else
#include <errno.h>
#include <spawn.h>
#include <sys/stat.h>
#include <sys/wait.h>
extern char **environ;
#endif

#define MAX_ARGS 40

static const char *base = "";

/* run a program next to this one; its exit code, -1 if it did not run or crashed */
static int run(char **args)
{
    char path[2048];
    int r;

#ifdef _WIN32
    snprintf(path, sizeof path, "%s%s.exe", base, args[0]);
    r = (int)_spawnv(_P_WAIT, path, (const char *const *)args);
#else
    pid_t pid;
    int state;

    snprintf(path, sizeof path, "%s%s", base, args[0]);
    r = -1;
    if (posix_spawn(&pid, path, NULL, NULL, args, environ) == 0) {
        while (waitpid(pid, &state, 0) < 0 && errno == EINTR)
            ;
        if (WIFEXITED(state))
            r = WEXITSTATUS(state);
        if (r == 127)
            r = -1;
    }
#endif
    printf("%s: %d\n", args[0], r);
    fflush(stdout);
    if (r < 0)
        fprintf(stderr, "%s did not run or crashed\n", path);
    return r;
}

/* RRRIO.INF for one race: the pupil's own name, keys and sound if there are any, and a full kart. 0 if written */
static int prepare_race(const char *save, const char *dir, int race)
{
    /* RRR.EXE's stage_table (0x57b8c), src/rrr.h; the record is struct rrrio there, 0x228 bytes */
    static const int stages[6][5] = {
        { 1, 2, 0, 3, 0 }, { 4, 0, 5, 6, 0 }, { 7, 8, 9, 10, 0 },
        { 11, 12, 0, 13, 14 }, { 15, 0, 16, 17, 18 }, { 19, 20, 21, 22, 23 }
    };
    static const int keys[6] = { 0x1c, 0x36, 0x4b, 0x4d, 0x48, 0x50 };
    union { int i[0x228 / 4]; char c[0x228]; } r;
    char path[2048];
    FILE *f;
    int w, s, have = 0;

    snprintf(path, sizeof path, "%s/RRRIO.INF", save);
    if (*save && (f = fopen(path, "rb"))) {
        have = fread(&r, 1, sizeof r, f) == sizeof r && r.i[0] == 3;
        fclose(f);
    }
    if (!have) {
        memset(&r, 0, sizeof r);
        r.i[0] = 3;
        r.i[10] = 6;                            /* groep */
        r.i[12] = 3;                            /* effects and music */
        memset(r.i + 14, 0xff, 6 * sizeof(int));        /* no joystick */
        memcpy(r.i + 20, keys, sizeof keys);
        strcpy(r.c + 0x68, "RedCat");
    }
    r.i[1] = 100;                               /* damage, boosts, rockets, fuel */
    r.i[3] = 5;
    r.i[5] = 10;
    r.i[8] = 75;
    r.i[0x1f8 / 4] = 0;                         /* race_done, start_order, waypoints, points */
    for (s = 0; s < 3; s++) {
        r.i[0x1fc / 4 + s] = 2 * s;
        r.i[0x208 / 4 + s] = r.i[0x214 / 4 + s] = 0;
    }
    for (w = 0; w < 6; w++)
        for (s = 0; s < 5; s++)
            if (stages[w][s] == race) {
                r.i[9] = s;
                r.i[11] = w;
            }
    mkdir(dir, 0777);                           /* it may be there already */
    snprintf(path, sizeof path, "%s/RRRIO.INF", dir);
    f = fopen(path, "wb");
    w = f && fwrite(&r, 1, sizeof r, f) == sizeof r;
    if (f && fclose(f) != 0)
        w = 0;
    if (!w)
        fprintf(stderr, "cannot write %s\n", path);
    return !w;
}

int main(int argc, char **argv)
{
    char *args[MAX_ARGS + 8], *own[MAX_ARGS], scale[16] = "2", dir[2000];
    char *fps = NULL, *data = NULL, *save = NULL;
    int i, n, nown = 0, code = 42, intro = 1, first = 1, full = 0, race = 0, bad = 0;

    for (i = 1; i < argc; i++) {
        if (i + 1 < argc && strcmp(argv[i], "--save") == 0)
            save = argv[++i];
        else if (i + 1 < argc && strcmp(argv[i], "--scale") == 0)
            snprintf(scale, sizeof scale, "%s", argv[++i]);
        else if (strcmp(argv[i], "--fullscreen") == 0)
            full = 1;
        else if (i + 1 < argc && strcmp(argv[i], "--fps") == 0)
            fps = argv[++i];
        else if (i + 1 < argc && strcmp(argv[i], "--race") == 0) {
            race = atoi(argv[++i]);
            bad |= race < 1 || race > 23;
        } else if (strncmp(argv[i], "--", 2) == 0)
            bad = 1;
        else if (!data)
            data = argv[i];
        else if (SDL_strcasecmp(argv[i], "/NI") == 0)
            intro = 0;
        else if (nown < MAX_ARGS - 8)
            own[nown++] = argv[i];
    }
    if (!data || bad || atoi(scale) < 1) {
        fprintf(stderr, "usage: %s [--save dir] [--scale n] [--fullscreen] [--fps n] [--race 1..23] <game data dir>"
                " [/NI] [/NOMUSIC ...]\n", argv[0]);
        return 2;
    }
    if (SDL_GetBasePath())
        base = SDL_GetBasePath();
    if (!save) {
        save = SDL_GetPrefPath("Davilex", "RedCat");
        if (!save)
            save = "";
    }
    if (race) {
        snprintf(dir, sizeof dir, "%s/race", *save ? save : ".");
        if (prepare_race(save, dir, race) != 0)
            return 1;
        save = dir;
        intro = 0;
        code = 40;
    }
    for (;;) {
        n = 0;
        args[n++] = intro ? "intro" : code == 40 ? "rrr" : code == 43 ? "reken" : "rrrmenu";
        args[n++] = "--save";
        args[n++] = save;
        args[n++] = "--scale";
        args[n++] = scale;
        if (full)
            args[n++] = "--fullscreen";
        if (fps && !intro && code == 40) {
            args[n++] = "--fps";
            args[n++] = fps;
        }
        args[n++] = data;
        for (i = 0; i < nown; i++)
            args[n++] = own[i];
        if (!intro && code == 42 && first) {
            args[n++] = "/1";
            first = 0;
        }
        args[n] = NULL;
        i = run(args);
        if (race)
            return i < 0;
        if (intro && i != 255) {        /* MOTOR goes on whatever the intro returned */
            intro = 0;
            continue;
        }
        if (i != 40 && i != 42 && i != 43)
            return i < 0;       /* 255: Einde, or the window was closed */
        code = i;
    }
}
