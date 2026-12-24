/* What to talk of: eight signs at the right, those without a talk left are shut. */
#include "wa.h"
#include "font.h"
#include "line.h"
#include "game.h"
#include "effect.h"
#include "frame.h"

typedef struct {            /* one of the eight */
    int shut;
    int pic, step;
    int kind, scene;        /* the talk that would come */
    int group, number;
    int fade, frame;        /* as they come and go */
} Spot;

// SYMBOL 0x406C60 demo_keys
// SYMBOL 0x419D10 sys_menu
// SYMBOL 0x441F28 g_op_pics
// SYMBOL 0x442128 g_spot_shut
// SYMBOL 0x442148 g_spot_chosen
// SYMBOL 0x442168 g_spot_steps
// SYMBOL 0x442188 g_spot_pics
// SYMBOL 0x4421A8 g_spot_x
// SYMBOL 0x4421C8 g_spot_y
// SYMBOL 0x4421E8 g_spot_mark
// SYMBOL 0x442208 g_topic_demo_0
// SYMBOL 0x442228 g_topic_demo_1
// SYMBOL 0x442258 g_topic_demo_2
// SYMBOL 0x442298 g_topic_demo_3
// SYMBOL 0x4422D8 g_topic_demo_4
// SYMBOL 0x442300 g_topic_demo_5
// SYMBOL 0x442340 g_week_cols_x
// SYMBOL 0x442350 g_week_rows_y
// SYMBOL 0x4423B0 g_week_kinds
// SYMBOL 0x44B4E0 g_spot_kinds
// SYMBOL 0x44B500 g_spot_scenes
// SYMBOL 0x44B8C0 g_day_wday
// SYMBOL 0x4579A8 g_op_text
// SYMBOL 0x457E50 g_topic_data_1
// SYMBOL 0x457E58 g_topic_data_4
// SYMBOL 0x457E60 g_topic_mark_at
// SYMBOL 0x457E68 g_topic_data_2
// SYMBOL 0x457E70 g_topic_at
// SYMBOL 0x457E74 g_topic_pressed
// SYMBOL 0x457E78 g_spots
// SYMBOL 0x457F98 g_topic_data_0
// SYMBOL 0x457FA0 g_topic_shown
// SYMBOL 0x457FA4 g_topic_open_at
// SYMBOL 0x457FA8 g_topic_picked
// SYMBOL 0x457FB0 g_topic_data_3
// SYMBOL 0x457FB8 g_topic_slide
// SYMBOL 0x457FBC g_topic_ready
// SYMBOL 0x457FC0 g_topic_timer
// SYMBOL 0x458058 g_week_promise
// SYMBOL 0x4580E0 g_week_day_kinds
// SYMBOL 0x458100 g_week_order
// SYMBOL 0x4582A0 g_week_list
// SYMBOL 0x467DE4 g_panels_on
// SYMBOL 0x467E0C g_right_button_on
// SYMBOL 0x4684F4 g_frame_whole
// SYMBOL 0x4684F8 g_scene_left

void demo_keys(int, int, int, int, int, int, int);
int sys_menu(int);
static int g_topic_mark_at;
static int g_topic_at;
static int g_topic_pressed;
static int g_topic_shown;
static int g_topic_open_at;
static int g_topic_picked;
static int g_topic_slide;
static int g_topic_ready;
extern int g_panels_on;
extern int g_right_button_on;
extern int g_frame_whole;
extern int g_scene_left;
extern BYTE g_down;
extern int g_font_new;
extern BYTE g_held;
extern int g_mouse_x;
extern int g_mouse_y;
extern int g_no_wait;
extern int g_talk_n[8][8][3];
extern BYTE g_up;
void input_reset(int pad);
void input_take(BYTE *held, BYTE *down, BYTE *up);
static Spot g_spots[8];
extern int *g_spot_pics[8];
extern int g_spot_x[8], g_spot_y[8], g_spot_shut[8], g_spot_chosen[8], g_spot_mark[8], g_spot_steps[8], g_spot_kinds[], g_spot_scenes[][3][5];
static Data g_topic_data_0, g_topic_data_4, g_topic_data_1, g_topic_data_3, g_topic_data_2;
static DWORD g_topic_timer;
extern int g_topic_demo_0[], g_topic_demo_1[], g_topic_demo_2[], g_topic_demo_3[], g_topic_demo_4[], g_topic_demo_5[];


// FUNCTION 0x41F170
void topic_clear(void)
{
    data_clear(&g_topic_data_0);
    data_clear(&g_topic_data_4);
    data_clear(&g_topic_data_1);
    data_clear(&g_topic_data_3);
    data_clear(&g_topic_data_2);
    g_topic_shown = 0;
}

// FUNCTION 0x41F1C0
void topic_free(void)
{
    g_topic_shown = 0;
    data_free(&g_topic_data_0);
    data_free(&g_topic_data_4);
    data_free(&g_topic_data_1);
    data_free(&g_topic_data_3);
    data_free(&g_topic_data_2);
}

// FUNCTION 0x41F210
void topic_load(void)
{
    data_load_n(&g_topic_data_0, "wasys1.pak", "n2tpn%03d.gad", 0, 0);
    data_load_n(&g_topic_data_4, "wasys1.pak", "n2tpn%03d.gad", 4, 0);
    data_load_n(&g_topic_data_1, "wasys1.pak", "n2tpn%03d.gad", 1, 0);
    data_load_n(&g_topic_data_3, "wasys1.pak", "n2tpn%03d.gad", 3, 0);
    data_load_n(&g_topic_data_2, "wasys1.pak", "n2tpn%03d.gad", 2, 0);
}

// FUNCTION 0x41F2A0
void topic_draw(void)
{
    int i, n;

    if (g_topic_shown && g_panels_on) {
        if (g_topic_open_at >= 7) item_draw(&g_topic_data_4, 6, 494, 20, 1, 0, -1);
        else if (g_topic_open_at >= 0) item_draw(&g_topic_data_4, g_topic_open_at, 494, 20, 1, 0, -1);
        if (g_topic_slide <= 0) item_draw(&g_topic_data_0, g_topic_at + 1, 494, 20, 1, 0, -1);
        else if (g_topic_slide < 8) item_draw(&g_topic_data_0, g_topic_at + 1, 494, 20, 1, g_topic_slide, 0);
        for (i = 0; i < 8; i++) {
            if (g_spots[i].frame >= 5) item_draw(&g_topic_data_3, 4, g_spot_x[i], g_spot_y[i], 1, 0, -1);
            else if (g_spots[i].frame >= 0) item_draw(&g_topic_data_3, g_spots[i].frame, g_spot_x[i], g_spot_y[i], 1, 0, -1);
            if (g_spots[i].shut) n = g_spot_shut[i];
            else if (i == g_topic_picked) n = g_spot_chosen[i];
            else n = g_spots[i].pic;
            if (g_spots[i].fade <= 0) item_draw(&g_topic_data_1, n, g_spot_x[i], g_spot_y[i], 0, 0, -1);
            else if (g_spots[i].fade < 8) item_draw(&g_topic_data_1, n, g_spot_x[i], g_spot_y[i], 0, g_spots[i].fade, 0);
        }
        if (g_topic_ready && g_topic_at != -1) item_draw(&g_topic_data_2, g_spot_mark[g_topic_mark_at], g_spot_x[g_topic_at], g_spot_y[g_topic_at], 1, 0, -1);
    }
}

// FUNCTION 0x41F430
void topic_find(void)
{
    int i, j, k, n;

    g_topic_slide = -1;
    g_topic_open_at = -1;
    for (i = 0; i < 8; i++) {
        g_spots[i].pic = g_spot_pics[i][0];
        g_spots[i].step = 0;
        g_spots[i].shut = 1;
        g_spots[i].fade = -1;
        g_spots[i].frame = -1;
        for (j = 0; j < g_game.talks[i]; j++) {
            n = g_talk_n[g_game.who][i][j];
            for (k = 0; k < n; k++) {
                if (talk_ok(g_game.who, g_game.place, i, j, k)) {
                    g_spots[i].group = j;
                    g_spots[i].number = k;
                    g_spots[i].shut = 0;
                    g_spots[i].kind = g_spot_kinds[g_game.who];
                    g_spots[i].scene = g_spot_scenes[i][j][k];
                    break;
                }
            }
            if (k < n) break;
        }
    }
}

// FUNCTION 0x41F540
void topic_move(void)
{
    int i;

    if (timer_wait(100, g_topic_timer) == 0) {
        timer_start(&g_topic_timer);
        for (i = 0; i < 8; i++) {
            if (g_topic_pressed == i) {
                g_spots[i].step++;
                if (g_spots[i].step == g_spot_steps[i]) g_spots[i].step = 0;
                g_spots[i].pic = g_spot_pics[i][g_spots[i].step];
            } else {
                g_spots[i].step = 0;
                g_spots[i].pic = g_spot_pics[i][0];
            }
        }
        g_topic_mark_at++;
        if (g_topic_mark_at == 8) g_topic_mark_at = 0;
    }
}

// FUNCTION 0x41F5E0
void topic_open(void)
{
    int i;
    DWORD t;

    g_topic_shown = 1;
    g_topic_ready = 0;
    g_topic_slide = 15;
    g_topic_open_at = -1;
    for (i = 0; i < 8; i++) {
        g_spots[i].fade = i * 2 + 17;
        g_spots[i].frame = -5 - (i << 1);
    }
    timer_start(&t);
    while (1) {
        if (g_no_wait) break;
        if (timer_wait(30, t) == 0) {
            g_topic_slide--;
            g_topic_open_at++;
            for (i = 0; i < 8; i++) {
                g_spots[i].fade--;
                g_spots[i].frame++;
            }
            if (g_spots[7].fade == 0) break;
            timer_start(&t);
            g_frame_whole = 1;
        }
        frame_show(494, 20, 638, 324, 0, 0);
    }
    g_topic_ready = 1;
    g_topic_slide = -1;
    g_topic_open_at = -1;
    for (i = 0; i < 8; i++) {
        g_spots[i].fade = -1;
        g_spots[i].frame = -1;
    }
    frame_show(494, 20, 638, 324, 1, 0);
}

// FUNCTION 0x41F720
void topic_close(void)
{
    int i;
    DWORD t;

    g_topic_ready = 0;
    g_topic_slide = -15;
    g_topic_open_at = 30;
    for (i = 0; i < 8; i++) {
        g_spots[7 - i].fade = -(i << 1);
        g_spots[7 - i].frame = i * 2 + 13;
    }
    timer_start(&t);
    while (1) {
        if (g_no_wait) break;
        if (timer_wait(30, t) == 0) {
            g_topic_slide++;
            g_topic_open_at--;
            for (i = 0; i < 8; i++) {
                g_spots[i].fade++;
                g_spots[i].frame--;
            }
            if (g_topic_open_at == 0) break;
            timer_start(&t);
            g_frame_whole = 1;
        }
        frame_show(494, 20, 638, 324, 0, 0);
    }
    g_topic_shown = 0;
    frame_show(494, 20, 638, 324, 1, 0);
}

// FUNCTION 0x41F840
void topic_test(int on)
{
    int i;

    if (on) {
        topic_clear();
        topic_load();
        for (i = 0; i < 8; i++) {
            g_spots[i].pic = g_spot_pics[i][0];
            g_spots[i].step = 0;
            g_spots[i].shut = 0;
            g_spots[i].fade = -1;
            g_spots[i].frame = -1;
        }
        g_topic_ready = 0;
        g_topic_pressed = -1;
        g_topic_picked = -1;
        topic_move();
    } else {
        topic_free();
    }
    g_topic_shown = on;
    frame_show(494, 20, 638, 324, 1, 0);
}

// FUNCTION 0x41F8D0
int topic_mouse(void)
{
    int i, x, y;

    g_topic_at = -1;
    g_topic_pressed = -1;
    x = g_mouse_x;
    y = g_mouse_y;
    for (i = 0; i < 8; i++) {
        if (x >= g_spot_x[i] && x <= g_spot_x[i] + 64 && y >= g_spot_y[i] && y <= g_spot_y[i] + 56) {
            g_topic_at = i;
            g_topic_pressed = i;
        }
    }
    for (i = 0; i < 8; i++) {
        if (g_spots[i].shut == 0 && x >= g_spot_x[i] && x <= g_spot_x[i] + 64 && y >= g_spot_y[i] && y <= g_spot_y[i] + 56) return i;
    }
    return -1;
}

// FUNCTION 0x41F970
int topic_keys(int dir, int on)
{
    int n;

    if (on) {
        if (g_topic_at != -1) {
            switch (dir) {
            case 0:
                g_topic_at -= 2;
                if (g_topic_at < 0) g_topic_at = (g_topic_at & 1) + 6;
                break;
            case 1:
                g_topic_at += 2;
                if (g_topic_at > 7) g_topic_at &= 1;
                break;
            case 2: case 3:
                if (g_topic_at & 1) g_topic_at--;
                else g_topic_at++;
                break;
            }
        } else {
            g_topic_at = 0;
        }
    }
    n = -1;
    if (g_topic_at != -1 && g_spots[g_topic_at].shut == 0) n = g_topic_at;
    g_topic_pressed = g_topic_at;
    return n;
}

// FUNCTION 0x41FA00
int topic_wait(int a1)
{
    int now, old, x, y, picked, held;

    g_topic_pressed = g_topic_at;
    now = -1;
    if (g_topic_at != -1 && g_spots[g_topic_at].shut == 0) now = g_topic_at;
    old = -1;
    x = g_mouse_x;
    y = g_mouse_y;
    picked = -1;
    held = 0;
    input_reset(0);
    while (1) {
        if (g_scene_left) break;
        input_take(&g_held, &g_down, &g_up);
        if (g_mouse_x != x || g_mouse_y != y) {
            x = g_mouse_x;
            y = g_mouse_y;
            now = topic_mouse();
        }
        if (g_up & 32) {
            if (g_topic_picked != -1 && now == g_topic_picked) {
                sound_play(0, 0);
                break;
            }
        } else if ((g_up & 16) && g_right_button_on) {
            sound_play(1, 0);
            if (sys_menu(1)) break;
        } else if (g_up & 1) {
            now = topic_keys(0, 1);
            sound_play(3, 0);
        } else if (g_up & 4) {
            now = topic_keys(1, 1);
            sound_play(3, 0);
        } else if (g_up & 8) {
            now = topic_keys(2, 1);
            sound_play(3, 0);
        } else if (g_up & 2) {
            now = topic_keys(3, 1);
            sound_play(3, 0);
        } else if (g_up & 64) {
            wait_bare();
        } else if (g_held & 32) {
            if (held == 0) {
                held = 1;
                picked = g_topic_pressed;
                g_topic_picked = g_topic_pressed;
            } else if (picked != g_topic_pressed) {
                g_topic_picked = -1;
            } else {
                g_topic_picked = picked;
            }
        } else {
            held = 0;
            g_topic_picked = picked = -1;
        }
        if (now != old) {
            old = now;
            g_frame_whole = 1;
        }
        if (g_font_new == 1) {
            font_size(-1);
            frame_show(-1, 0, 0, 0, 1, 0);
        }
        topic_move();
        frame_show(494, 20, 638, 324, 1, 0);
    }
    return now;
}

// FUNCTION 0x41FBE0
void topic_choose(void)
{
    g_topic_mark_at = 0;
    g_topic_pressed = -1;
    g_topic_picked = -1;
    g_topic_at = -1;
    topic_clear();
    topic_load();
    topic_find();
    topic_open();
    g_game.at_471760 = topic_wait(0);
    topic_close();
    topic_free();
    if (g_scene_left == 0) {
        g_game.people[g_game.who].seen[g_game.at_471760][g_spots[g_game.at_471760].group][g_spots[g_game.at_471760].number] = 1;
        g_game.at_471764 = g_spots[g_game.at_471760].kind;
        g_game.at_471768 = g_spots[g_game.at_471760].scene;
        g_game.scene_kind = g_game.at_471764;
        g_game.scene = g_game.at_471768;
        love_reward(g_game.who, g_game.at_471760);
    }
}

// FUNCTION 0x41FCB0
int topic_wait_demo(int *keys)
{
    int now, old, picked, held;
    int a, b, c, down, stop, up;

    g_topic_pressed = g_topic_at;
    now = -1;
    if (g_topic_at != -1 && g_spots[g_topic_at].shut == 0) now = g_topic_at;
    old = -1;
    picked = -1;
    held = 0;
    a = 0;
    b = 0;
    c = 0;
    while (1) {
        if (g_scene_left) break;
        demo_keys(&a, &b, keys, &c, &down, &stop, &up);
        if (stop) break;
        if (up & 32) {
            if (g_topic_picked != -1 && now == g_topic_picked) {
                sound_play(0, 0);
                break;
            }
        } else if ((up & 16) && g_right_button_on) {
            sound_play(1, 0);
            if (sys_menu(1)) break;
        } else if (up & 1) {
            now = topic_keys(0, 1);
            sound_play(3, 0);
        } else if (up & 4) {
            now = topic_keys(1, 1);
            sound_play(3, 0);
        } else if (up & 8) {
            now = topic_keys(2, 1);
            sound_play(3, 0);
        } else if (up & 2) {
            now = topic_keys(3, 1);
            sound_play(3, 0);
        } else if (up & 64) {
            wait_bare();
        } else if (down & 32) {
            if (held == 0) {
                held = 1;
                picked = g_topic_pressed;
                g_topic_picked = g_topic_pressed;
            } else if (picked != g_topic_pressed) {
                g_topic_picked = -1;
            } else {
                g_topic_picked = picked;
            }
        } else {
            held = 0;
            g_topic_picked = picked = -1;
        }
        if (now != old) {
            old = now;
            g_frame_whole = 1;
        }
        if (g_font_new == 1) {
            font_size(-1);
            frame_show(-1, 0, 0, 0, 1, 0);
        }
        topic_move();
        frame_show(494, 20, 638, 324, 1, 0);
    }
    return now;
}

// FUNCTION 0x41FE80
void topic_demo(int n)
{
    int i;

    g_topic_pressed = -1;
    g_topic_picked = -1;
    g_topic_at = -1;
    g_topic_mark_at = 0;
    topic_clear();
    topic_load();
    for (i = 0; i < 8; i++) {
        g_spots[i].pic = g_spot_pics[i][0];
        g_spots[i].step = 0;
        g_spots[i].shut = 0;
        g_spots[i].fade = -1;
        g_spots[i].frame = -1;
    }
    topic_open();
    switch (n) {
    case 1: g_game.at_471760 = topic_wait_demo(g_topic_demo_1); break;
    case 2: g_game.at_471760 = topic_wait_demo(g_topic_demo_2); break;
    case 3: g_game.at_471760 = topic_wait_demo(g_topic_demo_3); break;
    case 4: g_game.at_471760 = topic_wait_demo(g_topic_demo_4); break;
    case 5: g_game.at_471760 = topic_wait_demo(g_topic_demo_5); break;
    case 0: g_game.at_471760 = topic_wait_demo(g_topic_demo_0); break;
    default: g_game.at_471760 = topic_wait_demo(g_topic_demo_0); break;
    }
    topic_close();
    topic_free();
}
