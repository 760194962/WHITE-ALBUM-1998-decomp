/* The gallery: the list of the pictures seen, and the screens to look at them.
 * cg_: the list; gal_: the picture behind; menu_: the first menu; ask_: yes or no; order_: how to sort;
 * note_: one line to be read; rates_: how much has been seen of whom; album_: one picture after the other.
 * Each screen has the same parts: clear, free, make, draw, redraw, light, mouse, keys, wait, run. */
#include "wa.h"
#include "font.h"
#include "game.h"
#include "day.h"
#include "effect.h"
#include "frame.h"
#include "line.h"
#include "weather.h"
#include "gallery.h"

// SYMBOL 0x406620 chara_load_to
// SYMBOL 0x43D020 g_shine_steps
// SYMBOL 0x43D110 g_cg_who_total
// SYMBOL 0x43D138 g_cg_who_h
// SYMBOL 0x43D1B8 g_cg_who_e
// SYMBOL 0x43D2B0 g_cg_who_b
// SYMBOL 0x43D3A0 g_menu_title
// SYMBOL 0x43D3A4 g_menu_title_y
// SYMBOL 0x43D3A8 g_menu_words
// SYMBOL 0x43D3C0 g_menu_words_y
// SYMBOL 0x43D478 g_ask_title
// SYMBOL 0x43D47C g_ask_title_y
// SYMBOL 0x43D480 g_ask_words
// SYMBOL 0x43D488 g_ask_words_y
// SYMBOL 0x43D4B8 g_order_title
// SYMBOL 0x43D4BC g_order_title_y
// SYMBOL 0x43D4C0 g_order_words
// SYMBOL 0x43D4E0 g_order_words_y
// SYMBOL 0x43D594 g_note_y
// SYMBOL 0x43D598 g_rates_words
// SYMBOL 0x43D5C0 g_rates_y
// SYMBOL 0x43D660 g_album_labels
// SYMBOL 0x43D670 g_album_labels_x
// SYMBOL 0x43D680 g_album_labels_y
// SYMBOL 0x43D690 g_album_who
// SYMBOL 0x43D6B8 g_album_kinds
// SYMBOL 0x43D6C8 g_album_words
// SYMBOL 0x43D6F0 g_album_words_x
// SYMBOL 0x43D718 g_album_words_y
// SYMBOL 0x43D740 g_album_grid
// SYMBOL 0x43D75C g_album_grid_row3
// SYMBOL 0x43D790 g_album_grid_x
// SYMBOL 0x43D7B8 g_album_grid_y
// SYMBOL 0x43F8B0 g_pal_hour
// SYMBOL 0x44E678 g_gal_shown
// SYMBOL 0x44E680 g_gal_chara
// SYMBOL 0x44E6B8 g_gal_pict
// SYMBOL 0x44E6F0 g_gal_caption
// SYMBOL 0x44E710 g_menu_at
// SYMBOL 0x44E714 g_menu_mx
// SYMBOL 0x44E718 g_menu_my
// SYMBOL 0x44E720 g_menu_lit
// SYMBOL 0x44E7B0 g_menu_plain
// SYMBOL 0x44E83C g_menu_shown
// SYMBOL 0x44E840 g_menu_now
// SYMBOL 0x44E844 g_menu_x0
// SYMBOL 0x44E848 g_menu_x1
// SYMBOL 0x44E850 g_menu_title_pic
// SYMBOL 0x44E86C g_menu_drawn
// SYMBOL 0x44E870 g_ask_at
// SYMBOL 0x44E874 g_ask_mx
// SYMBOL 0x44E878 g_ask_my
// SYMBOL 0x44E880 g_ask_lit
// SYMBOL 0x44E8B8 g_ask_plain
// SYMBOL 0x44E8F0 g_ask_shown
// SYMBOL 0x44E8F4 g_ask_now
// SYMBOL 0x44E8F8 g_ask_title_pic
// SYMBOL 0x44E918 g_ask_line
// SYMBOL 0x44E934 g_ask_drawn
// SYMBOL 0x44E938 g_order_at
// SYMBOL 0x44E93C g_order_mx
// SYMBOL 0x44E940 g_order_my
// SYMBOL 0x44E948 g_order_lit
// SYMBOL 0x44EA10 g_order_plain
// SYMBOL 0x44EAD4 g_order_now
// SYMBOL 0x44EAD8 g_order_x0
// SYMBOL 0x44EADC g_order_x1
// SYMBOL 0x44EAE0 g_order_title_pic
// SYMBOL 0x44EAFC g_order_shown
// SYMBOL 0x44EB00 g_order_drawn
// SYMBOL 0x44EB08 g_note_shown
// SYMBOL 0x44EB10 g_note_pic
// SYMBOL 0x44EB30 g_rates_shown
// SYMBOL 0x44EB38 g_rates_pics
// SYMBOL 0x44EC50 g_rates_words_pics
// SYMBOL 0x44ED68 g_album_date_pic
// SYMBOL 0x44ED84 g_album_row
// SYMBOL 0x44ED88 g_album_col
// SYMBOL 0x44ED8C g_album_at
// SYMBOL 0x44ED90 g_album_mx
// SYMBOL 0x44ED94 g_album_my
// SYMBOL 0x44ED98 g_album_number_pic
// SYMBOL 0x44EDB8 g_album_lit
// SYMBOL 0x44EEB8 g_album_plain
// SYMBOL 0x44EFB4 g_album_shown
// SYMBOL 0x44EFB8 g_album_kinds_pics
// SYMBOL 0x44F00C g_album_now
// SYMBOL 0x44F010 g_album_who_pics
// SYMBOL 0x44F128 g_album_labels_pics
// SYMBOL 0x44F198 g_album_drawn
// SYMBOL 0x46C680 g_cg
// SYMBOL 0x46FE04 g_cg_view
// SYMBOL 0x46FE08 g_cg_by
// SYMBOL 0x46FE0C g_cg_up
// SYMBOL 0x46FE10 g_cg_now
// SYMBOL 0x46FE14 g_cg_count
// SYMBOL 0x46FE18 g_cg_counts
// SYMBOL 0x46FE3C g_cg_kept_n
// SYMBOL 0x46FE40 g_cg_saved
// SYMBOL 0x47133C g_view_x

void cg_sort(int, int);
void chara_load_to(int, int);
extern int g_cg_who_total[];
extern int g_cg_who_h[];
extern int g_cg_who_e[];
extern int g_cg_who_b[];
extern int g_menu_title[];
extern int g_menu_title_y[];
extern int g_menu_words[];
extern int g_menu_words_y[];
extern int g_ask_title[];
extern int g_ask_title_y[];
extern int g_ask_words[];
extern int g_ask_words_y[];
extern int g_order_title[];
extern int g_order_title_y[];
extern int g_order_words[];
extern int g_order_words_y[];
extern int g_note_y;
extern int g_rates_words[];
extern int g_rates_y[];
extern int g_album_labels[];
extern int g_album_labels_x[];
extern int g_album_labels_y[];
extern int g_album_who[];
extern int g_album_kinds[];
extern int g_album_words[];
extern int g_album_words_x[];
extern int g_album_words_y[];
extern int g_album_grid_row3;
static int g_gal_shown;
static Pict g_gal_chara;
static Pict g_gal_pict;
static Layer g_gal_caption;
static int g_menu_at;
static int g_menu_mx;
static int g_menu_my;
static Layer g_menu_lit[5];
static Layer g_menu_plain[5];
static int g_menu_shown;
static int g_menu_now;
static int g_menu_x0;
static int g_menu_x1;
static Layer g_menu_title_pic[1];
static int g_menu_drawn;
static int g_ask_at;
static int g_ask_mx;
static int g_ask_my;
static Layer g_ask_lit[2];
static Layer g_ask_plain[2];
static int g_ask_shown;
static int g_ask_now;
static Layer g_ask_title_pic[1];
static Layer g_ask_line;
static int g_ask_drawn;
static int g_order_at;
static int g_order_mx;
static int g_order_my;
static Layer g_order_lit[7];
static Layer g_order_plain[7];
static int g_order_now;
static int g_order_x0;
static int g_order_x1;
static Layer g_order_title_pic[1];
static int g_order_shown;
static int g_order_drawn;
static int g_note_shown;
static Layer g_note_pic;
static int g_rates_shown;
static Layer g_rates_pics[10];
static Layer g_rates_words_pics[10];
static Layer g_album_date_pic;
static int g_album_row;
static int g_album_col;
static int g_album_at;
static int g_album_mx;
static int g_album_my;
static Layer g_album_number_pic;
static Layer g_album_lit[9];
static Layer g_album_plain[9];
static int g_album_shown;
static Layer g_album_kinds_pics[3];
static int g_album_now;
static Layer g_album_who_pics[10];
static Layer g_album_labels_pics[4];
static int g_album_drawn;
extern Cg g_cg[323];
extern int g_cg_view;
extern int g_cg_by;
extern int g_cg_up;
extern int g_cg_now;
extern int g_cg_count;
extern int g_cg_counts[];
extern int g_cg_kept_n;
extern int g_cg_saved;
extern int g_view_x;
extern int g_day_mday[];
extern int g_day_month[];
extern int g_day_wday[];
extern BYTE g_down;
extern BYTE g_held;
extern int g_mouse_x;
extern int g_mouse_y;
extern int g_part;
extern int g_scroll_y;
extern BYTE g_up;
extern char *g_wday_name[];
void input_take(BYTE *held, BYTE *down, BYTE *up);
extern short g_shine_steps[];
extern int g_album_grid[][5];
extern int g_album_grid_x[];
extern int g_album_grid_y[];
extern int g_pal_hour[];

void cg_clear(void);
void cg_update(void);
void cg_check(void);
int cg_count(int a1);
void menu_clear(void);
void menu_free(void);
void menu_draw(void);
void menu_run(void);
void ask_clear(void);
void ask_free(void);
void ask_draw(void);
int ask_run(int a1);
void order_clear(void);
void order_free(void);
void order_draw(void);
void order_run(void);
void note_clear(void);
void note_free(void);
void note_draw(void);
void note_run(int n);
void rates_clear(void);
void rates_free(void);
void rates_draw(void);
void rates_run(void);
void album_clear(void);
void album_free(void);
void album_number(void);
void album_date(void);
void album_draw(void);
void album_view(int n);
void album_run(void);
void album_full(void);

// FUNCTION 0x401470
void gal_clear(void)
{
    menu_clear();
    order_clear();
    ask_clear();
    note_clear();
    rates_clear();
    album_clear();
    pict_clear(&g_gal_pict);
    pict_clear(&g_gal_chara);
    layer_init(&g_gal_caption);
    g_gal_shown = 0;
}

// FUNCTION 0x4014C0
void gal_free(void)
{
    menu_free();
    order_free();
    ask_free();
    note_free();
    rates_free();
    album_free();
    pict_free(&g_gal_pict);
    pict_free(&g_gal_chara);
    layer_free(&g_gal_caption);
    g_gal_shown = 0;
}

// FUNCTION 0x401510
void gal_caption(void)
{
    char n[32];
    if (g_cg[g_cg_now].day < 120) {
        str_format(n, "%!d\214\216%!d\223\372%s\227\152\223\372", g_day_month[g_cg[g_cg_now].day], g_day_mday[g_cg[g_cg_now].day], g_wday_name[g_day_wday[g_cg[g_cg_now].day]]);
    } else {
        str_format(n, "\201\110\214\216\201\110\223\372\201\110\227\152\223\372");
    }
    text_draw(n, 0, 0, 1, 2, 24, &g_gal_caption, 1);
}

// FUNCTION 0x4015A0
void gal_caption_on(int a1)
{
    g_gal_caption.on = a1;
}

// FUNCTION 0x4015B0
void gal_dim(void)
{
    pal_fade_start();
    pal_mask_all(1);
    pal_mask_range(0, 6, 0);
    pal_tint_next(150, 1, 1, 1, 1);
    fade_next(1);
}

// FUNCTION 0x4015F0
void gal_light(void)
{
    pal_fade_start();
    pal_mask_all(1);
    pal_mask_range(0, 6, 0);
    fade_next(1);
}

// FUNCTION 0x401620
void gal_pict_free(void)
{
    snow_stop(0);
    rain_stop(0);
    blow_stop(0);
    pict_free(&g_gal_pict);
    pict_free(&g_gal_chara);
}

// FUNCTION 0x401660
void gal_back(int a1)
{
    gal_pict_free();
    pal_fade_start();
    pal_mask_all(1);
    pal_tint_next(255, 1, 1, 1, 1);
    fade_next(1);
    screen_show_clear(0);
    pict_load_n(&g_gal_pict, "wasys2.pak", "n2s2g%03d.grp", 1, 1);
    g_gal_pict.on = 1;
    pal_changed(1);
    pal_fade_start();
    pal_tint_next(255, 1, 1, 1, 1);
    fade_next(0);
    frame_show(-1, 0, 0, 0, 1, 0);
    pal_fade_start();
    pal_mask_range(0, 6, 0);
    pal_tint_next(150, 1, 1, 1, 1);
    pal_mask_range(0, 6, 1);
    fade_next(1);
}

// FUNCTION 0x401750
void gal_show(int a1, int a2)
{
    switch (a2) {
    case 2:
        gal_pict_free();
        frame_show(-1, 0, 0, 0, 1, 0);
        break;
    case 1:
        gal_pict_free();
        screen_show_clear(0);
        break;
    case 0:
        pal_fade_start();
        pal_mask_all(1);
        pal_tint_next(255, 1, 1, 1, 1);
        fade_next(1);
        gal_pict_free();
        screen_show_clear(0);
        gal_caption();
        break;
    }
    switch (((int *)a1)[2]) {
    case 2:
        pict_load_n(&g_gal_pict, "wabg.pak", "n2bg%04d.grp", ((int *)a1)[4], 1);
        g_gal_pict.on = 1;
        g_gal_pict.x = ((int *)a1)[9];
        g_gal_pict.y = ((int *)a1)[10];
        g_game.at_471380 = ((int *)a1)[4];
        g_game.at_471388 = (((int *)a1)[4] / 1000);
        if (((int *)a1)[5] != -1) {
            ((((int *)a1)[4] / 1000) >> 31);
            chara_load_to(&g_gal_chara, ((int *)a1)[5]);
        }
        switch (((int *)a1)[6]) {
         default:
            pal_changed(0);
            break;
        case 3:
            blow_start(1, ((int *)a1)[7]);
            break;
        case 2:
            rain_start(1, ((int *)a1)[7]);
            break;
        case 1:
            snow_start(1, ((int *)a1)[7]);
            break;
        }
        break;
    case 1:
        pict_load_n(&g_gal_pict, "wahg.pak", "n2hg%03d.grp", ((int *)a1)[4], 1);
        g_gal_pict.on = 1;
        g_gal_pict.x = (((int *)a1)[9]);
        g_gal_pict.y = ((int *)a1)[10];
        pal_changed(1);
        break;
    case 0:
        pict_load_n(&g_gal_pict, "waeg.pak", "n2eg%03d.grp", ((int *)a1)[4], 1);
        g_gal_pict.on = 1;
        g_gal_pict.x = (((int *)a1)[9]);
        g_gal_pict.y = ((int *)a1)[10];
        pal_changed(1);
        break;
    }
    switch (a2) {
    case 2:
        pal_fade_start();
        pal_mask_all(1);
        pal_mask_range(0, 6, 0);
        pal_tint_next(150, 1, 1, 1, 1);
        fade_next(0);
        frame_show(-1, 0, 0, 0, 1, 0);
        return;
    case 1:
        pal_fade_start();
        pal_tint_next(255, 1, 1, 1, 1);
        fade_next(0);
        frame_show(-1, 0, 0, 0, 1, 0);
        pal_fade_start();
        pal_mask_range(0, 6, 0);
        pal_tint_next(150, 1, 1, 1, 1);
        pal_mask_range(0, 6, 1);
        fade_next(1);
        return;
    case 0:
        pal_fade_start();
        pal_tint_next(255, 1, 1, 1, 1);
        fade_next(0);
        frame_show(-1, 0, 0, 0, 1, 0);
        pal_fade_start();
        fade_next(1);
        break;
    }
}

// FUNCTION 0x401A30
void gal_open(void)
{
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 0, 0);
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 1, 0);
    pal_changed(1);
    layer_alloc(216, 24, &g_gal_caption);
    g_gal_caption.x = 400;
    g_gal_caption.y = 440;
}

// FUNCTION 0x401A90
void gal_draw(void)
{
    if (g_gal_shown) {
        if (g_gal_pict.on) {
            pict_show(&g_gal_pict);
        } else {
            box_fill(0, 0, 639, 479, 2);
        }
        snow_draw(0);
        rain_draw(0);
        blow_draw(0);
        pict_show(&g_gal_chara);
        snow_draw(1);
        rain_draw(1);
        blow_draw(1);
        menu_draw();
        order_draw();
        ask_draw();
        note_draw();
        rates_draw();
        album_draw();
        if (g_cg_view) layer_show(&g_gal_caption);
    }
}

// FUNCTION 0x401B50
void gallery(void)
{
    int n;

    fade_from_black(0);
    n = g_part;
    g_part = 8;
    cg_check();
    gal_clear();
    gal_open();
    g_gal_shown = 1;
    gal_back(0);
    g_cg_now = 0;
    cg_update();
    menu_run();
    g_gal_shown = 0;
    g_part = n;
    gal_free();
}

// FUNCTION 0x401BC0
void cg_reset(void)
{
    g_cg_by = 5;
    g_cg_view = 1;
    g_cg_up = 1;
    cg_clear();
}

// FUNCTION 0x401BE0
void cg_clear(void)
{
    int i;

    for (i = 0; i < 323; i++) {
        g_cg[i].on = 0;
    }
    g_cg_now = 0;
    g_cg_saved = 0;
    cg_update();
}

// FUNCTION 0x401C10
void cg_update(void)
{
    int i;

    for (i = 0; i < 10; i++) {
        g_cg_counts[i] = cg_count(i);
    }
    g_cg_count = g_cg_kept_n;
    cg_sort(g_cg_by, g_cg_up);
    if (g_cg_now >= g_cg_count || g_cg_now < 0) g_cg_now = 0;
}

// FUNCTION 0x401C70
int cg_empty(void)
{
    int n, i;

    for (i = 0; i < 323; i++) {
        n = i;
        if (g_cg[i].on == 0) return n;
    }
    return -1;
}

// FUNCTION 0x401C90
int cg_find(int a1, int a2, int a3, int a4, int a5, int a6, int a7)
{
    int i, k, j;

    switch (a1) {
    case 2:
        for (i = 0; i < 323; i++) {
            if (g_cg[i].on && g_cg[i].kind == 2 && g_cg[i].who == a2 && g_cg[i].at_10 == a3 && g_cg[i].at_14 == a4 && g_cg[i].at_18 == a5 && g_cg[i].at_24 == a6 && g_cg[i].at_28 == a7) {
                return 1;
            }
        }
        return 0;
    case 1:
        for (k = 0; k < 323; k++) {
            if (g_cg[k].on && g_cg[k].kind == 1 && g_cg[k].who == a2 && g_cg[k].at_10 == a3) return 1;
        }
        return 0;
    case 0:
        for (j = 0; j < 323; j++) {
            if (g_cg[j].on && g_cg[j].kind == 0 && g_cg[j].who == a2 && g_cg[j].at_10 == a3) return 1;
        }
        return 0;
    }
    return 1;
}

// FUNCTION 0x401D80
int cg_keep(int a1)
{
    int n, x, i, m;

    if (g_game.at_471380 == -1) return 0;
    if (a1) {
        n = 0;
        for (i = 0; i < 323; i++) {
            if (g_cg[i].on && g_cg[i].kind == 2) n++;
        }
        g_cg_saved = n;
        if (n >= 256) return 2;
L_401dd0:
        m = cg_empty();
        if (m != -1) {
            switch (g_game.at_471384) {
            case 2:
                if (cg_find(1, g_cg_who_h[g_game.at_471380], g_game.at_471380, g_game.at_471394, g_game.weather, g_view_x, g_scroll_y) == 0) {
                    g_cg[m].kind = 1;
                    g_cg[m].who = g_cg_who_h[g_game.at_471380];
                    g_cg[m].day = g_game.date.today;
                    g_cg[m].at_10 = g_game.at_471380;
                    g_cg[m].at_20 = 0;
                    g_cg[m].at_14 = -1;
                    g_cg[m].at_18 = 0;
                    g_cg[m].at_1c = 0;
                    g_cg[m].on = 1;
L_401f29:
                    g_cg[m].at_24 = g_view_x;
                    g_cg[m].at_28 = g_scroll_y;
                    cg_update();
                    return 0;
                }
                return 1;
            case 1:
                if (cg_find(0, g_cg_who_e[g_game.at_471380], g_game.at_471380, g_game.at_471394, g_game.weather, g_view_x, g_scroll_y) == 0) {
                    g_cg[m].kind = 0;
                    g_cg[m].who = g_cg_who_e[g_game.at_471380];
                    g_cg[m].day = g_game.date.today;
                    g_cg[m].at_10 = g_game.at_471380;
                    g_cg[m].at_20 = 0;
                    g_cg[m].at_14 = -1;
                    g_cg[m].at_18 = 0;
                    g_cg[m].at_1c = 0;
                    g_cg[m].on = 1;
                    goto L_401f29;
                }
                return 1;
            case 0:
                if (g_game.at_471394 != -1) {
                    x = g_cg_who_b[(g_game.at_471394 / 100)];
                } else {
                    x = 8;
                }
                if (cg_find(2, x, g_game.at_471380, g_game.at_471394, g_game.weather, g_view_x, g_scroll_y) == 0) {
                    g_cg[m].kind = 2;
                    g_cg[m].who = x;
                    g_cg[m].day = g_game.date.today;
                    g_cg[m].at_10 = g_game.at_471380;
                    g_cg[m].at_20 = 0;
                    g_cg[m].at_14 = g_game.at_471394;
                    g_cg[m].at_18 = g_game.weather;
                    g_cg[m].at_1c = g_game.weather_rate;
                    g_cg[m].on = 1;
                    g_cg[m].at_24 = g_view_x;
                    g_cg[m].at_28 = g_scroll_y;
                    g_cg_saved++;
                    cg_update();
                    return 0;
                }
                return 1;
            }
            return 3;
        }
        return 3;
    }
    goto L_401dd0;
}

// FUNCTION 0x402050
void cg_delete(int a1)
{
    if (g_cg[a1].on) {
        g_cg[a1].on = 0;
        cg_update();
        return;
    }
}

// FUNCTION 0x402080
void cg_check(void)
{
    int i, k;

    for (i = 0; i < 323; i++) {
        if (g_cg[i].on != 1) g_cg[i].on = 0;
        if (g_cg[i].kind < 0 || g_cg[i].kind >= 3) g_cg[i].on = 0;
        if (g_cg[i].who < 0 || g_cg[i].who >= 10) g_cg[i].on = 0;
    }
    for (i = 0; i < 323; i++) {
        if (g_cg[i].on) {
            switch (g_cg[i].kind) {
            case 0:
                for (k = i + 1; k < 323; k++) {
                    if (g_cg[k].on && g_cg[i].kind == g_cg[k].kind && g_cg[i].who == g_cg[k].who && g_cg[i].at_10 == g_cg[k].at_10) g_cg[k].on = 0;
                }
                break;
            case 1:
                for (k = i + 1; k < 323; k++) {
                    if (g_cg[k].on && g_cg[i].kind == g_cg[k].kind && g_cg[i].who == g_cg[k].who && g_cg[i].at_10 == g_cg[k].at_10) g_cg[k].on = 0;
                }
                break;
            case 2:
                for (k = i + 1; k < 323; k++) {
                    if (g_cg[k].on && g_cg[i].kind == g_cg[k].kind && g_cg[i].who == g_cg[k].who && g_cg[i].at_10 == g_cg[k].at_10 && g_cg[i].at_14 == g_cg[k].at_14 && g_cg[i].at_18 == g_cg[k].at_18 && g_cg[i].at_24 == g_cg[k].at_24 && g_cg[i].at_28 == g_cg[k].at_28) g_cg[k].on = 0;
                }
                break;
            }
        }
    }
    cg_update();
}

// FUNCTION 0x4021E0
int cg_count(int a1)
{
    int n, i, k;

    n = 0;
    if (a1 != 9) {
        for (i = 0; i < 323; i++) {
            if (g_cg[i].on && g_cg[i].who == a1) n++;
        }
        return n;
    }
    for (k = 0; k < 323; k++) {
        if (g_cg[k].on) n++;
    }
    return n;
}

// FUNCTION 0x402230
int cg_rate(int a1)
{
    int m, n, i, k;

    i = 0;
    k = 0;
    n = 0;
    if (a1 != 9) {
        do {
            if (g_cg[i].on && (g_cg[i].kind == 0 || g_cg[i].kind == 1) && g_cg[i].who == a1) n++;
            i++;
        } while (i < 323);
    } else {
        do {
            if (g_cg[k].on && (g_cg[k].kind == 0 || g_cg[k].kind == 1)) n++;
            k++;
        } while (k < 323);
    }
    if (g_cg_who_total[a1]) {
        m = ((n * 100) / g_cg_who_total[a1]);
        if (m > 100) m = 100;
    } else {
        m = 100;
    }
    return m;
}

// FUNCTION 0x4022B0
void cg_sort_by(int from, int to, int by, int up)
{
    int key[323], order[323];
    Cg cg[323];
    int i, k, j, t, u;

    if (from >= to) return;
    memset(cg, 0, sizeof cg);
    for (i = from; i < to; i++) {
        switch (by) {
        case 0: key[i] = g_cg[i].on; break;
        case 1: key[i] = g_cg[i].kind; break;
        case 2: key[i] = g_cg[i].day; break;
        case 3: key[i] = g_cg[i].who; break;
        case 4: key[i] = g_cg[i].at_20; break;
        case 5: key[i] = g_cg[i].at_10; break;
        }
        order[i] = i;
    }
    if (up) {
        for (i = from; i < to; i++) {
            for (k = i + 1; k < to; k++) {
                if (key[k] < key[i]) {
                    t = key[k];
                    for (j = k - i; j > 0; j--) key[i + j] = key[i + j - 1];
                    key[i] = t;
                    t = order[k];
                    for (j = k - i; j > 0; j--) order[i + j] = order[i + j - 1];
                    order[i] = t;
                }
            }
        }
    } else {
        for (i = from; i < to; i++) {
            for (k = i + 1; k < to; k++) {
                if (key[k] > key[i]) {
                    t = key[k];
                    for (j = k - i; j > 0; j--) key[i + j] = key[i + j - 1];
                    key[i] = t;
                    t = order[k];
                    for (j = k - i; j > 0; j--) order[i + j] = order[i + j - 1];
                    order[i] = t;
                }
            }
        }
    }
    for (i = from; i < to; i++) cg[i] = g_cg[order[i]];
    memcpy(&g_cg[from], &cg[from], (to - from) * sizeof(Cg));
}

// FUNCTION 0x402570
void cg_sort(int by, int up)
{
    int i;
    int k;
    int from;
    int to;

    cg_sort_by(0, g_cg_count, 5, up);
    cg_sort_by(0, 323, 0, 0);
    switch (by) {
    case 0:
    case 1:
        cg_sort_by(0, g_cg_count, 2, up);
        for (i = 0; i < 120; i++) {
            from = -1;
            for (k = 0; k < g_cg_count; k++) {
                if (from == -1) {
                    if (g_cg[k].day == i) {
                        from = k;
                    }
                } else {
                    to = k + 1;
                    if (g_cg[k].day != i) {
                        to = k;
                        break;
                    }
                }
            }
            if (from != -1) {
                if (by == 0) {
                    cg_sort_by(from, to, 3, 1);
                } else {
                    cg_sort_by(from, to, 1, 1);
                }
            }
        }
        break;
    case 2:
    case 3:
        cg_sort_by(0, g_cg_count, 3, up);
        for (i = 0; i < 10; i++) {
            from = -1;
            for (k = 0; k < g_cg_count; k++) {
                if (from == -1) {
                    if (g_cg[k].who == i) {
                        from = k;
                    }
                } else {
                    to = k + 1;
                    if (g_cg[(int)k].who != i) {
                        to = k;
                        break;
                    }
                }
            }
            if (from != -1) {
                if (by == 2) {
                    cg_sort_by(from, to, 2, 1);
                } else {
                    cg_sort_by(from, to, 1, 1);
                }
            }
        }
        break;
    case 4:
    case 5:
        cg_sort_by(0, g_cg_count, 1, up);
        for (i = 0; i < 3; i++) {
            from = -1;
            for (k = 0; k < g_cg_count; k++) {
                if (from == -1) {
                    if (g_cg[k].kind == i) {
                        from = k;
                    }
                } else {
                    to = k + 1;
                    if (g_cg[k].kind != i) {
                        to = k;
                        break;
                    }
                }
            }
            if (from != -1) {
                if (by == 4) {
                    cg_sort_by(from, to, 2, 1);
                } else {
                    cg_sort_by(from, to, 3, 1);
                }
            }
        }
        break;
    }
    g_cg_up = up;
    g_cg_by = by;
}

// FUNCTION 0x402750
void menu_clear(void)
{
    layer_init_n(&g_menu_title_pic, 1);
    layer_init_n(&g_menu_plain[0], 5);
    layer_init_n(&g_menu_lit[0], 5);
    g_menu_shown = 0;
}

// FUNCTION 0x402790
void menu_free(void)
{
    layer_free_n(&g_menu_title_pic, 1);
    layer_free_n(&g_menu_plain[0], 5);
    layer_free_n(&g_menu_lit[0], 5);
    g_menu_shown = 0;
}

// FUNCTION 0x4027D0
void menu_make(void)
{
    int i, k, n, m;

    for (i = 0; i < 1; i++) {
        n = str_size(g_menu_title[i]);
        layer_alloc((n >> 1) * 24, 24, &g_menu_title_pic[i]);
        g_menu_title_pic[i].on = 1;
        g_menu_title_pic[i].x = ((-(n >> 1) * 24 + 640) >> 1);
        g_menu_title_pic[i].y = g_menu_title_y[i];
        text_draw(g_menu_title[i], 0, 0, 1, 2, 24, &g_menu_title_pic[i], 1);
    }
    for (k = 0; k < 5; k++) {
        m = str_size(g_menu_words[k]);
        layer_alloc((m >> 1) * 24, 24, &g_menu_plain[k]);
        layer_alloc((m >> 1) * 24, 24, &g_menu_lit[k]);
        g_menu_plain[k].on = 1;
        g_menu_lit[k].x = ((-(m >> 1) * 24 + 640) >> 1);
        g_menu_plain[k].x = g_menu_lit[k].x;
        g_menu_lit[k].y = g_menu_words_y[k];
        g_menu_plain[k].y = g_menu_lit[k].y;
        text_draw(g_menu_words[k], 0, 0, 1, 2, 24, &g_menu_plain[k], 1);
        text_draw(g_menu_words[k], 0, 0, 3, 2, 24, &g_menu_lit[k], 1);
    }
    g_menu_x0 = g_menu_plain[2].x - 2;
    g_menu_x1 = g_menu_plain[2].x + g_menu_plain[2].w + 2;
}

// FUNCTION 0x402920
void menu_draw(void)
{
    if (g_menu_shown) {
        layer_show_n(&g_menu_title_pic, 1);
        layer_show_n(&g_menu_plain[0], 5);
        layer_show_n(&g_menu_lit[0], 5);
    }
}

// FUNCTION 0x402960
void menu_redraw(void)
{
    if (g_menu_drawn != -1) {
        frame_show(g_menu_x0, g_menu_plain[g_menu_drawn].y - 2, g_menu_x1, g_menu_plain[g_menu_drawn].h + g_menu_plain[g_menu_drawn].y + 2, 1, 0);
    }
    if (g_menu_at != -1) {
        frame_show(g_menu_x0, g_menu_plain[g_menu_at].y - 2, g_menu_x1, g_menu_plain[g_menu_at].h + g_menu_plain[g_menu_at].y + 2, 1, 0);
    }
}

// FUNCTION 0x4029F0
void menu_light(int show)
{
    int i;

    if (g_menu_drawn != g_menu_at) {
        for (i = 0; i < 5; i++) {
            if (i == g_menu_at) {
                g_menu_plain[i].on = 0;
                g_menu_lit[i].on = 1;
            } else {
                g_menu_plain[i].on = 1;
                g_menu_lit[i].on = 0;
            }
        }
        g_menu_now = g_menu_at;
        if (show) menu_redraw();
        g_menu_drawn = g_menu_at;
    }
}

// FUNCTION 0x402A60
void menu_mouse(void)
{
    int x, y, i;

    x = g_mouse_x;
    y = g_mouse_y;
    if (x != g_menu_mx || y != g_menu_my) {
        g_menu_mx = x;
        g_menu_my = y;
        for (i = 0, g_menu_at = -1; i < 5; i++) {
            if (x >= g_menu_x0 && x <= g_menu_x1 && y >= g_menu_plain[i].y - 2 && y <= g_menu_plain[i].y + g_menu_plain[i].h + 2) {
                g_menu_at = i;
                break;
            }
        }
    }
}

// FUNCTION 0x402AE0
void menu_keys(void)
{
    if ((g_up & 1)) {
        sound_play(3, 0);
        if (g_menu_at == -1) {
            g_menu_at = 0;
        } else {
            g_menu_at--;
            if (g_menu_at < 0) g_menu_at = 4;
        }
    }
    if ((g_up & 4)) {
        sound_play(3, 0);
        if (g_menu_at != -1) {
            g_menu_at++;
            if (g_menu_at > 4) g_menu_at = 0;
        } else {
            g_menu_at = 0;
        }
    }
}

// FUNCTION 0x402B60
void menu_wait(void)
{
    g_menu_at = -1;
    g_menu_drawn = -1;
    while (1) {
        win_idle();
        input_take(&g_held, &g_down, &g_up);
        menu_mouse();
        menu_keys();
        menu_light(1);
        if ((g_up & 32)) {
            if (g_menu_at != -1) {
                sound_play(0, 0);
                g_menu_shown = 0;
                switch (g_menu_at) {
                case 0:
                    if (g_cg_count == 0) {
                        note_run("\203\101\203\213\203\157\203\200\202\311\223\157\230\136\202\263\202\352\202\304\202\242\202\334\202\271\202\361");
                    } else {
                        gal_show(&g_cg[g_cg_now], 0);
                        album_full();
                        album_run();
                    }
                    break;
                case 1:
                    order_run();
                    break;
                case 2:
                    if (ask_run("\203\101\203\213\203\157\203\200\202\314\217\211\212\372\211\273")) {
                        cg_clear();
                        note_run("\203\101\203\213\203\157\203\200\202\360\217\211\212\372\211\273\202\265\202\334\202\265\202\275");
                    }
                    break;
                case 3:
                    rates_run();
                    break;
                }
                if (g_menu_at == 4) break;
                menu_mouse();
                menu_light(0);
                g_menu_shown = 1;
                frame_show(-1, 0, 0, 0, 1, 0);
                frame_show(-1, 0, 0, 0, 0, 0);
                continue;
            }
            frame_show(-1, 0, 0, 0, 0, 0);
            continue;
        }
        if ((g_up & 16)) {
            sound_play(1, 0);
            break;
        }
        frame_show(-1, 0, 0, 0, 0, 0);
        continue;
    }
}

// FUNCTION 0x402CD0
void menu_run(void)
{
    menu_clear();
    menu_make();
    g_menu_shown = 1;
    g_menu_now = -1;
    frame_show(-1, 0, 0, 0, 1, 0);
    menu_wait();
    g_menu_shown = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
    menu_free();
}

// FUNCTION 0x402D30
void ask_clear(void)
{
    layer_init(&g_ask_line);
    layer_init_n(&g_ask_title_pic, 1);
    layer_init_n(&g_ask_plain[0], 2);
    layer_init_n(&g_ask_lit[0], 2);
    g_ask_shown = 0;
}

// FUNCTION 0x402D80
void ask_free(void)
{
    layer_free(&g_ask_line);
    layer_free_n(&g_ask_title_pic, 1);
    layer_free_n(&g_ask_plain[0], 2);
    layer_free_n(&g_ask_lit[0], 2);
    g_ask_shown = 0;
}

// FUNCTION 0x402DD0
void ask_make(int a1)
{
    int i, k, n, m, c;

    n = str_size(a1);
    layer_alloc((n >> 1) * 24, 24, &g_ask_line);
    g_ask_line.on = 1;
    g_ask_line.x = ((-(n >> 1) * 24 + 640) >> 1);
    g_ask_line.y = 80;
    text_draw(a1, 0, 0, 1, 2, 24, &g_ask_line, 1);
    for (i = 0; i < 1; i++) {
        m = str_size(g_ask_title[i]);
        layer_alloc((m >> 1) * 24, 24, &g_ask_title_pic[i]);
        g_ask_title_pic[i].on = 1;
        g_ask_title_pic[i].x = ((-(m >> 1) * 24 + 640) >> 1);
        g_ask_title_pic[i].y = g_ask_title_y[i];
        text_draw(g_ask_title[i], 0, 0, 1, 2, 24, &g_ask_title_pic[i], 1);
    }
    for (k = 0; k < 2; k++) {
        c = str_size(g_ask_words[k]);
        layer_alloc((c >> 1) * 24, 24, &g_ask_plain[k]);
        layer_alloc((c >> 1) * 24, 24, &g_ask_lit[k]);
        g_ask_plain[k].on = 1;
        g_ask_lit[k].x = ((-(c >> 1) * 24 + 640) >> 1);
        g_ask_plain[k].x = g_ask_lit[k].x;
        g_ask_lit[k].y = g_ask_words_y[k];
        g_ask_plain[k].y = g_ask_lit[k].y;
        text_draw(g_ask_words[k], 0, 0, 1, 2, 24, &g_ask_plain[k], 1);
        text_draw(g_ask_words[k], 0, 0, 3, 2, 24, &g_ask_lit[k], 1);
    }
}

// FUNCTION 0x402F60
void ask_draw(void)
{
    if (g_ask_shown) {
        layer_show(&g_ask_line);
        layer_show_n(&g_ask_title_pic, 1);
        layer_show_n(&g_ask_plain[0], 2);
        layer_show_n(&g_ask_lit[0], 2);
    }
}

// FUNCTION 0x402FB0
void ask_redraw(void)
{
    if (g_ask_drawn != -1) {
        frame_show(g_ask_plain[g_ask_drawn].x - 2, g_ask_plain[g_ask_drawn].y - 2, g_ask_plain[g_ask_drawn].w + g_ask_plain[g_ask_drawn].x + 2, g_ask_plain[g_ask_drawn].h + g_ask_plain[g_ask_drawn].y + 2, 1, 0);
    }
    if (g_ask_at != -1) {
        frame_show(g_ask_plain[g_ask_at].x - 2, g_ask_plain[g_ask_at].y - 2, g_ask_plain[g_ask_at].w + g_ask_plain[g_ask_at].x + 2, g_ask_plain[g_ask_at].h + g_ask_plain[g_ask_at].y + 2, 1, 0);
    }
}

// FUNCTION 0x403050
void ask_light(int a1)
{
    int i;

    if (g_ask_drawn != g_ask_at) {
        for (i = 0; i < 2; i++) {
            if (i == g_ask_at) {
                g_ask_plain[i].on = 0;
                g_ask_lit[i].on = 1;
            } else {
                g_ask_plain[i].on = 1;
                g_ask_lit[i].on = 0;
            }
        }
        g_ask_now = g_ask_at;
        if (a1) ask_redraw();
        g_ask_drawn = g_ask_at;
    }
}

// FUNCTION 0x4030C0
void ask_mouse(void)
{
    int n, m, i;

    n = g_mouse_x;
    m = g_mouse_y;
    if (n != g_ask_mx || m != g_ask_my) {
        g_ask_mx = n;
        g_ask_my = m;
        for (i = 0, g_ask_at = -1; i < 2; i++) {
            if (n >= g_ask_plain[i].x - 2 && n <= g_ask_plain[i].w + g_ask_plain[i].x + 2 && m >= g_ask_plain[i].y - 2 && m <= g_ask_plain[i].h + g_ask_plain[i].y + 2) {
                g_ask_at = i;
                return;
            }
        }
        return;
    }
}

// FUNCTION 0x403140
void ask_keys(void)
{
    if ((g_up & 1)) {
        sound_play(3, 0);
        if (g_ask_at == -1) {
            g_ask_at = 0;
        } else {
            g_ask_at--;
            if (g_ask_at < 0) g_ask_at = 1;
        }
    }
    if ((g_up & 4)) {
        sound_play(3, 0);
        if (g_ask_at != -1) {
            g_ask_at++;
            if (g_ask_at > 1) g_ask_at = 0;
        } else {
            g_ask_at = 0;
        }
    }
}

// FUNCTION 0x4031C0
int ask_wait(void)
{
    g_ask_at = -1;
    g_ask_drawn = -1;
    while (1) {
        win_idle();
        input_take(&g_held, &g_down, &g_up);
        ask_mouse();
        ask_keys();
        ask_light(1);
        if (g_up & 32) {
            if (g_ask_at != -1) {
                sound_play(0, 0);
                if (g_ask_at == 0) return 1;
                else if (g_ask_at == 1) return 0;
            }
        } else if (g_up & 16) {
            sound_play(1, 0);
            return 0;
        }
        frame_show(-1, 0, 0, 0, 0, 0);
    }
}

// FUNCTION 0x403260
int ask_run(int a1)
{
    int n;

    ask_clear();
    ask_make(a1);
    g_ask_shown = 1;
    g_ask_now = -1;
    frame_show(-1, 0, 0, 0, 1, 0);
    n = ask_wait();
    g_ask_shown = 0;
    ask_free();
    return n;
}

// FUNCTION 0x4032C0
void order_clear(void)
{
    layer_init_n(&g_order_title_pic, 1);
    layer_init_n(&g_order_plain[0], 7);
    layer_init_n(&g_order_lit[0], 7);
    g_order_shown = 0;
}

// FUNCTION 0x403300
void order_free(void)
{
    layer_free_n(&g_order_title_pic, 1);
    layer_free_n(&g_order_plain[0], 7);
    layer_free_n(&g_order_lit[0], 7);
    g_order_shown = 0;
}

// FUNCTION 0x403340
void order_make(void)
{
    int i, k, n, m;

    for (i = 0; i < 1; i++) {
        n = str_size(g_order_title[i]);
        layer_alloc((n >> 1) * 24, 24, &g_order_title_pic[i]);
        g_order_title_pic[i].on = 1;
        g_order_title_pic[i].x = ((-(n >> 1) * 24 + 640) >> 1);
        g_order_title_pic[i].y = g_order_title_y[i];
        text_draw(g_order_title[i], 0, 0, 1, 2, 24, &g_order_title_pic[i], 1);
    }
    for (k = 0; k < 7; k++) {
        m = str_size(g_order_words[k]);
        layer_alloc((m >> 1) * 24, 24, &g_order_plain[k]);
        layer_alloc((m >> 1) * 24, 24, &g_order_lit[k]);
        g_order_plain[k].on = 1;
        g_order_lit[k].x = ((-(m >> 1) * 24 + 640) >> 1);
        g_order_plain[k].x = g_order_lit[k].x;
        g_order_lit[k].y = g_order_words_y[k];
        g_order_plain[k].y = g_order_lit[k].y;
        text_draw(g_order_words[k], 0, 0, 1, 2, 24, &g_order_plain[k], 1);
        text_draw(g_order_words[k], 0, 0, 3, 2, 24, &g_order_lit[k], 1);
    }
    g_order_x0 = g_order_plain[0].x - 2;
    g_order_x1 = g_order_plain[0].x + g_order_plain[2].w + 2;
}

// FUNCTION 0x403490
void order_draw(void)
{
    if (g_order_shown) {
        layer_show_n(&g_order_title_pic, 1);
        layer_show_n(&g_order_plain[0], 7);
        layer_show_n(&g_order_lit[0], 7);
    }
}

// FUNCTION 0x4034D0
void order_redraw(void)
{
    if (g_order_drawn != -1) {
        frame_show(g_order_x0, g_order_plain[g_order_drawn].y - 2, g_order_x1, g_order_plain[g_order_drawn].h + g_order_plain[g_order_drawn].y + 2, 1, 0);
    }
    if (g_order_at != -1) {
        frame_show(g_order_x0, g_order_plain[g_order_at].y - 2, g_order_x1, g_order_plain[g_order_at].h + g_order_plain[g_order_at].y + 2, 1, 0);
    }
}

// FUNCTION 0x403560
void order_light(int a1)
{
    int i;

    if (g_order_drawn != g_order_at) {
        for (i = 0; i < 7; i++) {
            if (i == g_order_at) {
                g_order_plain[i].on = 0;
                g_order_lit[i].on = 1;
            } else {
                g_order_plain[i].on = 1;
                g_order_lit[i].on = 0;
            }
        }
        g_order_now = g_order_at;
        if (a1) order_redraw();
        g_order_drawn = g_order_at;
    }
}

// FUNCTION 0x4035D0
void order_mouse(void)
{
    int i;

    if (g_mouse_x != g_order_mx || g_mouse_y != g_order_my) {
        g_order_mx = g_mouse_x;
        g_order_my = g_mouse_y;
        for (i = 0, g_order_at = -1; i < 7; i++) {
            if (g_mouse_x >= g_order_x0 && g_mouse_x <= g_order_x1 && g_mouse_y >= g_order_plain[i].y - 2 && g_mouse_y <= g_order_plain[i].h + g_order_plain[i].y + 2) {
                g_order_at = i;
                return;
            }
        }
        return;
    }
}

// FUNCTION 0x403650
void order_keys(void)
{
    if ((g_up & 1)) {
        sound_play(3, 0);
        if (g_order_at == -1) {
            g_order_at = 0;
        } else {
            g_order_at--;
            if (g_order_at < 0) g_order_at = 6;
        }
    }
    if ((g_up & 4)) {
        sound_play(3, 0);
        if (g_order_at != -1) {
            g_order_at++;
            if (g_order_at > 6) g_order_at = 0;
        } else {
            g_order_at = 0;
        }
    }
}

// FUNCTION 0x4036D0
void order_wait(void)
{
    g_order_at = -1;
    g_order_drawn = -1;
    while (1) {
        win_idle();
        input_take(&g_held, &g_down, &g_up);
        order_mouse();
        order_keys();
        order_light(1);
        if ((g_up & 32)) {
            if (g_order_at != -1) {
                sound_play(0, 0);
                g_order_shown = 0;
                if (g_order_at == 6) break;
                g_cg_by = g_order_at;
                cg_sort(g_order_at, 1);
                g_cg_now = 0;
                note_run("\203\101\203\213\203\157\203\200\202\360\220\256\227\235\202\265\202\334\202\265\202\275");
                order_mouse();
                order_light(0);
                g_order_shown = 1;
                frame_show(-1, 0, 0, 0, 1, 0);
                frame_show(-1, 0, 0, 0, 0, 0);
                continue;
            }
            frame_show(-1, 0, 0, 0, 0, 0);
            continue;
        }
        if ((g_up & 16)) {
            sound_play(1, 0);
            break;
        }
        frame_show(-1, 0, 0, 0, 0, 0);
        continue;
    }
}

// FUNCTION 0x4037C0
void order_run(void)
{
    order_clear();
    order_make();
    g_order_shown = 1;
    g_order_now = -1;
    frame_show(-1, 0, 0, 0, 1, 0);
    order_wait();
    g_order_shown = 0;
    order_free();
}

// FUNCTION 0x403810
void note_clear(void)
{
    layer_init_n(&g_note_pic, 1);
    g_note_shown = 0;
}

// FUNCTION 0x403830
void note_free(void)
{
    layer_free_n(&g_note_pic, 1);
    g_note_shown = 0;
}

// FUNCTION 0x403850
void note_make(int a1)
{
    int n;

    n = str_size(a1);
    layer_alloc((n >> 1) * 24, 24, &g_note_pic);
    g_note_pic.on = 1;
    g_note_pic.x = ((-(n >> 1) * 24 + 640) >> 1);
    g_note_pic.y = g_note_y;
    text_draw(a1, 0, 0, 1, 2, 24, &g_note_pic, 1);
}

// FUNCTION 0x4038C0
void note_draw(void)
{
    if (g_note_shown) layer_show_n(&g_note_pic, 1);
}

// FUNCTION 0x4038E0
void note_wait(void)
{
    while (1) {
        win_idle();
        input_take(&g_held, &g_down, &g_up);
        if ((g_up & 32)) {
            sound_play(0, 0);
            return;
        }
        if ((g_up & 16)) break;
        frame_show(-1, 0, 0, 0, 0, 0);
        continue;
    }
    sound_play(1, 0);
}

// FUNCTION 0x403940
void note_run(int n)
{
    note_clear();
    note_make(n);
    g_note_shown = 1;
    frame_show(-1, 0, 0, 0, 1, 0);
    note_wait();
    g_note_shown = 0;
    note_free();
}

// FUNCTION 0x403990
void rates_clear(void)
{
    layer_init_n(&g_rates_words_pics[0], 10);
    layer_init_n(&g_rates_pics[0], 10);
    g_rates_shown = 0;
}

// FUNCTION 0x4039C0
void rates_free(void)
{
    layer_free_n(&g_rates_words_pics[0], 10);
    layer_free_n(&g_rates_pics[0], 10);
    g_rates_shown = 0;
}

// FUNCTION 0x4039F0
void rates_make(void)
{
    char s[12];
    int i, rate, n;

    for (i = 0; i < 10; i++) {
        if (i != 6 && i != 7) {
            n = (str_size(g_rates_words[i]) >> 1) * 24;
            layer_alloc(n, 24, &g_rates_words_pics[i]);
            g_rates_words_pics[i].on = 1;
            g_rates_words_pics[i].x = 180;
            g_rates_words_pics[i].y = g_rates_y[i];
            text_draw(g_rates_words[i], 0, 0, 1, 2, 24, &g_rates_words_pics[i], 1);
            rate = cg_rate(i);
            str_format(s, "%!3d\201\223", rate);
            n = (str_size(s) >> 1) * 24;
            layer_alloc(n, 24, &g_rates_pics[i]);
            g_rates_pics[i].on = 1;
            g_rates_pics[i].x = 324;
            g_rates_pics[i].y = g_rates_y[i];
            if (rate == 100) {
                text_draw(s, 0, 0, 4, 2, 24, &g_rates_pics[i], 1);
            } else {
                text_draw(s, 0, 0, 1, 2, 24, &g_rates_pics[i], 1);
            }
        }
    }
}

// FUNCTION 0x403B20
void rates_draw(void)
{
    if (g_rates_shown) {
        layer_show_n(&g_rates_words_pics[0], 10);
        layer_show_n(&g_rates_pics[0], 10);
    }
}

// FUNCTION 0x403B50
void rates_wait(void)
{
    while (1) {
        win_idle();
        input_take(&g_held, &g_down, &g_up);
        if ((g_up & 32)) {
            sound_play(0, 0);
            break;
        }
        if ((g_up & 16)) {
            sound_play(1, 0);
            break;
        }
        continue;
    }
    frame_show(-1, 0, 0, 0, 0, 0);
}

// FUNCTION 0x403BB0
void rates_run(void)
{
    rates_clear();
    rates_make();
    g_rates_shown = 1;
    frame_show(-1, 0, 0, 0, 1, 0);
    rates_wait();
    g_rates_shown = 0;
    rates_free();
}

// FUNCTION 0x403BF0
void album_clear(void)
{
    layer_init_n(&g_album_labels_pics[0], 4);
    layer_init(&g_album_number_pic);
    layer_init(&g_album_date_pic);
    layer_init_n(&g_album_who_pics[0], 10);
    layer_init_n(&g_album_kinds_pics[0], 3);
    layer_init_n(&g_album_plain[0], 9);
    layer_init_n(&g_album_lit[0], 9);
    g_album_shown = 0;
}

// FUNCTION 0x403C60
void album_free(void)
{
    layer_free_n(&g_album_labels_pics[0], 4);
    layer_free(&g_album_number_pic);
    layer_free(&g_album_date_pic);
    layer_free_n(&g_album_who_pics[0], 10);
    layer_free_n(&g_album_kinds_pics[0], 3);
    layer_free_n(&g_album_plain[0], 9);
    layer_free_n(&g_album_lit[0], 9);
    g_album_shown = 0;
}

// FUNCTION 0x403CD0
void album_make(void)
{
    int i, n;

    for (i = 0; i < 4; i++) {
        n = (str_size(g_album_labels[i]) >> 1) * 24;
        layer_alloc(n, 24, &g_album_labels_pics[i]);
        g_album_labels_pics[i].on = 1;
        g_album_labels_pics[i].x = g_album_labels_x[i];
        g_album_labels_pics[i].y = g_album_labels_y[i];
        text_draw(g_album_labels[i], 0, 0, 1, 2, 24, &g_album_labels_pics[i], 1);
        if (i == 0) g_album_labels_pics[i].x = (640 - n) >> 1;
    }
    for (i = 0; i < 10; i++) {
        n = (str_size(g_album_who[i]) >> 1) * 24;
        layer_alloc(n, 24, &g_album_who_pics[i]);
        g_album_who_pics[i].on = 1;
        g_album_who_pics[i].x = 272;
        g_album_who_pics[i].y = 180;
        text_draw(g_album_who[i], 0, 0, 1, 2, 24, &g_album_who_pics[i], 1);
    }
    for (i = 0; i < 3; i++) {
        n = (str_size(g_album_kinds[i]) >> 1) * 24;
        layer_alloc(n, 24, &g_album_kinds_pics[i]);
        g_album_kinds_pics[i].on = 1;
        g_album_kinds_pics[i].x = 272;
        g_album_kinds_pics[i].y = 220;
        text_draw(g_album_kinds[i], 0, 0, 1, 2, 24, &g_album_kinds_pics[i], 1);
    }
    for (i = 0; i < 9; i++) {
        n = (str_size(g_album_words[i]) >> 1) * 24;
        layer_alloc(n, 24, &g_album_plain[i]);
        layer_alloc(n, 24, &g_album_lit[i]);
        g_album_plain[i].on = 1;
        g_album_lit[i].x = g_album_words_x[i];
        g_album_plain[i].x = g_album_lit[i].x;
        g_album_lit[i].y = g_album_words_y[i];
        g_album_plain[i].y = g_album_lit[i].y;
        text_draw(g_album_words[i], 0, 0, 1, 2, 24, &g_album_plain[i], 1);
        text_draw(g_album_words[i], 0, 0, 3, 2, 24, &g_album_lit[i], 1);
        if (i > 4) {
            g_album_lit[i].x = (640 - n) >> 1;
            g_album_plain[i].x = g_album_lit[i].x;
        }
    }
    album_view(-1);
    album_number();
    album_date();
}

// FUNCTION 0x403F20
void album_number(void)
{
    char n[32];
    int m;

    str_format(n, "%!d\226\207\226\332\201\136%!d\226\207\222\206", g_cg_now + 1, g_cg_count);
    m = str_size(n);
    layer_alloc((m >> 1) * 24, 24, &g_album_number_pic);
    g_album_number_pic.on = 1;
    g_album_number_pic.x = ((-(m >> 1) * 24 + 640) >> 1);
    g_album_number_pic.y = 90;
    text_draw(n, 0, 0, 1, 2, 24, &g_album_number_pic, 1);
}

// FUNCTION 0x403FB0
void album_date(void)
{
    char s[32];
    int n;

    if (g_cg[g_cg_now].day < 120) {
        str_format(s, "%!d\214\216%!d\223\372%s\227\152\223\372", g_day_month[g_cg[g_cg_now].day], g_day_mday[g_cg[g_cg_now].day], g_wday_name[g_day_wday[g_cg[g_cg_now].day]]);
    } else {
        str_format(s, "\201\110\214\216\201\110\223\372\201\110\227\152\223\372");
    }
    n = (str_size(s) >> 1) * 24;
    layer_alloc(n, 24, &g_album_date_pic);
    g_album_date_pic.on = 1;
    g_album_date_pic.x = 272;
    g_album_date_pic.y = 140;
    text_draw(s, 0, 0, 1, 2, 24, &g_album_date_pic, 1);
}

// FUNCTION 0x404080
void album_draw(void)
{
    int i;

    if (g_album_shown) {
        layer_show_n(g_album_labels_pics, 4);
        layer_show(&g_album_number_pic);
        layer_show(&g_album_date_pic);
        i = g_cg[g_cg_now].who;
        if (i < 10) layer_show(&g_album_who_pics[i]);
        i = g_cg[g_cg_now].kind;
        if (i < 3) layer_show(&g_album_kinds_pics[i]);
        for (i = 0; i < 9; i++) {
            if (i == g_album_now) {
                if (i >= 0 && i <= 4) box_draw(g_album_plain[i].x - 2, g_album_plain[i].y - 2, g_album_plain[i].x + g_album_plain[i].w + 2, g_album_plain[i].y + g_album_plain[i].h + 2, 3);
            } else {
                if (i >= 0 && i <= 4) box_draw(g_album_plain[i].x - 2, g_album_plain[i].y - 2, g_album_plain[i].x + g_album_plain[i].w + 2, g_album_plain[i].y + g_album_plain[i].h + 2, 1);
            }
        }
        layer_show_n(g_album_plain, 9);
        layer_show_n(g_album_lit, 9);
    }
}

// FUNCTION 0x4041A0
void album_view(int n)
{
    g_album_plain[5].on = 0;
    g_album_lit[5].on = 0;
    g_album_plain[6].on = 0;
    g_album_lit[6].on = 0;
    if (g_cg_view) {
        if (n != 5 && n != 6) g_album_plain[6].on = 1;
        else g_album_lit[6].on = 1;
        g_album_grid_row3 = 6;
    } else {
        if (n != 5 && n != 6) g_album_plain[5].on = 1;
        else g_album_lit[5].on = 1;
        g_album_grid_row3 = 5;
    }
}

// FUNCTION 0x404230
void album_redraw(void)
{
    if (g_album_drawn != -1) {
        frame_show(g_album_plain[g_album_drawn].x - 2, g_album_plain[g_album_drawn].y - 2, g_album_plain[g_album_drawn].w + g_album_plain[g_album_drawn].x + 2, g_album_plain[g_album_drawn].h + g_album_plain[g_album_drawn].y + 2, 1, 0);
    }
    if (g_album_at != -1) {
        frame_show(g_album_plain[g_album_at].x - 2, g_album_plain[g_album_at].y - 2, g_album_plain[g_album_at].w + g_album_plain[g_album_at].x + 2, g_album_plain[g_album_at].h + g_album_plain[g_album_at].y + 2, 1, 0);
    }
}

// FUNCTION 0x4042D0
void album_light(int a1)
{
    int n, i;

    if (g_album_drawn != g_album_at) {
        n = g_album_at;
        for (i = 0; i < 9; i++) {
            if (i == n) {
                g_album_plain[i].on = 0;
                g_album_lit[i].on = 1;
            } else {
                g_album_plain[i].on = 1;
                g_album_lit[i].on = 0;
            }
        }
        album_view(n);
        g_album_now = g_album_at;
        if (a1) album_redraw();
        g_album_drawn = g_album_at;
    }
}

// FUNCTION 0x404350
void album_mouse(void)
{
    int n, m, i;

    n = g_mouse_x;
    m = g_mouse_y;
    if (n != g_album_mx || m != g_album_my) {
        g_album_mx = n;
        g_album_my = m;
        g_album_at = -1;
        for (i = 0; i < 9; i++) {
            if (n >= g_album_plain[i].x - 2 && n <= g_album_plain[i].w + g_album_plain[i].x + 2 && m >= g_album_plain[i].y - 2 && m <= g_album_plain[i].h + g_album_plain[i].y + 2 && (g_album_plain[i].on || g_album_lit[i].on)) {
                g_album_at = i;
                return;
            }
        }
        return;
    }
}

// FUNCTION 0x4043F0
void album_keys(void)
{
    int x, y;

    if (g_up & 1) {
        sound_play(3, 0);
        if (g_album_at == -1) {
            g_album_col = 2;
            g_album_row = 0;
            g_album_at = g_album_grid[0][2];
        } else {
            x = g_album_grid_x[g_album_at];
            y = g_album_grid_y[g_album_at];
            g_album_col = x;
            do {
                y--;
                if (y < 0) y = 3;
            } while (g_album_grid[y][x] == -1);
            g_album_row = y;
            g_album_at = g_album_grid[y][x];
        }
    }
    if (g_up & 4) {
        sound_play(3, 0);
        if (g_album_at == -1) {
            g_album_col = 2;
            g_album_row = 0;
            g_album_at = g_album_grid[0][2];
        } else {
            x = g_album_grid_x[g_album_at];
            y = g_album_grid_y[g_album_at];
            g_album_col = x;
            do {
                y++;
                if (y > 3) y = 0;
            } while (g_album_grid[y][x] == -1);
            g_album_row = y;
            g_album_at = g_album_grid[y][x];
        }
    }
    if (g_up & 8) {
        sound_play(3, 0);
        if (g_album_at == -1) {
            g_album_col = 2;
            g_album_row = 0;
            g_album_at = g_album_grid[0][2];
        } else {
            x = g_album_grid_x[g_album_at];
            y = g_album_grid_y[g_album_at];
            g_album_row = y;
            do {
                x--;
                if (x < 0) x = 4;
            } while (g_album_grid[y][x] == -1);
            g_album_col = x;
            g_album_at = g_album_grid[y][x];
        }
    }
    if (g_up & 2) {
        sound_play(3, 0);
        if (g_album_at == -1) {
            g_album_col = 2;
            g_album_row = 0;
            g_album_at = g_album_grid[0][2];
        } else {
            x = g_album_grid_x[g_album_at];
            y = g_album_grid_y[g_album_at];
            g_album_row = y;
            do {
                x++;
                if (x > 4) x = 0;
            } while (g_album_grid[y][x] == -1);
            g_album_col = x;
            g_album_at = g_album_grid[y][x];
        }
    }
}

// FUNCTION 0x4045E0
void album_wait(void)
{
    int i, old;

    g_album_at = -1;
    g_album_drawn = -1;
    while (1) {
        win_idle();
        input_take(&g_held, &g_down, &g_up);
        album_mouse();
        album_keys();
        album_light(1);
        if (g_up & 32) {
            if (g_album_at != -1) {
                sound_play(0, 0);
                switch (g_album_at) {
                case 0:
                    old = g_cg_now;
                    for (i = 0; i < 10; i++) {
                        g_cg_now--;
                        if (g_cg_now < 0) {
                            if (g_cg_count <= 10) {
                                g_cg_now = 0;
                                break;
                            }
                            g_cg_now = g_cg_count - 1;
                        }
                    }
                    if (old != g_cg_now) {
                        album_number();
                        album_date();
                        gal_show(&g_cg[g_cg_now], 2);
                    }
                    break;
                case 1:
                    old = g_cg_now;
                    g_cg_now--;
                    if (g_cg_now < 0) g_cg_now = g_cg_count - 1;
                    if (old != g_cg_now) {
                        album_number();
                        album_date();
                        gal_show(&g_cg[g_cg_now], 2);
                    }
                    break;
                case 2:
                    g_album_shown = 0;
                    frame_show(-1, 0, 0, 0, 1, 0);
                    gal_light();
                    album_full();
                    album_mouse();
                    album_light(0);
                    album_number();
                    album_date();
                    g_album_shown = 1;
                    frame_show(-1, 0, 0, 0, 1, 0);
                    break;
                case 3:
                    old = g_cg_now;
                    g_cg_now++;
                    if (g_cg_now >= g_cg_count) g_cg_now = 0;
                    if (old != g_cg_now) {
                        album_number();
                        album_date();
                        gal_show(&g_cg[g_cg_now], 2);
                    }
                    break;
                case 4:
                    old = g_cg_now;
                    for (i = 0; i < 10; i++) {
                        g_cg_now++;
                        if (g_cg_now >= g_cg_count) {
                            if (g_cg_count <= 10) {
                                g_cg_now = g_cg_count - 1;
                                break;
                            }
                            g_cg_now = 0;
                        }
                    }
                    if (old != g_cg_now) {
                        album_number();
                        album_date();
                        gal_show(&g_cg[g_cg_now], 2);
                    }
                    break;
                case 5:
                    g_cg_view = 1;
                    g_album_at = 6;
                    album_view(6);
                    frame_show(-1, 0, 0, 0, 1, 0);
                    g_album_at = 6;
                    break;
                case 6:
                    g_cg_view = 0;
                    g_album_at = 5;
                    album_view(5);
                    frame_show(-1, 0, 0, 0, 1, 0);
                    g_album_at = 5;
                    break;
                }
                if (g_album_at == 7) {
                    g_album_shown = 0;
                    if (ask_run("\203\101\203\213\203\157\203\200\202\251\202\347\215\355\217\234")) {
                        cg_delete(g_cg_now);
                        note_run("\203\101\203\213\203\157\203\200\202\251\202\347\215\355\217\234\202\265\202\334\202\265\202\275");
                        if (g_cg_count <= 0) {
                            note_run("\223\157\230\136\202\263\202\352\202\304\202\242\202\351\212\107\202\252\202\120\226\207\202\340\202\240\202\350\202\334\202\271\202\361");
                            return;
                        }
                        gal_show(&g_cg[g_cg_now], 2);
                    }
                    album_mouse();
                    album_light(0);
                    album_number();
                    album_date();
                    g_album_shown = 1;
                    frame_show(-1, 0, 0, 0, 1, 0);
                } else if (g_album_at == 8) return;
            }
        } else if (g_up & 16) {
            sound_play(1, 0);
            return;
        }
        frame_show(-1, 0, 0, 0, 0, 0);
    }
}

// FUNCTION 0x4048F0
void album_run(void)
{
    int n;

    album_clear();
    album_make();
    n = g_part;
    g_part = 8;
    g_album_shown = 1;
    g_album_now = -1;
    g_album_col = 2;
    g_album_row = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
    album_wait();
    g_album_shown = 0;
    g_part = n;
    album_free();
    gal_back(0);
}

// FUNCTION 0x404970
void album_full(void)
{
    int old = g_cg_now;

    gal_caption_on(1);
    frame_show(-1, 0, 0, 0, 1, 0);
    while (1) {
        win_idle();
        input_take(&g_held, &g_down, &g_up);
        if (g_up & 32) {
            g_cg_now++;
            if (g_cg_now >= g_cg_count) g_cg_now = 0;
            gal_show(&g_cg[g_cg_now], 0);
            if (old == g_cg_now) {
                sound_play(0, 0);
                break;
            }
        } else if (g_up & 16) {
            sound_play(1, 0);
            break;
        }
        frame_show(-1, 0, 0, 0, 0, 0);
    }
    gal_dim();
    gal_caption_on(0);
    frame_show(-1, 0, 0, 0, 1, 0);
}
