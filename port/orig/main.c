/* One of the original programs, from its own source (src/). CMakeLists.txt names it: ORIGINAL_NAME, and
   ORIGINAL_MAIN and ORIGINAL_RETURNS for its main() and what that returns.
     <program> [options] <game data dir> [the program's own options]
       reken: G3..G8 (groep), M1..M4 (module)      rrrmenu: /1 (the first time: asks the name), /NOMUSIC
       --save DIR     where RRRIO.INF and the pupils' .SMD files are kept (default: nothing is kept)
       --scale N      window size
       --fullscreen   (F11 switches)
       --seed N       the sums' random seed
       --test SCRIPT  see dospc.c
       --fps N        rrr: pictures of the race a second (default 30); the original has no limit, and the race
                      goes faster with it (docs/research/discoveries.md "The race: speed") */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dospc.h"

#ifndef ORIGINAL_FPS
#define ORIGINAL_FPS 0
#endif

ORIGINAL_RETURNS ORIGINAL_MAIN(int argc, char **argv);

int main(int argc, char **argv)
{
    struct dospc_options o = { "RedCat's Razende Rekenrace", 1, NULL, -1, 0, ORIGINAL_FPS };
#ifdef __EMSCRIPTEN__           /* the page's folders (web/programs.js); the page passes only options */
    const char *data = "/data", *save = "/save";
#else
    const char *data = NULL, *save = "";
#endif
    char *args[32] = { ORIGINAL_NAME, "/DAVILEX" };
    int i, n = 2;

    for (i = 1; i < argc; i++) {
        if (i + 1 < argc && strcmp(argv[i], "--save") == 0)
            save = argv[++i];
        else if (i + 1 < argc && strcmp(argv[i], "--scale") == 0)
            o.scale = atoi(argv[++i]);
        else if (i + 1 < argc && strcmp(argv[i], "--seed") == 0)
            o.seed = atoi(argv[++i]);
        else if (i + 1 < argc && strcmp(argv[i], "--fps") == 0)
            o.fps = atoi(argv[++i]);
        else if (strcmp(argv[i], "--fullscreen") == 0)
            o.fullscreen = 1;
        else if (i + 1 < argc && strcmp(argv[i], "--test") == 0)
            o.test = argv[++i];
        else if (!data)
            data = argv[i];
        else if (n < 31)
            args[n++] = argv[i];
    }
    if (!data || o.scale < 1) {
        fprintf(stderr, "usage: %s [--save dir] [--scale n] [--seed n] <game data dir> [its own options]\n",
                argv[0]);
        return 2;
    }
    dosfile_init(data, save);
    if (dospc_init(&o) != 0)
        return 1;
    ORIGINAL_MAIN(n, args);
    return 0;
}
