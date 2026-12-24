/* The port's side of the PC (dospc.c) and its files (dosfile.c): what main.c sets up. */
#ifndef RC_DOSPC_H
#define RC_DOSPC_H

struct dospc_options {
    const char *title;
    int scale;                  /* window size, 1 = 640x480 */
    const char *test;           /* a script (see dospc.c): no window or sound, simulated time */
    int seed;                   /* -1: the game's own */
    int fullscreen;
    int fps;                    /* how many pictures of the race a second; 0: as fast as it goes */
};

int  dospc_init(const struct dospc_options *o);
void dosfile_init(const char *data_dir, const char *save_dir);
void dospc_poll(void);          /* events, picture, sound; also waits, so loops stay cool */
void dospc_quit(void);
unsigned dospc_ms(void);         /* the clock; simulated in a test */
void dospc_wait(int ms);

#endif
