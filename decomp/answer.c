/* A question in the text window with two answers. */
#include "wa.h"
#include "font.h"
#include "line.h"
#include "game.h"
#include "effect.h"
#include "frame.h"

// SYMBOL 0x459338 g_answer_at
// SYMBOL 0x459340 g_answer_lit
// SYMBOL 0x459378 g_answer_plain
// SYMBOL 0x4593B0 g_answer_title
// SYMBOL 0x4593D0 g_answer_title_box
// SYMBOL 0x4594A8 g_answer_lit_box
// SYMBOL 0x459580 g_answer_plain_box
// SYMBOL 0x467DE4 g_panels_on
// SYMBOL 0x4684F4 g_frame_whole
// SYMBOL 0x4684F8 g_scene_left
// SYMBOL 0x4747A4 g_answer_shown

static int g_answer_at;
extern int g_panels_on;
extern int g_frame_whole;
extern int g_scene_left;
extern int g_answer_shown;
extern BYTE g_down;
extern int g_font_new;
extern BYTE g_held;
extern int g_mouse_x;
extern int g_mouse_y;
extern BYTE g_up;
void input_reset(int pad);
void input_take(BYTE *held, BYTE *down, BYTE *up);
static Layer g_answer_title, g_answer_lit[2], g_answer_plain[2];
static TextBox g_answer_title_box, g_answer_lit_box, g_answer_plain_box;


// FUNCTION 0x4227F0
void answer_clear(void)
{
    g_answer_shown = 0;
    layer_init(&g_answer_title);
    layer_init_n(&g_answer_lit[0], 2);
    layer_init_n(&g_answer_plain[0], 2);
    box_reset(&g_answer_title_box, 24, 0, 1, 2, 0, 0, 21, 1);
    box_reset(&g_answer_lit_box, 24, 0, 3, 2, 0, 0, 21, 1);
    box_reset(&g_answer_plain_box, 24, 0, 1, 2, 0, 0, 21, 1);
}

// FUNCTION 0x422880
void answer_free(void)
{
    layer_free(&g_answer_title);
    layer_free_n(&g_answer_lit[0], 2);
    layer_free_n(&g_answer_plain[0], 2);
}

// FUNCTION 0x4228B0
void answer_drop(int a1)
{
    if (a1 == -1) {
        layer_free(&g_answer_title);
        layer_free_n(&g_answer_lit[0], 2);
        layer_free_n(&g_answer_plain[0], 2);
        return;
    }
    layer_free(&g_answer_lit[a1]);
    layer_free(&g_answer_plain[a1]);
}

// FUNCTION 0x422910
void answer_draw(void)
{
    if (g_answer_shown && g_panels_on) {
        layer_show(&g_answer_title);
        layer_show_n(&g_answer_lit[0], 2);
        layer_show_n(&g_answer_plain[0], 2);
    }
}

// FUNCTION 0x422950
int answer_text(int n, BYTE *text)
{
    if (n == 0) {
        answer_drop(-1);
        layer_alloc(528, 24, &g_answer_title);
        box_set(&g_answer_title_box, text, 0, 0, &g_answer_title, 0, 1);
        talk_text(&g_answer_title_box);
        return g_answer_title_box.p - text;
    }
    n--;
    layer_alloc(480, 24, &g_answer_lit[n]);
    box_set(&g_answer_lit_box, text, 0, 0, &g_answer_lit[n], 0, 1);
    talk_text(&g_answer_lit_box);
    layer_alloc(480, 24, &g_answer_plain[n]);
    box_set(&g_answer_plain_box, text, 0, 0, &g_answer_plain[n], 0, 1);
    talk_text(&g_answer_plain_box);
    return g_answer_lit_box.p - text;
}

// FUNCTION 0x422A40
void answer_light(int from, int on)
{
    int i, k;

    g_answer_title.on = 1;
    g_answer_title.x = 24;
    g_answer_title.y = 376;
    for (i = 0; i < 2; i++) {
        g_answer_lit[i].on = 0;
        g_answer_plain[i].on = 0;
    }
    for (i = from, k = 0; i < 2; i++) {
        if (g_answer_lit[i].data) {
            if (i == on) {
                g_answer_lit[i].on = 1;
                g_answer_plain[i].on = 0;
            } else {
                g_answer_lit[i].on = 0;
                g_answer_plain[i].on = 1;
            }
            g_answer_lit[i].x = g_answer_plain[i].x = 48;
            g_answer_lit[i].y = g_answer_plain[i].y = k * 26 + 402;
            k++;
            if (k == 3) break;
        }
    }
}

// FUNCTION 0x422B00
int answer_mouse(void)
{
    int m, n, i;

    g_answer_at = -1;
    n = g_mouse_x;
    m = g_mouse_y;
    for (i = 0; i < 2; i++) {
        if ((g_answer_lit[i].on || g_answer_plain[i].on) && n >= g_answer_lit[i].x && n <= g_answer_lit[i].x + 480 && m >= g_answer_lit[i].y && m <= g_answer_lit[i].y + 24) {
            g_answer_at = i;
            return i;
        }
    }
    return -1;
}

// FUNCTION 0x422B70
int answer_keys(int dir, int on)
{
    if (on) {
        if (g_answer_at != -1) {
            switch (dir) {
            case 1:
                do {
                    g_answer_at++;
                    if (g_answer_at == 2) g_answer_at = 0;
                } while (g_answer_lit[g_answer_at].on == 0 && g_answer_plain[g_answer_at].on == 0);
                break;
            case 0:
                do {
                    g_answer_at--;
                    if (g_answer_at < 0) g_answer_at = 1;
                } while (g_answer_lit[g_answer_at].on == 0 && g_answer_plain[g_answer_at].on == 0);
                break;
            }
        } else {
            do {
                g_answer_at++;
                if (g_answer_at == 2) g_answer_at = 0;
            } while (g_answer_lit[g_answer_at].on == 0 && g_answer_plain[g_answer_at].on == 0);
        }
    }
    return g_answer_at;
}

// FUNCTION 0x422C20
int answer_wait(int cancel)
{
    int i, now, old, x, y;

    for (i = 0; i < 2; i++) {
        if (g_answer_lit[i].data) break;
    }
    if (i == 2) return 0;
    g_answer_at = -1;
    answer_light(0, -1);
    now = g_answer_at;
    old = -1;
    x = g_mouse_x;
    y = g_mouse_y;
    input_reset(0);
    g_frame_whole = 1;
    while (1) {
        if (g_scene_left) break;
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
            g_frame_whole = 1;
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

    g_answer_shown = 1;
    n = answer_wait(a1);
    g_answer_shown = 0;
    frame_show(0, 300, 639, 479, 1, 0);
    answer_drop(-1);
    return n;
}
