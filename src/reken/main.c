/* main.c: C:\WORK\REKENM\PROG\main.c, 0x10010-0x10a91. As in RRR.EXE the sound functions (up to
   sound_ok) carry "sndman.c" in their messages, so main.c LIKELY #includes that file. That half is
   close to the one in src/main.c. */

#include "reken.h"

/* ---- _DATA 0x43dac-0x44f5a ------------------------------------------------------------------- */

/* the three ascii sets, 1309 bytes each in the game, the name first (as font12_name in src/main.c) */
char           set1[sizeof(struct ascii_set)] = "ascii20.img";              /* 0x43dac */
char           set2[sizeof(struct ascii_set)] = "ascii12.img";              /* 0x442c9 */
char           set3[sizeof(struct ascii_set)] = "ascii30.img";              /* 0x447e6 */

static char           CD_DIRECTORY[30] = "d:\\MOVIE";          /* 0x44d03 */
char          *snd_filenames[100] = {                   /* 0x44d21 */
    "click.wav", "fuel.wav", "fout1.wav", "fouttun1.wav", "doing.wav", "noise.wav", "whizz.wav", "knoppr.wav",
    "roll.wav", "yiha.wav", "rc3.wav", "rc4.wav", "rc5.wav", "rc6.wav", "rc7.wav", "rc8.wav",
    "rc9.wav", "rc10.wav", "rc11.wav", "01.wav", "02.wav", "03.wav", "04.wav", "05.wav",
    "06.wav", "07.wav", "08.wav", "09.wav", "10.wav", "11.wav", "12.wav", "13.wav",
    "14.wav", "15.wav", "16.wav", "17.wav", "18.wav", "19.wav", "20.wav", "21.wav",
    "22.wav", "23.wav", "24.wav", "25.wav", "26.wav", "27.wav", "28.wav", "29.wav",
    "30.wav", "31.wav", "32.wav", "33.wav", "34.wav", "35.wav", "36.wav", "37.wav",
    "38.wav", "39.wav", "40.wav", "41.wav", "42.wav", "43.wav", "44.wav", "45.wav",
    "46.wav", "47.wav", "48.wav", "49.wav", "50.wav", "51.wav", "52.wav", "53.wav",
    "54.wav", "55.wav", "56a.wav", "56b.wav", "57.wav", "58.wav", "59.wav", "60.wav",
    "61.wav", "62.wav", "63.wav", "64.wav", "65.wav", "66.wav", "67.wav", "68.wav",
    "69.wav", "70.wav", "71.wav", "72.wav", "73.wav", "74.wav", "75.wav", "76.wav",
    "77.wav", "78.wav", "79.wav", "80.wav"
};
int            sound_install_ok = 0;                    /* 0x44eb1 */
short          sb_addresses[8] = { 0x210, 0x220, 0x230, 0x240, 0x250, 0x260, 0x270, 0x280 };
char          *env_add_strs[8] = { "A210", "A220", "A230", "A240", "A250", "A260", "A270", "A280" };
short          irq_nrs[5] = { 2, 3, 5, 7, 10 };         /* 0x44ee5 */
char          *env_irq_strs[5] = { "I2", "I3", "I5", "I7", "I10" };
short          dma_channels[3] = { 0, 1, 3 };           /* 0x44f03 */
char          *env_dma_strs[3] = { "D0", "D1", "D3" };
short          rwm_sbp = -1;                            /* 0x44f15 */
short          rwm_irq = -1;                            /* 0x44f17 */
short          rwm_dma = -1;                            /* 0x44f19 */
char          *dma_channel_strs[3] = { "/DMA:0", "/DMA:1", "/DMA:3" };
char          *sb_address_strs[8] = { "/SBP:210", "/SBP:220", "/SBP:230", "/SBP:240", "/SBP:250",
                                      "/SBP:260", "/SBP:270", "/SBP:280" };
char          *irq_strs[5] = { "/IRQ:2", "/IRQ:3", "/IRQ:5", "/IRQ:7", "/IRQ:10" };

/* ---- _BSS 0x52e60-0x534f3, not laid out here yet ---------------------------------------------- */

static char    newfilename[200];                        /* 0x53000 */
char    op[768];                                /* 0x530c8: not used here; the type is a guess, the size is not */
char    buffer2[144];                            /* 0x533c8 */
char    buffer1[144];                            /* 0x53458 */
char   *screen;                                 /* 0x534e8: not used here */
short   rwm_volume2;                             /* 0x534ec */
short   rwm_volume1;                             /* 0x534ee */
short   rwm_volume_setp;                         /* 0x534f0 */
short   rwm_geluid;                              /* 0x534f2 */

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

int     last_choice_track[4];                    /* 0x52e60 */
int     snd_fx2[100];                            /* 0x52e70 */

int search_sound_string(char *name)
{
    int i;
    for (i = 0; i < 100; i++)
        if (stricmp(name, snd_filenames[i]) == 0)
            return snd_fx2[i];
    return -1;
}

/* ---- 0x100ae -------------------------------------------------------------------------------- */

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

/* ---- 0x100f1 -------------------------------------------------------------------------------- */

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

/* ---- 0x10134 -------------------------------------------------------------------------------- */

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

/* ---- 0x10177 -------------------------------------------------------------------------------- */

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

/* ---- 0x1023d -------------------------------------------------------------------------------- */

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

/* ---- 0x10303 -------------------------------------------------------------------------------- */

int sound_ok(void);

int check_track(int track)
{
    if (sound_ok()) {
        if (track < 0 || track >= 4)
            fatal_exit("%s(%d): track out of bounds %d (0..4)\n", "sndman.c", 155, track);
        if (last_choice_track[track] != -1 && track_busyp(track))
            return 0;
    }
    return 1;
}

/* ---- 0x10350 -------------------------------------------------------------------------------- */

int play_track(int track, int sample, int vol)
{
    if (!sound_ok())
        return 0;
    if (track < 0 || track >= 4)
        fatal_exit("%s(%d): track out of bounds %d (0..4)\n", "sndman.c", 173, track);
    if (sample < 0 || sample >= 100)
        fatal_exit("%s(%d): sample index out of bounds %d (0..%d)\n", "sndman.c", 176, sample, 99);
    if (last_choice_track[track] != -1 && !check_track(track))
        return 0;
    last_choice_track[track] = sample;
    play_sound_fx(track, sample, (unsigned char)vol);
    return 1;
}

/* ---- 0x103d1 -------------------------------------------------------------------------------- */

int install_sound_manager(int argc, char **argv)
{
    int irq, dma, port, i, err;

    for (i = 0; i < 4; i++)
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
    max_tracks = 2;
    if (fast_snd_init(2, 100, snd_fx2, snd_filenames, 0))
        fatal_exit("Soundblaster initialisatie fout. Probeer andere instellingen!");
    debugmsg("init done\n");
    mixer_master_volume(0xcc);
    mixer_midi_volume(0);
    mixer_cd_volume(0);
    mixer_voice_volume(0xff);
    sound_install_ok = 1;
    return 0;
}

/* ---- 0x10619 -------------------------------------------------------------------------------- */

int sound_ok(void)
{
    return sound_install_ok;
}

/* ---- 0x1061f -------------------------------------------------------------------------------- */

int init_animation(void)
{
    if (init_anims())
        return 0;
    if (use_menu_cfg_anims())
        return 0;
    RESET_ANIM_BASE();
    return 1;
}

/* ---- 0x10648 -------------------------------------------------------------------------------- */

int init_mouse(short n)
{
    SET_MOUSE_ANIM(n);
    return 1;
}

/* ---- 0x10654 -------------------------------------------------------------------------------- */

void __pascal INIT_TEST(int argc, char **argv)
{
    debug_file_ok = check_arg_strs("/DEBUG", argc, argv) != 0;
    locate_cd_rom(0, "intro.img");
    set_fg_video_mode(25);
    if (check_arg_strs("/V", argc, argv))
        set_fg_driver(1);
    INIT_XVGA_LIB(640, 480);
    init_fileio(file_path(buffer1, "reken.ind"), file_path(buffer2, "reken.img"));
    load_pcx_file("wachten.pcx", 15);
    xvga_store_screen();
    init_snd_fileio(file_path(buffer1, "rekensnd.ind"), file_path(buffer2, "rekensnd.img"));
    if (load_ascii_set(set1))
        fatal_exit("unable to create ascii set");
    if (load_ascii_set(set2))
        fatal_exit("unable to create ascii set");
    if (load_ascii_set(set3))
        fatal_exit("unable to create ascii set");
    SET_CURRENT_ASCII_SET(set1);
    SET_ASCII_FG_COLOR(254);
    SET_ASCII_BK_COLOR(255);
    SET_ASCII_COLOR(201, 0);
    SET_CURRENT_ASCII_SET(set2);
    SET_ASCII_FG_COLOR(254);
    SET_ASCII_BK_COLOR(255);
    SET_ASCII_COLOR(201, 0);
    SET_CURRENT_ASCII_SET(set3);
    SET_ASCII_FG_COLOR(254);
    SET_ASCII_BK_COLOR(255);
    SET_ASCII_COLOR(201, 0);
    TOGGLE_MSG_COLORS(0);
    debugmsg("Init sound manager.\n");
    install_sound_manager(argc, argv);
    debugmsg("Init sound manager ok.\n");
    init_animation();
    init_mouse(0);
}

/* ---- 0x1082d -------------------------------------------------------------------------------- */

void setsrand(void)
{
    struct tm now;
    time_t t;

    t = time(NULL);
    _localtime(&t, &now);
    srand(now.tm_sec);
}

/* ---- 0x10864 -------------------------------------------------------------------------------- */

/* G3..G8 and M1..M4 pick the groep and the module by hand. currentgroep holds groep 6, 7 and 8 as
   0, 1 and 2. */
void main(int argc, char **argv)
{
    if (!check_arg_strs("/DAVILEX", argc, argv)) {
        printf("\xda\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xb7\n");
        printf("\xb3                                  Redcats Razende Reken Race                 \xba\n");
        printf("\xb3                                 (c) 1996 Davilex Software BV                \xba\n");
        printf("\xd4\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xbc\n");
        printf("\n \n U kunt het spel opstarten door RACE in te typen en op [Enter] te drukken.\n");
        printf("\n \n Veel plezier !\n");
        exit(0);
    }
    INIT_TEST(argc, argv);
    xvga_clear_screen(0);
    if (check_arg_strs("/M", argc, argv))
        set_fg_mouse(0);
    setsrand();
    loadstatus();
    currentmodule = get_next_module();
    if (currentmodule == 4 && currentgroep == 3)
        currentmodule = 3;
    if (check_arg_strs("G3", argc, argv))
        currentgroep = 3;
    if (check_arg_strs("G4", argc, argv))
        currentgroep = 4;
    if (check_arg_strs("G5", argc, argv))
        currentgroep = 5;
    if (check_arg_strs("G6", argc, argv))
        currentgroep = 0;
    if (check_arg_strs("G7", argc, argv))
        currentgroep = 1;
    if (check_arg_strs("G8", argc, argv))
        currentgroep = 2;
    if (check_arg_strs("M1", argc, argv))
        currentmodule = 1;
    if (check_arg_strs("M2", argc, argv))
        currentmodule = 2;
    if (check_arg_strs("M3", argc, argv))
        currentmodule = 3;
    if (check_arg_strs("M4", argc, argv))
        currentmodule = 4;
    switch (currentmodule) {
    case 1:
        initmodule1();
        genereermodule1som();
        break;
    case 2:
        initmodule2();
        genereermodule2som();
        break;
    case 3:
        initmodule3();
        genereermodule3som();
        break;
    case 4:
        initmodule4();
        genereermodule4som();
        break;
    default:
        DO_USER_EXIT(42);
    }
    savestatus();
    DO_USER_EXIT(40);
}
