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
    int  f08;
    int  boosts;                /* 0x0c */
    int  f10;
    int  rockets;               /* 0x14 */
    int  f18, f1c;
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
    int  f208[3];
    int  points[3];             /* 0x214 */
    int  f220, f224;
};

/* main.c */
extern char buffer1[144], buffer2[144];
int  check_track(int track);
int  play_track(int track, int sample, int vol);
int  sound_ok(void);

/* infio.c */
extern struct overdracht overdracht;    /* 0x534f4 */
void save_overdracht(void);
int  load_overdracht(void);
int  get_next_module(void);
int  peek_next_module(int world, int groep);
int  get_current_track(void);
int  last_track(void);
int  first_track(void);

/* module1.c .. module4.c */
void initmodule1(void);
void genereermodule1som(void);
void initmodule2(void);
void genereermodule2som(void);
void initmodule3(void);
void genereermodule3som(void);
void initmodule4(void);
void genereermodule4som(void);

/* menuanim.c */
int  init_anims(void);
int  use_menu_cfg_anims(void);

/* logic.c */
extern unsigned char currentgroep;      /* 0x46c84 */
extern unsigned char currentmodule;     /* 0x46c85 */
void loadstatus(void);
void savestatus(void);

/* Davilex's libraries (src/lib/) */
extern int max_tracks;                  /* 0x46e2b, dma6.c */
extern int debug_file_ok;               /* 0x46f00, rctools.c */
short check_arg_strs(char *s, short argc, char **argv);
void fatal_exit(char *fmt, ...);
void debugmsg(char *fmt, ...);
void __pascal DO_USER_EXIT(int code);
void RESET_ANIM_BASE(void);
#pragma aux RESET_ANIM_BASE modify [eax ebx ecx edx];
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
int  locate_cd_rom(int drive, char *name);
char *file_path(char *buf, char *name);
void init_fileio(char *ind, char *img);
void init_snd_fileio(char *ind, char *img);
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
