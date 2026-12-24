/* main.c: 0x10010-0x1099a. The sound functions (up to sound_ok) carry "sndman.c" in their messages, as in RRR.EXE and
   REKEN.EXE, so main.c LIKELY #includes that file. */

#include "rrrmenu.h"

/* ---- _DATA 0x44700-0x45242 ------------------------------------------------------------------- */

int            first_run = 0;                           /* 0x44700 */
int            music_on = 1;                            /* 0x44704 */
char           set1[sizeof(struct ascii_set)] = "rrrfont.img";              /* 0x44708: ascii sets, the name first */
char           set2[sizeof(struct ascii_set)] = "rrrfont.img";              /* 0x44c25 */
int            new_overdracht = 0;                      /* 0x45142 */
static char    CD_DIRECTORY[30] = "d:\\MOVIE";          /* 0x45146; static: filepath.c has cd_directory, and WLINK ignores case */
char          *snd_filenames[11] = {                    /* 0x45164 */
    "CHKSND.WAV", "KNOPPR.WAV", "RC4.WAV", "WHIZZ.WAV", "RAPPORT.WAV", "BEDIEN1.WAV",
    "REDCAT.WAV", "TRACK1.WAV", "TRACK2.WAV", "RCEND.WAV", "MENU.WAV"
};
int            menu_track = 1;                          /* 0x45190 */
int            music_track = 0;                         /* 0x45194 */
int            sound_install_ok = 0;                    /* 0x45198 */
short          sb_addresses[8] = { 0x210, 0x220, 0x230, 0x240, 0x250, 0x260, 0x270, 0x280 };
char          *env_add_strs[8] = { "A210", "A220", "A230", "A240", "A250", "A260", "A270", "A280" };
short          irq_nrs[5] = { 2, 3, 5, 7, 10 };
char          *env_irq_strs[5] = { "I2", "I3", "I5", "I7", "I10" };
short          dma_channels[3] = { 0, 1, 3 };
char          *env_dma_strs[3] = { "D0", "D1", "D3" };
short          rwm_sbp = -1;
short          rwm_irq = -1;
short          rwm_dma = -1;
char          *dma_channel_strs[3] = { "/DMA:0", "/DMA:1", "/DMA:3" };
char          *sb_address_strs[8] = { "/SBP:210", "/SBP:220", "/SBP:230", "/SBP:240", "/SBP:250",
                                      "/SBP:260", "/SBP:270", "/SBP:280" };
char          *irq_strs[5] = { "/IRQ:2", "/IRQ:3", "/IRQ:5", "/IRQ:7", "/IRQ:10" };

/* ---- _BSS ------------------------------------------------------------------------------------ */

char    newfilename[200];                            /* 0x521c8 */
int     snd_fx2[11];                            /* 0x52440 */
int     joystick1_ok, joystick2_ok;             /* 0x5246c, 0x52470 */
short   rwm_volume2, rwm_volume1, rwm_volume_setp, rwm_geluid;    /* 0x52474 */
char    buffer2[288];                           /* 0x52290 */
char    buffer1[144];                           /* 0x523b0 */

/* ---- 0x10010 -------------------------------------------------------------------------------- */

char *make_filename(char *s)
{
    sprintf(newfilename, "%s", s);
    return newfilename;
}

/* ---- 0x10029 -------------------------------------------------------------------------------- */

FILE *cd_fopen(char *name, char *mode)
{
    return fopen(name, mode);
}

/* ---- 0x1002e -------------------------------------------------------------------------------- */

int cd_dir_exists(void)
{
    struct find_t ft;
    return _dos_findfirst(CD_DIRECTORY, _A_SUBDIR, &ft) == 0;
}

/* ---- 0x10052 -------------------------------------------------------------------------------- */

void cd_dir_create(void)
{
    mkdir(CD_DIRECTORY);
    if (!cd_dir_exists())
        fatal_exit("Couldn't create directory %s", CD_DIRECTORY);
}

/* ---- 0x10078 -------------------------------------------------------------------------------- */

int search_sound_string(char *name)
{
    int i;
    for (i = 0; i < 11; i++)
        if (stricmp(name, snd_filenames[i]) == 0)
            return snd_fx2[i];
    return -1;
}

/* ---- 0x100ab -------------------------------------------------------------------------------- */

int get_env_port(void)
{
    char *env;
    int i;
    env = getenv("BLASTER");
    if (env != NULL)
        for (i = 0; i < 6; i++)
            if (strstr(env, env_add_strs[i]) != NULL)
                return i;
    return -1;
}

/* ---- 0x100ee -------------------------------------------------------------------------------- */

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

/* ---- 0x10131 -------------------------------------------------------------------------------- */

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

/* ---- 0x10174 -------------------------------------------------------------------------------- */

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

/* ---- 0x1023a -------------------------------------------------------------------------------- */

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

/* ---- 0x10300 -------------------------------------------------------------------------------- */

int     last_choice_track[2];                   /* 0x521c0: the tests allow four */

int check_track(int track)
{
    if (sound_ok()) {
        if (track < 0 || track >= 4)
            fatal_exit("%s(%d): track out of bounds %d (0..4)\n", "sndman.c", 154, track);
        if (last_choice_track[track] != -1 && track_busyp(track))
            return 0;
    }
    return 1;
}

/* ---- 0x1034d -------------------------------------------------------------------------------- */

int play_track(int track, int sample, int vol)
{
    if (!sound_ok())
        return 0;
    if (track < 0 || track >= 4)
        fatal_exit("%s(%d): track out of bounds %d (0..4)\n", "sndman.c", 172, track);
    if (sample < 0 || sample >= 11)
        fatal_exit("%s(%d): sample index out of bounds %d (0..%d)\n", "sndman.c", 175, sample, 10);
    if (last_choice_track[track] != -1 && !check_track(track))
        return 0;
    last_choice_track[track] = sample;
    play_sound_fx(track, sample, (unsigned char)vol);
    return 1;
}

/* ---- 0x103ce -------------------------------------------------------------------------------- */

int install_sound_manager(int argc, char **argv)
{
    int irq, dma, port, i, err;

    for (i = 0; i < 2; i++)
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
    debugmsg("Adres:%x, IRQ:%d, DMA:%d\n", port, irq, dma);
    err = set_dsp_vars(port, irq, dma);
    if (err)
        fatal_exit("error setting soundblaster dsp variables {error=%d}", err);
    if (check_arg_strs("/STEREO", argc, argv))
        set_play_mode(1);
    else
        set_play_mode(0);
    set_mixer_frequency(11025);
    max_tracks = 2;
    if (fast_snd_init(2, 11, snd_fx2, snd_filenames, 0)) {
        fatal_exit("Soundblaster initialisatie fout. Probeer andere instellingen!");
        exit(0);
    }
    debugmsg("init done\n");
    mixer_master_volume(0xcc);
    mixer_midi_volume(0);
    mixer_cd_volume(0);
    mixer_voice_volume(0xff);
    sound_install_ok = 1;
    return 0;
}

/* ---- 0x10627 -------------------------------------------------------------------------------- */

int sound_ok(void)
{
    return sound_install_ok;
}

/* ---- 0x1062d -------------------------------------------------------------------------------- */

int init_animation(void)
{
    if (init_anims())
        return 0;
    if (use_menu_cfg_anims())
        return 0;
    RESET_ANIM_BASE();
    return 1;
}

/* ---- 0x10656 -------------------------------------------------------------------------------- */

/* the name is ours */
void __pascal INIT_MENU(int argc, char **argv)
{
    time_t t;

    view_tiles_w = 19;
    view_tiles_h = 10;
    set_fg_video_mode(25);
    INIT_XVGA_LIB(640, 480);
    init_fileio(file_path(buffer2, "rrrmenu.ind"), file_path(buffer1, "rrrmenu.img"));
    init_snd_fileio(file_path(buffer2, "rrrmsnd.ind"), file_path(buffer1, "rrrmsnd.img"));
    init_smack();
    time(&t);
    srand(t);
    xvga_clear_screen(0);
    load_pcx_file("menubs01.pcx", 15);
    xvga_store_screen();
    if (load_ascii_set(set1))
        fatal_exit("unable to create ascii set 1");
    if (load_ascii_set(set2))
        fatal_exit("unable to create ascii set 1");
    SET_CURRENT_ASCII_SET(set1);
    debugmsg("Init sound manager.\n");
    install_sound_manager(argc, argv);
    debugmsg("Init sound manager ok.\n");
    if (!init_animation())
        return;
    joystick1_ok = fg_initjoy(1) == 0;
    joystick2_ok = fg_initjoy(2) == 0;
    debugmsg("Joysticks availability: 1 = %s, 2 = %s\n", joystick1_ok ? "Ja" : "Nee", joystick2_ok ? "Ja" : "Nee");
    new_overdracht = load_overdracht() == 0;
    menu_init(1);
    debugmsg("exit init_game\n");
}

/* ---- 0x1080a -------------------------------------------------------------------------------- */

void banner(void)
{
    printf("\xda\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xb7\n");
    printf("\xb3                                  Redcats Razende Reken Race                 \xba\n");
    printf("\xb3                                 (c) 1996 Davilex Software BV                \xba\n");
    printf("\xd4\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xbc\n");
}

/* ---- 0x1083f -------------------------------------------------------------------------------- */

void goodbye(void)
{
    banner();
    printf("\n \n U kunt het spel opstarten door RACE in te typen en op [Enter] te drukken.\n");
    printf("\n \n Veel plezier !\n");
    exit(0);
}

/* ---- 0x10865 -------------------------------------------------------------------------------- */

/* the exit code tells MOTOR which program comes next: 40 rrr.exe, 43 reken.exe */
int main(int argc, char **argv)
{
    int go;

    debug_file_ok = 0;
    first_run = 0;
    music_on = 1;
    if (!check_arg_strs("/DAVILEX", argc, argv))
        goodbye();
    if (check_arg_strs("/V", argc, argv))
        set_fg_driver(1);
    if (check_arg_strs("/M", argc, argv))
        set_fg_mouse(0);
    if (check_arg_strs("/1", argc, argv))
        first_run = 1;
    if (check_arg_strs("/DEBUG", argc, argv))
        debug_file_ok = 1;
    if (check_arg_strs("/NOMUSIC", argc, argv))
        music_on = 0;
    locate_cd_rom(0, "INTRO.IMG");
    INIT_MENU(argc, argv);
    go = menu_loop();
    save_overdracht();
    debugmsg("do user_exit\n");
    DO_USER_EXIT(go ? (overdracht.race_done ? 43 : 40) : 255);
    debugmsg("do user_exit doei\n");
    return 0;
}
