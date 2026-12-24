/* Who stands in front of the picture, and how they come and go. */
#include "wa.h"
extern int n000, n001, n002, n003, n004, n005, n006, n007, n008, n009;    /* see names.h */
#include "font.h"
#include "game.h"
#include "day.h"
#include "effect.h"
#include "frame.h"
#include "line.h"
#include "weather.h"
#include "gallery.h"

// SYMBOL 0x417120 window_free
// SYMBOL 0x417E40 talk_close
// SYMBOL 0x417E70 talk_hide
// SYMBOL 0x417F30 talk_unhide
// SYMBOL 0x4237B0 state_doki
// SYMBOL 0x43D970 g_chara_x
// SYMBOL 0x43DFB0 g_chara_size
// SYMBOL 0x43F8B0 g_pal_hour
// SYMBOL 0x43F8B0 g_43f8b0
// SYMBOL 0x43F8C8 g_dress
// SYMBOL 0x44F20C g_cx0
// SYMBOL 0x44F210 g_cy0
// SYMBOL 0x44F214 g_cx1
// SYMBOL 0x44F218 g_cy1
// SYMBOL 0x468904 g_window_shown
// SYMBOL 0x468920 g_chara

#ifdef WA_PORT
#define g_43f8b0 g_pal_hour          /* two names for one place */
#endif
extern int g_43f8b0[];
void window_free(void);
void talk_close(void);
void talk_hide(void);
void talk_unhide(void);
void state_doki(int);
static int g_cx0;
static int g_cy0;
static int g_cx1;
static int g_cy1;
extern int g_window_shown;
extern Pict g_chara[2];
extern int g_fast_chara;
extern int g_no_wait;
extern int g_screen_h;
void input_reset(int pad);
extern int g_chara_size[][40];
extern int g_chara_x[][10];
extern int g_dress[][4];
extern int g_pal_hour[];



// FUNCTION 0x406340
void chara_clear(void)
{
    pict_clear_n(&g_chara[0], 2);
}

// FUNCTION 0x406350
void chara_free(void)
{
    pict_free_n(&g_chara[0], 2);
    g_game.chara = -1;
}

// FUNCTION 0x406370
void chara_pal(int n)
{
    char s[32];

    if (g_game.view_id == 2012) {
        n = n / 100 * 10;
    } else if (g_game.view_id == 2007) {
        n = n / 100 * 10;
    } else if (g_game.view_id == 2003) {
        n = n / 100 * 10;
    } else if (g_game.view_id == 2004) {
        n = n / 100 * 10;
    } else if (g_game.view_id == 2009) {
        n = n / 100 * 10;
    } else if (g_game.view_id == 2024) {
        n = n / 100 * 10;
    } else if (g_game.view_id == 2029) {
        n = n / 100 * 10;
    } else {
        n = g_43f8b0[g_game.view_time] + n / 100 * 10;
    }
    str_format(s, "n2chp%03d.c16", n);
    pal_load("wachp.pak", s);
}

// FUNCTION 0x406440
void chara_place(int a1)
{
    if (a1 == 2012 || a1 == 2007 || a1 == 2003 || a1 == 2004 || a1 == 2009 || a1 == 2024 || a1 == 2029) {
        g_game.view_time = 0;
    }
}

// FUNCTION 0x406480
int chara_season(int n)
{
    int k;

    if (n == -1) return -1;
    if (g_game.step == 12 || g_game.step == 14) {
        k = n / 100 % 10;
        n %= 1000;
        switch (g_game.plan[g_game.date.today]) {
        case 3: n += g_dress[k][0]; break;
        case 4: n += g_dress[k][1]; break;
        case 6: n += g_dress[k][2]; break;
        case 7: n += g_dress[k][3]; break;
        }
    }
    return n;
}

// FUNCTION 0x406530
void chara_load(int slot, int n)
{
    int c, d;

    if (n != -1) {
        pict_load_n(&g_chara[slot], "wach.pak", "n2ch%04d.grp", n, 0);
        chara_pal(n);
        if (g_chara[slot].data) {
            g_chara[slot].y = g_screen_h - ((WORD *)g_chara[slot].data)[1];
            if (n / 100 < 40 && n % 100 < 40) g_chara[slot].x = g_chara_x[n / 100][g_chara_size[n / 100][n % 100]];
            else g_chara[slot].x = g_chara_x[0][g_chara_size[0][0]];
            g_chara[slot].mode = 1;
            g_chara[slot].on = 1;
            g_game.chara = n;
            pal_changed(0);
        }
    }
}

// FUNCTION 0x406620
void chara_load_to(Pict *p, int n)
{
    if (n != -1) {
        pict_load_n(p, "wach.pak", "n2ch%04d.grp", n, 0);
        chara_pal(n);
        if (p->data) {
            p->y = g_screen_h - ((WORD *)p->data)[1];
            if (n / 100 < 40 && n % 100 < 40) p->x = g_chara_x[n / 100][g_chara_size[n / 100][n % 100]];
            else p->x = g_chara_x[0][g_chara_size[0][0]];
            p->mode = 1;
            p->on = 1;
        }
    }
}

// FUNCTION 0x4066F0
void chara_set(int a1)
{
    int n;

    n = chara_season(a1);
    if (g_chara[0].data == 0 || g_game.chara != n) chara_load(0, n);
}

// FUNCTION 0x406720
void chara_change(int n, int ms, int wait)
{
    int k, x0, y0, x1, y1;
    DWORD t;

    k = chara_season(n);
    if (g_chara[0].data && g_game.chara / 100 == k / 100) {
        if (g_game.chara != k) {
            if (wait) {
                talk_close();
            }
            talk_hide();
            chara_load(1, k);
            g_cx0 = g_chara[0].x;
            g_cy0 = g_chara[0].y;
            g_cx1 = g_cx0 + g_chara[0].data[0];
            g_cy1 = g_cy0 + g_chara[0].data[1];
            if (g_chara[1].data) {
                x0 = g_chara[1].x;
                y0 = g_chara[1].y;
                x1 = x0 + g_chara[1].data[0];
                y1 = g_chara[1].data[1] + y0;
                if (x0 < g_cx0) {
                    g_cx0 = x0;
                }
                if (y0 < g_cy0) {
                    g_cy0 = y0;
                }
                if (x1 > g_cx1) {
                    g_cx1 = x1;
                }
                if (y1 > g_cy1) {
                    g_cy1 = y1;
                }
            }
            g_chara[0].pattern = 1;
            g_chara[1].pattern = 103;
            g_chara[0].under = 0;
            g_chara[1].under = 0;
            t = 0;
            while (1) {
                if (g_no_wait || g_fast_chara) {
                    break;
                }
                if (timer_wait(ms, t) == 0) {
                    g_chara[0].pattern++;
                    g_chara[1].pattern--;
                    if (g_chara[0].pattern == 8) {
                        break;
                    }
                    timer_start(&t);
                }
                frame_show(g_cx0, g_cy0, g_cx1, g_cy1, 1, 0);
            }
            pict_free(&g_chara[0]);
            g_chara[1].pattern = -1;
            g_chara[1].under = -1;
            mem_copy(&g_chara[0], &g_chara[1], sizeof(Pict));
            g_chara[1].mem = 0;
            g_chara[1].data = 0;
            frame_show(g_cx0, g_cy0, g_cx1, g_cy1, 1, 0);
            talk_unhide();
        }
    } else {
        if (wait) {
            talk_close();
        }
        talk_hide();
        if (g_chara[0].data) {
            g_cx0 = g_chara[0].x;
            g_cy0 = g_chara[0].y;
            g_cx1 = g_cx0 + g_chara[0].data[0];
            g_cy1 = g_cy0 + g_chara[0].data[1];
            g_chara[0].pattern = 0;
            g_chara[0].under = 0;
            t = 0;
            while (1) {
                if (g_no_wait || g_fast_chara) {
                    break;
                } else {
                    if (timer_wait(ms, t) == 0) {
                        g_chara[0].pattern++;
                        if (g_chara[0].pattern == 8) {
                            break;
                        }
                        timer_start(&t);
                    }
                    frame_show(g_cx0, g_cy0, g_cx1, g_cy1, 1, 0);
                }
            }
            chara_free();
            frame_show(g_cx0, g_cy0, g_cx1, g_cy1, 1, 0);
        }
        chara_load(0, k);
        if (g_chara[0].data) {
            g_cx0 = g_chara[0].x;
            g_cy0 = g_chara[0].y;
            g_cx1 = g_cx0 + g_chara[0].data[0];
            g_cy1 = g_cy0 + g_chara[0].data[1];
            g_chara[0].pattern = 8;
            g_chara[0].under = 0;
            t = 0;
            while (1) {
                if (g_no_wait || g_fast_chara) {
                    break;
                }
                if (timer_wait(ms, t) == 0) {
                    g_chara[0].pattern--;
                    if (g_chara[0].pattern == 0) {
                        break;
                    }
                    timer_start(&t);
                }
                frame_show(g_cx0, g_cy0, g_cx1, g_cy1, 1, 0);
            }
            g_chara[0].pattern = -1;
            g_chara[0].under = -1;
            frame_show(g_cx0, g_cy0, g_cx1, g_cy1, 1, 0);
        }
        talk_unhide();
    }
    input_reset(0);
}

// FUNCTION 0x406B30
void chara_leave(int ms, int wait)
{
    DWORD t;
    int x, y, w, h;
    Pict *p;

    if (g_chara[0].data) {
        if (wait) talk_close();
        talk_hide();
        g_cx0 = g_chara[0].x;
        g_cy0 = g_chara[0].y;
        g_cx1 = g_cx0 + g_chara[0].data[0];
        g_cy1 = g_cy0 + g_chara[0].data[1];
        g_chara[0].pattern = 0;
        g_chara[0].under = 0;
        wait = 0;
        while (1) {
            if (g_no_wait || g_fast_chara) break;
            if (timer_wait(ms, wait) == 0) {
                g_chara[0].pattern++;
                if (g_chara[0].pattern == 8) break;
                timer_start(&wait);
            }
            frame_show(g_cx0, g_cy0, g_cx1, g_cy1, 1, 0);
        }
        chara_free();
        frame_show(g_cx0, g_cy0, g_cx1, g_cy1, 1, 0);
        talk_unhide();
        input_reset(0);
    }
}

// FUNCTION 0x406C50
void chara_draw(void)
{
    pict_show_n(&g_chara[0], 2);
}

// FUNCTION 0x406C60
void demo_keys(int *ms, DWORD *t, int *list, int *at, int *held, int *end, int *up)
{
    int *p;

    *end = 0;
    *up = 0;
    if (timer_wait(*ms, *t) == 0 || g_no_wait) {
        timer_start(t);
        p = list + *at;
        *held = 0;
        if (*p) {
            switch (*p) {
            case 1:
                *up = 1;
                break;
            case 2:
                *up = 4;
                break;
            case 3:
                *up = 8;
                break;
            case 4:
                *up = 2;
                break;
            case 5:
                *up = 32;
                break;
            case 6:
                *up = 16;
                break;
            case 7:
                *held = 32;
                break;
            case 9:
                *end = 1;
                break;
            }
            *ms = p[1];
            *at += 2;
        } else {
            *held = 0;
        }
    }
}

// FUNCTION 0x406DD0
void end_start(int a1)
{
    pal_fade_start();
    pal_mask_all(1);
    pal_tint_next(255, 1, 1, 1, 1);
    fade_next(3);
    g_window_shown = 0;
    g_game.status_on = 0;
    state_doki(0);
    snow_stop(0);
    rain_stop(0);
    blow_stop(0);
    chara_free();
    view_free(2);
    window_free();
    screen_show_clear(0);
    pal_fade_start();
    fade_next(0);
    cd_stop(g_hwnd, 1);
    g_game.music = -1;
}
