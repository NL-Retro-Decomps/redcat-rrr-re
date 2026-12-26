/* main.c: 0x10010-0x11526, the game's first object. The original main.c #included sndman.c (the
   sound functions 0x10010-0x107f6 carry "sndman.c" in their messages, init_game onwards "main.c",
   and the CONST and _DATA run on unaligned across the seam: docs/research/discoveries.md); here both are
   one file. */

#include "rrr.h"

/* ---- _DATA 0x55400-0x55fb3, in address order (Watcom packs it, no alignment) ----------------- */

/* the two ascii sets: 1309 bytes each, the name first; load_ascii_set fills in the rest */
char           ascii_set12[sizeof(struct ascii_set)] = "ascii12.img";       /* 0x55400 */
char           ascii_set20[sizeof(struct ascii_set)] = "ascii20.img";       /* 0x5591d */

/* sndman.c's */
static char    CD_DIRECTORY[30] = "d:\\MOVIE";            /* 0x55e3a */
char          *snd_filenames[34] = {                        /* 0x55e58 */
    "shot.wav", "explo_m.wav", "ping_m.wav", "to_m.wav", "r_horn_m.wav", "rengine.wav",
    "bengine.wav", "sengine.wav", "crash1.wav", "crash2.wav", "big_expl.wav", "tune.wav",
    "tune_m.wav", "duhh.wav", "kick.wav", "slidcar.wav", "boost.wav", "turbo.wav", "boing.wav",
    "kick.wav", "firerock.wav", "bump2.wav", "putbom.wav", "rcow.wav", "yippee.wav",
    "cacsmash.wav", "r_yiha06.wav", "b_yiha14.wav", "s_yiha01.wav", "rcend.wav", "ti.wav",
    "start.wav", "tu.wav", "tropical.wav"
};
unsigned char  snd_volume = 0xaa;                       /* 0x55ee0 */
int            sound_install_ok = 0;                         /* 0x55ee1 */
short          sb_addresses[8] = { 0x210, 0x220, 0x230, 0x240, 0x250, 0x260, 0x270, 0x280 };
char          *env_add_strs[8] = { "A210", "A220", "A230", "A240", "A250", "A260", "A270", "A280" };
short          irq_nrs[5] = { 2, 3, 5, 7, 10 };         /* 0x55f15 */
char          *env_irq_strs[5] = { "I2", "I3", "I5", "I7", "I10" };
short          dma_channels[3] = { 0, 1, 3 };                /* 0x55f33 */
char          *env_dma_strs[3] = { "D0", "D1", "D3" };
short          rwm_sbp = -1;                          /* 0x55f45 */
short          rwm_irq = -1;                          /* 0x55f47 */
short          rwm_dma = -1;                          /* 0x55f49 */
char          *dma_channel_strs[3] = { "/DMA:0", "/DMA:1", "/DMA:3" };
char          *sb_address_strs[8] = { "/SBP:210", "/SBP:220", "/SBP:230", "/SBP:240", "/SBP:250",
                                "/SBP:260", "/SBP:270", "/SBP:280" };
char          *irq_strs[5] = { "/IRQ:2", "/IRQ:3", "/IRQ:5", "/IRQ:7", "/IRQ:10" };

/* main.c's */
int            lights_done = 0;                         /* 0x55f8b */
int            shot_no = 0;                             /* 0x55f8f */
int            finish_order[3] = { -1, -1, -1 };        /* 0x55f93 */
int            finish_count = 0;                        /* 0x55f9f */
int            finish_done[3] = { 0, 0, 0 };            /* 0x55fa3 */
int            camera_racer = 0;                        /* 0x55faf */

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
    for (i = 0; i < 34; i++)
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
            fatal_exit("%s(%d): track out of bounds %d (0..4)\n", "sndman.c", 157, track);
        if (tracks[track] != -1 && track_busyp(track))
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
        fatal_exit("%s(%d): track out of bounds %d (0..4)\n", "sndman.c", 176, track);
    if (sample < 0 || sample >= 34)
        fatal_exit("%s(%d): sample index out of bounds %d (0..%d)\n", "sndman.c", 179, sample, 33);
    if (tracks[track] != -1 && !check_track(track))
        return 0;
    tracks[track] = sample;
    play_sound_fx(track, sample, (unsigned char)vol);
    return 1;
}

/* ---- 0x103d1 -------------------------------------------------------------------------------- */

int play_fx(int sample, int dist)
{
    int vol, t;

    if (!sound_ok())
        return 0;
    if (dist < 1)
        dist = 1;
    vol = 1500 / dist * 64;
    if (vol > 64)
        vol = 64;
    else if (vol < 0)
        vol = 0;
    for (t = 1; t < 4; t++) {
        if (check_track(t)) {
            play_track(t, sample, vol);
            return 1;
        }
    }
    return 0;
}

/* ---- 0x1043a -------------------------------------------------------------------------------- */

int install_sound_manager(short argc, char **argv)
{
    int dma, port, irq, i, err;

    for (i = 0; i < 4; i++)
        tracks[i] = -1;
    if (check_arg_strs("/NOSOUND", argc, argv))
        return -1;
    if (check_arg_strs("/NS", argc, argv))
        return -1;
    load_sb_data("sb.ins");
    if (rwm_sbp == -1) {
        rwm_sbp = get_env_port();
        if (rwm_sbp == -1)
            return -1;
    }
    if (rwm_irq == -1) {
        rwm_irq = get_env_irq();
        if (rwm_irq == -1)
            return -1;
    }
    if (rwm_dma == -1) {
        rwm_dma = get_env_dma();
        if (rwm_dma == -1)
            return -1;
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
#ifdef PORT         /* rrr.h: only the last argument is one */
    set_mixer_frequency(11025);
#else
    set_mixer_frequency(34, snd_fx2, snd_filenames, 11025);
#endif
    max_tracks = 4;
    if (fast_snd_init(30, 34, snd_fx2, snd_filenames, 33)) {
        fatal_exit("Soundblaster initialisatie fout. Probeer andere instellingen!");
        exit(0);
    }
    debugmsg("init done\n");
    if (check_arg_strs("/VMIN", argc, argv)) {
        snd_volume = 0x33;
        debugmsg("Volume set to minimum\n");
    }
    if (check_arg_strs("/VLOW", argc, argv)) {
        snd_volume = 0x77;
        debugmsg("Volume set to low\n");
    }
    if (check_arg_strs("/VNORM", argc, argv)) {
        snd_volume = 0xaa;
        debugmsg("Volume set to normal\n");
    }
    if (check_arg_strs("/VMAX", argc, argv)) {
        snd_volume = 0xff;
        debugmsg("Volume set to maximum\n");
    }
    mixer_master_volume(snd_volume);
    mixer_midi_volume(0);
    mixer_cd_volume(0);
    mixer_voice_volume(0xff);
    sound_install_ok = 1;
    return 0;
}

/* ---- 0x10754 -------------------------------------------------------------------------------- */

int sound_ok(void)
{
    return sound_install_ok;
}

/* ---- 0x1075a -------------------------------------------------------------------------------- */

void make_screenshot(void)
{
    char name[16];
    disable_vb();
    sprintf(name, "screen%#2.2d.pcx", shot_no++);
    fg_makepcx(0, scr_x_size - 1, 0, scr_y_size - 1, name);
    if (shot_no > 99)
        shot_no = 0;
    enable_vb();
}

/* ---- 0x107c1 -------------------------------------------------------------------------------- */

void banner(void)
{
    printf("\xda\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xb7\n");
    printf("\xb3                                Redcats Razende Rekenrace V1.2               \xba\n");
    printf("\xb3                                 (c) 1997 Davilex Software BV                \xba\n");
    printf("\xd4\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xcd\xbc\n");
}

/* ---- 0x107f6 -------------------------------------------------------------------------------- */

void goodbye(void)
{
    printf("\n \n U kunt het spel opstarten door RCRACE in te typen en op [Enter] te drukken.\n");
    printf("\n \n Veel plezier !\n");
    exit(0);
}

/* ---- 0x10817 -------------------------------------------------------------------------------- */

void init_game(char **argv, int argc);
/* stack arguments, callee pops (ret 8), saves only ESI/EDI: race_main pushes argc, then argv */
#pragma aux init_game parm routine [] modify [eax ebx ecx edx];

/* main.c's own declaration of sndman.c's install_sound_manager: an int argc, which init_game passes without
   the movsx that sndman.c's short parameter gets (0x10a45) */
int main_sound_init(int argc, char **argv);
#pragma aux main_sound_init "sound_init_";

void init_game(char **argv, int argc)
{
    time_t t;

    view_size = 0;
    if (!check_arg_strs("/DAVILEX", argc, argv))
        goodbye();
    if (!check_arg_strs("/M", argc, argv))
        set_fg_mouse(0);
    debug_file_ok = check_arg_strs("/DEBUG", argc, argv) != 0;
    locate_cd_rom(0, "intro.img");
    view_tiles_w = 19;
    view_tiles_h = 10;
    if (check_arg_strs("/V", argc, argv))
        set_fg_driver(1);
    set_fg_video_mode(25);
    INIT_XVGA_LIB(640, 480);
    init_smack();
    init_fileio(file_path(buffer1, "rcs.ind"), file_path(buffer2, "rcs.img"));
    init_snd_fileio(file_path(buffer1, "sndrcs.ind"), file_path(buffer2, "sndrcs.img"));
    time(&t);
    srand(t);
    xvga_clear_screen(0);
    debugmsg("Loading palette.\n");
    load_pcx_file("wacht.pcx", 15);
    xvga_store_screen();
    debugmsg("Palette loaded and stored ok.\n");
    debugmsg("Loading trans-tables.\n");
    if (load_shade_tables("trans.dat")) {
        debugmsg("Load trans-tables failed, generating tables.\n");
        init_trans_tables();
        save_shade_tables("trans.dat");
        debugmsg("Trans-tables generated & saved ok.\n");
    } else {
        debugmsg("Trans-tables loaded ok.\n");
    }
    debugmsg("Loading ascii sets.\n");
    if (load_ascii_set(ascii_set12))
        fatal_exit("unable to create ascii set1");
    if (load_ascii_set(ascii_set20))
        fatal_exit("unable to create ascii set2");
    SET_CURRENT_ASCII_SET(ascii_set12);
    SET_ASCII_FG_COLOR(15);
    SET_ASCII_BK_COLOR(0);
    debugmsg("Ascii sets loaded ok.\n");
    load_overdracht();
    set_keys();
    debugmsg("Init sound manager.\n");
    if ((rrrio.sound & 1) && main_sound_init(argc, argv) == 0) {
        sound_enabled = 1;
        debugmsg("Init sound manager ok.\n");
    } else {
        sound_enabled = 0;
        debugmsg("Sound off.\n");
    }
    debugmsg("Alloc sprites.\n");
    if (alloc_xvga_sprites(306))
        fatal_exit("not enough memory for xvga sprites");
    debugmsg("Sprites alloc'd ok.\n");
    debugmsg("Alloc objects.\n");
    if (alloc_objects(306))
        fatal_exit("not enough memory for objects");
    debugmsg("Objects alloc'd ok.\n");
    map_no = get_current_track();
    if (map_no < 0 || map_no > 22) {
        map_no = rand() % 22;
        if (map_no < 0 || map_no > 22)
            fatal_exit("%s(%d) : Illegal ammount of maps in rrrio.inf: %d", "main.c", 270, map_no);
    }
    src_map = 1;
    debugmsg("Loading bakground map : %s and images track : %s\n", track_maps[map_no], track_imgs[map_no]);
    if (load_xvga_map(track_maps[map_no]))
        fatal_exit("not enough memory for foreground map file <%s>", track_maps[rrrio.world]);
    if (load_xvga_map_images_mem(track_imgs[map_no]))
        fatal_exit("not enough memory for foreground map file <'dirt.img'>");
    debugmsg("Map and images loaded ok.\n");
    debugmsg("Searching waypoints in map\n");
    if (find_waypoints())
        fatal_exit("Waypoint-search found missing waypoint!");
    else
        debugmsg("Waypoints search returned ok.\n");
    debugmsg("Init anims.\n");
    init_anims();
    debugmsg("use config.\n");
    if (load_object_anims())
        fatal_exit("memory overflow initialising anims.");
    RESET_ANIM_BASE();
    if (load_rc_drive_anims())
        fatal_exit("memory overflow initialising anims.");
    RESET_ANIM_BASE();
    debugmsg("RC Drive Anims initialised ok using %ld bytes. \n", mem_image_usage);
    if (load_bull_drive_anims())
        fatal_exit("memory overflow initialising anims.");
    RESET_ANIM_BASE();
    debugmsg("BULL Drive Anims initialised ok using %ld bytes. \n", mem_image_usage);
    if (load_muis_drive_anims())
        fatal_exit("memory overflow initialising anims.");
    RESET_ANIM_BASE();
    debugmsg("MUIS Drive Anims initialised ok using %ld bytes. \n", mem_image_usage);
    debugmsg("Direction tables initialised ok.\n");
    scroll_y = 0;
    scroll_x = 0;
    tile_y = 0;
    tile_x = 0;
    debugmsg("Init direction tables.\n");
    cos_sin_init();
    create_dir_table();
    turn_tbl_init();
    merge_tbl_init();
    debugmsg("Init objects.\n");
    clear_objects();
    init_objects();
    debugmsg("Objects initialised ok.\n");
    center_camera(0);
    debugmsg("Searching bonus objects in map\n");
    find_bonus_objects();
    debugmsg("Bonus search returned.\n");
    music_on = (!check_arg_strs("/NOMUSIC", argc, argv) && (rrrio.sound & 2)) ? 1 : 0;
    stereo = check_arg_strs("/STEREO", argc, argv);
    if (sound_enabled && first_track()) {
        debugmsg("Starting music.\n");
        play_track(0, 31, 64);
        do {
            if (KEYISPRESSED(0x1f)) {
                while (KEYISPRESSED(0x1f))
                    ;
                stop_track_fx(0);
                break;
            }
            if (KEYISPRESSED(0x01)) {
                while (KEYISPRESSED(0x01))
                    ;
                stop_track_fx(0);
                break;
            }
            if (KEYISPRESSED(0x1c)) {
                while (KEYISPRESSED(0x1c))
                    ;
                stop_track_fx(0);
                break;
            }
            if (KEYISPRESSED(0x39)) {
                while (KEYISPRESSED(0x39))
                    ;
                stop_track_fx(0);
                break;
            }
        } while (track_busyp(0));
    }
    load_pcx_file("racescr3.pcx", 15);
    debugmsg("Initialising dashboard.\n");
    draw_hud_counts();
    if (sound_enabled && music_on) {
        debugmsg("Starting music.\n");
        if (stereo) {
            debugmsg("playing stereo music\n");
            play_track(0, 11, 64);
            if (!track_busyp(0))
                music_on = 0;
        } else {
            debugmsg("playing mono music\n");
            play_track(0, 12, 64);
            if (!track_busyp(0))
                music_on = 0;
        }
    }
    debugmsg("exit init_game : %d,%d\n", view_tiles_w, view_tiles_h);
}

/* ---- 0x10eff -------------------------------------------------------------------------------- */

int finish_check(void)
{
    if (finished0 && !finish_done[0]) {
        finish_done[0] = 1;
        finish_order[finish_count] = 0;
        finish_count++;
    }
    if (finished2 && !finish_done[1]) {
        finish_done[1] = 1;
        finish_order[finish_count] = 2;
        finish_count++;
    }
    if (finished4 && !finish_done[2]) {
        finish_done[2] = 1;
        finish_order[finish_count] = 4;
        finish_count++;
    }
    if ((finish_count == 2 && finish_done[0]) || finish_count == 3) {
        if (!finish_done[1])
            finish_order[finish_count] = 2;
        else if (!finish_done[2])
            finish_order[finish_count] = 4;
        if (finish_order[0] < 0 || finish_order[1] < 0 || finish_order[2] < 0)
            fatal_exit("%s(%d) Finish line not complete!", "main.c", 441);
        debugmsg(" finishline 1 : %d 2 : %d 3 : %d\n", finish_order[0], finish_order[1], finish_order[2]);
        return 1;
    }
    return 0;
}

/* ---- 0x1103e -------------------------------------------------------------------------------- */

/* MATCH 2026-11-26 with two pointer locals: lamps 1, 2 and 5 through f, lamps 3 and 4 through g. One
   local for all five lamps leaves the fourth lamp's product in EAX (imul eax,eax,0xc; mov
   edx,[frames]) where the game has imul edx,eax,0xc; mov eax,[frames] - the 3-row SKIP that ~2400
   one-local spellings did not move (open question 33). Of the 52 ways to share locals among the five
   lamps (.work/probe/sl4), 26 match; which one the original used is not decided by the code. */
void start_lights(void)
{
    struct frame *f, *g;

    f = &xvga_mem_images[xvga_anims[0x56].steps[0].frame];
    blt_char(xvga_screen, f->img, 226, 50, f->w, f->h);
    WAITMILLISEC(1500);
    f = &xvga_mem_images[xvga_anims[0x56].steps[1].frame];
    blt_char(xvga_screen, f->img, 226, 50, f->w, f->h);
    play_track(1, 30, 64);
    WAITMILLISEC(1000);
    g = &xvga_mem_images[xvga_anims[0x56].steps[2].frame];
    blt_char(xvga_screen, g->img, 226, 50, g->w, g->h);
    play_track(1, 30, 64);
    WAITMILLISEC(1000);
    g = &xvga_mem_images[xvga_anims[0x56].steps[3].frame];
    blt_char(xvga_screen, g->img, 226, 50, g->w, g->h);
    play_track(1, 30, 64);
    WAITMILLISEC(1000);
    f = &xvga_mem_images[xvga_anims[0x56].steps[4].frame];
    blt_char(xvga_screen, f->img, 226, 50, f->w, f->h);
    play_track(1, 32, 64);
    WAITMILLISEC(500);
}

/* ---- 0x111e8 -------------------------------------------------------------------------------- */

/* The quit-after-finish fill (0x1138d..0x11481) is written with BOTH tests negated: `if
   (!finished2)` and inside each arm `if (!finished4)`. That is what puts the game's blocks where
   they are: the !finished2 && !finished4 arm falls through (0x113a0 order[1] = 2, jmp 0x11481), its
   inner else (order[2] = 2, jmp the quit = 0 at 0x1148b) sits out of line at 0x11462, and the
   finished2 arm at 0x1146e tests finished4 with `je` straight to the shared order[2] = 4. The two
   order[1] = 2 stores (0x113a0, 0x11477) stay separate - one jumps to the shared store, the other
   falls into it - while every positive-test spelling of the same behaviour merges them (794 bytes,
   11-14 rows). 72 spellings in .work/probe/mn: nested with both test polarities x 3 negation
   spellings, flat else-if arms, and if/else-if chains over the four cases in all 24 orders (best 823
   bytes, 18 rows). */
int main(int argc, char **argv)
{
    int quit = 0;
    int best = -1;
    int best_points = 0;
    int i;

    init_game(argv, argc);
    for (;;) {
        if (KEYISPRESSED(0x01) || KEYISPRESSED(0x1f)) {
            quit = 1;
            break;
        }
        if (KEYISPRESSED(0x3b))
            camera_racer = 0;
        if (KEYISPRESSED(0x3c))
            camera_racer = 2;
        if (KEYISPRESSED(0x3d))
            camera_racer = 4;
        if (switch_anims())
            fatal_exit("%s(%d) : Error switching anims", "main.c", 503);
        DO_OBJECT_ANIM_CYCLE();
        camera_follow(camera_racer);
        determine_object_order();
        joystick_to_keys();
        hud_update();
        MB_EXTRA_FAST_SCREEN_UPDATE(scroll_y % 40, scroll_x % 32);
        if (!lights_done) {
            start_lights();
            lights_done = 1;
        }
        if (finish_check()) {
            stop_track_fx(0);
            if (sound_enabled && music_on)
                play_track(0, 29, 64);
            do {
                DO_OBJECT_ANIM_CYCLE();
                camera_follow(0);
                determine_object_order();
                MB_EXTRA_FAST_SCREEN_UPDATE(scroll_y % 40, scroll_x % 32);
            } while (!check_track(0) && music_on && !KEYISPRESSED(0x01));
            break;
        }
        if (KEYISPRESSED(0x14))
            play_fx(4, 0);
        if (KEYISPRESSED(0x44) && KEYISPRESSED(0x2a) && KEYISPRESSED(0x1d))
            make_screenshot();
        if (sound_enabled && music_on) {
            if (stereo) {
                debugmsg("playing Stereo Music\n");
                play_track(0, 11, 64);
            } else {
                debugmsg("playing Stereo Music\n");
                play_track(0, 12, 64);
            }
        }
    }
    if (quit && finished0 && finish_done[0]) {
        if (!finished2) {
            if (!finished4) {
                finish_order[1] = 2;
                finish_order[2] = 4;
            } else {
                finish_order[2] = 2;
            }
        } else {
            if (!finished4) {
                finish_order[2] = 4;
            } else {
                finish_order[1] = 2;
                finish_order[2] = 4;
            }
        }
        quit = 0;
    }
    race_end(quit);
    if (quit)
        DO_USER_EXIT(42);
    high_score(rrrio.names[0], rrrio.points[0]);
    if (last_track()) {
        for (i = 0; i < 3; i++) {
            if (best_points < rrrio.points[i]) {
                best = i;
                best_points = rrrio.points[i];
            }
        }
        if (best >= 0 && best < 3)
            winner_film(best * 2);
    } else {
        podium(quit);
    }
    DO_USER_EXIT(43);
    debugmsg("do user_exit succeeded\n");
    return 43;
}
