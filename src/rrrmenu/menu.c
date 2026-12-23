/* menu.c (our name): 0x1099b-0x121b2, the menu itself, the control screen and the high-score screen. One source file:
   its functions share their endings (0x119c5). */

#include "rrrmenu.h"

/* ---- _DATA 0x45244-0x4561a ------------------------------------------------------------------- */

/* key = scancode: S start, R world, P report, B controls, G sound, E end, 3-8 groep */
struct button  menu_buttons[13] = {                     /* 0x45244 */
    { 1, 0, 5, 31, 1, 22, 105, 133, 216, 0, 0 },
    { 1, 0, 5, 19, 1, 360, 162, 632, 418, 0, 0 },
    { 1, 0, 5, 25, 1, 181, 103, 253, 224, 0, 0 },
    { 1, 0, 5, 48, 1, 26, 268, 157, 431, 0, 0 },
    { 1, 0, 5, 34, 1, 177, 301, 255, 425, 0, 0 },
    { 1, 0, 5, 18, 1, 561, 436, 628, 464, 0, 0 },
    { 1, 0, 5, 4, 1, 342, 108, 378, 144, 0, 0 },
    { 1, 0, 5, 5, 1, 392, 108, 428, 144, 0, 0 },
    { 1, 0, 5, 6, 1, 442, 108, 478, 144, 0, 0 },
    { 1, 0, 5, 7, 1, 492, 108, 528, 144, 0, 0 },
    { 1, 0, 5, 8, 1, 542, 108, 578, 144, 0, 0 },
    { 1, 0, 5, 9, 1, 592, 108, 628, 144, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }
};
int            f45362[30] = {                           /* 0x45362: never used */
    1, 2, 0, 3, 0, 4, 0, 5, 6, 0, 7, 8, 9, 10, 0, 11,
    12, 0, 13, 14, 15, 0, 16, 17, 18, 19, 20, 21, 22, 23
};
int            key_no = 0;                              /* 0x453da: which key bediening_screen asks */
int            f453de = 0;                              /* 0x453de: flips with the world, never read */
struct key {                                            /* 0x453e2 */
    int   code;                                         /* scancode */
    char *name;
}              key_names[46] = {
    { 1, "       " }, { 30, "A      " }, { 48, "B      " }, { 46, "C      " },
    { 32, "D      " }, { 18, "E      " }, { 33, "F      " }, { 34, "G      " },
    { 35, "H      " }, { 23, "I      " }, { 36, "J      " }, { 37, "K      " },
    { 38, "L      " }, { 50, "M      " }, { 49, "N      " }, { 24, "O      " },
    { 25, "P      " }, { 16, "Q      " }, { 19, "R      " }, { 31, "S      " },
    { 20, "T      " }, { 22, "U      " }, { 47, "V      " }, { 17, "W      " },
    { 45, "X      " }, { 21, "Y      " }, { 44, "Z      " }, { 79, "End    " },
    { 80, "Omlaag " }, { 81, "PgDn   " }, { 75, "Links  " }, { 76, "5      " },
    { 77, "Rechts " }, { 71, "HOME   " }, { 72, "Omhoog " }, { 73, "PgUp   " },
    { 82, "INS    " }, { 83, "DEL    " }, { 57, "SPATIE " }, { 28, "ENTER  " },
    { 42, "L SHIFT" }, { 54, "R SHIFT" }, { 29, "CTRL   " }, { 56, "ALT    " },
    { 58, "CAPS LK" }, { 15, "TAB    " }
};
int            menu_world = 0;                          /* 0x45552 */
int            menu_geluid = 3;                         /* 0x45556: 0 off, 1 effects, 3 effects and music */
int            menu_joystick = 0;                       /* 0x4555a */
int            menu_groep = 0;                          /* 0x4555e: groep - 3 */
int            f45562 = 0;
int            text_colour = 0;                         /* 0x45566 */
int            font_clear = 0;                          /* 0x4556a */
struct {
    int fg, bk;
}              text_colours[4] = { { 253, 254 }, { 249, 250 }, { 247, 248 }, { 251, 252 } };
int            world_som[6][4] = {                      /* 0x4558e: the kinds of sums a world has */
    { 1, 0, 1, 0 }, { 0, 1, 1, 0 }, { 1, 1, 1, 0 },
    { 1, 0, 1, 1 }, { 0, 1, 1, 1 }, { 1, 1, 1, 1 }
};
struct button  high_buttons[2] = {                      /* 0x455ee */
    { 1, 0, 5, 28, 1, 0, 0, 639, 479, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }
};

int     key_choice[6];                                  /* 0x5247c: indices into key_names */

/* ---- 0x1099b -------------------------------------------------------------------------------- */

/* start_order and the points of a new world */
void world_reset(void)
{
    overdracht.damage = 100;
    overdracht.start_order[0] = 0;
    overdracht.start_order[1] = 2;
    overdracht.start_order[2] = 4;
    overdracht.f208[0] = 0;
    overdracht.f208[1] = 0;
    overdracht.f208[2] = 0;
    overdracht.points[0] = 0;
    overdracht.points[1] = 0;
    overdracht.points[2] = 0;
    save_overdracht();
}

/* ---- 0x10a04 -------------------------------------------------------------------------------- */

void font_bk_set(void)
{
    if (font_clear == 0)
        SET_ASCII_COLOR(0, 255);
    if (font_clear == 1)
        SET_ASCII_COLOR(169, 255);
}

/* ---- 0x10a38 -------------------------------------------------------------------------------- */

void font_bk_black(void)
{
    if (font_clear != 0) {
        SET_ASCII_COLOR(255, 0);
        font_clear = 0;
    }
}

/* ---- 0x10a5e -------------------------------------------------------------------------------- */

void font_bk_clear(void)
{
    if (font_clear != 1) {
        SET_ASCII_COLOR(0, 255);
        font_clear = 1;
    }
}

/* ---- 0x10a84 -------------------------------------------------------------------------------- */

void set_text_colour(int n)
{
    if (n == text_colour)
        return;
    SET_ASCII_COLOR(text_colours[text_colour].fg, text_colours[n].fg);
    SET_ASCII_COLOR(text_colours[text_colour].bk, text_colours[n].bk);
    text_colour = n;
}

/* ---- 0x10add -------------------------------------------------------------------------------- */

/* wait for a key that is not chosen yet; its index in key_names (0: Esc) */
int key_wait(void)
{
    int i, j, ok;

    for (;;) {
        for (i = 0; i < 46; i++) {
            if (KEYISPRESSED(key_names[i].code)) {
                ok = 1;
                for (j = 0; j < key_no; j++)
                    if (key_names[i].code == key_names[key_choice[j]].code)
                        ok = 0;
                if (ok)
                    return i;
            }
        }
    }
}

/* ---- 0x10b4f -------------------------------------------------------------------------------- */

/* play a sound effect of the menu, over the one before */
int menu_sound(int sample, int wait)
{
    int off = menu_geluid == 0;

    if (off)
        return 0;
    if (!check_track(menu_track))
        stop_track_fx(menu_track);
    sample = play_track(menu_track, sample, 64);
    if (wait && sound_install_ok)
        while (!check_track(menu_track))
            ;
    return sample;
}

/* ---- 0x10bb9 -------------------------------------------------------------------------------- */

void draw_groep_off(void)
{
    blt_char(xvga_buffer_screen, xvga_mem_images[xvga_anims[1].steps[menu_groep].frame].img, menu_groep * 50 + 342, 108, 36, 36);
}

/* ---- 0x10bfe -------------------------------------------------------------------------------- */

void draw_groep_on(void)
{
    blt_char(xvga_buffer_screen, xvga_mem_images[xvga_anims[0].steps[menu_groep].frame].img, menu_groep * 50 + 342, 108, 36, 36);
}

/* ---- 0x10c18 -------------------------------------------------------------------------------- */

/* the world and its exercises; the next one in another colour */
void draw_race_panel(int on, int lijst)
{
    int y = 265;
    int first = 1;
    int next = peek_next_module(menu_world, menu_groep + 3);
    int i;

    if (on)
        set_text_colour(0);
    else
        set_text_colour(1);
    pixel_printf(380, 205, "%d:", menu_world + 1);
    pixel_printf(420, 205, racenames[menu_world]);
    if (on) {
        if (!lijst)
            set_text_colour(1);
        else
            set_text_colour(3);
    } else
        set_text_colour(0);
    if (lijst) {
        for (i = 0; i < 4; i++) {
            if (world_som[menu_world][i]) {
                if ((i + 1 == next && overdracht.world == menu_world) || (first && overdracht.world != menu_world)) {
                    set_text_colour(1);
                    first = 0;
                }
                if (i == 3 && menu_groep < 1)
                    pixel_printf(400, y, "%s", somnaam[i - 1]);
                else
                    pixel_printf(400, y, "%s", somnaam[i]);
                y += 30;
            }
        }
        while (y < 360) {
            pixel_printf(400, y, somnaam[4]);
            y += 30;
        }
    }
}

/* ---- 0x10d67 -------------------------------------------------------------------------------- */

void draw_bediening(void)
{
    int n = xvga_anims[2].steps[menu_joystick ? 0 : xvga_anims[2].n - 1].frame;
    unsigned char *img = xvga_mem_images[n].img;

    blt_char(xvga_buffer_screen, img, 26, 270, xvga_mem_images[n].w, xvga_mem_images[n].h);
}

/* ---- 0x10db8 -------------------------------------------------------------------------------- */

void draw_geluid(void)
{
    int n;
    unsigned char *img;

    if (sound_ok()) {
        switch (menu_geluid) {
        case 0:
            n = xvga_anims[7].steps[0].frame;
            break;
        case 3:
            n = xvga_anims[5].steps[0].frame;
            break;
        case 1:
            n = xvga_anims[6].steps[0].frame;
            break;
        }
    } else
        n = xvga_anims[7].steps[0].frame;
    img = xvga_mem_images[n].img;
    blt_char(xvga_buffer_screen, img, 176, 300, xvga_mem_images[n].w, xvga_mem_images[n].h);
}

/* ---- 0x10e2d -------------------------------------------------------------------------------- */

void world_flash(void)
{
    int i;

    SET_MOUSE_OFF();
    for (i = 0; i < 20; i++) {
        draw_race_panel(i % 2, 1);
        WAITMILLISEC(10);
    }
    SET_MOUSE_ON();
}

/* ---- 0x10e69 -------------------------------------------------------------------------------- */

void menu_init(int start)
{
    ACTIVATE_BUTTONS(menu_buttons);
    if (start) {
        menu_geluid = overdracht.sound;
        menu_groep = overdracht.groep - 3;
        menu_joystick = overdracht.joystick;
        menu_world = overdracht.world;
        strcpy(player_name, overdracht.names[0]);
        if (player_name[0] == 0)
            strcpy(player_name, "RedCat");
        xvga_do_screen_update();
    } else
        SET_MOUSE_OFF();
    debugmsg("Sound: %d, Track: %d, Module: %d, Group: %d, Joystick: %d\r\n", menu_geluid, menu_world, overdracht.stage, menu_groep, menu_joystick);
    draw_race_panel(1, 0);
    if (start) {
        if (first_run) {
            if (new_overdracht || !name_list())
                name_type();
            SET_CURRENT_ASCII_SET(set2);
            font_bk_black();
            font_bk_black();
        }
        SET_MOUSE_ANIM(8);
    }
    draw_bediening();
    draw_geluid();
    draw_groep_on();
    SET_MOUSE_ON();
    xvga_do_screen_update();
    if ((!first_run || f45562) && overdracht.race_done) {
        if (peek_next_module(menu_world, menu_groep + 3) == -1) {
            menu_world = (menu_world + 1) % 6;
            overdracht.stage = 0;
            overdracht.world = menu_world;
            world_reset();
            world_flash();
        }
        draw_race_panel(1, 1);
    }
    if (first_run && start) {
        SET_MOUSE_OFF();
        menu_sound(10, 0);
        while (!check_track(menu_track)) {
            if (KEYISPRESSED(1)) {
                while (KEYISPRESSED(1))
                    ;
                stop_track_fx(menu_track);
                break;
            }
        }
        SET_MOUSE_ON();
    }
}

/* ---- 0x11056 -------------------------------------------------------------------------------- */

/* the first n steps of an animation (all when n < 1), forwards (dir 1) or backwards (-1) */
void play_anim(int x, int y, int anim, int dir, int n)
{
    int i, end; int begin;
    int f;
    unsigned char *img;

    begin = 0;
    end = n > 0 ? n : xvga_anims[anim].n;
    if (dir < 0) {
        end = -1;
        begin = n > 0 ? n - 1 : xvga_anims[anim].n - 1;
    }
    SET_MOUSE_OFF();
    for (i = begin; i != end;) {
        f = xvga_anims[anim].steps[i].frame;
        img = xvga_mem_images[f].img;
        blt_char(xvga_buffer_screen, img, x, y, xvga_mem_images[f].w, xvga_mem_images[f].h);
        xvga_do_screen_update();
        i += dir;
        WAITMILLISEC(1);
    }
    SET_MOUSE_ON();
}

/* ---- 0x1111a -------------------------------------------------------------------------------- */

/* wait for the release of a joystick button; which one (3: Esc) */
int joystick_button(int joy)
{
    if (KEYISPRESSED(1)) {
        while (KEYISPRESSED(1))
            ;
        return 3;
    }
    if (fg_button(joy) & 1) {
        while (fg_button(joy) & 1)
            ;
        return 1;
    }
    if (fg_button(joy) & 2) {
        while (fg_button(joy) & 2)
            ;
        return 2;
    }
    return 0;
}

/* ---- 0x1118f -------------------------------------------------------------------------------- */

/* calibrate the joystick or choose the keys; 0 when given up */
int bediening_screen(void)
{
    int joy = 1;
    int ok = 1;
    int cx, cy, b;
    int b1, down, b2, left, up, right;

    set_text_colour(0);
    if (joystick1_ok)
        joy = 1;
    if (joystick2_ok)
        joy = 2;
    SET_MOUSE_OFF();
    if (menu_joystick) {
        load_pcx_file("menujoy.pcx", 15);
        xvga_store_screen();
        pixel_printf(201, 202, "Centreer de joystick       ");
        pixel_printf(201, 222, "en druk op een             ");
        pixel_printf(201, 242, "button...                  ");
        do {
            cx = fg_getxjoy(joy);
            cy = fg_getyjoy(joy);
            b = joystick_button(joy);
        } while (!b);
        if (b == 3)
            ok = 0;
        if (ok) {
            pixel_printf(201, 202, "Beweeg de joystick naar    ");
            pixel_printf(201, 222, "linksboven en druk op een  ");
            pixel_printf(201, 242, "button...                  ");
            do {
                left = (fg_getxjoy(joy) + cx) / 2;
                up = (fg_getyjoy(joy) + cy) / 2;
                b = joystick_button(joy);
            } while (!b);
            if (b == 3)
                ok = 0;
        }
        if (ok) {
            pixel_printf(201, 202, "Beweeg de joystick naar    ");
            pixel_printf(201, 222, "rechtsonder en druk op een ");
            pixel_printf(201, 242, "button...                  ");
            do {
                right = (fg_getxjoy(joy) + cx) / 2;
                down = (fg_getyjoy(joy) + cy) / 2;
                b = joystick_button(joy);
            } while (!b);
            if (b == 3)
                ok = 0;
        }
        if (ok) {
            pixel_printf(201, 202, "Druk op een knop voor het");
            pixel_printf(201, 222, "afschieten van een raket...");
            pixel_printf(201, 242, "                           ");
            do {
                b = joystick_button(joy);
            } while (!b);
            if (b == 3)
                ok = 0;
            b1 = b;
        }
        if (ok) {
            pixel_printf(201, 202, "Druk op een knop voor het");
            pixel_printf(201, 222, "gebruiken van een Turbo    ");
            pixel_printf(201, 242, "Boost...                   ");
            do {
                do {
                    b = joystick_button(joy);
                } while (!b);
                if (b == 3)
                    ok = 0;
            } while (b == b1 && ok);
            b2 = b;
        }
        if (!ok) {
            overdracht.joy[0] = -1;
            overdracht.joy[1] = -1;
            overdracht.joy[2] = -1;
            overdracht.joy[3] = -1;
            overdracht.joy[4] = -1;
            overdracht.joy[5] = -1;
            overdracht.f220 = -1;
            overdracht.f224 = -1;
            menu_joystick = 0;
        } else {
            pixel_printf(201, 322, "Joystick is ingesteld!       ");
            pixel_printf(201, 342, "Druk op [Enter]              ");
            overdracht.joy[0] = left;
            overdracht.joy[1] = up;
            overdracht.joy[4] = right;
            overdracht.joy[5] = down;
            overdracht.joy[2] = cx;
            overdracht.f220 = b1;
            overdracht.joy[3] = cy;
            overdracht.f224 = b2;
        }
    } else {
        load_pcx_file("menukey.pcx", 15);
        xvga_store_screen();
        key_no = 0;
        pixel_printf(201, 202, "Geef 1 voor 1 de toetsen voor");
        pixel_printf(201, 222, "Linksaf:                     ");
        if ((key_choice[key_no] = key_wait()) == 0)
            ok = 0;
        if (ok) {
            while (KEYISPRESSED(key_names[key_choice[key_no]].code))
                ;
            set_text_colour(1);
            pixel_printf(321, 222, "%s", key_names[key_choice[key_no]].name);
            set_text_colour(0);
            pixel_printf(201, 242, "Rechtsaf:                    ");
            key_no++;
            if ((key_choice[key_no] = key_wait()) == 0)
                ok = 0;
        }
        if (ok) {
            while (KEYISPRESSED(key_names[key_choice[key_no]].code))
                ;
            set_text_colour(1);
            pixel_printf(321, 242, "%s", key_names[key_choice[key_no]].name);
            set_text_colour(0);
            pixel_printf(201, 262, "Vooruit:                     ");
            key_no++;
            if ((key_choice[key_no] = key_wait()) == 0)
                ok = 0;
        }
        if (ok) {
            while (KEYISPRESSED(key_names[key_choice[key_no]].code))
                ;
            set_text_colour(1);
            pixel_printf(321, 262, "%s", key_names[key_choice[key_no]].name);
            set_text_colour(0);
            pixel_printf(201, 282, "Achteruit:                   ");
            key_no++;
            if ((key_choice[key_no] = key_wait()) == 0)
                ok = 0;
        }
        if (ok) {
            while (KEYISPRESSED(key_names[key_choice[key_no]].code))
                ;
            set_text_colour(1);
            pixel_printf(321, 282, "%s", key_names[key_choice[key_no]].name);
            set_text_colour(0);
            pixel_printf(201, 302, "Turbo Boost:                 ");
            key_no++;
            if ((key_choice[key_no] = key_wait()) == 0)
                ok = 0;
        }
        if (ok) {
            while (KEYISPRESSED(key_names[key_choice[key_no]].code))
                ;
            set_text_colour(1);
            pixel_printf(321, 302, "%s", key_names[key_choice[key_no]].name);
            set_text_colour(0);
            pixel_printf(201, 322, "Raket:                       ");
            key_no++;
            if ((key_choice[key_no] = key_wait()) == 0)
                ok = 0;
        }
        if (ok) {
            while (KEYISPRESSED(key_names[key_choice[key_no]].code))
                ;
            set_text_colour(1);
            pixel_printf(321, 322, "%s", key_names[key_choice[key_no]].name);
            set_text_colour(0);
            overdracht.keys[2] = key_names[key_choice[0]].code;
            overdracht.keys[3] = key_names[key_choice[1]].code;
            overdracht.keys[4] = key_names[key_choice[2]].code;
            overdracht.keys[5] = key_names[key_choice[3]].code;
            overdracht.keys[0] = key_names[key_choice[4]].code;
            overdracht.keys[1] = key_names[key_choice[5]].code;
            pixel_printf(201, 342, "Druk op [Enter]              ");
        }
    }
    if (!ok) {
        pixel_printf(201, 322, "Afgebroken!                  ");
        pixel_printf(201, 342, "Druk op [Enter]              ");
    }
    while (!KEYISPRESSED(28))
        ;
    while (KEYISPRESSED(28))
        ;
    load_pcx_file("menubs01.pcx", 15);
    xvga_store_screen();
    draw_groep_on();
    draw_bediening();
    draw_geluid();
    draw_race_panel(1, 1);
    SET_MOUSE_ON();
    return ok;
}

/* ---- 0x119cc -------------------------------------------------------------------------------- */

/* the high-score screen, twice over for a shadow */
void einde_film(void)
{
    char regel[100];
    int i;

    high_load();
    SET_MOUSE_OFF();
    load_pcx_file("highscor.pcx", 15);
    xvga_store_screen();
    font_bk_set();
    set_text_colour(1);
    for (i = 0; i < 10; i++) {
        strcpy(regel, "                                        %3d  ");
        sprintf(regel + 2, "%s", high[i].name);
        regel[strlen(high[i].name) + 2] = ' ';
        sprintf(regel + 21, "%s", racenames[high[i].world]);
        regel[strlen(racenames[high[i].world]) + 21] = ' ';
        pixel_printf(51, i * 30 + 101, regel, high[i].score);
    }
    set_text_colour(0);
    for (i = 0; i < 10; i++) {
        strcpy(regel, "                                        %3d  ");
        sprintf(regel + 2, "%s", high[i].name);
        regel[strlen(high[i].name) + 2] = ' ';
        sprintf(regel + 21, "%s", racenames[high[i].world]);
        regel[strlen(racenames[high[i].world]) + 21] = ' ';
        pixel_printf(50, i * 30 + 100, regel, high[i].score);
    }
    if (music_on && (menu_geluid & 2)) {
        if (!check_track(music_track))
            stop_track_fx(music_track);
        play_track(music_track, 9, 64);
    }
    SET_MOUSE_ON();
    ACTIVATE_BUTTONS(high_buttons);
    do
        handle_mouse();
    while (!KEYISPRESSED(28) && !KEYISPRESSED(18));
    while (KEYISPRESSED(28) || KEYISPRESSED(18))
        ;
}

/* ---- 0x11bf7 -------------------------------------------------------------------------------- */

/* the menu until S (1) or E (0) */
int menu_loop(void)
{
    int mx, my;
    int groep = -1;
    int oldx = -1, oldy = -1;
    int start = 0;
    int idle = 0;
    int timeout = rand() % 10000 + 20000;

    ACTIVATE_BUTTONS(menu_buttons);
    for (;;) {
        xvga_get_mouse_pos(&mx, &my);
        if (oldx == mx && oldy == my) {
            if (++idle == timeout) {
                play_anim(22, 94, 4, 1, -1);
                idle = 0;
                timeout = rand() % 10000 + 20000;
            }
        } else {
            oldx = mx;
            oldy = my;
            idle = 0;
        }
        if (music_on && (menu_geluid & 2) && check_track(music_track))
            play_track(music_track, 6, 64);
        handle_mouse();
        if (KEYISPRESSED(18)) {
            while (KEYISPRESSED(18))
                ;
            menu_sound(3, 1);
            break;
        }
        if (KEYISPRESSED(28) || KEYISPRESSED(31)) {
            while (KEYISPRESSED(28) || KEYISPRESSED(31))
                ;
            menu_sound(2, 0);
            start = 1;
            play_anim(22, 94, 3, 1, -1);
            break;
        }
        if (KEYISPRESSED(19)) {
            while (KEYISPRESSED(19))
                ;
            menu_world = (menu_world + 1) % 6;
            f453de ^= 1;
            menu_sound(7, 0);
            draw_race_panel(1, 1);
        } else if (KEYISPRESSED(25)) {
            while (KEYISPRESSED(25))
                ;
            menu_sound(4, 0);
            rapport_screen();
            load_pcx_file("menubs01.pcx", 15);
            xvga_store_screen();
            menu_init(0);
            draw_race_panel(1, 1);
        } else if (KEYISPRESSED(48)) {
            while (KEYISPRESSED(48))
                ;
            menu_sound(5, 0);
            if (joystick1_ok || joystick2_ok) {
                menu_joystick ^= 1;
                if (menu_joystick) {
                    play_anim(26, 270, 2, -1, -1);
                    if (!bediening_screen()) {
                        menu_joystick = 0;
                        menu_sound(5, 0);
                        play_anim(26, 270, 2, 1, -1);
                    }
                } else {
                    if (joystick1_ok || joystick2_ok)
                        play_anim(26, 270, 2, 1, -1);
                    if (!bediening_screen()) {
                        if (joystick1_ok || joystick2_ok) {
                            menu_joystick = 1;
                            menu_sound(5, 0);
                            play_anim(26, 270, 2, -1, -1);
                        }
                    }
                }
            } else
                bediening_screen();
        } else if (KEYISPRESSED(34)) {
            while (KEYISPRESSED(34))
                ;
            switch (menu_geluid) {
            case 0:
                menu_geluid = 3;
                play_anim(176, 300, 7, 1, -1);
                break;
            case 3:
                menu_geluid = 1;
                if (!check_track(music_track))
                    stop_track_fx(music_track);
                play_anim(176, 300, 5, 1, -1);
                break;
            case 1:
            case 2:
                menu_geluid = 0;
                if (!check_track(music_track))
                    stop_track_fx(music_track);
                if (!check_track(menu_track))
                    stop_track_fx(menu_track);
                play_anim(176, 300, 6, 1, -1);
                break;
            }
        } else if (KEYISPRESSED(4)) {
            groep = 0;
        } else if (KEYISPRESSED(5)) {
            groep = 1;
        } else if (KEYISPRESSED(6)) {
            groep = 2;
        } else if (KEYISPRESSED(7)) {
            groep = 3;
        } else if (KEYISPRESSED(8)) {
            groep = 4;
        } else if (KEYISPRESSED(9)) {
            groep = 5;
        } else if (groep != menu_groep) {
            if (groep > -1) {
                menu_sound(1, 0);
                SET_MOUSE_OFF();
                draw_groep_off();
                menu_groep = groep;
                draw_groep_on();
                SET_MOUSE_ON();
            } else
                groep = menu_groep;
            draw_race_panel(1, 1);
        }
    }
    if (overdracht.world != menu_world) {
        overdracht.stage = 0;
        overdracht.world = menu_world;
        world_reset();
    }
    overdracht.groep = menu_groep + 3;
    overdracht.sound = menu_geluid;
    overdracht.joystick = menu_joystick;
    if (start)
        overdracht.race_done = 0;
    strcpy(overdracht.names[0], player_name);
    debugmsg("next module: %d\n", peek_next_module(menu_world, menu_groep + 3));
    if (!start) {
        einde_film();
        SET_MOUSE_OFF();
        buffer_play_smack(xvga_buffer_screen, "EINDANI2.SMK", 2);
        WAITMILLISEC(1000);
    }
    return start;
}
