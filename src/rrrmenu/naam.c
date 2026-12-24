/* naam.c (our name): 0x12ff1-0x1357d, who plays: the four last names are in RRRIO.INF. */

#include "rrrmenu.h"

char    player_name[256];                       /* 0x528f4 */

/* ---- 0x131a4 -------------------------------------------------------------------------------- */

/* put a name first in the list. A new one pushes the others down: the fourth lands on race_done (a bug in the original) */
void name_take(char *name)
{
    char oud[100];
    int i;

    for (i = 0; i < 4; i++) {
        if (stricmp(overdracht.names[i], name) == 0) {
            strcpy(oud, overdracht.names[0]);
            strcpy(overdracht.names[0], overdracht.names[i]);
            strcpy(overdracht.names[i], oud);
            return;
        }
    }
    for (i = 3; i >= 0; i--)
        strcpy(overdracht.names[i + 1], overdracht.names[i]);
    strcpy(overdracht.names[0], name);
}

/* ---- 0x13285 -------------------------------------------------------------------------------- */

/* ask for a name; 0 when given up */
int name_type(void)
{
    char name[255] = { 0 };
    struct fm_field f[2];
    int ok;

    strcpy(name, "");
    f[0].type = 0;
    f[0].prompt = NULL;
    f[0].w = 25;
    f[0].h = 1;
    f[0].x = 5;
    f[0].y = 5;
    f[0].text = name;
    f[1].text = NULL;
    ok = 0;
    if (handle_fm(alloc_fm("Hallo, hoe heet jij?", f, 0)) == 1) {
        strcpy(player_name, "RedCat");
        name_take(player_name);
    } else {
        if (name[0] == 0 || name[0] == ' ')
            strcpy(name, "RedCat");
        name_take(name);
        strcpy(player_name, overdracht.names[0]);
        ok = 1;
    }
    if (KEYISPRESSED(28))
        while (KEYISPRESSED(28))
            ;
    return ok;
}

/* ---- 0x133b9 -------------------------------------------------------------------------------- */

/* choose one of the last four names; 0: none of them */
int name_list(void)
{
    struct fm_field f[6] = {
        { NULL, "                              ", NULL, 0, 0, 0, 30, 1, 2, 4, 0, 0 },
        { NULL, "                              ", NULL, 0, 0, 0, 30, 1, 2, 5, 0, 0 },
        { NULL, "                              ", NULL, 0, 0, 0, 30, 1, 2, 6, 0, 0 },
        { NULL, "                              ", NULL, 0, 0, 0, 30, 1, 2, 7, 0, 0 },
        { NULL, "                              ", NULL, 0, 0, 0, 30, 1, 2, 8, 0, 0 },
        { NULL, NULL, NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0 }
    };
    char name[100];
    struct cl *cl;
    int i, n;

    set_text_colour(0);
    pixel_printf(0, 30, "");
    set_text_colour(1);
    pixel_printf(0, 0, "");
#ifdef PORT             /* the names are written over these constants */
    {
        static char text[5][31];

        for (i = 0; i < 5; i++)
            f[i].text = strcpy(text[i], f[i].text);
    }
#endif
    for (i = 0; i < 4; i++) {
        strcpy(name, overdracht.names[i]);
        if (strlen(name) > 30)
            name[30] = 0;
        strcpy(f[i].text, name);
    }
    strcpy(f[4].text, "Ik sta er niet bij!");
    cl = alloc_cl("Hallo, hoe heet jij?", f, 0);
    cl->choice = 0;
    SET_ASCII_BK_COLOR(0);
    font_bk_black();
    SET_FM_COLORS(253, 253, 253, 0, 254, 253, 232);
    n = handle_cl(cl);
    font_bk_clear();
    switch (n) {
    case 0:
    case 1:
    case 2:
    case 3:
        strcpy(name, cl->fields[cl->choice].text);
        if (name[0] != 0 && name[0] != ' ') {
            name_take(name);
            strcpy(player_name, overdracht.names[0]);
            return 1;
        }
        break;
    case -1:
    case 4:
        break;
    }
    return 0;
}
