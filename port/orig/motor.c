/* motor: the game as MOTOR.EXE runs it. The programs do not call each other: each ends with a code that names
   the next one (MOTOR.EXE's dispatcher, file image 0x2ff). A program of its own each time, because the
   originals count on starting with clean variables.

     motor [--save dir] [--scale n] [--fullscreen] <game data dir> [/NI] [the programs' own options]

   /NI: no intro. The other options go to every program, as MOTOR passes its own on. The intro and the race are
   still the hand-written ones (redcat --intro, --stage). */
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <process.h>
#else
#include <errno.h>
#include <spawn.h>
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

int main(int argc, char **argv)
{
    char *args[MAX_ARGS + 8], *own[MAX_ARGS], scale[16] = "2";
    char *data = NULL, *save = NULL;
    int i, n, nown = 0, code = 42, intro = 1, first = 1, full = 0;

    for (i = 1; i < argc; i++) {
        if (i + 1 < argc && strcmp(argv[i], "--save") == 0)
            save = argv[++i];
        else if (i + 1 < argc && strcmp(argv[i], "--scale") == 0)
            snprintf(scale, sizeof scale, "%s", argv[++i]);
        else if (strcmp(argv[i], "--fullscreen") == 0)
            full = 1;
        else if (!data)
            data = argv[i];
        else if (SDL_strcasecmp(argv[i], "/NI") == 0)
            intro = 0;
        else if (nown < MAX_ARGS - 8)
            own[nown++] = argv[i];
    }
    if (!data || atoi(scale) < 1) {
        fprintf(stderr, "usage: %s [--save dir] [--scale n] [--fullscreen] <game data dir> [/NI] [/NOMUSIC ...]\n",
                argv[0]);
        return 2;
    }
    if (SDL_GetBasePath())
        base = SDL_GetBasePath();
    if (!save) {                /* where redcat keeps it too */
        save = SDL_GetPrefPath("Davilex", "RedCat");
        if (!save)
            save = "";
    }
    for (;;) {
        int race = code == 40;

        n = 0;
        if (intro || race) {
            args[n++] = "redcat";
            args[n++] = data;
            args[n++] = intro ? "--intro" : "--stage";
        } else
            args[n++] = code == 43 ? "reken" : "rrrmenu";
        args[n++] = "--save";
        args[n++] = save;
        args[n++] = "--scale";
        args[n++] = scale;
        if (full)
            args[n++] = "--fullscreen";
        if (!intro && !race) {
            args[n++] = data;
            for (i = 0; i < nown; i++)
                args[n++] = own[i];
            if (code == 42 && first) {
                args[n++] = "/1";
                first = 0;
            }
        }
        args[n] = NULL;
        i = run(args);
        if (intro) {            /* MOTOR goes on whatever the intro returned; here a closed window ends the game */
            intro = 0;
            if (i == 42)
                continue;
            return i < 0;
        }
        if (i != 40 && i != 42 && i != 43)
            return i < 0;       /* 255: Einde; 0: the window was closed */
        code = i;
    }
}
