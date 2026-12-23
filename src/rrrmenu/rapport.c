/* rapport.c (our name): 0x12673-0x12ab7, the report screen: per kind of sums the last mark, the average and a graph. */

#include "rrrmenu.h"

/* ---- _DATA 0x45914-0x45958 ------------------------------------------------------------------- */

int            rapport_x = 36;                          /* 0x45914 */
int            grafiek_x = 310;                         /* 0x45918 */
int            rapport_y[4] = { 111, 192, 274, 354 };   /* 0x4591c */
struct button  rapport_buttons[2] = {                   /* 0x4592c: T back */
    { 1, 0, 5, 20, 1, 561, 436, 628, 464, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }
};

/* ---- 0x12673 -------------------------------------------------------------------------------- */

void rapport_cijfer(int module, int laatste, int totaal)
{
    set_text_colour(2);
    pixel_printf(rapport_x, rapport_y[module], "%s", somnaam[module]);
    set_text_colour(0);
    pixel_printf(rapport_x, rapport_y[module] + 25, "Cijfer:%2d", laatste / 10);
    set_text_colour(1);
    pixel_printf(rapport_x + 120, rapport_y[module] + 25, "Totaal:%2d", totaal / 10);
}

/* ---- 0x12722 -------------------------------------------------------------------------------- */

/* 300 x 48 pixels: the percentages (colour 253) and their running average (249) */
void rapport_grafiek(int module)
{
    int n = module_count(module);
    int y, step, p, i, x;

    if (n) {
        step = 300 / n;
        while (step > 1 && n * step >= 300)
            step--;
        for (i = 0; i < 10; i++) {
            if (i == 5)
                fg_setcolor(64);
            else
                fg_setcolor(16);
            fg_move(grafiek_x, rapport_y[module] + 48 - i * 10 / 2);
            fg_draw(grafiek_x + 300, rapport_y[module] + 48 - i * 10 / 2);
        }
        if (step > 1) {
            fg_setcolor(16);
            for (i = 0; i <= n; i++) {
                fg_move(grafiek_x + i * step, rapport_y[module] + 48);
                fg_draw(grafiek_x + i * step, rapport_y[module]);
            }
        }
        p = get_first_perc(module);
        if (p != -1) {
            fg_setcolor(253);
            x = grafiek_x;
            fg_move(x, rapport_y[module] + 48);
            do {
                x += step;
                if (x - grafiek_x <= 300) {
                    y = rapport_y[module] + 48 - p / 2;
                    if (y < rapport_y[module])
                        y = rapport_y[module];
                    fg_draw(x, y);
                }
                p = get_next_perc();
            } while (p >= 0);
            x = grafiek_x;
            fg_move(x, rapport_y[module] + 48);
            fg_setcolor(249);
            for (i = 0; i < n; i++) {
                p = somdata_total_perc(module, i + 1);
                x += step;
                if (x - grafiek_x <= 300) {
                    y = rapport_y[module] + 48 - p / 2;
                    if (y < rapport_y[module])
                        y = rapport_y[module];
                    fg_draw(x, y);
                }
            }
            xvga_do_screen_update();
        }
    }
}

/* ---- 0x1294e -------------------------------------------------------------------------------- */

void rapport_naam(void)
{
    set_text_colour(2);
    pixel_printf(38, 438, "Rapport van");
    set_text_colour(0);
    pixel_printf(156, 438, "%s", player_name);
}

/* ---- 0x12990 -------------------------------------------------------------------------------- */

void rapport_screen(void)
{
    int i, laatste, totaal;

    load_pcx_file("rapport.pcx", 15);
    xvga_store_screen();
    ACTIVATE_BUTTONS(rapport_buttons);
    load_somdata(player_name);
    rapport_naam();
    for (i = 0; i < 4; i++) {
        laatste = somdata_perc(i);
        totaal = somdata_total_perc(i, -1);
        if (laatste > -1) {
            rapport_cijfer(i, laatste, totaal);
            rapport_grafiek(i);
        } else {
            set_text_colour(2);
            pixel_printf(rapport_x, rapport_y[i], "%s", somnaam[i]);
            set_text_colour(0);
            pixel_printf(rapport_x, rapport_y[i] + 25, "Nog niet gedaan");
        }
    }
    do {
        if (music_on && (menu_geluid & 2) && check_track(music_track))
            play_track(music_track, 6, 64);
        handle_mouse();
    } while (!KEYISPRESSED(20));
    while (KEYISPRESSED(20))
        ;
    menu_sound(3, 0);
}
