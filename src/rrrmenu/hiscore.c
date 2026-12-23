/* hiscore.c (our name): 0x1357e-0x137d4, RRRHIGH.DAT. RRR.EXE's src/hiscore.c. */

#include "rrrmenu.h"

char *high_names[3] = { "RedCat", "Brutus", "Snitch" };

/* ---- 0x1357e -------------------------------------------------------------------------------- */

void high_score(char *name, int score)
{
    int i, j;
    FILE *f;

    high_load();
    debugmsg("Save score %d for %s\n", score, name);
    for (i = 0; i < 10; i++) {
        if (high[i].score < score) {
            debugmsg("New place = %d\n", i);
            for (j = 9; j > i; j--) {
                debugmsg("%d to %d\n", j - 1, j);
                strcpy(high[j].name, high[j - 1].name);
                high[j].score = high[j - 1].score;
                high[j].world = high[j - 1].world;
            }
            strcpy(high[i].name, name);
            high[i].score = score;
            high[i].world = overdracht.world;
            f = fopen("RRRHIGH.DAT", "r+b");
            if (f == NULL) {
                f = fopen("RRRHIGH.DAT", "wb");
                if (f == NULL)
                    return;
            }
            fwrite(high, 1, sizeof(high), f);
            fclose(f);
            return;
        }
    }
}

/* ---- 0x136eb -------------------------------------------------------------------------------- */

int high_load(void)
{
    FILE *f;
    int i;

    f = fopen("RRRHIGH.DAT", "rb");
    if (f == NULL) {
        for (i = 0; i < 10; i++) {
            strcpy(high[i].name, high_names[rand() % 3]);
            high[i].score = 10 - i;
            high[i].world = rand() % 6;
        }
        strcpy(high[0].name, high_names[0]);
        return 0;
    }
    fread(high, 1, sizeof(high), f);
    fclose(f);
    return 1;
}

