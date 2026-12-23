/* reken: REKEN.EXE, the exercises, from the original source (src/reken/ and src/lib/).
     reken [options] <game data dir> [the game's own options: G3..G8 (groep), M1..M4 (module)]
       --save DIR     where RRRIO.INF and the pupils' .SMD files are kept (default: nothing is kept)
       --scale N      window size
       --seed N       the sums' random seed
       --test SCRIPT  see dospc.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dospc.h"

void reken_main(int argc, char **argv);         /* src/reken/main.c's main */

int main(int argc, char **argv)
{
    struct dospc_options o = { "RedCat's Razende Rekenrace", 1, NULL, -1 };
#ifdef __EMSCRIPTEN__           /* the page's folders (web/save.js); the page passes only options */
    const char *data = "/data", *save = "/save";
#else
    const char *data = NULL, *save = "";
#endif
    char *args[32] = { "REKEN", "/DAVILEX" };
    int i, n = 2;

    for (i = 1; i < argc; i++) {
        if (i + 1 < argc && strcmp(argv[i], "--save") == 0)
            save = argv[++i];
        else if (i + 1 < argc && strcmp(argv[i], "--scale") == 0)
            o.scale = atoi(argv[++i]);
        else if (i + 1 < argc && strcmp(argv[i], "--seed") == 0)
            o.seed = atoi(argv[++i]);
        else if (i + 1 < argc && strcmp(argv[i], "--test") == 0)
            o.test = argv[++i];
        else if (!data)
            data = argv[i];
        else if (n < 31)
            args[n++] = argv[i];
    }
    if (!data || o.scale < 1) {
        fprintf(stderr, "usage: reken [--save dir] [--scale n] [--seed n] <game data dir> [G3..G8] [M1..M4]\n");
        return 2;
    }
    dosfile_init(data, save);
    if (dospc_init(&o) != 0)
        return 1;
    reken_main(n, args);
    return 0;
}
