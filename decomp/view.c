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

// SYMBOL 0x404DC0 view_change
// SYMBOL 0x4170E0 window_load
// SYMBOL 0x417E70 talk_hide
// SYMBOL 0x417F30 talk_unhide
// SYMBOL 0x423130 state_colour
// SYMBOL 0x44F1A0 g_44f1a0
// SYMBOL 0x44F208 g_44f208
// SYMBOL 0x468240 g_view_next
// SYMBOL 0x4684F4 g_4684f4
// SYMBOL 0x4712FC g_4712fc
// SYMBOL 0x471300 g_view
// SYMBOL 0x47133C g_47133c
// SYMBOL 0x4755F4 g_4755f4
// SYMBOL 0x4755F8 g_4755f8
// SYMBOL 0x475600 g_475600

void view_change(int, int, int, int, int);
void window_load(int);
void talk_hide(void);
void talk_unhide(void);
void state_colour(void);
extern Pict g_44f1a0[2];
extern int g_44f208;
extern Pict g_view_next;
extern int g_4684f4;
extern int g_4712fc;
extern Pict g_view;
extern int g_47133c;
extern int g_4755f4;
extern int g_4755f8;
extern int g_475600;
extern BYTE g_down;
extern int g_fast_back;
extern BYTE g_held;
extern int g_no_wait;
extern int g_scroll_y;
extern BYTE g_up;
void input_reset(int pad);
void input_take(BYTE *held, BYTE *down, BYTE *up);



// FUNCTION 0x404A50
void view_clear(void)
{
    pict_clear(&g_view);
    pict_clear(&g_view_next);
    g_47133c = 0;
    g_scroll_y = 0;
}

// FUNCTION 0x404A80
void view_load(Pict *p, int n, int kind, int next)
{
    if (n == -1) return;
    switch (kind) {
    case 0:
        pict_load_n(p, "wabg.pak", "n2bg%04d.grp", n, next);
        g_game.at_471380 = n;
        g_game.at_471388 = n / 1000;
        g_game.at_471384 = 0;
        window_load(0);
        state_colour();
        break;
    case 1:
        pict_load_n(p, "waeg.pak", "n2eg%03d.grp", n, next);
        g_game.at_471380 = n;
        g_game.at_471384 = 1;
        cg_keep(0);
        window_load(1);
        break;
    case 2:
        pict_load_n(p, "wahg.pak", "n2hg%03d.grp", n, next);
        g_game.at_471380 = n;
        g_game.at_471384 = 2;
        cg_keep(0);
        window_load(1);
        break;
    case 3:
        pict_load_n(p, "waed.pak", "n2ed%03d.grp", n, next);
        g_game.at_471380 = n;
        g_game.at_471384 = 3;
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
    g_game.at_471380 = -1;
    g_game.at_4713c4 = 12;
    g_game.at_4713c8 = a1;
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
            if (g_4755f8 || g_no_wait || g_fast_back) break;
            if (timer_wait(ms, t) == 0) {
                if (down == 0) {
                    *p += step;
                    if (*p >= to) break;
                } else {
                    *p -= step;
                    if (*p <= to) break;
                }
                timer_start(&t);
                g_4684f4 = 1;
            }
            frame_show(-1, 0, 0, 0, 0, 0);
        }
    }
}

// FUNCTION 0x405930
void view_over(int n, int how, int kind)
{
    int sum;
    HDC dc;
    DWORD t;

    if (g_4755f8 == 0) {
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
            g_game.at_471398 = 1;
            g_game.at_47139c = 8;
            count_to(&g_game.at_47139c, 30, 1, 0);
            break;
        case 5:
            g_game.at_471398 = 1;
            g_game.at_47139c = 8;
            count_to(&g_game.at_47139c, 30, 2, 24);
            break;
        case 6:
            g_game.at_471398 = 1;
            g_game.at_47139c = 53;
            count_to(&g_game.at_47139c, 30, 1, 67);
            break;
        case 7:
            g_game.at_471398 = 2;
            g_game.at_47139c = 0;
            g_game.at_4713a0 = 0;
            count_to(&g_game.at_47139c, 30, 2, 50);
            break;
        case 8:
            g_game.at_471398 = 2;
            g_game.at_47139c = 50;
            g_game.at_4713a0 = 1;
            count_to(&g_game.at_47139c, 30, 2, 0);
            break;
        case 9:
            g_game.at_471398 = 4;
            g_game.at_47139c = 0;
            g_game.at_4713a0 = 0;
            count_to(&g_game.at_47139c, 30, 2, 40);
            break;
        case 10:
            g_game.at_471398 = 4;
            g_game.at_47139c = 40;
            g_game.at_4713a0 = 1;
            count_to(&g_game.at_47139c, 30, 2, 0);
            break;
        case 11:
            g_game.at_471398 = 3;
            g_game.at_47139c = 0;
            g_game.at_4713a0 = 0;
            count_to(&g_game.at_47139c, 30, 2, 50);
            break;
        case 12:
            g_game.at_471398 = 3;
            g_game.at_47139c = 50;
            g_game.at_4713a0 = 1;
            count_to(&g_game.at_47139c, 30, 2, 0);
            break;
        case 13:
            g_game.at_471398 = 5;
            g_game.at_47139c = 0;
            g_game.at_4713a0 = 0;
            count_to(&g_game.at_47139c, 30, 2, 40);
            break;
        case 14:
            g_game.at_471398 = 5;
            g_game.at_47139c = 40;
            g_game.at_4713a0 = 1;
            count_to(&g_game.at_47139c, 30, 2, 0);
            break;
        case 22:
            g_game.at_471398 = 6;
            g_game.at_47139c = 0;
            count_to(&g_game.at_47139c, 30, 1, 24);
            break;
        case 23:
            g_game.at_471398 = 7;
            g_game.at_47139c = 0;
            count_to(&g_game.at_47139c, 30, 1, 19);
            break;
        case 24:
            g_game.at_471398 = 8;
            g_game.at_47139c = 0;
            count_to(&g_game.at_47139c, 30, 1, 28);
            break;
        case 25:
            g_game.at_471398 = 9;
            g_game.at_47139c = 0;
            count_to(&g_game.at_47139c, 30, 1, 23);
            break;
        case 26:
            g_game.at_471398 = 10;
            g_game.at_47139c = 0;
            count_to(&g_game.at_47139c, 30, 1, 28);
            break;
        case 27:
            g_game.at_471398 = 11;
            g_game.at_47139c = 0;
            count_to(&g_game.at_47139c, 30, 1, 23);
            break;
        case 28:
            g_game.at_471398 = 13;
            g_game.at_47139c = 0;
            g_game.at_4713a0 = 0;
            count_to(&g_game.at_47139c, 30, 1, 90);
            break;
        case 29:
            g_game.at_471398 = 13;
            g_game.at_47139c = 90;
            g_game.at_4713a0 = 1;
            count_to(&g_game.at_47139c, 30, 1, 0);
            break;
        case 30:
            g_game.at_471398 = 14;
            g_game.at_47139c = 0;
            g_game.at_4713a0 = 0;
            count_to(&g_game.at_47139c, 30, 1, 70);
            break;
        case 31:
            g_game.at_471398 = 14;
            g_game.at_47139c = 70;
            g_game.at_4713a0 = 1;
            count_to(&g_game.at_47139c, 30, 1, 0);
            break;
        case 32:
            g_game.at_471398 = 1;
            g_game.at_47139c = 8;
            t = 0;
            sum = 0;
            frame_show(-1, 0, 0, 0, 1, 0);
            while (1) {
                if (g_no_wait || g_fast_back) break;
                if (timer_wait(30, t) == 0) {
                    sum += 32;
                    g_game.at_47139c--;
                    if (g_game.at_47139c == 0) break;
                    timer_start(&t);
                    g_4684f4 = 1;
                    dc = GetDC(g_hwnd);
                    pal_fade(dc, sum);
                    ReleaseDC(g_hwnd, dc);
                }
                frame_show(-1, 0, 0, 0, 0, 0);
            }
            dc = GetDC(g_hwnd);
            pal_fade(dc, sum);
            ReleaseDC(g_hwnd, dc);
            g_game.at_471398 = 0;
            frame_show(-1, 0, 0, 0, 1, 0);
            g_game.at_471398 = -1;
            view_pal(n, kind);
            break;
        case 33:
            g_game.at_471398 = 15;
            g_game.at_47139c = 0;
            g_game.at_4713a0 = 0;
            count_to(&g_game.at_47139c, 30, 1, 90);
            break;
        case 34:
            g_game.at_471398 = 15;
            g_game.at_47139c = 90;
            g_game.at_4713a0 = 1;
            count_to(&g_game.at_47139c, 30, 1, 0);
            break;
        case 35:
            g_game.at_471398 = 16;
            g_game.at_47139c = 0;
            g_game.at_4713a0 = 0;
            count_to(&g_game.at_47139c, 30, 1, 70);
            break;
        case 36:
            g_game.at_471398 = 16;
            g_game.at_47139c = 70;
            g_game.at_4713a0 = 1;
            count_to(&g_game.at_47139c, 30, 1, 0);
            break;
        }
        if (g_4755f8 == 0) {
            g_game.at_471398 = 0;
            frame_show(-1, 0, 0, 0, 1, 0);
            g_game.at_471398 = -1;
            g_47133c = 0;
            g_scroll_y = 0;
            pict_free(&g_view);
            mem_copy(&g_view, &g_view_next, 52);
            g_game.at_471380 = n;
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

    if (g_4755f8) return;
    if (ms == 0) {
        g_47133c = x;
        g_scroll_y = y;
        return;
    }
    talk_hide();
    timer_start(&start);
    x0 = g_47133c;
    y0 = g_scroll_y;
    input_reset(0);
    armed = 0;
    while (1) {
        if (g_4755f8) return;
        if (g_no_wait) {
            g_47133c = x;
            g_scroll_y = y;
            break;
        }
        timer_start(&now);
        if (now < start) start = 0;
        if (line_point(x0, y0, x, y, &g_47133c, &g_scroll_y, (now - start) / ms)) break;
        frame_show(-1, 0, 0, 0, 1, 0);
        input_take(&g_held, &g_down, &g_up);
        win_idle();
        if (g_475600 && g_4755f4) {
            if ((g_up & 32) && armed) {
                g_4755f8 = 1;
                break;
            }
            armed = 1;
        }
    }
    if (g_4755f8) return;
    frame_show(-1, 0, 0, 0, 1, 0);
    talk_unhide();
}

// FUNCTION 0x4061C0
void card_clear(void)
{
    pict_clear_n(&g_44f1a0[0], 2);
    g_44f208 = 0;
}

// FUNCTION 0x4061E0
void card_free(void)
{
    pict_free_n(&g_44f1a0[0], 2);
    g_44f208 = 0;
}

// FUNCTION 0x406200
void card_show(int a1, int a2)
{
    card_clear();
    view_change(9999, 3, 0, 1, 0);
    pict_load_n(&g_44f1a0[1], "waca.pak", "n2ca%03d.grp", a2, 1);
    g_44f1a0[1].x = 60;
    g_44f1a0[0].x = 60;
    g_44f1a0[1].on = 1;
    g_44f1a0[1].y = 55;
    g_44f1a0[0].y = 55;
    pal_refresh();
    g_44f208 = 1;
    view_change(9999, 0, 39, 1, 0);
    if (g_4712fc == 0) wait_ms(1000, 1);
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
    if (g_44f208) pict_show_n(&g_44f1a0[0], 2);
}
