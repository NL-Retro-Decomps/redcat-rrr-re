/* reken.h: REKEN.EXE, the arithmetic part (C:\WORK\REKENM\PROG). Function and global names are the
   original's own, from the debug info at the end of REKEN.EXE; types and field names are ours. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <dos.h>
#include <direct.h>

/* RRRIO.INF, shared with RRR.EXE (struct rrrio in src/rrr.h; reverse-engineering/file-formats.md) */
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

/* an entry field of the exercise screens, 40 bytes */
struct field {
    int  type;                  /* +0: addtoform sets 1 */
    int  x, y;                  /* +4: -1 = free */
    int  maxlen;                /* +0xc: digits */
    char text[20];              /* +0x10: what has been typed */
    int *result;                /* +0x24: gets the number; -1 = stop, -2 = help */
};

/* a button of a screen (button_s of src/lib/rcbutton.c), 22 bytes; a list ends at used = 0 */
#ifndef button_id               /* port/orig makes it as wide as a pointer: rcbutton.c also keeps a name in it */
#define button_id int
#endif
struct button {
    button_id used;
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
int  check_track(int track);
int  play_track(int track, int sample, int vol);
int  sound_ok(void);

extern char set1[], set2[], set3[];     /* 0x43dac, 0x442c9, 0x447e6: ascii sets */

/* infio.c */
extern struct overdracht overdracht;    /* 0x534f4 */
void save_overdracht(void);
int  load_overdracht(void);
int  get_next_module(void);
int  peek_next_module(int world, int groep);
int  get_current_track(void);
int  last_track(void);
int  first_track(void);

/* gfx.c */
void teken_frame(int anim, int step, int x, int y);
void restorebackground(int x, int y, int w, int h);
void restore_teken_frame(int anim, int step, int x, int y);
void restorecenter_teken_frame(int anim, int step, int x, int y);
void wis_frame(int anim, int step, int x, int y);

/* module1.c .. module4.c */
void initmodule1(void);
void genereermodule1som(void);
void initmodule2(void);
void genereermodule2som(void);
void initmodule3(void);
void genereermodule3som(void);
void initmodule4(void);
void genereermodule4som(void);

/* logic.c, 0x18c17-0x19cb5 */
void handlestatus(void);
int  centerxstring(char *s, int w);
int  centerystring(int h);
int  playsample(int sample, int wait);
void bepaalprijs(void);
void goedantwoord(void);
void foutantwoord(void);
void showsommenleft(int n);
void drawmainbuttons(void);
void showtitel(void);
void playintrosamples(void);

/* invoer.c */
void setboxcolor(unsigned char c);
void setcursorcolor(unsigned char c);
void addtoform(int x, int y, char *s, int *result);
void clearform(void);
void handleform(void);

/* menuanim.c */
int  init_anims(void);
int  use_menu_cfg_anims(void);
int  use_menu_cfg_demi_anims(void);

/* logic.c */
extern unsigned char currentgroep;      /* 0x46c84 */
extern unsigned char currentmodule;     /* 0x46c85 */
extern unsigned char geluid;            /* 0x46c87: sound on */
void handlebuttondown(int anim, int x, int y);
void handlebuttonup(int anim, int x, int y);
void loadstatus(void);
void savestatus(void);

/* somdata.c */
int  load_somdata(char *user);
void save_somdata(char *user, int module, int total, int good);
int  somdata_total_perc(int module, int n);
int  somdata_perc(int module);
int  get_first_perc(int module);
int  get_next_perc(void);
int  module_count(void);

/* Davilex's libraries (src/lib/) */
extern int max_tracks;                  /* 0x46e2b, dma6.c */
extern int debug_file_ok;               /* 0x46f00, rctools.c */
short check_arg_strs(char *s, short argc, char **argv);
void fatal_exit(char *fmt, ...);
void debugmsg(char *fmt, ...);
void __pascal DO_USER_EXIT(int code);
void RESET_ANIM_BASE(void);
#pragma aux RESET_ANIM_BASE "*" modify [eax ebx ecx edx];
void __pascal ADD_ARRAY_TO_ANIM_BASE(struct anim *anims, int *list);
void __pascal ADD_DEMI_ARRAY_TO_ANIM_BASE(struct anim *anims, int *list);
extern int anim_base[];                 /* 0x5c814, stdlib.c */
extern struct anim *xvga_anims;         /* 0x674d4, rcobj.c */
extern struct frame *xvga_mem_images;   /* 0x46fdc, rcimgret.c */
extern short max_mem_image_ptr;         /* 0x46fe0 */
extern unsigned char *xvga_screen;      /* 0x66c38, rctools.c */
extern unsigned char *xvga_buffer_screen;   /* 0x66c2c */
extern short scr_x_size;                /* 0x66c46 */
extern short scr_y_size;                /* 0x66c4a */
extern int xvga_my, xvga_mx;            /* 0x66c7c, 0x66c80: the mouse */
extern int mouse_on;                    /* 0x66c84, mouse.c */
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
