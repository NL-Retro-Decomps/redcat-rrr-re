/* reken_gen: the sum generators and the prize choice of the original source, without a screen, in
   reken_sim's output format:
     reken_gen gen <type 0..3> <level 0..5> <seed> <count>
     reken_gen gen2|gen3|gen4 <level 0..5> <seed> <count>
     reken_gen prize <fuel> <repair> <boosts> <rockets> <seed> <count>
   port/tools/check_reken.py compares this with REKEN.EXE's own code. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* module1.c .. module4.c and logic.c */
void genereermaalsom(unsigned char), genereerdeelsom(unsigned char);
void genereeroptelsom(unsigned char), genereerminussom(unsigned char);
void genereergetallen(unsigned char), genereermodule3som(void), genereermodule4som(void), bepaalprijs(void);
extern char m1string[], sommen[10][100];
extern int m1antwoord, somantwoord[], nmbofm3sommen, nmbgetallen, m4getallen[], m4antwoord;
extern unsigned char currentgroep, currentbonus;
struct kaartje { char text[50]; int antwoord, soort; } __attribute__((packed));
struct item { int x0, y0, x1, y1, value; };
extern struct kaartje memory[];
extern struct item damage, sboost, nrocket, benzine;

/* Watcom's rand(), and what the modules call on the way */
static unsigned seed;
int dos_rand(void) { seed = seed * 0x41c64e6du + 0x3039; return (int)(seed >> 16 & 0x7fff); }
void debugmsg(char *fmt, ...) { }
void save_somdata(char *user, int module, int total, int good) { }
void restorecenter_teken_frame(int anim, int step, int x, int y) { }
void xvga_do_screen_update(void) { }
void WAITMILLISEC(int ms) { }
char overdracht[552];

static int cells;

void gen_play3(void)
{
    int k;

    for (k = 0; k < cells; k++)
        printf("%s/%d/%d|", memory[k].text, memory[k].antwoord, memory[k].soort);
}

void gen_play4(int left)
{
    int j;

    for (j = 0; j < nmbgetallen; j++)
        printf("%d ", m4getallen[j]);
    printf("= %d|", m4antwoord);
}

int main(int argc, char **argv)
{
    static void (*const make[4])(unsigned char) = {
        genereermaalsom, genereerdeelsom, genereeroptelsom, genereerminussom
    };
    static const int grid[6] = { 20, 30, 30, 12, 16, 20 };      /* cards per level, module 3 */
    const char *what = argc > 1 ? argv[1] : "";
    int prize = strcmp(what, "prize") == 0, plain = strcmp(what, "gen") == 0;
    int at = prize ? 6 : plain ? 4 : 3;
    int type = 0, i, k, n;
    unsigned first;

    if (argc != at + 2 || (!prize && strncmp(what, "gen", 3) != 0)) {
        fprintf(stderr, "usage: see port/orig/reken_gen.c\n");
        return 2;
    }
    first = strtoul(argv[at], NULL, 0);
    n = atoi(argv[at + 1]);
    if (!prize)
        currentgroep = (unsigned char)atoi(argv[at - 1]);
    if (plain)
        type = atoi(argv[2]) & 3;
    for (i = 0; i < n; i++) {
        seed = first + (unsigned)i;
        if (prize) {
            benzine.value = atoi(argv[2]);
            damage.value = atoi(argv[3]);
            sboost.value = atoi(argv[4]);
            nrocket.value = atoi(argv[5]);
            currentbonus = 0;
            bepaalprijs();
            printf("%d|", currentbonus);
        } else if (plain) {
            m1string[0] = 0;
            m1antwoord = 0;
            make[type](currentgroep);
            printf("%s|%d|", m1string, m1antwoord);
        } else if (what[3] == '2') {
            genereergetallen(currentgroep);
            for (k = 0; k < 3; k++)
                printf("%s|%d|", sommen[k], somantwoord[k]);
        } else if (what[3] == '3') {
            nmbofm3sommen = cells = grid[currentgroep];
            genereermodule3som();
        } else {
            nmbgetallen = currentgroep == 4 || currentgroep == 5 ? 3 : 4;
            genereermodule4som();
        }
        printf("%u\n", seed);
    }
    return 0;
}
