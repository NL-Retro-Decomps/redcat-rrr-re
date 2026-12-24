/*
 * RRR.EXE's own C: the types, globals and prototypes every module of src/ shares.
 *
 * The library's names are the originals (debug info of Davilex's other titles); main.c's sound half uses
 * the names REKEN.EXE has for the same functions and tables. The other names, the types and the struct
 * layouts are this project's. Evidence:
 * reverse-engineering/analysis/rrr_names.txt; older names: renames.txt there.
 */
#ifndef RRR_H
#define RRR_H

#include <stdio.h>
#include <math.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include <dos.h>

/* ---- types ---------------------------------------------------------------------------------- */

/* RRRIO.INF: RRR's globals 0x75178..0x753a0, dumped to and read from disk as one block
   (reverse-engineering/file-formats.md "RRRIO.INF") */
struct rrrio {
    int  version;               /* 0x00: 3; anything else and load_overdracht writes the defaults */
    int  damage;                /* 0x04: 100 */
    int  unused08;                   /* 0x08: not set by the defaults */
    int  boosts;                /* 0x0c: 5 */
    int  unused10;
    int  rockets;               /* 0x14: 10 */
    int  unused18, unused1c;     /* 0x18: RRR.EXE only carries them through a race */
    int  fuel;                  /* 0x20: 75 */
    int  stage;                 /* 0x24: map column */
    int  groep;                 /* 0x28: 3..8 */
    int  world;                 /* 0x2c: 0..5, the row of the map table */
    int  sound;                 /* 0x30: bit 0 effects, bit 1 music */
    int  joystick;              /* 0x34 */
    int  joy[6];                /* 0x38: -1 */
    int  keys[6];               /* 0x50: Enter, right Shift, left, right, up, down */
    char names[4][100];         /* 0x68: the pupil's name first */
    int  race_done;             /* 0x1f8 */
    int  start_order[3];        /* 0x1fc: 0, 2, 4 */
    int  waypoints[3];          /* 0x208: how many each racer had reached */
    int  points[3];             /* 0x214 */
    int  joy_rocket, joy_boost; /* 0x220: joystick buttons (bit masks) */
};

/* an object slot, 16 bytes, 306 of them at [objects] (research/discoveries.md, DO_OBJECT_ANIM_CYCLE) */
struct object {
    short period;               /* +0: tick period, -1 = free */
    short sprite;               /* +2: sprite slot */
    short x, y;                 /* +4, +6 */
    short anim;                 /* +8 */
    short frame;                /* +10 */
    int (*callback)(int);       /* +12: called with its own number */
};

/* a sprite slot, 16 bytes, at [sprites] */
struct sprite {
    short x;
    short y;
    unsigned char *img;         /* +4 */
    short mode;                 /* +8: 1, 2 opaque; 4, 5, 6 translucent */
    short w;                    /* +0xa */
    short h;                    /* +0xc */
    short unused0e;
};

/* the 40-byte movement record per object at 0x6cbf0 (16.16 fixed point) */
struct body {
    int x, y, z;                /* +0x00 */
    int vx, vy, vz;             /* +0x0c */
    int speed;                  /* +0x18 */
    int order_bias;             /* +0x1c: taken off the draw-order key (order.c) */
    int stats;                  /* +0x20 */
    int timer;                  /* +0x24: ticks left: fuse, lifetime or cooldown */
};

/* an ascii set (src/lib/rcascii.c, which has it as ascii_set_hdr) */
struct ascii_set {
    char  name[20];
    char *img[256];             /* +0x14 */
    short fg, bk;               /* +0x414 */
    short xsize, ysize;         /* +0x418 */
    char  unused41c;
    char  used[256];            /* +0x41d */
};

/* ---- functions not rebuilt yet --------------------------------------------------------------- */

void hide_object(int n);
void fatal_exit(char *fmt, ...);
void debugmsg(char *fmt, ...);
short check_arg_strs(char *opt, short argc, char **argv);            /* 0x1bc7f, stdlib.c */
int track_busyp(int track);                                /* 0x1cd3f */
int set_dsp_vars(short port, short irq, short dma);
void set_play_mode(int stereo);
/* 0x1d2a6 is literally `mov [0x5fe99], eax; ret`, so it clobbers only EAX, and `modify exact`
   (plain `modify` only adds to the default clobber set) lets install_sound_manager 0x1043a reuse the
   ECX/EBX/EDX it set for this call as fast_snd_init's arguments, which is what the game does at
   0x10624-0x10638. Watcom materialises arguments in reverse parm order, so the list is written back
   to front to land the game's EAX,ECX,EBX,EDX; the registers holding the values do not change.
   watcom-levers.md, open question 26. */
#pragma aux set_mixer_frequency parm [edx][ebx][ecx][eax] modify exact [eax];
#ifdef PORT
void set_mixer_frequency(int rate);         /* src/lib/dma6.c */
#else
void set_mixer_frequency(int n, int *handles, char **names, int rate);
#endif
int mixer_voice_volume(int v);
int mixer_master_volume(int v);
int mixer_midi_volume(int v);
int mixer_cd_volume(int v);
int play_sound_fx(int track, int sample, unsigned char vol);  /* 0x1ec03, sndbuf.c; RRR's own code
                                                 calls it from main.c */
int disable_vb(void);
int enable_vb(void);
int fast_snd_init(int nbuffs, int n, int *ids, char **names, int sample);   /* 0x20b80 */
void __cdecl fg_makepcx(int x0, int x1, int y0, int y1, char *name);   /* 0x20d1f, Fastgraph */
void goodbye(void);
int install_sound_manager(short argc, char **argv);
void set_fg_mouse(int on);
void locate_cd_rom(char *dir, char *name);                     /* 0x21815 */
void set_fg_driver(int n);
void set_fg_video_mode(int mode);
void __pascal INIT_XVGA_LIB(int w, int h);
void init_smack(void);
char *file_path(void *p, char *name);  /* 0x218e4, WINLIB filepath.c */
int init_fileio(char *ind, char *img);
int init_snd_fileio(char *ind, char *img);
void xvga_clear_screen(int color);
int load_pcx_file(char *name, int flags);
void xvga_store_screen(void);
short load_shade_tables(char *name);
void init_trans_tables(void);
int save_shade_tables(char *name);
short load_ascii_set(char *name);
void SET_CURRENT_ASCII_SET(char *name);
#pragma aux SET_CURRENT_ASCII_SET parm routine [] modify [eax ecx edx];
int pixel_printf(int x, int y, char *fmt, ...);   /* 0x200b0: rctools.c, sprintf + rcascii */
void SET_ASCII_FG_COLOR(int color);
#pragma aux SET_ASCII_FG_COLOR parm routine [] modify [eax ecx edx];
void SET_ASCII_BK_COLOR(int color);
#pragma aux SET_ASCII_BK_COLOR parm routine [] modify [eax ecx edx];
int load_overdracht(void);
void save_overdracht(void);                    /* 0x1ab7f */
short alloc_xvga_sprites(int n);
short alloc_objects(int n);           /* 0x25bbd, WINLIB rcobj.c (was fn_25bbd) */
int get_current_track(void);
short load_xvga_map(char *name);
short load_xvga_map_images_mem(char *name);
int find_waypoints(void);
int init_anims(void);
int load_object_anims(void);
int load_rc_drive_anims(void);
int load_bull_drive_anims(void);
int load_muis_drive_anims(void);
void RESET_ANIM_BASE(void);
#pragma aux RESET_ANIM_BASE modify [eax ebx ecx edx];
void cos_sin_init(void);
void create_dir_table(void);
void turn_tbl_init(void);
void merge_tbl_init(void);
void clear_objects(void);
void init_objects(void);
void center_camera(int racer);
int ai_unstick(int racer);
void find_bonus_objects(void);
int first_track(void);
int KEYISPRESSED(int scancode);
#pragma aux KEYISPRESSED parm routine [] modify [eax ecx edx];
int stop_track_fx(int track);
void draw_hud_counts(void);
int switch_anims(void);
void DO_OBJECT_ANIM_CYCLE(void);
#pragma aux DO_OBJECT_ANIM_CYCLE modify [eax ebx ecx edx];
void camera_follow(int racer);

void joystick_to_keys(void);
void hud_update(void);
void MB_EXTRA_FAST_SCREEN_UPDATE(short dy, short dx);
#pragma aux MB_EXTRA_FAST_SCREEN_UPDATE parm routine [] modify [eax ebx ecx edx];
void race_end(int quit);
void DO_USER_EXIT(int code);
#pragma aux DO_USER_EXIT parm routine [];
void high_score(char *name, int points);
void winner_film(int racer);
void podium(int quit);
void draw_bk_image(int tile, int x, int y);                       /* 0x1fa94 */
void __cdecl BLT_SPRITE(void *dst, unsigned char *src, int x, int y, int w, int h, int skip, int pitch);
void __cdecl TRANS_ASM(void *dst, unsigned char *src, unsigned char *trans, int x, int y, int w, int h, int skip, int pitch);
void __cdecl fg_vbpaste(int x0, int x1, int y0, int y1, int sx, int sy);
void blt_char(void *dst, void *img, int x, int y, int w, int h);  /* 0x2425d */
void WAITMILLISEC(int ms);
#pragma aux WAITMILLISEC parm routine [] modify [eax ebx edx];   /* its own code: ECX kept */

/* ---- globals (addresses in rrr_names.txt) --------------------------------------------------- */

extern char          *snd_filenames[34];        /* 0x55e58 */
extern char          *env_add_strs[8];     /* 0x55ef5: "A210".."A280" */
extern char          *env_irq_strs[5];      /* 0x55f1f: "I2".."I10" */
extern char          *env_dma_strs[3];      /* 0x55f39: "D0", "D1", "D3" */
extern short          rwm_sbp;            /* 0x55f45 */
extern short          rwm_irq;            /* 0x55f47 */
extern short          rwm_dma;            /* 0x55f49 */
extern unsigned char  snd_volume;           /* 0x55ee0 */
extern int            sound_install_ok;          /* 0x55ee1 */
extern short          sb_addresses[8];          /* 0x55ee5: 0x210..0x280 */
extern short          irq_nrs[5];           /* 0x55f15: 2, 3, 5, 7, 10 */
extern short          dma_channels[3];           /* 0x55f33: 0, 1, 3 */
extern char          *dma_channel_strs[3];          /* 0x55f4b: "/DMA:0" .. */
extern char          *sb_address_strs[8];         /* 0x55f57: "/SBP:210" .. */
extern char          *irq_strs[5];          /* 0x55f77: "/IRQ:2" .. */
extern int            shot_no;              /* 0x55f8f */
extern int            max_tracks;           /* 0x5fe67 */
extern int            tracks[4];            /* 0x6c970: sample per track, -1 = none */
extern short          scr_x_size;             /* 0x7f95e */
extern short          scr_y_size;             /* 0x7f962 */
extern char           ascii_set12[];        /* 0x55400: "ascii12.img" */
extern char           ascii_set20[];        /* 0x5591d: "ascii20.img" */
extern char          *world_names[];        /* 0x57c18: the six world names, padded to 16 */
extern char          *track_maps[];         /* 0x57a60: "track1a.map" .. */
extern char          *track_imgs[];         /* 0x57abc: "track1.img" .. */
extern int            view_size;
extern short          src_map;
extern int            debug_file_ok;             /* 0x5ff3c */
extern int            view_tiles_w;
extern int            view_tiles_h;
extern long           mem_image_usage;           /* 0x600d6 */
extern char           buffer1[];
extern char           buffer2[];
extern int            stereo;               /* 0x6fc50 */
#ifndef PORT
extern int            sound_enabled;        /* 0x6fc54 */
#endif
extern int            music_on;             /* 0x6fc58 */
extern int            map_no;               /* 0x6fc5c */
extern int            tile_y, tile_x, scroll_y, scroll_x;
extern int            scroll_step_x;        /* 0x56060: this frame's scroll_x delta */
extern int            scroll_step_y;        /* 0x56064: this frame's scroll_y delta */
struct frame {                              /* 12 bytes: an anim frame image */
    void   *img;
    short   w;                                  /* +4 */
    short   h;                                  /* +6 */
    short   cx, cy;                             /* +8: its centre */
};
struct animstep {                           /* 4 bytes: one step of an animation */
    short   mode;                               /* for sprite.mode (rcobj.c) */
    short   frame;                              /* +2: index into frames */
};
struct animset {                            /* 8 bytes per animation; 0x56 = the start lights */
    short   count;                              /* number of steps (spawners: random start frame) */
    short   used;                               /* 1; 0 = free, -1 = end of a list */
    struct animstep *steps;                     /* +4 */
};
extern int            lights_done;          /* 0x55f8b */
extern int            finish_order[3];      /* 0x55f93 */
extern int            finish_count;         /* 0x55f9f */
extern int            finish_done[3];       /* 0x55fa3 */
extern int            camera_racer;         /* 0x55faf */
extern int            finished0;            /* 0x55fbc: racer 0's finished flag */
extern int            finished2;            /* 0x55ff0 */
extern int            finished4;            /* 0x56014 */
extern struct frame  *xvga_mem_images;               /* 0x600d0 */
extern void          *xvga_screen;           /* 0x7f954 */
extern struct animset *xvga_anims;             /* 0x804bc */
struct order {                              /* 16 bytes: the draw-order list, 306 elements */
    int     key;                                /* +0: sort key, larger first */
    int     sprite;                             /* +4: -1 free, -2 taken but not linked */
    int     next;                               /* +8: -1 = end */
    int     prev;                               /* +0xc */
};
extern unsigned char *xvga_map;                  /* 0x5fec4: 6 bytes per cell, +0 tile */
#ifndef PORT
extern struct order   order[306];           /* 0x6fc6c */
#endif
extern int            order_head;           /* 0x70f8c */
extern unsigned char *trans;                /* 0x70f90 */
extern unsigned       map_x_size;                /* 0x7f944: map size in cells */
extern unsigned       map_y_size;                /* 0x7f948 */
extern short          max_sprite_ptr;          /* 0x7f964 */
#ifndef PORT
extern int            turn_tbl[32][32];     /* 0x71de0: [target][current] -> next heading */
extern int            merge_tbl[32][32];    /* 0x72de0 */
#endif
extern int            cos_tbl[32];          /* 0x73de0 */
extern int            sin_tbl[32];          /* 0x73e60 */
extern int            dir_tbl[33][33];      /* 0x73ee0: heading by (dy, dx) + 16 */
struct stats {                              /* 48 bytes per racer (discoveries.md) */
    int     mass;                             /* +0: 16.16, 60<<16 RedCat/Snitch, 90<<16 Brutus */
    int     heading;                            /* +4: 0..31 */
    int     fuel, boosts;
    int     unused10, unused14;                 /* +0x10: only carried from and to rrrio */
    int     pickups22;                          /* +0x18: objects of kind 22 picked up; never read */
    int     rockets;                            /* +0x1c */
    int     drops; unsigned action;                       /* +0x20: objects left to drop; action (0 none, 3 boost) STRONGLY SUPPORTED unsigned: the game's tests on it are jbe/ja, and muis_crash_tick 0x1a63d switches on the field itself (32 -> 6 rows) */
    int     damage;                             /* +0x28 */
    int     top_speed;                          /* +0x2c */
};
#ifndef PORT
extern struct stats   stats[];              /* 0x6fbc0 */
#endif
extern int            key_forward, key_back;  /* 0x55fd0, 0x55fd4: keymap[5]/keymap[4] held, set by
                                           player_crash_tick 0x195a0 and read by player_tick */
extern int            player_drives;             /* 0x55fe0: a steering key is held this frame */
extern int            rocket_key, boost_key;     /* 0x55fe4, 0x55fe8: rocket/boost key held (keymap[0]/[1]) */
extern int            player_bounced;             /* 0x55fc4: the player bounced off a racer last frame */
extern int            rocket_fired, boost_used;     /* 0x55fc8: rocket fired since the key went down;
                                           0x55fcc: boost applied since the key went down */
extern int            player_puff_count;             /* 0x75174: player throttle counter (0-4 per puff) */
extern int            steer_tbl[3][3];    /* 0x56030: [forward/back/straight][left/right/straight]
                                           -> heading step, -1 = keep heading */
extern int            bull_bounced;             /* 0x55ff4: racer 2 bounced off a racer last frame */
extern int            bull_drives, bull_brakes, bull_turns_right, bull_turns_left, bull_no_limiter, bull_may_act;
                                        /* 0x55ff8-0x5600c: racer 2's tick state, read only by
                                           bull_tick 0x12826 and bull_crash_tick 0x19c8c */
extern int            muis_drives, muis_brakes, muis_turns_right, muis_turns_left, muis_no_limiter, muis_may_act;
                                        /* 0x56018-0x5602c: racer 4's tick state, read only by
                                           muis_tick 0x130f8 and muis_crash_tick 0x1a42a */
extern int            bull_puff_count;      /* 0x71918: racer 2's puff counter (spawn_puffs) */
#ifndef PORT
extern int            muis_puff_count;      /* 0x71ddc: racer 4's */
#endif
extern int            stuck2, stuck4;       /* 0x56070, 0x56074 */
#ifndef PORT
extern int            stage_table[][5];     /* 0x57b8c: map per [world][stage], 0 = no race */
#endif
extern int            snd_fx2[34];      /* 0x6c980 */
extern char           newfilename[];             /* 0x6ca08 */
extern short          rwm_volume2;            /* 0x6fc60 */
extern short          rwm_volume1;            /* 0x6fc62 */
extern short          rwm_volume_setp;            /* 0x6fc64 */
extern short          rwm_geluid;            /* 0x6fc66 */
extern struct sprite *xvga_sprites;              /* 0x5fec0 */
extern int            free_objects;         /* 0x57a5c */
extern short          max_object_ptr;          /* 0x600c8 */
#ifndef PORT
extern struct body    bodies[];             /* 0x6cbf0 */
#else
/* The game reads and writes beside these tables, so in the port what lies there is the same (port/orig/rrr_data.c).
   ground_check 0x1889d turns stats[bodies[n].stats] for every object that hits a wall, but only a racer has stats:
   others have -1 there, the end of bodies, and a rocket its heading, 0..31, which from 3 on is sound_enabled or a
   `next` of order. What it finds there, -1 to 305, it then looks up in turn_tbl.
   first_track 0x1aea5 reads stage_table[-1] in the first world. */
extern struct body    *const bodies;
extern struct stats   *const stats;
extern struct order   *const order;
extern int            (*const turn_tbl)[32], (*const merge_tbl)[32], (*const stage_table)[5];
extern int            *const sound_enabled_at, *const muis_puff_count_at;
#define sound_enabled   (*sound_enabled_at)
#define muis_puff_count (*muis_puff_count_at)
#endif
extern struct rrrio   rrrio;                /* 0x75178 */
extern struct object *xvga_objects;              /* 0x804b8 */

/* new2io.c */
/* MB_EXTRA_FAST_SCREEN_UPDATE: above, with its pragma */

/* order.c */
int reset_order(void);
int get_free_order(void);
int insert_order(int e, int n);
int add_to_order(int sprite, int key);
int in_order(int sprite);
int determine_object_order(void);

/* shade.c */
extern unsigned char  palette[256][3];      /* 0x7fd38 */
unsigned char lookup_color(unsigned char r, unsigned char g, unsigned char b);


/* raceanim.c and the animation library it calls */
extern int            anims_inited;         /* 0x57a58 */
extern struct animset anim_list[];          /* 0x57798 */
extern char           anim_base[];           /* 0x7552c */
extern char           anim_img_path[];      /* 0x750ac */
extern char           anim_ind_path[];      /* 0x74fe4 */
extern short          max_mem_image_ptr;             /* 0x600d4 */
extern int            object_anims[];
extern int            rc_drive_anims[];
extern int            bull_drive_anims[];
extern int            muis_drive_anims[];
extern int            rc_crash_anims[];
extern int            bull_crash_anims[];
extern int            muis_crash_anims[];
short init_animations(void *list);   /* 0x25a9d, WINLIB rcobj.c (src/lib/rcobj.c); was fn_25a9d */
short init_mem_images(char *path, int n);
short use_mem_images(char *img, char *ind, void *buf);
short disable_mem_images(void *buf);
void RESET_ANIM_BASE(void);
#pragma aux RESET_ANIM_BASE modify [eax ebx ecx edx];
void __pascal ADD_ARRAY_TO_ANIM_BASE(struct animset *anims, int *list);
void __pascal ADD_DEMI_ARRAY_TO_ANIM_BASE(struct animset *anims, int *list);
int load_object_anims(void);
int free_object_anims(void);
int load_object_anims_half(void);
int free_object_anims_half(void);
int load_rc_drive_anims(void);
int free_rc_drive_anims(void);
int load_rc_drive_anims_half(void);
int free_rc_drive_anims_half(void);
int load_bull_drive_anims(void);
int free_bull_drive_anims(void);
int load_bull_drive_anims_half(void);
int free_bull_drive_anims_half(void);
int load_muis_drive_anims(void);
int free_muis_drive_anims(void);
int load_muis_drive_anims_half(void);
int free_muis_drive_anims_half(void);
int load_rc_crash_anims(void);
int free_rc_crash_anims(void);
int load_rc_crash_anims_half(void);
int free_rc_crash_anims_half(void);
int load_bull_crash_anims(void);
int free_bull_crash_anims(void);
int load_bull_crash_anims_half(void);
int free_bull_crash_anims_half(void);
int load_muis_crash_anims(void);
int free_muis_crash_anims(void);
int load_muis_crash_anims_half(void);
int free_muis_crash_anims_half(void);

/* rrr.c, still unsplit */
void hud_count(int what);
void draw_hud_counts(void);
void free_object(int n);
int free_object_tick(short n);
int range_sign(int v, int lo, int hi);
int first_track(void);
int check_object_nr(int n, char *file, int line);
int check_waypoint_nr(int n, char *file, int line);
int still_smoke_tick(short n);
int boost_pickup_tick(short n);
int orb_pickup_tick(short n);
struct script {                             /* 24 bytes: one waypoint action of a racer's script */
    int     key;                                /* waypoint number, -1 = end */
    int     action;                             /* 0, -1 none; 1 rocket, 2 drop, 3 boost, 4 wait */
    int     arg;                                /* the kind to drop, or the racer to aim at */
    int     unused0c, unused10;
    int     player_waypoint;                    /* action 4: wait until the player has reached it */
};
extern struct script  script2[][30];        /* 0x57c90: Brutus (racer 2), per world */
extern struct script  script4[][30];        /* 0x5bd40: Snitch (racer 4) */
int ai_script_find(int racer, int n);
void buffer_play_smack_sound_xy(void *buf, int x, int y, int w, int h, char *name, int flags, int track, int sample);
extern int            module_table[][4];    /* 0x57c30: [world][stage - 1], 0 = module off */
int do_get_next_module(int set, int world, int groep);
struct high {                               /* 38 bytes: one RRRHIGH.DAT entry */
    char    name[30];
    int     score;                              /* +0x1e */
    int     world;                              /* +0x22 */
};
extern struct high    high[10];             /* 0x753b0: RRRHIGH.DAT, 380 bytes */
extern char          *high_names[3];        /* 0x5fdf4: the default table's names */
int high_load(void);
int mine_tick(short n);
int sign_tick(short n);
int bomb_tick(short n);
int cactus_tick(short n);
int trail_tick(short n);
int spawn_trail(int count, int racer);
int new_boost_pickup(int x, int y);
int new_cactus(int x, int y);
int new_orb_pickup(int x, int y);
int new_mine(int x, int y);
int new_sign(int x, int y, int anim);
int new_bomb(int x, int y);
int get_obj_2_pos_direction(int racer, int x, int y);
int aim_at_player(int racer, int target);
extern int            crash0, crash2, crash4;   /* 0x56078, 0x56080, 0x5607c: set when that racer's
                                           damage or fuel runs out (muis_tick 0x13177), and its tick
                                           switches to the crash tick then */
extern int            joy_on;               /* 0x5fdf0 */
extern int            key_right;            /* 0x55fd8: right key held this frame */
extern int            key_left;             /* 0x55fdc: left key held this frame */
extern int            keymap[7];            /* 0x7144c: [0] rocket, [1] boost, [3] left, [4] back, [5] forward, [6] right;
                                            [2] is read by no keyboard action and player_tick 0x1229e
                                            uses it as the player's puff counter */
extern int            waypoint_index0;      /* 0x71444: racer 0/2/4's waypoint reached so far */
extern int            waypoint_index2;      /* 0x71920 */
extern int            waypoint_index4;      /* 0x71dd8 */
struct waypoint {                           /* find_waypoints 0x1517a: cell centre in 16.16 */
    int x, y;
};
extern struct waypoint waypoint0[150];      /* 0x70f94: racer 0/2/4's path, by waypoint number */
extern struct waypoint waypoint2[150];      /* 0x71468 */
extern struct waypoint waypoint4[150];      /* 0x71924 */
extern int            waypoint_count0;      /* 0x71448: waypoints found in the map */
extern int            waypoint_count2;      /* 0x7191c */
extern int            waypoint_count4;      /* 0x71dd4 */
extern int            wait2, wait4;         /* 0x55fec, 0x56010: racer 2/4 waits (script action 4) */
void ai_waypoint_action(int racer, int n);
extern int            joymap[4];            /* 0x753a0 */
int __cdecl fg_initjoy(int n);
void start_crash(int racer);
int player_crash_tick(short n);
int bull_crash_tick(short n);
int muis_crash_tick(short n);
int player_tick(short n);                   /* 0x11eb5, not rebuilt yet */
int bull_tick(short n);                     /* 0x12826, not rebuilt yet */
int muis_tick(short n);                     /* 0x130f8, not rebuilt yet */
extern int            racer_top_speeds[];   /* 0x57b18: 16.16 top speed per map, by map_no */
void racer_bounce(int a, int b);
int racer_contact(int a, int b);
void set_keys(void);
extern int            mouse_keys[];           /* 0x804c0: 1 while a key (scancode) is down */
int __cdecl fg_button(int n);
int __cdecl fg_getxjoy(int n);
int __cdecl fg_getyjoy(int n);
void joystick_to_keys(void);
/* The C library's start-up sets the 387 to 53 bits (0x33769: 0x127f), so the original calculates in double whatever
   the types say. A modern compiler has to be told, or a racer now and then picks the next heading. */
#ifdef PORT
#define AS_DOUBLE(x) ((double)(x))
#else
#define AS_DOUBLE(x) x
#endif
/* 16.16 fixed point, inline as the game's code has them (hud_update) */
long fixmul(long a, long b);
#pragma aux fixmul = "imul ebx" "shrd eax,edx,16" parm [eax] [ebx] value [eax] modify [edx];
long fixdiv(long a, long b);
#pragma aux fixdiv = "cdq" "shld edx,eax,16" "shl eax,16" "idiv ebx" parm [eax] [ebx] value [eax] modify [edx];
extern int            hud_fuel;             /* 0x57b74: the value hud_update last drew */
extern int            hud_damage;           /* 0x57b78 */
extern int            hud_speed;            /* 0x57b7c */
extern int            hud_rockets;          /* 0x57b80 */
extern int            hud_boosts;           /* 0x57b84 */
void hud_update(void);
void camera_ease_to(int x, int y, int vx, int vy);
void step_and_draw_view(int racer);
int on_screen(int x, int y);
int hit_test(int a, int b, int size);              /* 0x1430e */
int get_next_module(void);
int peek_next_module(int world, int groep);
int explode_objects(int count, int racer);
int spawn_puffs(int count, int racer, int kind);
int follower_tick(short n);
int smoke_tick(short n);
int explosion_tick(short n);
int ground_check(int n);
int hit_test(int n, int racer, int dist);
int rocket_tick(short n);
int dropped2_tick(short n);
int dropped0_tick(short n);
int dropped4_tick(short n);
int fire_rocket(int racer);
int spawn_dropped_object(int racer, int kind);
int play_fx(int sample, int dist);
void cell_checks(int n);
void cell_effect(int n, int x, int y, int r);
#endif
