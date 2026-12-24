/* A question in the text window with two answers. */
#include "wa.h"
#include "font.h"
#include "line.h"
#include "game.h"
#include "effect.h"
#include "frame.h"

// SYMBOL 0x459338 g_459338
// SYMBOL 0x459340 g_459340
// SYMBOL 0x459378 g_459378
// SYMBOL 0x4593B0 g_4593b0
// SYMBOL 0x4593D0 g_4593d0
// SYMBOL 0x4594A8 g_4594a8
// SYMBOL 0x459580 g_459580
// SYMBOL 0x467DE4 g_467de4
// SYMBOL 0x4684F4 g_4684f4
// SYMBOL 0x4684F8 g_4684f8
// SYMBOL 0x4747A4 g_4747a4

static int g_459338;
extern int g_467de4;
extern int g_4684f4;
extern int g_4684f8;
extern int g_4747a4;
extern BYTE g_down;
extern int g_font_new;
extern BYTE g_held;
extern int g_mouse_x;
extern int g_mouse_y;
extern BYTE g_up;
void input_reset(int pad);
void input_take(BYTE *held, BYTE *down, BYTE *up);
static Layer g_4593b0, g_459340[2], g_459378[2];
static TextBox g_4593d0, g_4594a8, g_459580;


// FUNCTION 0x4227F0
void answer_clear(void)
{
    g_4747a4 = 0;
    layer_init(&g_4593b0);
    layer_init_n(&g_459340[0], 2);
    layer_init_n(&g_459378[0], 2);
    box_reset(&g_4593d0, 24, 0, 1, 2, 0, 0, 21, 1);
    box_reset(&g_4594a8, 24, 0, 3, 2, 0, 0, 21, 1);
    box_reset(&g_459580, 24, 0, 1, 2, 0, 0, 21, 1);
}

// FUNCTION 0x422880
void answer_free(void)
{
    layer_free(&g_4593b0);
    layer_free_n(&g_459340[0], 2);
    layer_free_n(&g_459378[0], 2);
}

// FUNCTION 0x4228B0
void answer_drop(int a1)
{
    if (a1 == -1) {
        layer_free(&g_4593b0);
        layer_free_n(&g_459340[0], 2);
        layer_free_n(&g_459378[0], 2);
        return;
    }
    layer_free(&g_459340[a1]);
    layer_free(&g_459378[a1]);
}

// FUNCTION 0x422910
void answer_draw(void)
{
    if (g_4747a4 && g_467de4) {
        layer_show(&g_4593b0);
        layer_show_n(&g_459340[0], 2);
        layer_show_n(&g_459378[0], 2);
    }
}

// FUNCTION 0x422950
int answer_text(int n, BYTE *text)
{
    if (n == 0) {
        answer_drop(-1);
        layer_alloc(528, 24, &g_4593b0);
        box_set(&g_4593d0, text, 0, 0, &g_4593b0, 0, 1);
        talk_text(&g_4593d0);
        return g_4593d0.p - text;
    }
    n--;
    layer_alloc(480, 24, &g_459340[n]);
    box_set(&g_4594a8, text, 0, 0, &g_459340[n], 0, 1);
    talk_text(&g_4594a8);
    layer_alloc(480, 24, &g_459378[n]);
    box_set(&g_459580, text, 0, 0, &g_459378[n], 0, 1);
    talk_text(&g_459580);
    return g_4594a8.p - text;
}

// FUNCTION 0x422A40
void answer_light(int from, int on)
{
    int i, k;

    g_4593b0.on = 1;
    g_4593b0.x = 24;
    g_4593b0.y = 376;
    for (i = 0; i < 2; i++) {
        g_459340[i].on = 0;
        g_459378[i].on = 0;
    }
    for (i = from, k = 0; i < 2; i++) {
        if (g_459340[i].data) {
            if (i == on) {
                g_459340[i].on = 1;
                g_459378[i].on = 0;
            } else {
                g_459340[i].on = 0;
                g_459378[i].on = 1;
            }
            g_459340[i].x = g_459378[i].x = 48;
            g_459340[i].y = g_459378[i].y = k * 26 + 402;
            k++;
            if (k == 3) break;
        }
    }
}

// FUNCTION 0x422B00
int answer_mouse(void)
{
    int m, n, i;

    g_459338 = -1;
    n = g_mouse_x;
    m = g_mouse_y;
    for (i = 0; i < 2; i++) {
        if ((g_459340[i].on || g_459378[i].on) && n >= g_459340[i].x && n <= g_459340[i].x + 480 && m >= g_459340[i].y && m <= g_459340[i].y + 24) {
            g_459338 = i;
            return i;
        }
    }
    return -1;
}

// FUNCTION 0x422B70
int answer_keys(int dir, int on)
{
    if (on) {
        if (g_459338 != -1) {
            switch (dir) {
            case 1:
                do {
                    g_459338++;
                    if (g_459338 == 2) g_459338 = 0;
                } while (g_459340[g_459338].on == 0 && g_459378[g_459338].on == 0);
                break;
            case 0:
                do {
                    g_459338--;
                    if (g_459338 < 0) g_459338 = 1;
                } while (g_459340[g_459338].on == 0 && g_459378[g_459338].on == 0);
                break;
            }
        } else {
            do {
                g_459338++;
                if (g_459338 == 2) g_459338 = 0;
            } while (g_459340[g_459338].on == 0 && g_459378[g_459338].on == 0);
        }
    }
    return g_459338;
}

// FUNCTION 0x422C20
int answer_wait(int cancel)
{
    int i, now, old, x, y;

    for (i = 0; i < 2; i++) {
        if (g_459340[i].data) break;
    }
    if (i == 2) return 0;
    g_459338 = -1;
    answer_light(0, -1);
    now = g_459338;
    old = -1;
    x = g_mouse_x;
    y = g_mouse_y;
    input_reset(0);
    g_4684f4 = 1;
    while (1) {
        if (g_4684f8) break;
        input_take(&g_held, &g_down, &g_up);
        if (g_mouse_x != x || g_mouse_y != y) {
            x = g_mouse_x;
            y = g_mouse_y;
            now = answer_mouse();
        }
        if ((g_up & 32) && now != -1) {
            sound_play(0, 0);
            break;
        } else if (g_up & 16) {
            if (cancel) {
                sound_play(1, 0);
                now = 1;
                break;
            }
        } else if (g_up & 1) {
            now = answer_keys(0, 1);
            sound_play(3, 0);
        } else if (g_up & 4) {
            now = answer_keys(1, 1);
            sound_play(3, 0);
        } else if (g_up & 64) {
            wait_bare();
        }
        if (now != old) {
            old = now;
            g_4684f4 = 1;
            answer_light(0, now);
        }
        if (g_font_new == 1) {
            font_size(-1);
            frame_show(0, 300, 639, 479, 1, 0);
        }
        frame_show(0, 300, 639, 479, 0, 0);
    }
    return now;
}

// FUNCTION 0x422DC0
int answer_run(int a1)
{
    int n;

    g_4747a4 = 1;
    n = answer_wait(a1);
    g_4747a4 = 0;
    frame_show(0, 300, 639, 479, 1, 0);
    answer_drop(-1);
    return n;
}
