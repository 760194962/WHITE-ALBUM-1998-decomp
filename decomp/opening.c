/* The opening: pictures and scrolls that keep to the place in the music. A key ends it: g_op_skipped. */
#include "wa.h"
#include "font.h"
#include "line.h"
#include "game.h"
#include "effect.h"
#include "frame.h"
#include "weather.h"

typedef struct {            /* a picture, and how it changes */
    int n;                  /* number of the file */
    int kind, step, dir;    /* see screen_wipe in wipe.c; -1: not drawn */
    int at_10, at_14, at_18;
} Change;

// SYMBOL 0x438BE0 nothing
// SYMBOL 0x441EA8 g_op_letter_pics
// SYMBOL 0x441EE8 g_op_ms
// SYMBOL 0x4579A8 g_op_text
// SYMBOL 0x4579B0 g_op_small
// SYMBOL 0x457AE8 g_op_white
// SYMBOL 0x457AF0 g_op_picts
// SYMBOL 0x457CF8 g_op_wipe_n
// SYMBOL 0x457CFC g_op_wipe_dir
// SYMBOL 0x457D00 g_op_wipe_4
// SYMBOL 0x457D04 g_op_wipe_5
// SYMBOL 0x457D08 g_op_wipe_6
// SYMBOL 0x457D10 g_op_effect_a
// SYMBOL 0x457D14 g_op_effect_b
// SYMBOL 0x457D18 g_op_effect_c
// SYMBOL 0x457D1C g_op_effect_d
// SYMBOL 0x457D20 g_op_effect_e
// SYMBOL 0x457D28 g_op_changes
// SYMBOL 0x457E40 g_op_wipe_kind
// SYMBOL 0x457E44 g_op_skipped
// SYMBOL 0x457E48 g_op_effect
// SYMBOL 0x457E4C g_op_dancer
// SYMBOL 0x441F28 g_op_pics
// SYMBOL 0x416200 wipe_pict
// SYMBOL 0x4327B0 pict_show
// SYMBOL 0x4684F4 g_frame_whole
// SYMBOL 0x468900 g_window_kind
// SYMBOL 0x471334 g_scroll_y

void nothing(void);
static Data g_op_text;
static Pict g_op_small[6];
static Pict g_op_picts[10];
static int g_op_dancer;
extern int g_frame_whole;
extern int g_window_kind;
extern int g_scroll_y;
extern BYTE g_down;
extern BYTE g_held;
extern int g_pal_state;
extern int g_part;
extern BYTE g_up;
int cd_before(DWORD t);
void input_reset(int pad);
void input_take(BYTE *held, BYTE *down, BYTE *up);
static Change g_op_changes[10];
extern int g_op_pics[5];          /* which text is shown at each stage */
extern int g_op_letter_pics[16], g_op_ms[16];
static int g_op_skipped, g_op_effect, g_op_effect_a, g_op_effect_b, g_op_effect_c, g_op_effect_d, g_op_effect_e, g_op_wipe_kind, g_op_wipe_n, g_op_wipe_dir, g_op_wipe_4, g_op_wipe_5, g_op_wipe_6;
static BYTE g_op_white;
void wipe_color(BYTE c, int kind, int n, int dir, int at_4, int at_5, int at_6);
void tint_next(int);


// FUNCTION 0x41D6B0
void op_change_clear(int a1)
{
    g_op_changes[a1].kind = 0;
}

// FUNCTION 0x41D6D0
void op_clear(void)
{
    int i;

    pict_clear_n(&g_op_picts[0], 10);
    pict_clear_n(&g_op_small[0], 6);
    data_clear(&g_op_text);
    for (i = 0; i < 10; i++) {
        op_change_clear(i);
    }
    g_op_wipe_kind = 0;
    g_op_effect = 0;
}

// FUNCTION 0x41D730
void op_free(void)
{
    pict_free_n(&g_op_picts[0], 10);
    pict_free_n(&g_op_small[0], 6);
    data_free(&g_op_text);
}

// FUNCTION 0x41D760
void op_move(int a1, int a2)
{
    mem_copy(&g_op_changes[a1], &g_op_changes[a2], sizeof(Change));
    op_change_clear(a2);
    pict_free(&g_op_picts[a1]);
    mem_copy(&g_op_picts[a1], &g_op_picts[a2], sizeof(Pict));
    pict_clear(&g_op_picts[a2]);
}

// FUNCTION 0x41D7E0
void op_load(int a1, int a2)
{
    pict_load_n(&g_op_picts[a1], "waop.pak", "n2op%03d.grp", a2, 0);
    g_op_changes[a1].n = a2;
}

// FUNCTION 0x41D820
void op_load_small(int a1, int a2)
{
    pict_load_n(&g_op_small[a1], "waop.pak", "n2op%03d.grp", a2, 0);
}

// FUNCTION 0x41D850
void op_load_text(int a1)
{
    data_load_n(&g_op_text, "waop.pak", "n2opa%03d.gad", a1, 0);
}

// FUNCTION 0x41D870
void op_palette(int a1, int a2)
{
    if (a2 == 2) {
        pal_load_n("waop.pak", "n2op%03d.grp", a1, 1);
        return;
    }
    pal_load_n("waop.pak", "n2op%03d.grp", a1, 0);
    pal_changed(a2);
}

// FUNCTION 0x41D8C0
void op_drop(int a1)
{
    pict_free(&g_op_picts[a1]);
    g_op_picts[a1].data = 0;
    g_op_picts[a1].on = 0;
    g_op_picts[a1].x = 0;
    g_op_picts[a1].y = 0;
    g_op_picts[a1].pattern = -1;
    g_op_picts[a1].under = -1;
}

// FUNCTION 0x41D910
int op_skip(void)
{
    input_take(&g_held, &g_down, &g_up);
    if ((g_up & 32)) {
        g_op_skipped = 1;
        return 1;
    }
    if ((g_up & 16)) {
        g_op_skipped = 1;
        return 1;
    }
    return 0;
}

// FUNCTION 0x41D950
void op_until(int a1)
{
    int n;

    if (g_op_skipped == 0) {
        while (1) {
            if (cd_before(a1) == 0) break;
            n = op_skip();
            if (n) break;
            frame_show(-1, n, n, n, n, n);
            continue;
        }
    }
}

// FUNCTION 0x41D990
void op_step(int *v, int ms, int step, int to)
{
    int n;
    DWORD t;

    if (*v != to && step > 0) {
        n = (*v > to);
        t = 0;
        frame_show(-1, 0, 0, 0, 1, 0);
        while (1) {
            if (timer_wait(ms, t) == 0) {
                if (n == 0) {
                    *v = *v + step;
                    if (*v >= to) break;
L_41da09:
                    timer_start(&t);
                    g_frame_whole = 1;
L_41da20:
                    frame_show(-1, 0, 0, 0, 0, 0);
                    if (op_skip() == 0) continue;
                } else {
                    *v = *v - step;
                    if (*v <= to) break;
                    goto L_41da09;
                }
            } else {
                goto L_41da20;
            }
            break;
        }
        frame_show(-1, 0, 0, 0, 1, 0);
    }
}

/* Move the picture from `level' to `to', a step each `ms', and from `from' on fade it out as well. */
// FUNCTION 0x41DA60
void op_shake(int fade_ms, int level, int to, int ms, int from, int down)
{
    int done, stage, dark;
    int old, now;
    HDC dc;

    done = stage = 0;
    g_op_effect_a = level;
    dark = 0;
    timer_start(&old);
    do {
        timer_start(&now);
        if (now < old) now = old;
        if (done == 0) {
            if (ms == 0) {
                g_op_effect_a = to;
            } else if (down == 0) {
                g_op_effect_a += (now - old) / ms + 1;
            } else {
                g_op_effect_a -= (now - old) / ms + 1;
            }
            if (down == 0) {
                if (g_op_effect_a >= to) {
                    g_op_effect_a = to;
                    done = 1;
                    if (stage == 0) stage = 1;
                }
                if (g_op_effect_a >= from && stage == 0) stage = 1;
            } else {
                if (g_op_effect_a <= to) {
                    g_op_effect_a = to;
                    done = 1;
                    if (stage == 0) stage = 1;
                }
                if (g_op_effect_a <= from && stage == 0) stage = 1;
            }
        }
        frame_show(-1, 0, 0, 0, 1, 0);
        win_idle();
        if (stage == 1 && from != -1) {
            dark = fade_ms == 0 ? 255 : dark + (now - old) / fade_ms;
            pal_fade(dc = GetDC(g_hwnd), dark);
            ReleaseDC(g_hwnd, dc);
            if (dark >= 255) stage = 2;
        }
        old = now;
        if ((stage == 2 || from == -1) && done == 1) return;
    } while (op_skip() == 0);
}

// FUNCTION 0x41DBF0
void op_fade(int ms)
{
    DWORD old, now;
    int step, level;
    HDC dc;

    dc = GetDC(g_hwnd);
    if (ms == 0) {
        pal_fade(dc, 255);
    } else {
        step = ms / 255;
        if (step == 0) step = 1;
        level = 0;
        timer_start(&old);
        while (1) {
            timer_start(&now);
            if ((int)now < (int)old) now = old;
            level += (int)(now - old) / step;
            pal_fade(dc, level);
            frame_show(0, 0, 0, 0, 0, 0);
            old = now;
            if (level >= 255) break;
            if (op_skip()) break;
        }
    }
    ReleaseDC(g_hwnd, dc);
}

// FUNCTION 0x41DCC0
void op_scroll(int ms, int *v, int to)
{
    DWORD old, now;
    int down, speed, sum, n;

    if (*v != to) {
        if (ms == 0) {
            *v = to;
            frame_show(-1, 0, 0, 0, 1, 0);
            return;
        }
        if (*v <= to) {
            down = 0;
            n = to - *v;
        } else {
            n = *v - to;
            down = 1;
        }
        speed = (n << 10) / ms;
        if (speed == 0) speed = 1;
        sum = 0;
        timer_start(&old);
        frame_show(-1, 0, 0, 0, 1, 0);
        while (1) {
            timer_start(&now);
            if ((int)now < (int)old) now = old;
            sum += (now - old) * speed;
            old = now;
            if (sum >= 256) {
                if (down == 0) *v += sum >> 10;
                else *v -= sum >> 10;
                g_frame_whole = 1;
                sum %= 1024;
            }
            if (down == 0) {
                if (*v >= to) break;
            } else {
                if (*v <= to) break;
            }
            g_scroll_y = *v;
            frame_show(-1, 0, 0, 0, 0, 0);
            if (op_skip()) goto end;
        }
        *v = to;
        g_scroll_y = to;
        frame_show(-1, 0, 0, 0, 1, 0);
end:
        g_scroll_y = 0;
    }
}

// FUNCTION 0x41DE20
void op_scroll_fade(int ms, int *v, int to, int in, int out)
{
    DWORD old, now;
    int down, speed, sum, n, last, all, end, stage, level;
    HDC dc;

    if (*v != to) {
        if (ms == 0) {
            *v = to;
            frame_show(-1, 0, 0, 0, 1, 0);
            return;
        }
        if (*v <= to) {
            down = 0;
            n = to - *v;
        } else {
            down = 1;
            n = *v - to;
        }
        speed = (n << 10) / ms;
        if (speed == 0) speed = 1;
        last = 0;
        if (out == 0) last = 1;
        all = 0;
        end = ms - out;
        if (end <= 0) end = ms - 1;
        if (in > out) in = 0;
        in = in / 255;
        out = out / 255;
        if (in == 0) in = 1;
        if (out == 0) out = 1;
        level = 0;
        stage = 0;
        sum = 0;
        timer_start(&old);
        frame_show(-1, 0, 0, 0, 1, 0);
        while (1) {
            timer_start(&now);
            if ((int)now < (int)old) now = old;
            all += now - old;
            if (stage == 0) {
                dc = GetDC(g_hwnd);
                level += (int)(now - old) / in;
                pal_fade(dc, level);
                if (level >= 255) stage = last ? 3 : 1;
                ReleaseDC(g_hwnd, dc);
            } else if (stage == 1) {
                if (end <= all) {
                    level = 0;
                    pal_fade_start();
                    pal_mask_all(1);
                    pal_tint_next(255, 1, 1, 1, 1);
                    stage = 2;
                }
            }
            if (stage == 2) {
                dc = GetDC(g_hwnd);
                level += (int)(now - old) / out;
                pal_fade(dc, level);
                if (level >= 255) stage = 3;
                ReleaseDC(g_hwnd, dc);
            }
            sum += (now - old) * speed;
            old = now;
            if (sum >= 256) {
                if (down == 0) *v += sum >> 10;
                else *v -= sum >> 10;
                g_frame_whole = 1;
                sum %= 1024;
            }
            if (stage == 3) {
                if (down == 0) {
                    if (*v >= to) break;
                } else {
                    if (*v <= to) break;
                }
            }
            g_scroll_y = *v;
            frame_show(-1, 0, 0, 0, 0, 0);
            if (op_skip()) goto end;
        }
        *v = to;
        g_scroll_y = to;
        frame_show(-1, 0, 0, 0, 1, 0);
end:
        g_scroll_y = 0;
    }
}

// FUNCTION 0x41E100
void op_hide(int n)
{
    if (g_op_skipped == 0) {
        g_op_wipe_kind = 12;
        g_op_white = 2;
        g_op_picts[n].on = 0;
        frame_show(-1, 0, 0, 0, 1, 0);
        op_drop(n);
    }
}

// FUNCTION 0x41E150
void op_from_white(int n)
{
    if (g_op_skipped == 0) {
        g_op_wipe_kind = 12;
        g_op_white = 2;
        g_op_picts[n].on = 1;
        op_palette(g_op_changes[n].n, 1);
        pal_fade_start();
        pal_mask_all(1);
        pal_tint_next(255, 1, 1, 1, 1);
        op_fade(0);
        g_op_wipe_kind = 0;
        frame_show(-1, 0, 0, 0, 1, 0);
        pal_fade_start();
        pal_mask_all(1);
    }
}

// FUNCTION 0x41E200
void op_show(int a1, int a2)
{
    if (g_op_skipped == 0) {
        if (a2) op_palette(g_op_changes[a1].n, 1);
        g_op_wipe_kind = 0;
        g_op_picts[a1].on = 1;
        frame_show(-1, 0, 0, 0, 1, 0);
    }
}

// FUNCTION 0x41E260
void op_dim(int ms, int white)
{
    if (g_op_skipped == 0) {
        pal_fade_start();
        pal_mask_all(1);
        pal_tint_next(255, 1, 1, 1, white);
        op_fade(ms);
        g_op_wipe_kind = 12;
        g_op_white = white + 1;
        frame_show(-1, 0, 0, 0, 1, 0);
    }
}

// FUNCTION 0x41E2D0
void op_fade_out(int n, int ms, int white)
{
    if (g_op_skipped == 0) {
        pal_fade_start();
        pal_mask_all(1);
        pal_tint_next(255, 1, 1, 1, white);
        op_fade(ms);
        g_op_wipe_kind = 12;
        g_op_white = white + 1;
        frame_show(-1, 0, 0, 0, 1, 0);
        op_drop(n);
    }
}

// FUNCTION 0x41E350
void op_fade_in(int n, int ms, int white)
{
    if (g_op_skipped == 0) {
        op_palette(g_op_changes[n].n, 1);
        pal_fade_start();
        pal_mask_all(1);
        pal_tint_next(255, 1, 1, 1, white);
        op_fade(0);
        g_op_wipe_kind = 0;
        g_op_picts[n].on = 1;
        frame_show(-1, 0, 0, 0, 1, 0);
        pal_fade_start();
        pal_mask_all(1);
        op_fade(ms);
    }
}

// FUNCTION 0x41E400
void op_next(int from, int to, int white)
{
    op_hide(from);
    op_fade_in(to, 100, 1);
}

// FUNCTION 0x41E420
void op_wave_out(int n)
{
    if (g_op_skipped == 0) {
        tint_next(1);
        g_op_effect = 7;
        op_shake(4, 0, 640, 2, 0, 0);
        g_op_effect = 0;
        g_op_wipe_kind = 12;
        g_op_picts[n].on = 0;
        g_op_white = 2;
        frame_show(-1, 0, 0, 0, 1, 0);
        op_drop(n);
    }
}

// FUNCTION 0x41E4B0
void op_wave_in(int a1)
{
    if (g_op_skipped == 0) {
        op_palette(g_op_changes[a1].n, 1);
        op_dim(0, 1);
        tint_next(0);
        g_op_wipe_kind = 0;
        g_op_effect = 7;
        g_op_picts[a1].on = 1;
        op_shake(4, 640, 0, 2, 640, 1);
        g_op_effect = 0;
        frame_show(-1, 0, 0, 0, 1, 0);
    }
}

// FUNCTION 0x41E550
int op_dancers(int from, int to)
{
    int i, stage;
    DWORD old, last;

    if (g_op_skipped) return 0;
    g_op_dancer = 0;
    stage = 0;
    last = 0;
    i = 0;
    g_op_picts[1].data = g_op_small[g_op_letter_pics[0]].data;
    g_op_changes[1].n = g_op_letter_pics[0] + 21;
    op_next(0, 1, 2);
    g_op_picts[1].pattern = -1;
    g_op_picts[1].under = -1;
    timer_start(&old);
    g_op_picts[2].data = g_op_picts[1].data;
    g_op_changes[2].n = g_op_changes[1].n;
    g_op_picts[2].pattern = 4;
    g_op_picts[2].under = i;
    g_op_picts[2].on = 1;
    while (1) {
        if (timer_wait(g_op_ms[i], old) == 0) {
            g_op_picts[2].data = g_op_picts[1].data;
            g_op_changes[2].n = g_op_changes[1].n;
            timer_start(&old);
            i++;
            if (i == 16) i = 0;
            g_op_picts[1].data = g_op_small[g_op_letter_pics[i]].data;
            g_op_changes[1].n = g_op_letter_pics[i] + 21;
            g_frame_whole = 1;
        }
        if (stage == 0) {
            if (cd_before(from) == 0) stage = 1;
        } else if (stage == 2) {
            if (cd_before(to) == 0) break;
        }
        if (stage && g_op_dancer < 4 && timer_wait(150, last) == 0) {
            timer_start(&last);
            g_op_dancer++;
            if (g_op_dancer == 4) stage = 2;
            g_frame_whole = 1;
        }
        if (op_skip()) break;
        frame_show(-1, 0, 0, 0, 0, 0);
    }
    g_op_picts[2].pattern = -1;
    g_op_picts[2].under = -1;
    op_drop(1);
    op_drop(2);
    return i;
}

// FUNCTION 0x41E720
void op_play(void)
{
    if (g_op_skipped == 0) {
        op_load(0, 0);
        op_palette(0, 1);
        op_load(1, 18);
        op_load(2, 2);
        op_load(3, 3);
        op_load(4, 4);
        op_load(5, 26);
        snow_start(0, 640);
    }
    op_show(0, 1);
    op_until(2000);
    snow_rate(100);
    op_until(8700);
    if (g_op_skipped == 0) {
        g_op_picts[1].on = 1;
        g_op_changes[1].kind = 13;
        g_op_changes[1].step = 0;
        g_op_changes[1].dir = 0;
        op_step(&g_op_changes[1].step, 30, 2, 100);
        op_drop(0);
        g_op_changes[1].kind = 0;
    }
    op_until(13300);
    if (g_op_skipped == 0) {
        g_op_picts[2].on = 1;
        g_op_changes[2].kind = 1;
        g_op_changes[2].step = 8;
        op_step(&g_op_changes[2].step, 60, 1, 0);
        op_drop(1);
        g_op_changes[2].kind = 0;
    }
    op_until(26700);
    op_fade_out(2, 0, 0);
    if (g_op_skipped == 0) snow_stop(0);
    op_fade_in(3, 300, 0);
    op_until(27600);
    if (g_op_skipped == 0) {
        g_op_wipe_kind = 8;
        g_op_white = 1;
        g_op_wipe_n = 0;
        op_step(&g_op_wipe_n, 30, 1, 28);
        op_drop(3);
        if (g_op_skipped == 0) {
            op_palette(4, 1);
            g_op_picts[4].on = 1;
            g_op_wipe_kind = 8;
            g_op_white = 1;
            g_op_wipe_n = 28;
            op_step(&g_op_wipe_n, 30, 1, 0);
            g_op_wipe_kind = 0;
            frame_show(-1, 0, 0, 0, 1, 0);
            if (g_op_skipped == 0) {
                g_op_picts[5].on = 1;
                g_op_changes[5].kind = 1;
                g_op_changes[5].step = 8;
                op_step(&g_op_changes[5].step, 60, 1, 0);
                op_drop(4);
                g_op_changes[5].kind = 0;
                if (g_op_skipped == 0) {
                    op_move(3, 5);
                    op_load(4, 4);
                    op_load(5, 5);
                    op_load(6, 7);
                }
            }
        }
    }
    op_until(36500);
    if (g_op_skipped == 0) {
        g_op_picts[4].on = 1;
        g_op_changes[4].kind = 1;
        g_op_changes[4].step = 8;
        op_step(&g_op_changes[4].step, 60, 1, 0);
        op_drop(3);
        g_op_changes[4].kind = 0;
    }
    op_until(38000);
    op_fade_out(4, 2, 1);
    op_from_white(5);
    if (g_op_skipped == 0) op_scroll_fade(9000, &g_op_picts[5].x, -639, 1500, 1500);
    op_hide(5);
    op_fade_in(6, 100, 1);
    if (g_op_skipped == 0) op_load(7, 6);
    op_until(56500);
    op_wave_out(6);
    op_wave_in(7);
    if (g_op_skipped == 0) {
        op_load(0, 9);
        op_load(1, 10);
        op_load(2, 11);
        op_load(3, 19);
    }
    op_until(65000);
    op_hide(7);
    if (g_op_skipped == 0) {
        op_palette(9, 1);
        pal_fade_start();
        pal_mask_all(1);
        pal_mask_range(0, 7, 0);
        pal_tint_next(140, 1, 1, 1, 0);
        op_fade(0);
    }
    op_show(0, 0);
    if (g_op_skipped == 0) {
        pal_fade_start();
        op_fade(50);
    }
    op_until(0x10040);
    op_hide(0);
    op_show(1, 1);
    if (g_op_skipped == 0) {
        g_op_picts[1].on = 0;
        g_op_picts[2].on = 1;
        frame_show(-1, 0, 0, 0, 1, 0);
        g_op_picts[2].on = 0;
        g_op_picts[3].on = 1;
        frame_show(-1, 0, 0, 0, 1, 0);
        op_drop(1);
        op_drop(2);
        op_move(2, 3);
        op_load(3, 12);
        op_load(4, 13);
    }
    op_until(0x10298);
    op_hide(2);
    op_show(3, 1);
    op_until(0x10680);
    if (g_op_skipped == 0) {
        g_op_picts[4].on = 1;
        g_op_changes[4].kind = 10;
        g_op_changes[4].step = 0;
        op_step(&g_op_changes[4].step, 30, 1, 28);
        g_op_changes[4].kind = 0;
        op_drop(3);
        if (g_op_skipped == 0) op_load(5, 14);
    }
    op_until(0x1174c);
    op_next(4, 5, 2);
    if (g_op_skipped == 0) op_load(6, 15);
    op_until(0x12ad4);
    op_next(5, 6, 2);
    if (g_op_skipped == 0) op_load(7, 16);
    op_until(0x13f24);
    op_next(6, 7, 2);
    if (g_op_skipped == 0) {
        op_load(8, 17);
        g_op_picts[8].y = -480;
    }
    op_until(0x151e4);
    op_hide(7);
    op_from_white(8);
    if (g_op_skipped == 0) {
        op_scroll_fade(7000, &g_op_picts[8].y, 0, 1500, 0);
        op_move(0, 8);
        if (g_op_skipped == 0) {
            op_load_small(0, 21);
            op_load_small(1, 22);
            op_load_small(2, 23);
            op_load_small(3, 24);
            op_load_small(4, 25);
            op_load_text(0);
        }
    }
    op_until(0x1750c);
    if (g_op_skipped == 0) op_dancers(0x186a0, 0x188f8);
    op_fade_out(1, 1500, 0);
    if (g_op_skipped == 0) {
        pict_free(&g_op_small[0]);
        pict_free(&g_op_small[1]);
        pict_free(&g_op_small[2]);
        pict_free(&g_op_small[3]);
        pict_free(&g_op_small[4]);
        data_free(&g_op_text);
        if (g_op_skipped == 0) {
            op_load(0, 20);
            g_op_picts[0].y = -960;
        }
    }
    op_until(0x194b0);
    if (g_op_skipped == 0) {
        g_game.tint = 2;
        blow_start(0, 240);
    }
    op_fade_in(0, 1500, 0);
    if (g_op_skipped == 0) blow_rate(60);
    op_until(0x19ce4);
    if (g_op_skipped == 0) op_scroll(16500, &g_op_picts[0].y, 0);
    op_until(0x1e848);
    op_fade_out(0, 2000, 1);
    op_until(0x1fbd0);
}

// FUNCTION 0x41EEE0
void opening(void)
{
    char n[6004];
    int m;

    cursor_show(0);
    g_window_kind = 3;
    op_clear();
    g_op_skipped = 0;
    mem_copy(n, &g_game.head[0], 6004);
    m = g_part;
    g_part = 10;
    snow_load();
    nothing();
    blow_load();
    fade_to_black(10);
    screen_show_clear(0);
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 0, 0);
    g_game.tint = 0;
    g_pal_state = 1;
    pal_refresh();
    cd_play(g_hwnd, 3, 0, 0, 0, 1);
    input_reset(0);
    op_play();
    fade_to_black(10);
    screen_show_clear(0);
    cd_stop(g_hwnd, 0);
    op_free();
    g_scroll_y = 0;
    snow_stop(0);
    rain_stop(0);
    blow_stop(0);
    g_part = m;
    mem_copy(&g_game.head[0], n, 6004);
    g_window_kind = -1;
    cursor_show(1);
}

// FUNCTION 0x41F040
void op_effects(void)
{
    screen_effect(g_op_effect, g_op_effect_a, g_op_effect_b, g_op_effect_c, g_op_effect_d, g_op_effect_e);
    wipe_color(g_op_white, g_op_wipe_kind, g_op_wipe_n, g_op_wipe_dir, g_op_wipe_4, g_op_wipe_5, g_op_wipe_6);
}

/* The pictures of the opening, with the text that belongs to the song's place (g_op_dancer) */
// FUNCTION 0x41F0B0
void op_draw(void)
{
    int i;

    for (i = 0; i < 10; i++) {
        if (g_op_picts[i].data && g_op_picts[i].on && g_op_changes[i].kind != -1) {
            if (g_op_changes[i].kind == 0) {
                pict_show(&g_op_picts[i]);
                if (g_op_changes[i].n >= 21 && g_op_changes[i].n <= 25) {
                    if (g_op_picts[i].pattern != -1)
                        item_draw(&g_op_text, g_op_pics[g_op_dancer] * 5 - 21 + g_op_changes[i].n, 240, 64, 0, g_op_picts[i].pattern, 0);
                    else
                        item_draw(&g_op_text, g_op_pics[g_op_dancer] * 5 - 21 + g_op_changes[i].n, 240, 64, 0, -1, -1);
                }
            } else {
                g_op_picts[i].under = 0;
                wipe_pict(&g_op_picts[i], g_op_changes[i].kind, g_op_changes[i].step, g_op_changes[i].dir, g_op_changes[i].at_10, g_op_changes[i].at_14, g_op_changes[i].at_18);
            }
        }
    }
}
