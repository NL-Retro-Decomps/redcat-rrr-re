/* intro.h: INTRO.EXE, the film before the menu. INTRO.EXE has no debug info: the names of its own
   functions are RRR.EXE's and REKEN.EXE's for the same code, and ours where neither has it. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Davilex's libraries (src/lib/) */
extern int max_tracks;                  /* 0x43717, dma6.c */
extern int debug_file_ok;               /* 0x437ec, rctools.c */
extern char *xvga_screen;               /* 0x5a3d4, rctools.c */
extern short scr_x_size;                /* 0x5a3de */
extern short scr_y_size;                /* 0x5a3e2 */
short check_arg_strs(char *s, short argc, char **argv);
void fatal_exit(char *fmt, ...);
void debugmsg(char *fmt, ...);
void __pascal DO_USER_EXIT(int code);
int  track_busyp(int track);
int  stop_track_fx(int track);
int  play_sound_fx(int track, int sample, unsigned char vol);
int  set_dsp_vars(short port, short irq, short dma);
void set_play_mode(unsigned mode);
void set_mixer_frequency(int f);
void set_snd_interval(int n);
int  fast_snd_init(int nbuffs, int n, int *ids, char **names, int sample);
int  locate_cd_rom(int drive, char *name);
char *file_path(char *buf, char *name);
int  init_fileio(char *ind, char *img);
int  init_snd_fileio(char *ind, char *img);
void set_fg_video_mode(int mode);
void __pascal INIT_XVGA_LIB(int w, int h);
void xvga_clear_screen(int color);
void xvga_do_screen_update(void);
void init_smack(void);
void buffer_play_smack_sound_xy(char *buf, unsigned left, unsigned top, unsigned pitch, unsigned height, char *name,
                                int flags, int track, int sample);
void __pascal EMPTY_KEY_BUFFER(void);
int  __pascal KEYISPRESSED(int key);
void allow_vbuffer(int allowed);
