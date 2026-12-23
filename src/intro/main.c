/* main.c: INTRO.EXE's own code, 0x10010-0x10736: sndman.c's sound functions (its name is in the messages) and the
   film. The file's own name is not known. */

#include "intro.h"

/* ---- _DATA 0x43600-0x436b6 ------------------------------------------------------------------- */

char          *snd_filenames[3] = { "rrrintro.wav", "rrrintro.wav", "rrrintro.wav" };
short          sb_addresses[8] = { 0x210, 0x220, 0x230, 0x240, 0x250, 0x260, 0x270, 0x280 };
char          *env_add_strs[8] = { "A210", "A220", "A230", "A240", "A250", "A260", "A270", "A280" };
short          irq_nrs[5] = { 2, 3, 5, 7, 10 };         /* 0x4363c */
char          *env_irq_strs[5] = { "I2", "I3", "I5", "I7", "I10" };
short          dma_channels[3] = { 0, 1, 3 };           /* 0x4365a */
char          *env_dma_strs[3] = { "D0", "D1", "D3" };
int            sound_install_ok = 0;                    /* 0x4366c */
short          rwm_sbp = -1;                            /* 0x43670 */
short          rwm_irq = -1;                            /* 0x43672 */
short          rwm_dma = -1;                            /* 0x43674 */
char          *dma_channel_strs[3] = { "/DMA:0", "/DMA:1", "/DMA:3" };
char          *sb_address_strs[8] = { "/SBP:210", "/SBP:220", "/SBP:230", "/SBP:240", "/SBP:250",
                                      "/SBP:260", "/SBP:270", "/SBP:280" };
char          *irq_strs[5] = { "/IRQ:2", "/IRQ:3", "/IRQ:5", "/IRQ:7", "/IRQ:10" };

/* ---- _BSS 0x4fdb0-0x4ffac -------------------------------------------------------------------- */

char    buffer2[144];                           /* 0x4ff08 */
char    buffer1[144];                           /* 0x4fe78 */
int     snd_fx2[3];                             /* 0x4ff98 */
short   rwm_volume2;                            /* 0x4ffa4 */
short   rwm_volume1;                            /* 0x4ffa6 */
short   rwm_volume_setp;                        /* 0x4ffa8 */
short   rwm_geluid;                             /* 0x4ffaa */

/* ---- 0x10010 -------------------------------------------------------------------------------- */

int sound_ok(void)
{
    return sound_install_ok;
}

/* ---- 0x10016 -------------------------------------------------------------------------------- */

int search_sound_string(char *name)
{
    int i;
    for (i = 0; i < 3; i++)
        if (stricmp(name, snd_filenames[i]) == 0)
            return snd_fx2[i];
    return -1;
}

/* ---- 0x10049 -------------------------------------------------------------------------------- */

int get_env_port(void)
{
    char *env;
    int i;
    env = getenv("BLASTER");
    if (env != NULL)
        for (i = 0; i < 8; i++)
            if (strstr(env, env_add_strs[i]) != NULL)
                return i;
    return -1;
}

/* ---- 0x1008c -------------------------------------------------------------------------------- */

int get_env_irq(void)
{
    char *env;
    int i;
    env = getenv("BLASTER");
    if (env != NULL)
        for (i = 0; i < 5; i++)
            if (strstr(env, env_irq_strs[i]) != NULL)
                return i;
    return -1;
}

/* ---- 0x100cf -------------------------------------------------------------------------------- */

int get_env_dma(void)
{
    char *env;
    int i;
    env = getenv("BLASTER");
    if (env != NULL)
        for (i = 0; i < 3; i++)
            if (strstr(env, env_dma_strs[i]) != NULL)
                return i;
    return -1;
}

/* ---- 0x10112 -------------------------------------------------------------------------------- */

int load_sb_data(char *name)
{
    FILE *f = fopen(name, "rb");
    if (f == NULL)
        return 1000;
    fread(&rwm_geluid, 2, 1, f);
    fread(&rwm_sbp, 2, 1, f);
    fread(&rwm_irq, 2, 1, f);
    fread(&rwm_dma, 2, 1, f);
    fread(&rwm_volume1, 2, 1, f);
    fread(&rwm_volume2, 2, 1, f);
    fread(&rwm_volume_setp, 2, 1, f);
    fclose(f);
    return 0;
}

/* ---- 0x101d8 -------------------------------------------------------------------------------- */

int save_sb_data(char *name)
{
    FILE *f = fopen(name, "wb+");
    if (f == NULL)
        return 1000;
    fwrite(&rwm_geluid, 2, 1, f);
    fwrite(&rwm_sbp, 2, 1, f);
    fwrite(&rwm_irq, 2, 1, f);
    fwrite(&rwm_dma, 2, 1, f);
    fwrite(&rwm_volume1, 2, 1, f);
    fwrite(&rwm_volume2, 2, 1, f);
    fwrite(&rwm_volume_setp, 2, 1, f);
    fclose(f);
    return 0;
}

/* ---- 0x1029e -------------------------------------------------------------------------------- */

int     last_choice_track[50];                  /* 0x4fdb0: only four are used */

int check_track(int track)
{
    if (sound_ok()) {
        if (track < 0 || track >= 4)
            fatal_exit(" %s(%d) : track out of bounds %d (0..4)\n", "sndman.c", 162, track);
        if (last_choice_track[track] != -1 && track_busyp(track))
            return 0;
    }
    return 1;
}

/* ---- 0x102eb -------------------------------------------------------------------------------- */

int play_track(int track, int sample, int vol)
{
    if (sound_ok()) {
        if (track < 0 || track >= 4)
            fatal_exit(" %s(%d) : track out of bounds %d (0..4)\n", "sndman.c", 180, track);
        if (sample < 0 || sample >= 3)
            fatal_exit(" %s(%d) : sample index out of bounds %d (0..%d)\n", "sndman.c", 183, sample, 2);
        if (last_choice_track[track] != -1 && !check_track(track))
            return 0;
        last_choice_track[track] = sample;
        play_sound_fx(track, sample, (unsigned char)vol);
    }
    return 1;
}

/* ---- 0x1036c -------------------------------------------------------------------------------- */

int install_sound_manager(int argc, char **argv)
{
    int irq, dma, port, i, err;

    for (i = 0; i < 50; i++)
        last_choice_track[i] = -1;
    if (check_arg_strs("/NOSOUND", argc, argv))
        return 0;
    load_sb_data("sb.ins");
    if (rwm_sbp == -1) {
        rwm_sbp = get_env_port();
        if (rwm_sbp == -1)
            return 0;
    }
    if (rwm_irq == -1) {
        rwm_irq = get_env_irq();
        if (rwm_irq == -1)
            return 0;
    }
    if (rwm_dma == -1) {
        rwm_dma = get_env_dma();
        if (rwm_dma == -1)
            return 0;
    }
    irq = irq_nrs[rwm_irq];
    dma = dma_channels[rwm_dma];
    port = sb_addresses[rwm_sbp];
    for (i = 0; i < 5; i++)
        if (check_arg_strs(irq_strs[i], argc, argv))
            irq = irq_nrs[i];
    for (i = 0; i < 8; i++)
        if (check_arg_strs(sb_address_strs[i], argc, argv))
            port = sb_addresses[i];
    for (i = 0; i < 3; i++)
        if (check_arg_strs(dma_channel_strs[i], argc, argv))
            dma = dma_channels[i];
    debugmsg("sb:%x, irq:%d, dma:%d\n", port, irq, dma);
    err = set_dsp_vars(port, irq, dma);
    if (err)
        fatal_exit("error setting soundblaster dsp variables {error=%d}", err);
    if (check_arg_strs("/STEREO", argc, argv))
        set_play_mode(1);
    else
        set_play_mode(0);
    set_mixer_frequency(22050);
    set_snd_interval(15);
    max_tracks = 1;
    if (fast_snd_init(3, 3, snd_fx2, snd_filenames, 0)) {
        debugmsg("Fast init\n");
        fatal_exit("Soundblaster initialisatie fout. Probeer andere instellingen!");
        exit(0);
    }
    debugmsg("Fast init\n");
    sound_install_ok = 1;
    return 0;
}

/* ---- 0x105b7 -------------------------------------------------------------------------------- */

/* the film with its sound; without sound it then waits for Esc, space or Enter to be pressed and released */
void __pascal PLAY_INTRO(int argc, char **argv)
{
    locate_cd_rom(0, "intro.img");
    set_fg_video_mode(0x13);
    INIT_XVGA_LIB(320, 200);
    init_fileio(file_path(buffer1, "intro.ind"), file_path(buffer2, "intro.img"));
    init_snd_fileio(file_path(buffer1, "introsnd.ind"), file_path(buffer2, "introsnd.img"));
    init_smack();
    xvga_clear_screen(0);
    xvga_do_screen_update();
    install_sound_manager(argc, argv);
    EMPTY_KEY_BUFFER();
    buffer_play_smack_sound_xy(xvga_screen, 0, 0, scr_x_size, scr_y_size, "rrrintro.smk", 6, 0, 2);
    if (sound_ok()) {
        stop_track_fx(0);
        return;
    }
    while (!check_track(0) && !KEYISPRESSED(0x01) && !KEYISPRESSED(0x39) && !KEYISPRESSED(0x1c))
        ;
    while (KEYISPRESSED(0x01) || KEYISPRESSED(0x39) || KEYISPRESSED(0x1c))
        ;
}

/* ---- 0x106d8 -------------------------------------------------------------------------------- */

int main(int argc, char **argv)
{
    if (check_arg_strs("/NOSMACK", argc, argv))
        exit(0);
    debug_file_ok = 0;
    if (check_arg_strs("/VBUF", argc, argv))
        allow_vbuffer(1);
    PLAY_INTRO(argc, argv);
    DO_USER_EXIT(0);
    return 0;
}
