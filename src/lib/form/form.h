/* form.h (our name): what the modules of Davilex's form library share: fm2.c (forms), cl2.c (choice lists) and
   stredit.c (typing in a field). Of the games on the disc only RRRMENU.EXE has it; RKLEUR.EXE's debug info gives the
   names of the functions and variables. Types and field names are ours. */

typedef struct {
    int    used;                /* 0 ends the list */
    short  type;
    short  key;                 /* +6: scancode */
    short  anim;
    short  y1, x1, y2, x2;      /* +0xa, named as in rcbutton.c */
    void  *bits;
} button_s;                     /* 0x16, rcbutton.c */

typedef struct {
    short x, y, h, w;           /* in characters */
    short sort;                 /* +8 */
    short unused0a, unused0c;
} wn_t;                         /* 0xe; rcascii.c uses the first five */

struct fm_s;

typedef struct {
    char          *prompt;      /* text before the field, or NULL */
    char          *text;        /* +4: what is typed; NULL ends the list */
    void          *arg;         /* +8: type 2, 3: a choice list; type 9: the number (float) */
    short          anim;        /* +0xc: types 1, 3, 6: the picture */
    short          step;        /* +0xe */
    unsigned short type;        /* +0x10: 0 text, 1 toggle, 2 text from a list, 3 picture from a list, 6-8 no input, 9 number */
    short          w, h;        /* +0x12 */
    short          x, y;        /* +0x16; -1 = in the middle */
    short          x2, y2;      /* +0x1a */
} field_s;                      /* 0x1e */

typedef struct fm_s {
    char     *title;
    field_s  *fields;           /* +4 */
    button_s *buttons;          /* +8 */
    wn_t     *wn;               /* +0xc */
    short     cur;              /* +0x10 */
    short     n;                /* +0x12 */
} fm_s;                         /* 0x14, also of a choice list */

typedef struct { short mode, frame; } step_s;
typedef struct { short n, used; step_s *steps; } anim_s;
typedef struct { char *img; short w, h, cx, cy; } image_s;

extern anim_s  *xvga_anims;
extern image_s *xvga_mem_images;
extern char    *xvga_screen;
extern short    scr_x_size, scr_y_size;
extern int      xvga_ascii_xsize, xvga_ascii_ysize;
extern int      current_screen_width, current_screen_height;    /* in characters */
extern int      mouse_keys[256], keys[256];                     /* int9v2.c */
extern int      mouse_on;
extern char    *ascii_set[256];                                 /* rcascii.c */

extern fm_s    *active_fm;                                      /* fm2.c */
extern fm_s    *active_cl;
extern int      field_editp;
extern int      screen_fm_toggle;

void fatal_exit(char *fmt, ...);
void debugmsg(char *fmt, ...);
int  scr_printf(short x, short y, char *fmt, ...);
void blt_char(char *dst, char *img, int x, int y, int xs, int ys);
void __pascal SET_ASCII_FG_COLOR(short c);
void __pascal SET_ASCII_BK_COLOR(short c);
void __pascal G_CLEAR_SLOT(short x1, short y1, short x2, short y2);
void __pascal G_CLEAR_STONE_SLOT(short x1, short y1, short x2, short y2);
void __pascal WN_SET(wn_t *w, short x, short y);
void __pascal WN_UNSET(wn_t *w);
short calc_nr_of_lines(short indent, short width, char *text);
short print_centered_wrapped(short left, short y, short right, char *text);
short init_mem_button(button_s *b);
void __pascal ACTIVATE_BUTTONS(button_s *b);
int  show_active_buttons(void);
#ifdef STREDIT
int  handle_mouse(void);                /* stredit.c keeps the whole register: no prototype in the original (LIKELY) */
#else
short handle_mouse(void);
#endif
void __pascal SET_MOUSE_ON(void);
void __pascal SET_MOUSE_OFF(void);
void __pascal TMP_SET_MOUSE_ON(void);
void __pascal TMP_SET_MOUSE_OFF(void);
void __pascal EMPTY_KEY_BUFFER(void);
void __pascal USE_KEYBUFFER(int flag);
int  __pascal KEYISPRESSED(int key);
void __pascal WAITMILLISEC(int ms);

/* fm2.c */
int  strlen2(char *s);
int  ignore_fieldp(field_s *f);
int  image_fieldp(field_s *f);
void __pascal SET_FIELD_PROMPT(field_s *f);
void __pascal SET_FIELD_VAR(field_s *f, int active);
void __pascal SET_FIELD_IMAGE(field_s *f, int active);
void __pascal SET_FIELD_CL(field_s *f);
void __pascal SET_ACTIVE_FIELD_CL(field_s *f);
int  handle_fm_slots(short x, short y);
short handle_fm(fm_s *fm);

/* cl2.c */
int  cl_goto_field(fm_s *cl, int d);
int  cl_first_field(fm_s *cl);
int  cl_last_field(fm_s *cl);
fm_s *alloc_cl(char *title, field_s *fields, button_s *buttons);
short handle_cl(fm_s *cl);

/* stredit.c */
int  init_fm_slots(void);
int  display_string(int x, int y, int x2, int y2, char *s);
#ifndef STREDIT
int  scr_input2(int x, int y, int w, int h, char *s);
#endif
int  num_input2(int x, int y, int w, int h, char *s, float *number);
