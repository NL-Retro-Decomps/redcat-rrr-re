/* rrrmenu.h: RRRMENU.EXE, the menu between the races. It has no debug info: the names are REKEN.EXE's and
   RRR.EXE's for the same code, and ours where neither has it. Types and field names are ours. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <dos.h>
#include <direct.h>

/* RRRIO.INF, shared with RRR.EXE and REKEN.EXE (reverse-engineering/file-formats.md) */
struct overdracht {
    int  version;               /* 0x00: 3 */
    int  damage;                /* 0x04 */
    int  unused08;
    int  boosts;                /* 0x0c */
    int  unused10;
    int  rockets;               /* 0x14 */
    int  unused18, unused1c;     /* 0x18: RRR.EXE only carries them through a race */
    int  fuel;                  /* 0x20 */
    int  stage;                 /* 0x24: map column */
    int  groep;                 /* 0x28: 3..8 */
    int  world;                 /* 0x2c: 0..5 */
    int  sound;                 /* 0x30 */
    int  joystick;              /* 0x34 */
    int  joy[6];                /* 0x38 */
    int  keys[6];               /* 0x50 */
    char names[4][100];         /* 0x68 */
    int  race_done;             /* 0x1f8 */
    int  start_order[3];        /* 0x1fc */
    int  waypoints[3];          /* 0x208: how many each racer had reached */
    int  points[3];             /* 0x214 */
    int  joy_rocket, joy_boost; /* 0x220: joystick buttons (bit masks) */
};

/* one step of an animation: its sprite mode (src/lib/rcobj.c) and its image in xvga_mem_images */
struct step {
    short mode;
    short frame;
};

/* an entry of an animation list: ends at n = -1 */
struct anim {
    short n;                    /* number of steps */
    short used;                 /* 1 in every entry */
    struct step *steps;         /* +4 */
};

/* an image of xvga_mem_images, 12 bytes */
struct frame {
    unsigned char *img;
    short w, h;                 /* +4, +6 */
    short cx, cy;               /* +8, +0xa: its centre */
};

/* a button of a screen (button_s of src/lib/rcbutton.c), 22 bytes; a list ends at used = 0 */
struct button {
    int   used;
    short type;                 /* +4: 5 = an area only */
    short key;                  /* +6: scancode of the key that does the same */
    short anim;                 /* +8 */
    short x1, y1, x2, y2;       /* +0xa */
    void *bits;                 /* +0x12 */
};

/* the head of an ascii set (src/lib/rcascii.c) */
struct ascii_set {
    char  name[20];
    char *img[256];             /* +0x14 */
    short fg, bk;               /* +0x414 */
    short xsize, ysize;         /* +0x418 */
    char  unused41c;
    char  used[256];            /* +0x41d */
};

/* main.c */
extern int  first_run;                  /* 0x44700: /1 */
extern int  music_on;                   /* 0x44704: not /NOMUSIC */
extern char set1[], set2[];             /* 0x44708, 0x44c25: ascii sets */
extern int  new_overdracht;             /* 0x45142: there was no RRRIO.INF */
extern int  menu_track;                 /* 0x45190 */
extern int  music_track;                /* 0x45194 */
extern int  sound_install_ok;           /* 0x45198 */
extern int  joystick1_ok, joystick2_ok;  /* 0x5246c, 0x52470 */
extern char buffer2[], buffer1[];       /* 0x52290, 0x523b0 */
int  check_track(int track);
int  play_track(int track, int sample, int vol);
int  sound_ok(void);

/* menu.c */
extern int  menu_geluid;                /* 0x45556 */
void font_bk_black(void);
void font_bk_clear(void);
void set_text_colour(int n);
int  menu_sound(int sample, int wait);
void world_reset(void);
void menu_init(int start);
void play_anim(int x, int y, int anim, int dir, int n);
int  bediening_screen(void);
void einde_film(void);
int  menu_loop(void);

/* menuanim.c */
int  init_anims(void);
int  use_menu_cfg_anims(void);
int  use_menu_cfg_demi_anims(void);

/* infio.c */
extern struct overdracht overdracht;    /* 0x5263c */
extern char *somnaam[5];                /* 0x45888: the kinds of sums */
extern char *racenames[6];              /* 0x4589c */
void save_overdracht(void);
int  load_overdracht(void);
int  get_next_module(void);
int  peek_next_module(int world, int groep);
int  get_current_track(void);
int  last_track(void);
int  first_track(void);

/* somdata.c */
int  load_somdata(char *user);
void save_somdata(char *user, int module, int total, int good);
int  somdata_total_perc(int module, int n);
int  somdata_perc(int module);
int  get_first_perc(int module);
int  get_next_perc(void);
int  module_count(int module);

/* rapport.c */
void rapport_screen(void);

/* naam.c */
extern char player_name[];              /* 0x528f4 */
int  name_type(void);
int  name_list(void);

/* hiscore.c */
struct high {                           /* 38 bytes: one RRRHIGH.DAT entry */
    char name[30];
    int  score;                         /* +0x1e */
    int  world;                         /* +0x22 */
};
extern struct high high[10];
void high_score(char *name, int score);
int  high_load(void);

/* the form library (fm2.c, cl2.c): a field of a form or a choice list, 30 bytes; a list ends at text = NULL */
struct fm_field {
    char *prompt;
    char *text;                         /* +4 */
    void *arg;
    short anim, step;                   /* +0xc */
    unsigned short type;                /* +0x10 */
    short w, h;                         /* +0x12 */
    short x, y;                         /* +0x16: in characters */
    short x2, y2;
};
struct cl {
    char *title;
    struct fm_field *fields;            /* +4 */
    struct button *buttons;
    void *wn;                           /* +0xc: wn_t */
    short choice;                       /* +0x10 */
};
void *alloc_fm(char *title, struct fm_field *f, struct button *buttons);
short handle_fm(void *fm);
struct cl *alloc_cl(char *title, struct fm_field *f, struct button *buttons);
short handle_cl(struct cl *cl);
void __pascal SET_FM_COLORS(int prompt, int prompt_active, int prompt_text, int field, int field_active, int field_text, int form_text);

/* Davilex's libraries (src/lib/) */
extern int max_tracks;                  /* dma6.c */
extern int debug_file_ok;               /* rctools.c */
short check_arg_strs(char *s, short argc, char **argv);
void fatal_exit(char *fmt, ...);
void debugmsg(char *fmt, ...);
void __pascal DO_USER_EXIT(int code);
void RESET_ANIM_BASE(void);
#pragma aux RESET_ANIM_BASE "*" modify [eax ebx ecx edx];
void __pascal ADD_ARRAY_TO_ANIM_BASE(struct anim *anims, int *list);
void __pascal ADD_DEMI_ARRAY_TO_ANIM_BASE(struct anim *anims, int *list);
extern int anim_base[];
extern struct anim *xvga_anims;
extern struct frame *xvga_mem_images;
extern short max_mem_image_ptr;
extern unsigned char *xvga_screen;
extern unsigned char *xvga_screen;
extern short scr_x_size;
extern short scr_y_size;
extern int xvga_my, xvga_mx;
extern int mouse_on;
void __pascal SET_MOUSE_ON(void);
void __pascal SET_MOUSE_OFF(void);
void buffer_blt_char(unsigned char *dst, unsigned char *img, int x, int y, int w, int h);
short init_animations(struct anim *anims);
short init_mem_images(char *name, short load);
short use_mem_images(char *img, char *ind, int *list);
short disable_mem_images(int *list);
int  stop_track_fx(int track);
int  __pascal KEYISPRESSED(int key);
short handle_mouse(void);
void __pascal WAITMILLISEC(int ms);
int  pixel_printf(short x, short y, char *fmt, ...);
int  buffer_printf(unsigned char *buf, int w, int h, int x, int y, char *fmt, ...);
void xvga_do_screen_update(void);
void __pascal ACTIVATE_BUTTONS(struct button *b);
struct ascii_set *get_current_ascii_set(void);
short get_ascii_fg_color(void);
short get_ascii_bk_color(void);
int  track_busyp(int track);
int  play_sound_fx(int track, int sample, unsigned char vol);
int  set_dsp_vars(short port, short irq, short dma);
void set_play_mode(unsigned mode);
int  mixer_voice_volume(unsigned char vol);
int  mixer_master_volume(unsigned char vol);
int  mixer_midi_volume(unsigned char vol);
int  mixer_cd_volume(unsigned char vol);
int  fast_snd_init(int nbuffs, int n, int *ids, char **names, int sample);
void __pascal SET_MOUSE_ANIM(int n);
void locate_cd_rom(char *dir, char *name);
char *file_path(char *buf, char *name);
int  init_fileio(char *ind, char *img);
int  init_snd_fileio(char *ind, char *img);
void set_fg_driver(int n);
void set_fg_mouse(int on);
void set_fg_video_mode(int mode);
void __pascal INIT_XVGA_LIB(int w, int h);
void xvga_clear_screen(int color);
void xvga_store_screen(void);
int  load_pcx_file(char *name, int flags);
short load_ascii_set(void *set);
void __pascal SET_CURRENT_ASCII_SET(void *set);
void __pascal SET_ASCII_FG_COLOR(short c);
void __pascal SET_ASCII_BK_COLOR(short c);
void __pascal SET_ASCII_COLOR(short from, short to);
void __pascal TOGGLE_MSG_COLORS(int on);
extern int view_tiles_w, view_tiles_h;  /* 0x45bf0, 0x45bf4 (LIKELY: src/rrr.h's) */
void set_mixer_frequency(int f);
void init_smack(void);
int  __cdecl fg_initjoy(int n);
int  __cdecl fg_button(int n);
int  __cdecl fg_getxjoy(int n);
int  __cdecl fg_getyjoy(int n);
void __cdecl fg_setcolor(int c);
void __cdecl fg_move(int x, int y);
void __cdecl fg_draw(int x, int y);
void xvga_get_mouse_pos(int *x, int *y);
void buffer_play_smack(void *buf, char *name, int flags);
void blt_char(void *dst, void *img, int x, int y, int w, int h);
