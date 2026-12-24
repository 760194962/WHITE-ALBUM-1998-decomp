/* The mark of the maker, shown once at the start: letters over which a light runs. */
#include "wa.h"
#include "font.h"
#include "game.h"
#include "day.h"
#include "effect.h"
#include "frame.h"
#include "line.h"
#include "weather.h"
#include "gallery.h"

// SYMBOL 0x43D020 g_shine_steps
// SYMBOL 0x44E640 g_logo

static Pict g_logo;
extern short g_shine_steps[];
extern int g_screen_w, g_screen_h;
extern BYTE g_clear_colour;
extern int g_pal_animate, g_frame_ms, g_dirty_x0;
void logo_shine(BYTE *c, int n);

/* The original shows it to the end; in the port a key ends it at once, as in the port of ToHeart */
#ifdef WA_PORT
extern int g_pal_state;
int  logo_skipped(void);            /* src/port/overlay.c */
void logo_skip_over(void);
#define CUT if (logo_skipped()) goto cut
#else
#define CUT
#endif

// FUNCTION 0x401000
void logo_clear(void)
{
    pict_clear(&g_logo);
}

// FUNCTION 0x401010
void logo_free(void)
{
    pict_free(&g_logo);
}

// FUNCTION 0x401020
void logo(void)
{
    DWORD start, last, now;
    PALETTEENTRY c[16], black[16];
    int k, i, n, y, w, h;

    fade_to_black(0);
    screen_show_clear(0);
    pict_clear(&g_logo);
    pict_load("leaflogo.pak", "leaflogo.grp", &g_logo, 1);
    g_logo.on = 1;
    g_logo.mode = 0;
    if (g_logo.data) {
        w = g_logo.data[0];
        h = g_logo.data[1];
        if (g_screen_w < w) g_logo.x = -((w - g_screen_w) >> 1);
        else g_logo.x = (g_screen_w - w) >> 1;
        if (g_screen_h < h) g_logo.y = 0;
        else g_logo.y = (g_screen_h - h) >> 1;
        for (i = 0; i < 16; i++) pal_get_one(&c[i], i);
        for (i = 0; i < 16; i++) {
            black[i].peRed = 0;
            black[i].peGreen = 0;
            black[i].peBlue = 0;
            black[i].peFlags = 1;
            pal_set_one(i, &black[i]);
        }
        pal_refresh();
        g_clear_colour = 15;
        screen_show_clear(0);
        g_clear_colour = 0;
        cd_play(g_hwnd, 2, 0, 0, 0, 1);
        timer_start(&start);
        fade_from_black(20);
        CUT;
        fade_to_white(20);
        CUT;
        for (i = 0; i < 16; i++) {
            black[i].peRed = 255;
            black[i].peGreen = 255;
            black[i].peBlue = 255;
            black[i].peFlags = 1;
            pal_set_one(i, &black[i]);
        }
        pal_refresh();
        for (i = 0; i <= 4; i++) pal_set_one(i, &c[i]);
        pal_refresh();
        pict_show(&g_logo);
        g_frame_ms = 0;
        g_dirty_x0 = -1;
        screen_blit();
        win_idle();
        while (timer_wait(0, start)) win_idle();
        fade_from_white(20);
        CUT;
        while (timer_wait(0, start)) win_idle();
        timer_start(&last);
        n = 40;
        for (k = 0; k < 60; k++) {
            for (i = 5; i < 15; i++) {
                logo_shine((BYTE *)&c[i], i + k - 15);
                pal_set_one(i, &c[i]);
            }
            if (n / 40 <= 1 || k == 60) {
                pal_refresh();
                if (g_pal_animate == 0) screen_show(0);
            }
            while (1) {
                timer_start(&now);
                if ((int)now < (int)last) last = 0;
                if ((int)(now - last) >= 40) break;
                win_idle();
                CUT;
            }
            n = now - last;
            last = now;
        }
        while (timer_wait(7500, start)) {
            win_idle();
            CUT;
        }
        for (k = 0; k < 170; k += 5) {
            y = k;
            for (i = 0; i < 5; i++) {
                if (y >= 0) {
                    line_draw(0, y, g_screen_w - 1, y, 0);
                    line_draw(0, g_screen_h - y - 1, g_screen_w - 1, g_screen_h - y - 1, 0);
                }
                y -= 4;
            }
            if (k & 1) {
                g_frame_ms = 50;
                g_dirty_x0 = -1;
                screen_blit();
                win_idle();
                CUT;
            }
        }
        while (timer_wait(9500, start)) {
            win_idle();
            CUT;
        }
        fade_to_black(5);
#ifdef WA_PORT
cut:
        if (logo_skipped()) {
            pal_fade_start();
            pal_mask_all(1);
            pal_tint_next(255, 1, 1, 1, 1);
            pal_fade(GetDC(g_hwnd), 255);
            g_pal_state = 0;
            logo_skip_over();
        }
#endif
        screen_show_clear(0);
        cd_stop(g_hwnd, 0);
        pict_free(&g_logo);
    }
}

// FUNCTION 0x401400
void logo_shine(BYTE *c, int n)
{
    if (n < 0) {
        c[2] = 255;
        c[1] = 255;
        c[0] = 255;
    } else {
        n /= 10;
        if (n < 5) {
            n *= 3;
            c[0] += g_shine_steps[n];
            c[1] += g_shine_steps[n + 1];
            c[2] += g_shine_steps[n + 2];
        }
    }
}
