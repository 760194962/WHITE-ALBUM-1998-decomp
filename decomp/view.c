/* view_: The picture behind the text: one gives way to the next in some forty ways, or moves. Cards with the name of a day. */
#include "wa.h"
#include "font.h"
#include "game.h"
#include "day.h"
#include "effect.h"
#include "frame.h"
#include "line.h"
#include "weather.h"
#include "gallery.h"

// SYMBOL 0x4170E0 window_load
// SYMBOL 0x417E70 talk_hide
// SYMBOL 0x417F30 talk_unhide
// SYMBOL 0x423130 state_colour
// SYMBOL 0x44F1A0 g_card_picts
// SYMBOL 0x44F208 g_card_shown
// SYMBOL 0x468240 g_view_next
// SYMBOL 0x4684F4 g_frame_whole
// SYMBOL 0x4712FC g_skip_read
// SYMBOL 0x471300 g_view
// SYMBOL 0x47133C g_view_x
// SYMBOL 0x4755F4 g_end_can_skip
// SYMBOL 0x4755F8 g_end_skip
// SYMBOL 0x475600 g_end_on

void window_load(int);
void talk_hide(void);
void talk_unhide(void);
void state_colour(void);
static Pict g_card_picts[2];
static int g_card_shown;
extern Pict g_view_next;
extern int g_frame_whole;
extern int g_skip_read;
extern Pict g_view;
extern int g_view_x;
extern int g_end_can_skip;
extern int g_end_skip;
extern int g_end_on;
extern BYTE g_down;
extern int g_fast_back;
extern BYTE g_held;
extern int g_no_wait;
extern int g_scroll_y;
extern BYTE g_up;
void input_reset(int pad);
void input_take(BYTE *held, BYTE *down, BYTE *up);
// SYMBOL 0x406350 chara_free
// SYMBOL 0x40BAA0 tint_set
// SYMBOL 0x40C0D0 show_1
// SYMBOL 0x40C160 show_2
// SYMBOL 0x40C1E0 show_5
// SYMBOL 0x40C260 show_2_slow
// SYMBOL 0x40C2E0 show_3
// SYMBOL 0x40C380 show_4
// SYMBOL 0x40C420 show_6
// SYMBOL 0x40C4B0 show_7
// SYMBOL 0x467DE4 g_panels_on
extern int g_panels_on;
void chara_free(void);
void tint_set(int a1, int a2, int a3);
void show_1(int a1, int a2);
void show_2(int a1, int a2);
void show_2_slow(int a1, int a2);
void show_3(int a1, int a2, int a3);
void show_4(int a1, int a2, int a3);
void show_5(int a1, int a2);
void show_6(int a1, int a2);
void show_7(int a1, int a2);

// FUNCTION 0x404A50
void view_clear(void)
{
    pict_clear(&g_view);
    pict_clear(&g_view_next);
    g_view_x = 0;
    g_scroll_y = 0;
}

// FUNCTION 0x404A80
void view_load(Pict *p, int n, int kind, int next)
{
    if (n == -1) return;
    switch (kind) {
    case 0:
        pict_load_n(p, "wabg.pak", "n2bg%04d.grp", n, next);
        g_game.view_id = n;
        g_game.view_time = n / 1000;
        g_game.view_kind = 0;
        window_load(0);
        state_colour();
        break;
    case 1:
        pict_load_n(p, "waeg.pak", "n2eg%03d.grp", n, next);
        g_game.view_id = n;
        g_game.view_kind = 1;
        cg_keep(0);
        window_load(1);
        break;
    case 2:
        pict_load_n(p, "wahg.pak", "n2hg%03d.grp", n, next);
        g_game.view_id = n;
        g_game.view_kind = 2;
        cg_keep(0);
        window_load(1);
        break;
    case 3:
        pict_load_n(p, "waed.pak", "n2ed%03d.grp", n, next);
        g_game.view_id = n;
        g_game.view_kind = 3;
        break;
    }
    p->on = 1;
    pal_changed(0);
}

// FUNCTION 0x404C00
void view_pal(int a1, int a2)
{
    switch (a2) {
    case 0:
        pal_load_n("wabg.pak", "n2bg%04d.grp", a1, 0);
        pal_changed(0);
        return;
    case 1:
        pal_load_n("waeg.pak", "n2eg%03d.grp", a1, 0);
        pal_changed(0);
        return;
    case 2:
        pal_load_n("wahg.pak", "n2hg%03d.grp", a1, 0);
        pal_changed(0);
        return;
    case 3:
        pal_load_n("waed.pak", "n2ed%03d.grp", a1, 0);
        break;
    }
    pal_changed(0);
}

// FUNCTION 0x404CC0
void view_free(int a1)
{
    pict_free(&g_view);
    pict_free(&g_view_next);
    g_game.view_id = -1;
    g_game.fade_wipe_kind = 12;
    g_game.fade_wipe_colour = a1;
}

// FUNCTION 0x404D00
void count_to(int *p, int ms, int step, int to)
{
    int down;
    DWORD t;

    if (*p != to && step > 0) {
        down = *p > to;
        t = 0;
        frame_show(-1, 0, 0, 0, 1, 0);
        while (1) {
            if (g_end_skip || g_no_wait || g_fast_back) break;
            if (timer_wait(ms, t) == 0) {
                if (down == 0) {
                    *p += step;
                    if (*p >= to) break;
                } else {
                    *p -= step;
                    if (*p <= to) break;
                }
                timer_start(&t);
                g_frame_whole = 1;
            }
            frame_show(-1, 0, 0, 0, 0, 0);
        }
    }
}

// FUNCTION 0x404DC0
void view_change(int n, int out, int in, int tint, int kind)
{
    int light;
    int sepia;

    if (g_end_skip) {
        return;
    }
    if (out) {
        talk_hide();
    }
    light = g_game.tint;
    if (g_game.fade_wipe_kind == 12) {
        out = 0;
    }
    sepia = 1;
    if (g_game.status_on == 0 || g_panels_on == 0) {
        sepia = 0;
    }
    if (g_game.view_kind == 0 && g_game.view_id == 1) {
        tint = 1;
        out = sepia == 1 ? 3 : 1;
    }
    if (out) {
        g_game.fade_wipe_colour = tint;
    }
    if (g_game.view_kind == 0 && g_game.view_id == 0 && out == 2 && sepia == 0) {
        out = 1;
    }
    if (kind == 0 && n == 0 && in == 2 && sepia == 0) {
        in = 1;
    }
    if (g_game.view_kind == 0 && g_game.view_id == 0 && out == 1 && sepia == 1) {
        out = 2;
    }
    if (kind == 0 && n == 0 && in == 1 && sepia == 1) {
        in = 2;
    }
    switch (out) {
    case 0:
        break;
    case 2:
        tint_set(1, 3, 1);
        break;
    case 3:
        tint_set(2, 3, 1);
        break;
    case 4:
        g_game.fade_wipe_kind = 1;
        g_game.fade_wipe_n = 0;
        count_to(&g_game.fade_wipe_n, 30, 1, 8);
        break;
    case 5:
        g_game.fade_wipe_kind = 1;
        g_game.fade_wipe_n = 52;
        count_to(&g_game.fade_wipe_n, 30, 2, 37);
        break;
    case 6:
        g_game.fade_wipe_kind = 1;
        g_game.fade_wipe_n = 37;
        count_to(&g_game.fade_wipe_n, 30, 1, 23);
        break;
    case 7:
        g_game.fade_wipe_kind = 2;
        g_game.fade_wipe_n = 0;
        g_game.fade_wipe_dir = 0;
        count_to(&g_game.fade_wipe_n, 30, 2, 50);
        break;
    case 8:
        g_game.fade_wipe_kind = 2;
        g_game.fade_wipe_n = 50;
        g_game.fade_wipe_dir = 1;
        count_to(&g_game.fade_wipe_n, 30, 2, 0);
        break;
    case 9:
        g_game.fade_wipe_kind = 4;
        g_game.fade_wipe_n = 0;
        g_game.fade_wipe_dir = 0;
        count_to(&g_game.fade_wipe_n, 30, 2, 40);
        break;
    case 10:
        g_game.fade_wipe_kind = 4;
        g_game.fade_wipe_n = 40;
        g_game.fade_wipe_dir = 1;
        count_to(&g_game.fade_wipe_n, 30, 2, 0);
        break;
    case 11:
        g_game.fade_wipe_kind = 3;
        g_game.fade_wipe_n = 0;
        g_game.fade_wipe_dir = 0;
        count_to(&g_game.fade_wipe_n, 30, 2, 50);
        break;
    case 12:
        g_game.fade_wipe_kind = 3;
        g_game.fade_wipe_n = 50;
        g_game.fade_wipe_dir = 1;
        count_to(&g_game.fade_wipe_n, 30, 2, 0);
        break;
    case 13:
        g_game.fade_wipe_kind = 5;
        g_game.fade_wipe_n = 0;
        g_game.fade_wipe_dir = 0;
        count_to(&g_game.fade_wipe_n, 30, 2, 40);
        break;
    case 14:
        g_game.fade_wipe_kind = 5;
        g_game.fade_wipe_n = 40;
        g_game.fade_wipe_dir = 1;
        count_to(&g_game.fade_wipe_n, 30, 2, 0);
        break;
    case 15:
        show_3(1, 0, 0);
        break;
    case 16:
        show_3(1, 0, 1);
        break;
    case 17:
        show_4(1, 0, 0);
        break;
    case 18:
        show_4(1, 0, 1);
        break;
    case 19:
        show_1(1, 0);
        break;
    case 20:
        show_2(1, 0);
        break;
    case 21:
        show_5(1, 0);
        break;
    case 22:
        g_game.fade_wipe_kind = 6;
        g_game.fade_wipe_n = 0;
        count_to(&g_game.fade_wipe_n, 30, 1, 24);
        break;
    case 23:
        g_game.fade_wipe_kind = 7;
        g_game.fade_wipe_n = 0;
        count_to(&g_game.fade_wipe_n, 30, 1, 19);
        break;
    case 24:
        g_game.fade_wipe_kind = 8;
        g_game.fade_wipe_n = 0;
        count_to(&g_game.fade_wipe_n, 30, 1, 28);
        break;
    case 25:
        g_game.fade_wipe_kind = 9;
        g_game.fade_wipe_n = 0;
        count_to(&g_game.fade_wipe_n, 30, 1, 23);
        break;
    case 26:
        g_game.fade_wipe_kind = 10;
        g_game.fade_wipe_n = 0;
        count_to(&g_game.fade_wipe_n, 30, 1, 28);
        break;
    case 27:
        g_game.fade_wipe_kind = 11;
        g_game.fade_wipe_n = 0;
        count_to(&g_game.fade_wipe_n, 30, 1, 23);
        break;
    case 28:
        g_game.fade_wipe_kind = 13;
        g_game.fade_wipe_n = 0;
        g_game.fade_wipe_dir = 0;
        count_to(&g_game.fade_wipe_n, 30, 1, 90);
        break;
    case 29:
        g_game.fade_wipe_kind = 13;
        g_game.fade_wipe_n = 90;
        g_game.fade_wipe_dir = 1;
        count_to(&g_game.fade_wipe_n, 30, 1, 0);
        break;
    case 30:
        g_game.fade_wipe_kind = 14;
        g_game.fade_wipe_n = 0;
        g_game.fade_wipe_dir = 0;
        count_to(&g_game.fade_wipe_n, 30, 1, 70);
        break;
    case 31:
        g_game.fade_wipe_kind = 14;
        g_game.fade_wipe_n = 70;
        g_game.fade_wipe_dir = 1;
        count_to(&g_game.fade_wipe_n, 30, 1, 0);
        break;
    case 33:
        g_game.fade_wipe_kind = 15;
        g_game.fade_wipe_n = 0;
        g_game.fade_wipe_dir = 0;
        count_to(&g_game.fade_wipe_n, 30, 1, 90);
        break;
    case 34:
        g_game.fade_wipe_kind = 15;
        g_game.fade_wipe_n = 90;
        g_game.fade_wipe_dir = 1;
        count_to(&g_game.fade_wipe_n, 30, 1, 0);
        break;
    case 35:
        g_game.fade_wipe_kind = 16;
        g_game.fade_wipe_n = 0;
        g_game.fade_wipe_dir = 0;
        count_to(&g_game.fade_wipe_n, 30, 1, 70);
        break;
    case 36:
        g_game.fade_wipe_kind = 16;
        g_game.fade_wipe_n = 70;
        g_game.fade_wipe_dir = 1;
        count_to(&g_game.fade_wipe_n, 30, 1, 0);
        break;
    case 37:
        show_6(1, 0);
        break;
    case 38:
        show_7(1, 0);
        break;
    case 39:
        show_2_slow(2, 0);
        break;
    case 40:
        tint_set(1, 8, 1);
        break;
    case 41:
        tint_set(2, 8, 1);
        break;
    default:
        break;
    }
    if (g_end_skip) {
        return;
    }
    if (out) {
        switch (out) {
        case 2:
            view_free(2);
            break;
        case 3:
            view_free(1);
            break;
        case 15:
        case 16:
        case 17:
        case 18:
        case 19:
        case 20:
        case 21:
            view_free(2);
            break;
        case 37:
        case 38:
            view_free(2);
            break;
        case 39:
            view_free(1);
            break;
        case 40:
            view_free(2);
            break;
        case 41:
            view_free(1);
            break;
        default:
            view_free(g_game.fade_wipe_colour);
            break;
        }
        frame_show(-1, 0, 0, 0, 1, 0);
        tint_set(light, 0, 1);
        chara_free();
        snow_stop(0);
        rain_stop(0);
        blow_stop(0);
        g_view_x = 0;
        g_scroll_y = 0;
    }
    if (in) {
        view_load(&g_view, n, kind, 1);
        switch (in) {
        case 2:
            if (g_game.fade_wipe_colour == 1) {
                tint_set(2, 0, 1);
                g_game.fade_wipe_kind = 0;
                frame_show(-1, 0, 0, 0, 1, 0);
                in = 3;
            } else {
                tint_set(1, 0, 1);
                g_game.fade_wipe_kind = 0;
                frame_show(-1, 0, 0, 0, 1, 0);
            }
            break;
        case 3:
            if (g_game.fade_wipe_colour == 2) {
                tint_set(1, 0, 1);
                g_game.fade_wipe_kind = 0;
                frame_show(-1, 0, 0, 0, 1, 0);
                in = 2;
            } else {
                tint_set(2, 0, 1);
                g_game.fade_wipe_kind = 0;
                frame_show(-1, 0, 0, 0, 1, 0);
            }
            break;
        case 15:
        case 16:
        case 17:
        case 18:
        case 19:
        case 20:
        case 21:
            if (g_game.fade_wipe_colour == 1) {
                tint_set(2, 0, 1);
                g_game.fade_wipe_kind = 0;
                frame_show(-1, 0, 0, 0, 1, 0);
                in = 3;
            } else {
                tint_set(1, 0, 1);
                g_game.fade_wipe_kind = 0;
                frame_show(-1, 0, 0, 0, 1, 0);
            }
            break;
        case 37:
        case 38:
            if (g_game.fade_wipe_colour == 1) {
                tint_set(2, 0, 1);
                g_game.fade_wipe_kind = 0;
                frame_show(-1, 0, 0, 0, 1, 0);
                in = 3;
            } else {
                tint_set(1, 0, 1);
                g_game.fade_wipe_kind = 0;
                frame_show(-1, 0, 0, 0, 1, 0);
            }
            break;
        case 39:
            if (g_game.fade_wipe_colour == 2) {
                tint_set(1, 0, 1);
                g_game.fade_wipe_kind = 0;
                frame_show(-1, 0, 0, 0, 1, 0);
                in = 2;
            } else {
                tint_set(2, 0, 1);
                g_game.fade_wipe_kind = 0;
                frame_show(-1, 0, 0, 0, 1, 0);
            }
            break;
        case 40:
            if (g_game.fade_wipe_colour == 1) {
                tint_set(2, 0, 1);
                g_game.fade_wipe_kind = 0;
                frame_show(-1, 0, 0, 0, 1, 0);
                in = 3;
            } else {
                tint_set(1, 0, 1);
                g_game.fade_wipe_kind = 0;
                frame_show(-1, 0, 0, 0, 1, 0);
            }
            break;
        case 41:
            if (g_game.fade_wipe_colour == 2) {
                tint_set(1, 0, 1);
                g_game.fade_wipe_kind = 0;
                frame_show(-1, 0, 0, 0, 1, 0);
                in = 2;
            } else {
                tint_set(2, 0, 1);
                g_game.fade_wipe_kind = 0;
                frame_show(-1, 0, 0, 0, 1, 0);
            }
            break;
        }
    }
    switch (in) {
    case 2:
    case 3:
        tint_set(light, 3, 1);
        break;
    case 4:
        g_game.fade_wipe_kind = 1;
        g_game.fade_wipe_n = 7;
        count_to(&g_game.fade_wipe_n, 30, 1, 0);
        break;
    case 5:
        g_game.fade_wipe_kind = 1;
        g_game.fade_wipe_n = 8;
        count_to(&g_game.fade_wipe_n, 30, 2, 24);
        break;
    case 6:
        g_game.fade_wipe_kind = 1;
        g_game.fade_wipe_n = 53;
        count_to(&g_game.fade_wipe_n, 30, 1, 67);
        break;
    case 7:
        g_game.fade_wipe_kind = 2;
        g_game.fade_wipe_n = 0;
        g_game.fade_wipe_dir = 1;
        count_to(&g_game.fade_wipe_n, 30, 2, 50);
        break;
    case 8:
        g_game.fade_wipe_kind = 2;
        g_game.fade_wipe_n = 50;
        g_game.fade_wipe_dir = 0;
        count_to(&g_game.fade_wipe_n, 30, 2, 0);
        break;
    case 9:
        g_game.fade_wipe_kind = 4;
        g_game.fade_wipe_n = 0;
        g_game.fade_wipe_dir = 1;
        count_to(&g_game.fade_wipe_n, 30, 2, 40);
        break;
    case 10:
        g_game.fade_wipe_kind = 4;
        g_game.fade_wipe_n = 40;
        g_game.fade_wipe_dir = 0;
        count_to(&g_game.fade_wipe_n, 30, 2, 0);
        break;
    case 11:
        g_game.fade_wipe_kind = 3;
        g_game.fade_wipe_n = 0;
        g_game.fade_wipe_dir = 1;
        count_to(&g_game.fade_wipe_n, 30, 2, 50);
        break;
    case 12:
        g_game.fade_wipe_kind = 3;
        g_game.fade_wipe_n = 50;
        g_game.fade_wipe_dir = 0;
        count_to(&g_game.fade_wipe_n, 30, 2, 0);
        break;
    case 13:
        g_game.fade_wipe_kind = 5;
        g_game.fade_wipe_n = 0;
        g_game.fade_wipe_dir = 1;
        count_to(&g_game.fade_wipe_n, 30, 2, 40);
        break;
    case 14:
        g_game.fade_wipe_kind = 5;
        g_game.fade_wipe_n = 40;
        g_game.fade_wipe_dir = 0;
        count_to(&g_game.fade_wipe_n, 30, 2, 0);
        break;
    case 15:
        show_3(light, 1, 0);
        break;
    case 16:
        show_3(light, 1, 1);
        break;
    case 17:
        show_4(light, 1, 0);
        break;
    case 18:
        show_4(light, 1, 1);
        break;
    case 19:
        show_1(light, 1);
        break;
    case 20:
        show_2(light, 1);
        break;
    case 21:
        show_5(light, 1);
        break;
    case 22:
        g_game.fade_wipe_kind = 6;
        g_game.fade_wipe_n = 24;
        count_to(&g_game.fade_wipe_n, 30, 1, -1);
        break;
    case 23:
        g_game.fade_wipe_kind = 7;
        g_game.fade_wipe_n = 19;
        count_to(&g_game.fade_wipe_n, 30, 1, -1);
        break;
    case 24:
        g_game.fade_wipe_kind = 8;
        g_game.fade_wipe_n = 28;
        count_to(&g_game.fade_wipe_n, 30, 1, -1);
        break;
    case 25:
        g_game.fade_wipe_kind = 9;
        g_game.fade_wipe_n = 23;
        count_to(&g_game.fade_wipe_n, 30, 1, -1);
        break;
    case 26:
        g_game.fade_wipe_kind = 10;
        g_game.fade_wipe_n = 28;
        count_to(&g_game.fade_wipe_n, 30, 1, -1);
        break;
    case 27:
        g_game.fade_wipe_kind = 11;
        g_game.fade_wipe_n = 23;
        count_to(&g_game.fade_wipe_n, 30, 1, -1);
        break;
    case 28:
        g_game.fade_wipe_kind = 13;
        g_game.fade_wipe_n = 0;
        g_game.fade_wipe_dir = 1;
        count_to(&g_game.fade_wipe_n, 30, 1, 90);
        break;
    case 29:
        g_game.fade_wipe_kind = 13;
        g_game.fade_wipe_n = 90;
        g_game.fade_wipe_dir = 0;
        count_to(&g_game.fade_wipe_n, 30, 1, 0);
        goto done;
    case 30:
        g_game.fade_wipe_kind = 14;
        g_game.fade_wipe_n = 0;
        g_game.fade_wipe_dir = 1;
        count_to(&g_game.fade_wipe_n, 30, 1, 70);
        break;
    case 31:
        g_game.fade_wipe_kind = 14;
        g_game.fade_wipe_n = 70;
        g_game.fade_wipe_dir = 0;
        count_to(&g_game.fade_wipe_n, 30, 1, 0);
        goto done;
    case 33:
        g_game.fade_wipe_kind = 15;
        g_game.fade_wipe_n = 0;
        g_game.fade_wipe_dir = 1;
        count_to(&g_game.fade_wipe_n, 30, 1, 90);
        break;
    case 34:
        g_game.fade_wipe_kind = 15;
        g_game.fade_wipe_n = 90;
        g_game.fade_wipe_dir = 0;
        count_to(&g_game.fade_wipe_n, 30, 1, 0);
        goto done;
    case 35:
        g_game.fade_wipe_kind = 16;
        g_game.fade_wipe_n = 0;
        g_game.fade_wipe_dir = 1;
        count_to(&g_game.fade_wipe_n, 30, 1, 70);
        break;
    case 36:
        g_game.fade_wipe_kind = 16;
        g_game.fade_wipe_n = 70;
        g_game.fade_wipe_dir = 0;
        count_to(&g_game.fade_wipe_n, 30, 1, 0);
        break;
    case 37:
        show_6(light, 1);
        break;
    case 38:
        show_7(light, 1);
        break;
    case 39:
        show_2_slow(light, 1);
        break;
    case 40:
    case 41:
        tint_set(light, 8, 1);
        break;
    case 0:
        break;
    default:
        break;
    }
done:
    if (g_end_skip) {
        return;
    }
    if (in) {
        g_game.fade_wipe_kind = 0;
        frame_show(-1, 0, 0, 0, 1, 0);
    }
    if (in) {
        talk_unhide();
    }
    input_reset(0);
}

// FUNCTION 0x405930
void view_over(int n, int how, int kind)
{
    int sum;
    HDC dc;
    DWORD t;

    if (g_end_skip == 0) {
        talk_hide();
        if (how == 32) {
            pal_fade_start();
            pal_mask_all(1);
            view_load(&g_view_next, n, kind, 2);
        } else {
            view_load(&g_view_next, n, kind, 0);
        }
        g_view_next.under = 0;
        switch (how) {
        case 0:
            chara_free();
            break;
        case 4:
            g_game.view_wipe_kind = 1;
            g_game.view_wipe_n = 8;
            count_to(&g_game.view_wipe_n, 30, 1, 0);
            break;
        case 5:
            g_game.view_wipe_kind = 1;
            g_game.view_wipe_n = 8;
            count_to(&g_game.view_wipe_n, 30, 2, 24);
            break;
        case 6:
            g_game.view_wipe_kind = 1;
            g_game.view_wipe_n = 53;
            count_to(&g_game.view_wipe_n, 30, 1, 67);
            break;
        case 7:
            g_game.view_wipe_kind = 2;
            g_game.view_wipe_n = 0;
            g_game.view_wipe_dir = 0;
            count_to(&g_game.view_wipe_n, 30, 2, 50);
            break;
        case 8:
            g_game.view_wipe_kind = 2;
            g_game.view_wipe_n = 50;
            g_game.view_wipe_dir = 1;
            count_to(&g_game.view_wipe_n, 30, 2, 0);
            break;
        case 9:
            g_game.view_wipe_kind = 4;
            g_game.view_wipe_n = 0;
            g_game.view_wipe_dir = 0;
            count_to(&g_game.view_wipe_n, 30, 2, 40);
            break;
        case 10:
            g_game.view_wipe_kind = 4;
            g_game.view_wipe_n = 40;
            g_game.view_wipe_dir = 1;
            count_to(&g_game.view_wipe_n, 30, 2, 0);
            break;
        case 11:
            g_game.view_wipe_kind = 3;
            g_game.view_wipe_n = 0;
            g_game.view_wipe_dir = 0;
            count_to(&g_game.view_wipe_n, 30, 2, 50);
            break;
        case 12:
            g_game.view_wipe_kind = 3;
            g_game.view_wipe_n = 50;
            g_game.view_wipe_dir = 1;
            count_to(&g_game.view_wipe_n, 30, 2, 0);
            break;
        case 13:
            g_game.view_wipe_kind = 5;
            g_game.view_wipe_n = 0;
            g_game.view_wipe_dir = 0;
            count_to(&g_game.view_wipe_n, 30, 2, 40);
            break;
        case 14:
            g_game.view_wipe_kind = 5;
            g_game.view_wipe_n = 40;
            g_game.view_wipe_dir = 1;
            count_to(&g_game.view_wipe_n, 30, 2, 0);
            break;
        case 22:
            g_game.view_wipe_kind = 6;
            g_game.view_wipe_n = 0;
            count_to(&g_game.view_wipe_n, 30, 1, 24);
            break;
        case 23:
            g_game.view_wipe_kind = 7;
            g_game.view_wipe_n = 0;
            count_to(&g_game.view_wipe_n, 30, 1, 19);
            break;
        case 24:
            g_game.view_wipe_kind = 8;
            g_game.view_wipe_n = 0;
            count_to(&g_game.view_wipe_n, 30, 1, 28);
            break;
        case 25:
            g_game.view_wipe_kind = 9;
            g_game.view_wipe_n = 0;
            count_to(&g_game.view_wipe_n, 30, 1, 23);
            break;
        case 26:
            g_game.view_wipe_kind = 10;
            g_game.view_wipe_n = 0;
            count_to(&g_game.view_wipe_n, 30, 1, 28);
            break;
        case 27:
            g_game.view_wipe_kind = 11;
            g_game.view_wipe_n = 0;
            count_to(&g_game.view_wipe_n, 30, 1, 23);
            break;
        case 28:
            g_game.view_wipe_kind = 13;
            g_game.view_wipe_n = 0;
            g_game.view_wipe_dir = 0;
            count_to(&g_game.view_wipe_n, 30, 1, 90);
            break;
        case 29:
            g_game.view_wipe_kind = 13;
            g_game.view_wipe_n = 90;
            g_game.view_wipe_dir = 1;
            count_to(&g_game.view_wipe_n, 30, 1, 0);
            break;
        case 30:
            g_game.view_wipe_kind = 14;
            g_game.view_wipe_n = 0;
            g_game.view_wipe_dir = 0;
            count_to(&g_game.view_wipe_n, 30, 1, 70);
            break;
        case 31:
            g_game.view_wipe_kind = 14;
            g_game.view_wipe_n = 70;
            g_game.view_wipe_dir = 1;
            count_to(&g_game.view_wipe_n, 30, 1, 0);
            break;
        case 32:
            g_game.view_wipe_kind = 1;
            g_game.view_wipe_n = 8;
            t = 0;
            sum = 0;
            frame_show(-1, 0, 0, 0, 1, 0);
            while (1) {
                if (g_no_wait || g_fast_back) break;
                if (timer_wait(30, t) == 0) {
                    sum += 32;
                    g_game.view_wipe_n--;
                    if (g_game.view_wipe_n == 0) break;
                    timer_start(&t);
                    g_frame_whole = 1;
                    dc = GetDC(g_hwnd);
                    pal_fade(dc, sum);
                    ReleaseDC(g_hwnd, dc);
                }
                frame_show(-1, 0, 0, 0, 0, 0);
            }
            dc = GetDC(g_hwnd);
            pal_fade(dc, sum);
            ReleaseDC(g_hwnd, dc);
            g_game.view_wipe_kind = 0;
            frame_show(-1, 0, 0, 0, 1, 0);
            g_game.view_wipe_kind = -1;
            view_pal(n, kind);
            break;
        case 33:
            g_game.view_wipe_kind = 15;
            g_game.view_wipe_n = 0;
            g_game.view_wipe_dir = 0;
            count_to(&g_game.view_wipe_n, 30, 1, 90);
            break;
        case 34:
            g_game.view_wipe_kind = 15;
            g_game.view_wipe_n = 90;
            g_game.view_wipe_dir = 1;
            count_to(&g_game.view_wipe_n, 30, 1, 0);
            break;
        case 35:
            g_game.view_wipe_kind = 16;
            g_game.view_wipe_n = 0;
            g_game.view_wipe_dir = 0;
            count_to(&g_game.view_wipe_n, 30, 1, 70);
            break;
        case 36:
            g_game.view_wipe_kind = 16;
            g_game.view_wipe_n = 70;
            g_game.view_wipe_dir = 1;
            count_to(&g_game.view_wipe_n, 30, 1, 0);
            break;
        }
        if (g_end_skip == 0) {
            g_game.view_wipe_kind = 0;
            frame_show(-1, 0, 0, 0, 1, 0);
            g_game.view_wipe_kind = -1;
            g_view_x = 0;
            g_scroll_y = 0;
            pict_free(&g_view);
            mem_copy(&g_view, &g_view_next, sizeof(Pict));
            g_game.view_id = n;
            g_view_next.mem = 0;
            g_view_next.data = 0;
            g_view_next.on = 0;
            talk_unhide();
            input_reset(0);
        }
    }
}

// FUNCTION 0x405E50
void view_scroll(int x, int y, int ms)
{
    int x0, y0, armed;
    int start, now;

    if (g_end_skip) return;
    if (ms == 0) {
        g_view_x = x;
        g_scroll_y = y;
        return;
    }
    talk_hide();
    timer_start(&start);
    x0 = g_view_x;
    y0 = g_scroll_y;
    input_reset(0);
    armed = 0;
    while (1) {
        if (g_end_skip) return;
        if (g_no_wait) {
            g_view_x = x;
            g_scroll_y = y;
            break;
        }
        timer_start(&now);
        if (now < start) start = 0;
        if (line_point(x0, y0, x, y, &g_view_x, &g_scroll_y, (now - start) / ms)) break;
        frame_show(-1, 0, 0, 0, 1, 0);
        input_take(&g_held, &g_down, &g_up);
        win_idle();
        if (g_end_on && g_end_can_skip) {
            if ((g_up & 32) && armed) {
                g_end_skip = 1;
                break;
            }
            armed = 1;
        }
    }
    if (g_end_skip) return;
    frame_show(-1, 0, 0, 0, 1, 0);
    talk_unhide();
}

// FUNCTION 0x405FC0
void view_draw(void)
{
    int w, h, x, y;

    if (g_view.data) {
        g_view.x = g_view_x;
        g_view.y = g_scroll_y;
        pict_show(&g_view);
        w = g_view.data[0];
        h = g_view.data[1];
        if (g_view_x > 0) {
            if (g_scroll_y > 0) {
                box_fill(0, 0, g_view_x - 1, 479, 2);
                box_fill(g_view_x, 0, 639, g_scroll_y - 1, 2);
            } else if (g_scroll_y < 0) {
                box_fill(0, 0, g_view_x - 1, 479, 2);
                y = h + g_scroll_y;
                if (h < 480) box_fill(g_view_x, y, 639, 479, 2);
            } else {
                box_fill(0, 0, g_view_x - 1, 479, 2);
            }
        } else if (g_view_x < 0) {
            if (g_scroll_y > 0) {
                x = w + g_view_x;
                if (w < 640) box_fill(x, 0, 639, 479, 2);
                box_fill(0, 0, g_view_x + 639, g_scroll_y - 1, 2);
            } else if (g_scroll_y < 0) {
                x = w + g_view_x;
                if (w < 640) box_fill(x, 0, 639, 479, 2);
                y = h + g_scroll_y;
                if (h < 480) box_fill(0, y, g_view_x + 639, 479, 2);
            } else {
                x = w + g_view_x;
                if (w < 640) box_fill(x, 0, 639, 479, 2);
            }
        } else {
            if (g_scroll_y > 0) {
                box_fill(0, 0, 639, g_scroll_y - 1, 2);
            } else if (g_scroll_y < 0) {
                y = h + g_scroll_y;
                if (h < 480) box_fill(0, y, g_view_x + 639, 479, 2);
            }
        }
    } else {
        box_fill(0, 0, 639, 479, 2);
    }
}

// FUNCTION 0x4061C0
void card_clear(void)
{
    pict_clear_n(&g_card_picts[0], 2);
    g_card_shown = 0;
}

// FUNCTION 0x4061E0
void card_free(void)
{
    pict_free_n(&g_card_picts[0], 2);
    g_card_shown = 0;
}

// FUNCTION 0x406200
void card_show(int a1, int a2)
{
    card_clear();
    view_change(9999, 3, 0, 1, 0);
    pict_load_n(&g_card_picts[1], "waca.pak", "n2ca%03d.grp", a2, 1);
    g_card_picts[1].x = 60;
    g_card_picts[0].x = 60;
    g_card_picts[1].on = 1;
    g_card_picts[1].y = 55;
    g_card_picts[0].y = 55;
    pal_refresh();
    g_card_shown = 1;
    view_change(9999, 0, 39, 1, 0);
    if (g_skip_read == 0) wait_ms(1000, 1);
    view_change(9999, 39, 0, 1, 0);
    card_free();
    frame_show(-1, 0, 0, 0, 1, 0);
    view_change(1, 0, 1, 1, 0);
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 0, 0);
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 1, 0);
    pal_changed(0);
}

// FUNCTION 0x406320
void card_draw(void)
{
    if (g_card_shown) pict_show_n(&g_card_picts[0], 2);
}
