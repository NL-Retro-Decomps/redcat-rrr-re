/* module4.c: C:\WORK\REKENM\PROG\module4.c, 0x14fe3-0x17f7b: make the answer from three or four numbers, two at
   a time ("24 spel"). A second game, where all four numbers go into one sum ("invulspel"), is there but
   never started: currentspeltype stays 0. */

#include "reken.h"

/* ---- _DATA 0x457cc-0x45c3b ------------------------------------------------------------------- */

int m4buttonokxpos = 152;               /* 0x457cc */
int m4buttonokypos = 368;

struct button m4_buttons[] = {          /* 0x457d4 */
    { 1, 0, 5, 0x02, 1,   8, 168, 190, 209 },   /* 1..4: the numbers */
    { 1, 0, 5, 0x03, 1,   8, 216, 190, 257 },
    { 1, 0, 5, 0x04, 1,   8, 264, 190, 305 },
    { 1, 0, 5, 0x05, 1,   8, 312, 190, 353 },
    { 1, 0, 5, 0x4e, 1,   8, 368,  70, 416 },   /* + */
    { 1, 0, 5, 0x4a, 1,   8, 425,  70, 473 },   /* - */
    { 1, 0, 5, 0x23, 1, 564,   3, 632,  33 },   /* H: help */
    { 1, 0, 5, 0x0e, 1, 503, 368, 635, 416 },   /* Backspace: one step back */
    { 1, 0, 5, 0x1f, 1,  10,   6,  78,  35 },   /* S: stop */
    { 1, 0, 5, 0x18, 1, 503, 424, 635, 472 },   /* O: start again */
    { 1, 0, 5, 0x1c, 1,   0,   0,  62, 106 },   /* Enter: ok; initmodule4 sets the place */
    { 1, 0, 5, 0x49, 1,  78, 368, 140, 416 },   /* x */
    { 1, 0, 5, 0x48, 1,  78, 425, 140, 473 },   /* : */
    { 0 }
};

/* per currentgroep (groep 6, 7, 8, 3, 4, 5) four choices of three operators: 0 x, 1 :, 2 +, 3 - */
unsigned char m4operators[6 * 4 * 3] = {        /* 0x45908 */
    0, 2, 2,  3, 0, 2,  1, 3, 2,  1, 2, 2,
    0, 2, 2,  3, 0, 2,  1, 2, 2,  1, 2, 2,
    0, 2, 0,  1, 2, 0,  2, 0, 3,  2, 0, 3,
    3, 2, 2,  2, 3, 2,  2, 3, 2,  3, 2, 2,
    3, 2, 2,  2, 3, 2,  2, 3, 2,  3, 2, 2,
    3, 2, 2,  2, 3, 2,  2, 3, 2,  3, 2, 2
};

/* the numbers to draw from, per currentgroep */
int m4randomtabel[6][10] = {            /* 0x45950: first number; + and - */
    { 2, 2, 4, 5, 4, 5, 2, 4, 4, 5 },
    { 3, 2, 4, 4, 3, 4, 3, 3, 6, 6 },
    { 3, 2, 6, 5, 6, 6, 3, 6, 4, 3 },
    { 1, 2, 3, 4, 5, 1, 2, 3, 4, 5 },
    { 1, 2, 3, 4, 5, 1, 2, 3, 4, 5 },
    { 6, 3, 8, 4, 5, 2, 7, 9, 10, 5 }
};
int m4randomtabel1[6][10] = {           /* 0x45a40: second factor */
    { 2, 2, 4, 5, 5, 2, 2, 4, 5, 2 },
    { 3, 2, 4, 3, 3, 2, 3, 5, 5, 4 },
    { 3, 3, 4, 5, 4, 5, 4, 5, 4, 3 },
    { 1, 2, 3, 4, 5, 1, 2, 3, 4, 5 },
    { 1, 2, 3, 4, 5, 1, 2, 3, 4, 5 },
    { 6, 2, 3, 4, 5, 6, 2, 3, 4, 5 }
};
int m4randomdeeltabel[6][10] = {        /* 0x45b30: dividend */
    { 8, 6, 4, 6, 8, 4, 6, 4, 4, 8 },
    { 4, 8, 4, 8, 4, 6, 4, 4, 6, 6 },
    { 8, 4, 6, 4, 6, 4, 8, 6, 4, 6 },
    { 2, 4, 6, 2, 4, 6, 2, 4, 6, 2 },
    { 2, 4, 6, 2, 4, 6, 2, 4, 6, 2 },
    { 2, 4, 6, 2, 4, 6, 2, 4, 6, 2 }
};

char operatorchar[4][2] = { "x", ":", "+", "-" };   /* 0x45c20 */
int undopos = 0;                        /* 0x45c28: steps in undobuffer */
int selectedoperator = -1;              /* 0x45c2c */
int nmbgetallen = 3;                    /* 0x45c30: 3 for groep 4 and 5, else 4 */
int currentspeltype = 0;                /* 0x45c34: 0 = 24 spel, 1 = invulspel; never changed */
int sompos = 0;                         /* 0x45c38: sums in m4sommen */

/* ---- _BSS, not laid out here ----------------------------------------------------------------- */

struct undo {
    int getal0, getal1;
    int pos0, pos1;
};
struct som {
    char text[50];
    char used;                          /* +0x32 */
};

extern struct undo undobuffer[40];      /* 0x5bcf4 */
extern int  selectedpos[4];             /* 0x5bf74: where the chosen numbers came from */
extern int  selectedgetal[4];           /* 0x5bf84: the chosen numbers, -1 = none */
extern int  m4getallen[4];              /* 0x5bf94: the numbers left, -1 = used */
extern int  selectm4getallen[4];        /* 0x5bfa4: the ones on the screen */
extern int  oldm4getallen[4];           /* 0x5bfb4: the numbers at the start */
extern struct som m4sommen[4];          /* 0x5bfc4: the sums made so far */
extern unsigned char operatorselected[4];       /* 0x5c090: the operators of the computer's sum */
extern int  m4goed;                     /* 0x5c094: never raised */
extern int  getallenleft;               /* 0x5c098 */
extern int  oldgetal;                   /* 0x5c09c: the sum so far while making one */
extern int  m4antwoord;                 /* 0x5c104 */
extern unsigned char getalnr;           /* 0x5c108 */
extern unsigned char opnr;              /* 0x5c109 */

/* text s, centred: one of the numbers, the answer, the sum under way */
#define PRINT_GETAL(y, f, s)    buffer_printf(xvga_screen, scr_x_size, scr_y_size, \
                                    centerxstring(s, 182) + 30, centerystring(41) + (y), f, s)
#define PRINT_ANTWOORD(f, s)    buffer_printf(xvga_screen, scr_x_size, scr_y_size, \
                                    centerxstring(s, 132) + 502, centerystring(144) + 209, f, s)
#define PRINT_SOM(f, s)         buffer_printf(xvga_screen, scr_x_size, scr_y_size, \
                                    centerxstring(s, 280) + 224, centerystring(185) + 168, f, s)
/* the same without "%s", for the help */
#define HELP_GETAL(y, s)        buffer_printf(xvga_screen, scr_x_size, scr_y_size, \
                                    centerxstring(s, 182) + 30, centerystring(41) + (y), s)
#define HELP_ANTWOORD(s)        buffer_printf(xvga_screen, scr_x_size, scr_y_size, \
                                    centerxstring(s, 132) + 502, centerystring(144) + 209, s)
#define HELP_SOM(s)             buffer_printf(xvga_screen, scr_x_size, scr_y_size, \
                                    centerxstring(s, 280) + 224, centerystring(185) + 168, s)

void updatescherm(void);
void playmodule4help(void);

/* 0x14fe3 */
void m4drawgamebuttons(void)
{
    teken_frame(21, 0, 8, 168);
    teken_frame(21, 1, 8, 216);
    teken_frame(21, 2, 8, 264);
    if (nmbgetallen != 3)
        teken_frame(21, 3, 8, 312);
    teken_frame(22, 0, 502, 168);
    teken_frame(23, 0, 224, 168);
    teken_frame(26, 0, 8, 425);
    teken_frame(24, 0, 8, 368);
    if (currentgroep != 3 && currentgroep != 4 && currentgroep != 5) {
        teken_frame(25, 0, 78, 368);
        teken_frame(27, 0, 78, 425);
    }
    teken_frame(16, 0, m4buttonokxpos, m4buttonokypos);
}

/* 0x1510b */
void m4redrawbuttons(void)
{
    teken_frame(21, 0, 8, 168);
    teken_frame(21, 1, 8, 216);
    teken_frame(21, 2, 8, 264);
    if (nmbgetallen != 3)
        teken_frame(21, 3, 8, 312);
    teken_frame(22, 0, 502, 168);
    teken_frame(23, 0, 224, 168);
}

/* 0x151a2 */
int getrandm4(short van, short tot)
{
    return rand() % (tot - van) + van;
}

/* 0x151c6: the first two numbers of the sum, or one more */
void genereermaalsomm4(unsigned char groep)
{
    if (oldgetal == 0) {
        m4getallen[getalnr] = m4randomtabel[groep][rand() % 10];
        m4getallen[getalnr + 1] = m4randomtabel1[groep][rand() % 10];
        oldgetal = m4getallen[getalnr] * m4getallen[getalnr + 1];
        debugmsg("%d x %d", m4getallen[getalnr], m4getallen[getalnr + 1]);
        getalnr += 2;
        operatorselected[opnr] = 0;
        opnr++;
    } else {
        m4getallen[getalnr] = m4randomtabel1[groep][rand() % 10];
        oldgetal *= m4getallen[getalnr];
        debugmsg(" x %d", m4getallen[getalnr]);
        getalnr++;
        operatorselected[opnr] = 0;
        opnr++;
    }
}

/* 0x1530f: a later divisor comes from one of the two numbers before it, so it need not fit */
void genereerdeelsomm4(unsigned char groep)
{
    if (oldgetal == 0) {
        m4getallen[getalnr] = m4randomdeeltabel[groep][rand() % 10];
        switch (rand() % 2) {
        case 0:
            m4getallen[getalnr + 1] = 2;
            break;
        case 1:
            m4getallen[getalnr + 1] = m4getallen[getalnr] / 2;
            break;
        }
        oldgetal = m4getallen[getalnr] / m4getallen[getalnr + 1];
        debugmsg("%d : %d", m4getallen[getalnr], m4getallen[getalnr + 1]);
        getalnr += 2;
        operatorselected[opnr] = 1;
        opnr++;
    } else {
        switch (rand() % 4) {
        case 0:
            m4getallen[getalnr] = m4getallen[getalnr - 2];
            break;
        case 1:
            m4getallen[getalnr] = m4getallen[getalnr - 2] / 2;
            break;
        case 2:
            m4getallen[getalnr] = m4getallen[getalnr - 1];
            break;
        case 3:
            m4getallen[getalnr] = m4getallen[getalnr - 1] / 2;
            break;
        }
        oldgetal /= m4getallen[getalnr];
        debugmsg(" : %d", m4getallen[getalnr]);
        getalnr++;
        operatorselected[opnr] = 1;
        opnr++;
    }
}

/* 0x154bf */
void genereeroptelsomm4(unsigned char groep)
{
    if (oldgetal == 0) {
        m4getallen[getalnr] = m4randomtabel[groep][rand() % 10];
        m4getallen[getalnr + 1] = m4randomtabel[groep][rand() % 10];
        oldgetal = m4getallen[getalnr] + m4getallen[getalnr + 1];
        debugmsg("%d + %d", m4getallen[getalnr], m4getallen[getalnr + 1]);
        getalnr += 2;
        operatorselected[opnr] = 2;
        opnr++;
    } else {
        m4getallen[getalnr] = m4randomtabel[groep][rand() % 10];
        oldgetal += m4getallen[getalnr];
        debugmsg(" + %d", m4getallen[getalnr]);
        getalnr++;
        operatorselected[opnr] = 2;
        opnr++;
    }
}

/* 0x155ed */
void genereerminussomm4(unsigned char groep)
{
    if (oldgetal == 0) {
        m4getallen[getalnr] = m4randomtabel[groep][rand() % 10];
        m4getallen[getalnr + 1] = m4randomtabel[groep][rand() % 10];
        if (m4getallen[getalnr] == m4getallen[getalnr + 1]) {
            if (m4getallen[getalnr] > 1)
                m4getallen[getalnr]--;
            else
                m4getallen[getalnr]++;
        }
        if (m4getallen[getalnr] > m4getallen[getalnr + 1]) {
            oldgetal = m4getallen[getalnr] - m4getallen[getalnr + 1];
            debugmsg("%d - %d", m4getallen[getalnr], m4getallen[getalnr + 1]);
        } else {
            oldgetal = m4getallen[getalnr + 1] - m4getallen[getalnr];
            debugmsg("%d - %d", m4getallen[getalnr + 1], m4getallen[getalnr]);
        }
        getalnr += 2;
        operatorselected[opnr] = 3;
        opnr++;
    } else {
        if (oldgetal <= 10) {
            m4getallen[getalnr] = rand() % oldgetal + 1;
            if (m4getallen[getalnr] == oldgetal) {
                if (m4getallen[getalnr] > 1)
                    m4getallen[getalnr]--;
                else
                    m4getallen[getalnr]++;
            }
        } else
            m4getallen[getalnr] = m4randomtabel[groep][rand() % 10];
        oldgetal -= m4getallen[getalnr];
        operatorselected[opnr] = 3;
        debugmsg(" - %d", m4getallen[getalnr]);
        getalnr++;
        opnr++;
    }
}

/* 0x157df: -1 = not allowed; the division multiplies (sic). Nothing calls it */
int calcnewvalue(int a, int b, unsigned char op)
{
    switch (op) {
    case 0:
        a = a * b;
        break;
    case 1:
        if (a % b == 0)
            a = a * b;
        else
            a = -1;
        break;
    case 2:
        a = a + b;
        break;
    case 3:
        if (b <= a)
            a = a - b;
        else
            a = -1;
        break;
    default:
        a = -1;
        break;
    }
    return a;
}

/* 0x1583f. The impossible test leaves no code, but one more use of 182 makes Watcom keep that number in a
   register (0x15870); what the author wrote there is not known */
void showgetalleninvulspel(void)
{
    int n = 0;
    char t[50];
    char s[50];
    int i;

    for (i = 0; i < 4; i++) {
        selectm4getallen[i] = -1;
        if (m4getallen[i] != -1)
            getallenleft++;
    }
    for (i = 0; i < 4; i++) {
        if (m4getallen[i] != -1) {
            sprintf(s, "%d", m4getallen[i]);
            switch (i) {
            case 0:
                PRINT_GETAL(169, "%s", s);
                break;
            case 1:
                PRINT_GETAL(217, "%s", s);
                break;
            case 2:
                PRINT_GETAL(265, "%s", s);
                break;
            case 3:
                PRINT_GETAL(313, "%s", s);
                break;
            }
            if ((unsigned char)i > 255)     /* never */
                n = 182;
            n++;
            selectm4getallen[i] = m4getallen[i];
        }
    }
    getallenleft = n;
    sprintf(s, "%d", m4antwoord);
    PRINT_ANTWOORD("%s", s);
    strcpy(s, "");
    if (selectedgetal[0] != -1)
        sprintf(t, "%d ", selectedgetal[0]);
    else
        sprintf(t, ".. ", selectedgetal[0]);
    strcat(s, t);
    sprintf(t, "%c ", operatorchar[operatorselected[0]][0]);
    strcat(s, t);
    if (selectedgetal[1] != -1)
        sprintf(t, "%d ", selectedgetal[1]);
    else
        sprintf(t, ".. ", selectedgetal[1]);
    strcat(s, t);
    sprintf(t, "%c ", operatorchar[operatorselected[1]][0]);
    strcat(s, t);
    if (selectedgetal[2] != -1)
        sprintf(t, "%d ", selectedgetal[2]);
    else
        sprintf(t, ".. ", selectedgetal[2]);
    strcat(s, t);
    sprintf(t, "%c ", operatorchar[operatorselected[2]][0]);
    strcat(s, t);
    if (selectedgetal[3] != -1)
        sprintf(t, "%d ", selectedgetal[3]);
    else
        sprintf(t, ".. ", selectedgetal[3]);
    strcat(s, t);
    buffer_printf(xvga_screen, scr_x_size, scr_y_size, 224, centerystring(185) + 168, "%s", s);
}

/* 0x15c5f: returns 1 = done, 2 = stop */
int handleinvulspel(void)
{
    int klaar = 0;
    int pos = 0;
    int aantal = 0;
    int i;

    while (klaar == 0) {
        handle_mouse();
        for (i = 0; i < 4; i++) {
            if (KEYISPRESSED(i + 2) && selectm4getallen[i] != -1) {
                if (pos < 4) {
                    if (geluid)
                        play_track(0, 0, 64);
                    selectedgetal[pos] = selectm4getallen[i];
                    m4getallen[i] = -1;
                    selectedpos[pos] = i;
                    pos++;
                    aantal++;
                    updatescherm();
                }
                while (KEYISPRESSED(i + 2))
                    ;
            }
        }
        if (KEYISPRESSED(0x18)) {
            if (geluid)
                play_track(0, 7, 64);
            handlebuttondown(20, 503, 424);
            for (i = 0; i < 4; i++)
                m4getallen[i] = oldm4getallen[i];
            selectedoperator = -1;
            selectedgetal[0] = -1;
            selectedgetal[1] = -1;
            selectedgetal[2] = -1;
            selectedgetal[3] = -1;
            pos = 0;
            aantal = 0;
            updatescherm();
            handlebuttonup(20, 503, 424);
        }
        if (KEYISPRESSED(0x0e) || KEYISPRESSED(0x14)) {
            if (aantal == 0 && geluid)
                play_track(0, 2, 64);
            else {
                if (geluid)
                    play_track(0, 7, 64);
                handlebuttondown(19, 503, 368);
            }
            switch (aantal) {
            case 1:
                if (geluid)
                    play_track(1, 6, 64);
                pos = 0;
                aantal--;
                m4getallen[selectedpos[0]] = selectedgetal[0];
                selectedgetal[0] = -1;
                updatescherm();
                break;
            case 2:
                if (geluid)
                    play_track(1, 6, 64);
                pos = 1;
                aantal--;
                m4getallen[selectedpos[1]] = selectedgetal[1];
                selectedgetal[1] = -1;
                updatescherm();
                break;
            case 3:
                if (geluid)
                    play_track(1, 6, 64);
                pos = 2;
                aantal--;
                m4getallen[selectedpos[2]] = selectedgetal[2];
                selectedgetal[2] = -1;
                updatescherm();
                break;
            case 4:
                if (geluid)
                    play_track(1, 6, 64);
                pos = 3;
                aantal--;
                m4getallen[selectedpos[3]] = selectedgetal[3];
                selectedgetal[3] = -1;
                updatescherm();
                break;
            }
            handlebuttonup(19, 503, 368);
        }
        if (KEYISPRESSED(0x1c) || KEYISPRESSED(0x0d)) {
            if (aantal == 3) {
                handlebuttondown(16, m4buttonokxpos, m4buttonokypos);
                switch (selectedoperator) {
                case 0:
                    if (geluid)
                        play_track(0, 7, 64);
                    aantal = 0;
                    pos = 0;
                    m4getallen[selectedpos[0]] = selectedgetal[0] * selectedgetal[1];
                    selectedoperator = -1;
                    selectedgetal[0] = -1;
                    selectedgetal[1] = -1;
                    updatescherm();
                    break;
                case 1:
                    if (geluid)
                        play_track(0, 7, 64);
                    aantal = 0;
                    pos = 0;
                    m4getallen[selectedpos[0]] = selectedgetal[0] / selectedgetal[1];
                    selectedoperator = -1;
                    selectedgetal[0] = -1;
                    selectedgetal[1] = -1;
                    updatescherm();
                    break;
                case 2:
                    if (geluid)
                        play_track(0, 7, 64);
                    aantal = 0;
                    pos = 0;
                    m4getallen[selectedpos[0]] = selectedgetal[0] + selectedgetal[1];
                    selectedoperator = -1;
                    selectedgetal[0] = -1;
                    selectedgetal[1] = -1;
                    updatescherm();
                    break;
                case 3:
                    if (geluid)
                        play_track(0, 7, 64);
                    aantal = 0;
                    pos = 0;
                    m4getallen[selectedpos[0]] = abs(selectedgetal[0] - selectedgetal[1]);
                    selectedoperator = -1;
                    selectedgetal[0] = -1;
                    selectedgetal[1] = -1;
                    updatescherm();
                    break;
                }
                if (getallenleft == 1) {
                    SET_MOUSE_OFF();
                    if (m4getallen[selectedpos[0]] == m4antwoord)
                        goedantwoord();
                    else
                        foutantwoord();
                    SET_MOUSE_ON();
                    klaar = 1;
                }
                handlebuttonup(16, m4buttonokxpos, m4buttonokypos);
            } else if (geluid)
                play_track(0, 2, 64);
        }
        if (KEYISPRESSED(0x1f))
            klaar = 2;
    }
    return klaar;
}

/* 0x161d3: a last number that is left stands where the sum is */
void showgetallen24spel(void)
{
    char s[50], t[50];
    int i, n = 0;

    for (i = 0; i < nmbgetallen; i++) {
        selectm4getallen[i] = -1;
        if (m4getallen[i] != -1)
            getallenleft++;
    }
    for (i = 0; i < nmbgetallen; i++) {
        if (m4getallen[i] != -1) {
            sprintf(s, "%d", m4getallen[i]);
            switch (i) {
            case 0:
                if (getallenleft == 1 && selectedgetal[0] == -1)
                    PRINT_SOM("%s", s);
                else
                    PRINT_GETAL(169, "%s", s);
                break;
            case 1:
                if (getallenleft == 1 && selectedgetal[0] == -1)
                    PRINT_SOM("%s", s);
                else
                    PRINT_GETAL(217, "%s", s);
                break;
            case 2:
                if (getallenleft == 1 && selectedgetal[0] == -1)
                    PRINT_SOM("%s", s);
                else
                    PRINT_GETAL(265, "%s", s);
                break;
            case 3:
                if (getallenleft == 1 && selectedgetal[0] == -1)
                    PRINT_SOM("%s", s);
                else
                    PRINT_GETAL(313, "%s", s);
                break;
            }
            n++;
            selectm4getallen[i] = m4getallen[i];
        }
    }
    getallenleft = n;
    sprintf(s, "%d", m4antwoord);
    PRINT_ANTWOORD("%s", s);
    strcpy(s, "");
    if (selectedgetal[0] != -1) {
        sprintf(t, "%d ", selectedgetal[0]);
        strcat(s, t);
    }
    if (selectedoperator != -1) {
        sprintf(t, "%c ", operatorchar[selectedoperator][0]);
        strcat(s, t);
    }
    if (selectedgetal[1] != -1) {
        sprintf(t, "%d ", selectedgetal[1]);
        strcat(s, t);
    }
    PRINT_SOM("%s", s);
    SET_CURRENT_ASCII_SET(set2);
    for (i = 0; i < 4; i++)
        if (m4sommen[i].used)
            buffer_printf(xvga_screen, scr_x_size, scr_y_size, centerxstring(m4sommen[i].text, 280) + 224,
                          i * 20 + 178, "%s", m4sommen[i].text);
    SET_CURRENT_ASCII_SET(set3);
}

/* 0x1659d */
void updatescherm(void)
{
    SET_MOUSE_OFF();
    m4redrawbuttons();
    switch (currentspeltype) {
    case 0:
        showgetallen24spel();
        break;
    case 1:
        showgetalleninvulspel();
        break;
    }
    handlestatus();
    xvga_do_screen_update();
    SET_MOUSE_ON();
}

/* 0x165fb: returns 1 = done, 2 = stop */
int handle24spel(void)
{
    int klaar = 0;
    int i;
    int pos = 0;
    int n;
    int mag;
    int stap = 0;

    while (klaar == 0) {
        handle_mouse();
        KEYISPRESSED(0x44);
        if (KEYISPRESSED(0x23)) {
            if (geluid)
                stop_track_fx(0);
            while (KEYISPRESSED(0x23))
                ;
            n = nmbgetallen;
            nmbgetallen = 4;
            handlebuttondown(17, 564, 3);
            SET_MOUSE_OFF();
            playmodule4help();
            nmbgetallen = n;
            handlebuttonup(17, 564, 3);
            showtitel();
            restorebackground(8, 168, 204, 467);
            m4drawgamebuttons();
            showgetallen24spel();
            xvga_do_screen_update();
            SET_MOUSE_ON();
        }
        for (i = 0; i < nmbgetallen; i++) {
            if (KEYISPRESSED(i + 2) && selectm4getallen[i] != -1) {
                if (selectedoperator == -1 && pos == 0) {
                    if (geluid)
                        stop_track_fx(0);
                    if (geluid)
                        play_track(0, 0, 64);
                    selectedgetal[pos] = selectm4getallen[i];
                    m4getallen[i] = -1;
                    selectedpos[pos] = i;
                    pos++;
                    stap++;
                    updatescherm();
                } else if (selectedoperator != -1 && pos == 1) {
                    mag = 0;
                    switch (selectedoperator) {
                    case 0:
                        mag = 1;
                        break;
                    case 1:
                        if (selectm4getallen[i] != 0 && selectedgetal[0] % selectm4getallen[i] == 0)
                            mag = 1;
                        break;
                    case 2:
                        mag = 1;
                        break;
                    case 3:
                        if (selectedgetal[0] >= selectm4getallen[i])
                            mag = 1;
                        break;
                    }
                    if (mag) {
                        if (geluid)
                            stop_track_fx(0);
                        if (geluid)
                            play_track(0, 0, 64);
                        selectedgetal[pos] = selectm4getallen[i];
                        m4getallen[i] = -1;
                        selectedpos[pos] = i;
                        stap++;
                        updatescherm();
                        pos = 0;
                    } else if (geluid)
                        play_track(1, 2, 64);
                } else if (geluid)
                    play_track(1, 2, 64);
            }
            while (KEYISPRESSED(i + 2))
                ;
        }
        if (KEYISPRESSED(0x49) || KEYISPRESSED(0x2d)) {
            if (pos == 1) {
                if (geluid)
                    stop_track_fx(0);
                if (geluid)
                    play_track(0, 0, 64);
                handlebuttondown(25, 78, 368);
                selectedoperator = 0;
                stap = 2;
                updatescherm();
                handlebuttonup(25, 78, 368);
            } else if (geluid)
                play_track(1, 2, 64);
        }
        if (KEYISPRESSED(0x48)) {
            if (pos == 1) {
                if (geluid)
                    stop_track_fx(0);
                if (geluid)
                    play_track(0, 0, 64);
                handlebuttondown(27, 78, 425);
                selectedoperator = 1;
                stap = 2;
                updatescherm();
                handlebuttonup(27, 78, 425);
            } else if (geluid)
                play_track(1, 2, 64);
        }
        if (KEYISPRESSED(0x4e)) {
            if (pos == 1) {
                if (geluid)
                    stop_track_fx(0);
                if (geluid)
                    play_track(0, 0, 64);
                handlebuttondown(24, 8, 368);
                selectedoperator = 2;
                stap = 2;
                updatescherm();
                handlebuttonup(24, 8, 368);
            } else if (geluid)
                play_track(1, 2, 64);
        }
        if (KEYISPRESSED(0x4a)) {
            if (pos == 1) {
                if (geluid)
                    stop_track_fx(0);
                if (geluid)
                    play_track(0, 0, 64);
                handlebuttondown(26, 8, 425);
                selectedoperator = 3;
                stap = 2;
                updatescherm();
                handlebuttonup(26, 8, 425);
            } else if (geluid)
                play_track(1, 2, 64);
        }
        if (KEYISPRESSED(0x18)) {
            if (geluid)
                stop_track_fx(0);
            if (geluid)
                play_track(0, 7, 64);
            handlebuttondown(20, 503, 424);
            for (i = 0; i < 4; i++) {
                m4getallen[i] = oldm4getallen[i];
                m4sommen[i].used = 0;
            }
            selectedoperator = -1;
            selectedgetal[0] = -1;
            selectedgetal[1] = -1;
            pos = 0;
            stap = 0;
            updatescherm();
            handlebuttonup(20, 503, 424);
        }
        if (KEYISPRESSED(0x0e) || KEYISPRESSED(0x14)) {
            if (stap == 0 && geluid) {          /* sic: without sound there is no undo */
                if (undopos != 0) {
                    if (geluid)
                        stop_track_fx(0);
                    if (geluid)
                        play_track(0, 7, 64);
                    if (geluid)
                        stop_track_fx(1);
                    if (geluid)
                        play_track(1, 6, 64);
                    handlebuttondown(19, 503, 368);
                    sompos--;
                    undopos--;
                    m4sommen[sompos].used = 0;
                    m4getallen[undobuffer[undopos].pos0] = undobuffer[undopos].getal0;
                    m4getallen[undobuffer[undopos].pos1] = undobuffer[undopos].getal1;
                    updatescherm();
                } else {
                    if (geluid)
                        stop_track_fx(0);
                    play_track(0, 2, 64);
                }
            } else {
                if (geluid)
                    stop_track_fx(0);
                if (geluid)
                    play_track(0, 7, 64);
                handlebuttondown(19, 503, 368);
            }
            switch (stap) {
            case 1:
                if (geluid)
                    stop_track_fx(1);
                if (geluid)
                    play_track(1, 6, 64);
                stap--;
                pos = 0;
                m4getallen[selectedpos[0]] = selectedgetal[0];
                selectedgetal[0] = -1;
                updatescherm();
                break;
            case 2:
                if (geluid)
                    stop_track_fx(1);
                if (geluid)
                    play_track(1, 6, 64);
                stap--;
                selectedoperator = -1;
                updatescherm();
                break;
            case 3:
                if (geluid)
                    stop_track_fx(1);
                if (geluid)
                    play_track(1, 6, 64);
                stap--;
                pos = 1;
                m4getallen[selectedpos[1]] = selectedgetal[1];
                selectedgetal[1] = -1;
                updatescherm();
                break;
            }
            handlebuttonup(19, 503, 368);
        }
        if (KEYISPRESSED(0x1c) || KEYISPRESSED(0x0d)) {
            if (stap == 3) {
                handlebuttondown(16, m4buttonokxpos, m4buttonokypos);
                undobuffer[undopos].getal0 = selectedgetal[0];
                undobuffer[undopos].pos0 = selectedpos[0];
                undobuffer[undopos].getal1 = selectedgetal[1];
                undobuffer[undopos].pos1 = selectedpos[1];
                undopos++;
                switch (selectedoperator) {
                case 0:
                    if (geluid)
                        stop_track_fx(0);
                    if (geluid)
                        play_track(0, 7, 64);
                    sprintf(m4sommen[sompos].text, "%d x %d = %d", selectedgetal[0], selectedgetal[1],
                            selectedgetal[0] * selectedgetal[1]);
                    m4sommen[sompos].used = 1;
                    sompos++;
                    stap = 0;
                    pos = 0;
                    m4getallen[selectedpos[0]] = selectedgetal[0] * selectedgetal[1];
                    selectedoperator = -1;
                    selectedgetal[0] = -1;
                    selectedgetal[1] = -1;
                    updatescherm();
                    break;
                case 1:
                    if (geluid)
                        stop_track_fx(0);
                    if (geluid)
                        play_track(0, 7, 64);
                    sprintf(m4sommen[sompos].text, "%d : %d = %d", selectedgetal[0], selectedgetal[1],
                            selectedgetal[0] / selectedgetal[1]);
                    m4sommen[sompos].used = 1;
                    sompos++;
                    stap = 0;
                    pos = 0;
                    m4getallen[selectedpos[0]] = selectedgetal[0] / selectedgetal[1];
                    selectedoperator = -1;
                    selectedgetal[0] = -1;
                    selectedgetal[1] = -1;
                    updatescherm();
                    break;
                case 2:
                    if (geluid)
                        stop_track_fx(0);
                    if (geluid)
                        play_track(0, 7, 64);
                    sprintf(m4sommen[sompos].text, "%d + %d = %d", selectedgetal[0], selectedgetal[1],
                            selectedgetal[0] + selectedgetal[1]);
                    m4sommen[sompos].used = 1;
                    sompos++;
                    stap = 0;
                    pos = 0;
                    m4getallen[selectedpos[0]] = selectedgetal[0] + selectedgetal[1];
                    selectedoperator = -1;
                    selectedgetal[0] = -1;
                    selectedgetal[1] = -1;
                    updatescherm();
                    break;
                case 3:
                    if (geluid)
                        stop_track_fx(0);
                    if (geluid)
                        play_track(0, 7, 64);
                    sprintf(m4sommen[sompos].text, "%d - %d = %d", selectedgetal[0], selectedgetal[1],
                            selectedgetal[0] - selectedgetal[1]);
                    m4sommen[sompos].used = 1;
                    sompos++;
                    stap = 0;
                    pos = 0;
                    m4getallen[selectedpos[0]] = abs(selectedgetal[0] - selectedgetal[1]);
                    selectedoperator = -1;
                    selectedgetal[0] = -1;
                    selectedgetal[1] = -1;
                    updatescherm();
                    break;
                }
                if (getallenleft == 1) {
                    SET_MOUSE_OFF();
                    if (m4getallen[selectedpos[0]] == m4antwoord)
                        goedantwoord();
                    else
                        foutantwoord();
                    SET_MOUSE_ON();
                    klaar = 1;
                }
                handlebuttonup(16, m4buttonokxpos, m4buttonokypos);
            } else if (geluid)
                play_track(0, 2, 64);
        }
        if (KEYISPRESSED(0x1f))
            klaar = 2;
    }
    return klaar;
}

/* 0x171ea: makes 8 from 2, 2, 2 and 2 */
void playmodule4help(void)
{
    restorebackground(8, 168, 204, 467);
    m4drawgamebuttons();
    xvga_do_screen_update();
    if (playsample(26, 1)) return;
    if (playsample(27, 1)) return;
    if (playsample(28, 1)) return;
    if (playsample(29, 1)) return;
    m4drawgamebuttons();
    HELP_ANTWOORD("8");
    HELP_GETAL(169, "2");
    HELP_GETAL(217, "2");
    HELP_GETAL(265, "2");
    HELP_GETAL(313, "2");
    xvga_do_screen_update();
    if (playsample(30, 1)) return;
    if (playsample(31, 1)) return;
    if (playsample(32, 1)) return;
    teken_frame(21, 0, 8, 168);
    HELP_SOM("2");
    xvga_do_screen_update();
    if (playsample(33, 1)) return;
    handlebuttondown(24, 8, 368);
    teken_frame(23, 0, 224, 168);
    HELP_SOM("2 +");
    handlebuttonup(24, 8, 368);
    xvga_do_screen_update();
    if (playsample(34, 1)) return;
    teken_frame(21, 3, 8, 312);
    teken_frame(23, 0, 224, 168);
    HELP_SOM("2 + 2");
    xvga_do_screen_update();
    if (playsample(35, 1)) return;
    handlebuttondown(16, m4buttonokxpos, m4buttonokypos);
    if (playsample(36, 1)) return;
    teken_frame(23, 0, 224, 168);
    HELP_GETAL(169, "4");
    handlebuttonup(16, m4buttonokxpos, m4buttonokypos);
    if (playsample(37, 1)) return;
    if (playsample(38, 1)) return;
    teken_frame(21, 1, 8, 216);
    HELP_SOM("2");
    xvga_do_screen_update();
    if (playsample(39, 1)) return;
    handlebuttondown(24, 8, 368);
    teken_frame(23, 0, 224, 168);
    HELP_SOM("2 +");
    handlebuttonup(24, 8, 368);
    xvga_do_screen_update();
    if (playsample(40, 1)) return;
    teken_frame(21, 2, 8, 264);
    teken_frame(23, 0, 224, 168);
    HELP_SOM("2 + 2");
    xvga_do_screen_update();
    if (playsample(41, 1)) return;
    handlebuttondown(16, m4buttonokxpos, m4buttonokypos);
    if (playsample(42, 1)) return;
    handlebuttonup(16, m4buttonokxpos, m4buttonokypos);
    teken_frame(23, 0, 224, 168);
    HELP_GETAL(217, "4");
    if (playsample(43, 1)) return;
    if (playsample(44, 1)) return;
    if (playsample(45, 1)) return;
    teken_frame(21, 0, 8, 168);
    HELP_SOM("4");
    xvga_do_screen_update();
    if (playsample(46, 1)) return;
    handlebuttondown(24, 8, 368);
    teken_frame(23, 0, 224, 168);
    HELP_SOM("4 +");
    handlebuttonup(24, 8, 368);
    xvga_do_screen_update();
    if (playsample(47, 1)) return;
    teken_frame(21, 1, 8, 216);
    teken_frame(23, 0, 224, 168);
    HELP_SOM("4 + 4");
    xvga_do_screen_update();
    if (playsample(48, 1)) return;
    handlebuttondown(16, m4buttonokxpos, m4buttonokypos);
    if (playsample(49, 1)) return;
    handlebuttonup(16, m4buttonokxpos, m4buttonokypos);
    teken_frame(23, 0, 224, 168);
    HELP_SOM("8");
    xvga_do_screen_update();
    WAITMILLISEC(2000);
    m4drawgamebuttons();
}

/* 0x17b95 */
void handlemodule4(int n)
{
    int i;
    int klaar = 0;

    for (i = 0; i < nmbgetallen; i++) {
        oldm4getallen[i] = m4getallen[i];
        m4sommen[i].used = 0;
    }
    selectedoperator = -1;
    selectedgetal[0] = -1;
    selectedgetal[1] = -1;
    selectedgetal[2] = -1;
    selectedgetal[3] = -1;
    SET_MOUSE_OFF();
    bepaalprijs();
    showsommenleft(n);
    updatescherm();
    switch (currentspeltype) {
    case 0:
        klaar = handle24spel();
        break;
    case 1:
        klaar = handleinvulspel();
        break;
    }
    if (klaar == 2)
        DO_USER_EXIT(42);
}

/* 0x17c57: eight sums with an answer up to 50 */
void genereermodule4som(void)
{
    int groep = currentgroep;
    int i, j, k, n, t;

    if (groep == 3)
        groep = 4;
    m4goed = 0;
    for (i = 8; i; i--) {
        k = rand() % 4;
        sompos = 0;
        undopos = 0;
        m4antwoord = 60;
        while (m4antwoord > 50) {
            getalnr = 0;
            oldgetal = 0;
            opnr = 0;
            for (j = 0; j < nmbgetallen - 1; j++) {
                switch (m4operators[k * 3 + groep * 12 + j]) {
                case 0:
                    genereermaalsomm4(groep);
                    break;
                case 1:
                    genereerdeelsomm4(groep);
                    break;
                case 2:
                    genereeroptelsomm4(groep);
                    break;
                case 3:
                    genereerminussomm4(groep);
                    break;
                }
            }
            m4antwoord = oldgetal;
        }
        if (nmbgetallen == 4) {
            n = rand() % 4;
            for (j = 0; j < n; j++) {
                t = m4getallen[0];
                m4getallen[0] = m4getallen[1];
                m4getallen[1] = m4getallen[2];
                m4getallen[2] = m4getallen[3];
                m4getallen[3] = t;
            }
        }
        if (nmbgetallen == 3) {
            n = rand() % 3;
            for (j = 0; j < n; j++) {
                t = m4getallen[0];
                m4getallen[0] = m4getallen[1];
                m4getallen[1] = m4getallen[2];
                m4getallen[2] = t;
            }
            m4getallen[3] = -1;
        }
        debugmsg(" = %d\n", oldgetal);
        handlemodule4(i);
    }
    save_somdata(overdracht.names[0], currentmodule - 1, 8, m4goed);
}

/* 0x17e18 */
void initmodule4(void)
{
    load_pcx_file("mod_124.pcx", 15);
    currentmodule = 4;
    xvga_store_screen();
    if (currentgroep == 4 || currentgroep == 5)
        nmbgetallen = 3;
    else
        nmbgetallen = 4;
    if (currentgroep == 4 || currentgroep == 5 || currentgroep == 3) {
        m4buttonokxpos = 78;
        m4buttonokypos = 368;
    } else {
        m4buttonokxpos = 152;
        m4buttonokypos = 368;
    }
    drawmainbuttons();
    m4drawgamebuttons();
    restorecenter_teken_frame(13, 0, 51, 83);
    handlestatus();
    showsommenleft(8);
    xvga_do_screen_update();
    SET_MOUSE_OFF();
    playintrosamples();
    SET_MOUSE_ON();
    setboxcolor(0xa2);
    setcursorcolor(0xa9);
    m4_buttons[10].x1 = m4buttonokxpos;
    m4_buttons[10].y1 = m4buttonokypos;
    m4_buttons[10].x2 = m4buttonokxpos + 62;
    m4_buttons[10].y2 = m4buttonokypos + 106;
    if (currentgroep == 3 || currentgroep == 4 || currentgroep == 5) {
        m4_buttons[11].x1 = 0;
        m4_buttons[11].y1 = 0;
        m4_buttons[11].x2 = 0;
        m4_buttons[11].y2 = 0;
    }
    ACTIVATE_BUTTONS(m4_buttons);
}
