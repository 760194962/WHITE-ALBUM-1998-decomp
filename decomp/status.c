/* At the left: the date, how tired the player is and how the face looks. It slides in and out. */
#include "wa.h"
#include "font.h"
#include "line.h"
#include "game.h"
#include "effect.h"
#include "frame.h"

// SYMBOL 0x442B10 g_figure_steps
// SYMBOL 0x442E30 g_mark_steps
// SYMBOL 0x442E70 g_hp_x1
// SYMBOL 0x442FF0 g_hp_x2
// SYMBOL 0x459658 g_status_date
// SYMBOL 0x459690 g_status_mark
// SYMBOL 0x4596A0 g_status_body
// SYMBOL 0x4596A8 g_status_x
// SYMBOL 0x4596AC g_status_y
// SYMBOL 0x4596B0 g_status_date_x
// SYMBOL 0x4596B4 g_status_date_y
// SYMBOL 0x4596B8 g_status_date_next
// SYMBOL 0x4596EC g_status_hp_mem
// SYMBOL 0x4596F0 g_status_figure_x
// SYMBOL 0x4596F4 g_status_figure_y
// SYMBOL 0x4596F8 g_status_mark_n
// SYMBOL 0x459700 g_status_figure
// SYMBOL 0x459708 g_status_mark_pic
// SYMBOL 0x45970C g_status_mark_at
// SYMBOL 0x459710 g_status_mark_steps
// SYMBOL 0x459714 g_status_shown
// SYMBOL 0x459718 g_status_figure_steps
// SYMBOL 0x45971C g_status_figure_at
// SYMBOL 0x459720 g_status_hp_colours
// SYMBOL 0x459724 g_status_figure_n
// SYMBOL 0x459728 g_status_figure_pic
// SYMBOL 0x45972C g_status_timer
// SYMBOL 0x467DE4 g_panels_on
// SYMBOL 0x4684F4 g_frame_whole

static int g_status_figure_y, g_status_figure_x;
extern int g_hp_x1[], g_hp_x2[];
void state_update(void);
static int g_status_date_x;
static int g_status_date_y;
static int g_status_hp_mem;
static int g_status_mark_n;
static int g_status_mark_pic;
static int g_status_mark_at;
static int g_status_shown;
static int g_status_figure_at;
static int g_status_figure_n;
static int g_status_figure_pic;
extern int g_panels_on;
extern int g_frame_whole;
extern int g_no_wait;
static int g_status_y, g_status_x;
static int *g_status_figure_steps, *g_status_mark_steps;
static BYTE *g_status_hp_colours;
static Pict g_status_date, g_status_date_next;
static Data g_status_body, g_status_mark, g_status_figure;
static DWORD g_status_timer;

void state_free(void);
void state_date(int a1);
void state_slide(int on, int now);
// SYMBOL 0x471360 g_game
// SYMBOL 0x442AD0 g_figure_steps_n
// SYMBOL 0x442DF0 g_mark_steps_n
// SYMBOL 0x4425C0 g_figure_x
// SYMBOL 0x442600 g_figure_y
// SYMBOL 0x443170 g_figure_kind
// SYMBOL 0x459698 g_status_kind
extern int g_figure_steps_n[], g_mark_steps_n[], g_figure_x[], g_figure_y[], g_figure_kind[];
extern int *g_figure_steps[], *g_mark_steps[];
static int g_status_kind;


// FUNCTION 0x422E10
void state_clear(void)
{
    g_status_hp_mem = 0;
    g_status_hp_colours = 0;
    data_clear(&g_status_body);
    data_clear(&g_status_mark);
    data_clear(&g_status_figure);
    pict_clear(&g_status_date);
    pict_clear(&g_status_date_next);
    g_status_figure_pic = 0;
    g_status_figure_at = 0;
    g_status_mark_pic = 0;
    g_status_mark_at = 0;
    g_status_date_x = 0;
    g_status_date_y = 0;
    g_status_x = 0;
    g_status_y = 0;
    g_status_shown = 1;
}

// FUNCTION 0x422EA0
void state_load(void)
{
    char n[40];
    state_free();
    g_status_shown = 1;
    g_status_figure_pic = 0;
    g_status_figure_at = 0;
    g_status_mark_pic = 0;
    g_status_mark_at = 0;
    str_format(n, "n2pal%03d.c16", 3);
    pal_load_raw("wasys1.pak", n, &g_status_hp_mem);
    g_status_hp_colours = GlobalLock(g_status_hp_mem);
    data_load_n(&g_status_body, "wapar.pak", "n2par%03d.gad", 0, 0);
    data_load_n(&g_status_mark, "wapar.pak", "n2par%03d.gad", 1, 0);
    state_update();
    state_date(&g_status_date);
    g_status_date_x = 0;
    g_status_date_y = 0;
    g_status_x = 0;
    g_status_y = 0;
}

// FUNCTION 0x422F70
void state_free(void)
{
    if (g_status_hp_mem) {
        GlobalUnlock(g_status_hp_mem);
        GlobalFree(g_status_hp_mem);
        g_status_hp_mem = 0;
        g_status_hp_colours = 0;
    }
    data_free(&g_status_body);
    data_free(&g_status_mark);
    data_free(&g_status_figure);
    pict_free(&g_status_date);
    pict_free(&g_status_date_next);
    g_status_shown = 0;
}

// FUNCTION 0x422FF0
void state_date(int a1)
{
    pict_load_n(a1, "wadat.pak", "n2dat%03d.grp", g_game.date.today, 0);
    ((int *)a1)[1] = 1;
    ((int *)a1)[0] = 1;
    ((int *)a1)[2] = 10;
    ((int *)a1)[3] = 20;
}

// FUNCTION 0x423030
void state_update(void)
{
    int n;

    if (g_game.at_471448) {
        if (g_game.at_471750 < 50)
            n = 1;
        else if (g_game.at_471750 >= 50 && g_game.at_471750 < 70)
            n = 2;
        else if (g_game.at_471750 >= 70)
            n = 3;
        n += (3 - g_game.hp / 25) * 4;
    } else {
        n = (3 - g_game.hp / 25) * 4;
    }
    g_status_figure_n = g_figure_steps_n[n];
    g_status_figure_steps = g_figure_steps[n];
    g_status_mark_n = g_mark_steps_n[n];
    g_status_mark_steps = g_mark_steps[n];
    if (n != g_status_kind || g_status_figure.data == 0) {
        g_status_figure_x = g_figure_x[g_figure_kind[n]];
        g_status_figure_y = g_figure_y[g_figure_kind[n]];
        data_load_n(&g_status_figure, "wapar.pak", "n2par%03d.gad", g_figure_kind[n], 0);
        g_status_kind = n;
    }
}

// FUNCTION 0x423130
int state_colour(void)
{
    PALETTEENTRY c;
    BYTE *p;

    if (g_status_hp_colours) {
        p = g_status_hp_colours + 2 + (99 - g_game.hp) / 5 * 4;
        c.peBlue = p[1];
        c.peGreen = p[2];
        c.peRed = p[3];
        c.peFlags = 1;
        pal_set_one(35, &c);
        return 1;
    }
    return 0;
}

// FUNCTION 0x4231A0
void state_draw(void)
{
    int i, n, y, from;

    if (g_status_shown == 0 || g_game.at_471444 == 0 || g_panels_on == 0) return;
    g_status_date.ox = g_status_date_next.ox = -g_status_date_x;
    g_status_date.oy = g_status_date_next.oy = -g_status_date_y;
    pict_show(&g_status_date);
    pict_show(&g_status_date_next);
    if (g_game.at_4713c4 == 12) {
        item_fill(&g_status_body, 1, g_status_x + 34, g_status_y + 168, 1, 2);
    } else {
        item_shadow(&g_status_body, 1, g_status_x + 34, g_status_y + 168);
    }
    n = g_game.hp * 96 / 99;
    for (i = 0; i < n; i++) {
        y = 263 - i;
        line_draw(g_status_x + g_hp_x1[i] + 34, g_status_y + y, g_status_x + g_hp_x2[i] + 34, g_status_y + y, 35);
    }
    item_draw(&g_status_body, 0, g_status_x + 16, g_status_y + 150, 1, 0, -1);
    item_draw(&g_status_figure, g_status_figure_pic, g_status_x + g_status_figure_x, g_status_y + g_status_figure_y, 1, 0, -1);
    item_draw(&g_status_mark, g_status_mark_pic, g_status_x + 91, g_status_y + 135, 1, 0, -1);
}

// FUNCTION 0x423360
int state_tick(void)
{
    if (g_status_shown == 0 || g_game.at_471444 == 0 || g_panels_on == 0 || timer_wait(70, g_status_timer)) return 0;
    timer_start(&g_status_timer);
    g_status_figure_at++;
    if (g_status_figure_at >= g_status_figure_n) g_status_figure_at = 0;
    g_status_figure_pic = g_status_figure_steps[g_status_figure_at];
    g_status_mark_at++;
    if (g_status_mark_at >= g_status_mark_n) g_status_mark_at = 0;
    g_status_mark_pic = g_status_mark_steps[g_status_mark_at];
    return 1;
}

// FUNCTION 0x423410
void state_redraw(int a1, int a2, int a3, int a4, int a5)
{
    if (state_tick() && (a5 == 0 || (a1 != -1 && (a1 > 9 || a3 < 162 || a2 > 135 || a4 < 282)))) {
        frame_part(9, 135, 162, 282);
    }
}

// FUNCTION 0x423470
void state_next_day(void)
{
    int n, m;

    n = g_game.at_471444;
    state_slide(1, 0);
    if (g_game.at_471444) wait_ms(600, 0);
    state_date(&g_status_date_next);
    g_status_date_next.pattern = 8;
    g_status_date_next.under = 0;
    frame_show(10, 20, 172, 132, 1, 0);
    if (g_status_shown && g_game.at_471444 && g_panels_on) {
        timer_start(&m);
        while (1) {
            if (g_no_wait) break;
            if (timer_wait(80, m) == 0) {
                timer_start(&m);
                g_status_date_next.pattern--;
                if (g_status_date_next.pattern == 0) break;
                g_frame_whole = 1;
                frame_show(10, 20, 172, 132, 0, 0);
                continue;
            }
            frame_show(10, 20, 172, 132, 0, 0);
            continue;
        }
    }
    pict_free(&g_status_date);
    g_status_date_next.pattern = -1;
    g_status_date_next.under = -1;
    mem_copy(&g_status_date, &g_status_date_next, 52);
    g_status_date_next.on = 0;
    g_status_date_next.mem = 0;
    g_status_date_next.data = 0;
    frame_show(10, 20, 172, 132, 1, 0);
    if (g_game.at_471444) wait_ms(600, 0);
    if (n == 0) state_slide(0, 0);
}

// FUNCTION 0x4235E0
void state_show(int a1)
{
    g_status_shown = a1;
    frame_show(-1, 0, 0, 0, 1, 0);
}

// FUNCTION 0x423600
void state_slide(int on, int now)
{
    int n;
    DWORD old, t;

    if (g_game.at_471444 != on && now == 0) {
        n = 0;
        if (on) {
            g_game.at_471444 = on;
            timer_start(&old);
            g_status_date_x = -200;
            g_status_x = -200;
            while (1) {
                if (g_no_wait) break;
                timer_start(&t);
                if ((int)t < (int)old) t = old;
                n += (int)(t - old) >> 1;
                if (n > 0) {
                    g_status_date_x = n - 200;
                    if (g_status_date_x >= 0) g_status_date_x = 0;
                }
                if (n > 150) {
                    g_status_x = n - 350;
                    if (g_status_x >= 0) break;
                }
                frame_show(0, 0, 200, 300, 1, 0);
                win_idle();
                old = t;
            }
        } else {
            timer_start(&old);
            g_status_date_x = 0;
            g_status_x = 0;
            while (1) {
                if (g_no_wait) break;
                timer_start(&t);
                if ((int)t < (int)old) t = old;
                n += (int)(t - old) >> 1;
                if (n > 150) {
                    g_status_date_x = 150 - n;
                    if (g_status_date_x < -200) break;
                }
                if (n > 0) g_status_x = -n;
                frame_show(0, 0, 200, 300, 1, 0);
                win_idle();
                old = t;
            }
        }
    }
    g_game.at_471444 = on;
    g_status_date_x = 0;
    g_status_x = 0;
    frame_show(0, 0, 200, 300, 1, 0);
}

// FUNCTION 0x4237B0
void state_kind(int a1)
{
    g_game.at_471448 = a1;
    state_update();
    frame_show(-1, 0, 0, 0, 1, 0);
}

// FUNCTION 0x4237E0
void hp_add_slow(int n)
{
    int k, shown;
    DWORD old;

    shown = g_game.at_471444;
    state_slide(1, 0);
    if (g_game.at_471444) wait_ms(600, 0);
    old = 0;
    k = 0;
    while (1) {
        if (g_game.hp == 99 || n == 0) break;
        if (timer_wait(30, old) == 0) {
            timer_start(&old);
            g_game.hp++;
            n--;
            k++;
            g_frame_whole = 1;
            if (k == 5) {
                k = 0;
                state_colour();
                pal_changed(0);
            }
        }
        frame_show(9, 135, 162, 282, 0, 0);
    }
    state_update();
    pal_changed(0);
    if (g_game.at_471444) wait_ms(600, 0);
    if (shown == 0) state_slide(0, 0);
}

// FUNCTION 0x4238E0
void hp_sub_slow(int n)
{
    int k, shown;
    DWORD old;

    shown = g_game.at_471444;
    state_slide(1, 0);
    if (g_game.at_471444) wait_ms(600, 0);
    old = 0;
    k = 0;
    while (1) {
        if (g_game.hp == 0 || n == 0) break;
        if (timer_wait(30, old) == 0) {
            timer_start(&old);
            g_game.hp--;
            n--;
            k++;
            g_frame_whole = 1;
            if (k == 5) {
                k = 0;
                state_colour();
                pal_changed(0);
            }
        }
        frame_show(9, 135, 162, 282, 0, 0);
    }
    state_update();
    pal_changed(0);
    if (g_game.at_471444) wait_ms(600, 0);
    if (shown == 0) state_slide(0, 0);
}

// FUNCTION 0x4239D0
void at_750_add(int a1)
{
    g_game.at_471750 += a1;
    if (g_game.at_471750 > 99) g_game.at_471750 = 99;
    state_update();
}

// FUNCTION 0x423A00
void at_750_sub(int a1)
{
    g_game.at_471750 -= a1;
    if (g_game.at_471750 < 0) g_game.at_471750 = 0;
    state_update();
}

// FUNCTION 0x423A30
void at_750_set(int a1)
{
    g_game.at_471750 = a1;
    if (a1 > 99) g_game.at_471750 = 99;
    state_update();
}

// FUNCTION 0x423A50
void state_reload(void)
{
    data_free(&g_status_figure);
    state_update();
    pict_free(&g_status_date);
    state_date(&g_status_date);
    state_colour();
    pal_changed(0);
}
