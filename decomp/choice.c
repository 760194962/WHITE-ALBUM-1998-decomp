/* The answers to choose from: three in the window of the text, four for the plan of the week. */
#include "wa.h"
#include "font.h"
#include "line.h"
#include "game.h"
#include "effect.h"
#include "frame.h"

// SYMBOL 0x406C60 demo_keys
// SYMBOL 0x419D10 sys_menu
// SYMBOL 0x4415A8 g_choice_demo
// SYMBOL 0x453378 g_talk_name_pic
// SYMBOL 0x453478 g_line_box
// SYMBOL 0x453550 g_line_layer
// SYMBOL 0x453668 g_choice_at
// SYMBOL 0x453670 g_choice_lit
// SYMBOL 0x4536C8 g_choice_plain
// SYMBOL 0x453720 g_choice_title
// SYMBOL 0x453740 g_choice_title_box
// SYMBOL 0x453818 g_choice_lit_box
// SYMBOL 0x4538F0 g_choice_plain_box
// SYMBOL 0x4539C8 g_pick_at
// SYMBOL 0x4539D0 g_pick_lit
// SYMBOL 0x453A40 g_pick_plain
// SYMBOL 0x453AB0 g_pick_lit_box
// SYMBOL 0x453B2C g_453b2c
// SYMBOL 0x453B88 g_pick_plain_box
// SYMBOL 0x467DE4 g_panels_on
// SYMBOL 0x467E00 g_choice_shown
// SYMBOL 0x467E0C g_right_button_on
// SYMBOL 0x468284 g_pick_shown
// SYMBOL 0x4684F4 g_frame_whole
// SYMBOL 0x4684F8 g_scene_left
// SYMBOL 0x468904 g_window_shown

void demo_keys(int, int, int, int, int, int, int);
int sys_menu(int);
static int g_choice_at;
static int g_pick_at;
static TextBox g_pick_lit_box;
static int g_453b2c;
static TextBox g_pick_plain_box;
extern int g_panels_on;
extern int g_choice_shown;
extern int g_right_button_on;
extern int g_pick_shown;
extern int g_frame_whole;
extern int g_scene_left;
extern int g_window_shown;
extern int g_font_new;
extern int g_mouse_x;
extern int g_mouse_y;
void input_reset(int pad);
extern TextBox g_line_box, g_choice_title_box, g_choice_lit_box, g_choice_plain_box;
extern Layer g_line_layer, g_talk_name_pic, g_choice_title, g_choice_lit[3], g_choice_plain[3];
static Layer g_pick_lit[4], g_pick_plain[4];
extern int g_choice_demo[];
// SYMBOL 0x417DE0 talk_log
// SYMBOL 0x4183A0 talk_redraw
// SYMBOL 0x4183C0 talk_redraw_left
// SYMBOL 0x4183E0 talk_redraw_right
// SYMBOL 0x432ED0 input_take
// SYMBOL 0x467DA9 g_held
// SYMBOL 0x467DAA g_down
// SYMBOL 0x467DAB g_up
// SYMBOL 0x468280 g_log_on_pic
// SYMBOL 0x4684FC g_font_new
// SYMBOL 0x468908 g_mouse_y
// SYMBOL 0x468910 g_mouse_x
// SYMBOL 0x46B1A8 g_log_back_pic
// SYMBOL 0x4712E0 g_log_close_pic
// SYMBOL 0x4712F8 g_log_n
extern int g_log_on_pic, g_log_back_pic, g_log_close_pic;
extern BYTE g_held, g_down, g_up;
extern DWORD g_log_n;
void input_take(BYTE *held, BYTE *down, BYTE *up);
void input_take(BYTE *held, BYTE *down, BYTE *up);
void talk_log(int a1);
void talk_redraw(void);
void talk_redraw_left(void);
void talk_redraw_right(void);


// FUNCTION 0x418710
void choice_clear(void)
{
    g_choice_shown = 0;
    layer_init(&g_choice_title);
    layer_init_n(&g_choice_lit[0], 3);
    layer_init_n(&g_choice_plain[0], 3);
    box_reset(&g_choice_title_box, 24, 0, 1, 2, 0, 0, 21, 1);
    box_reset(&g_choice_lit_box, 24, 0, 3, 2, 0, 0, 21, 1);
    box_reset(&g_choice_plain_box, 24, 0, 1, 2, 0, 0, 21, 1);
}

// FUNCTION 0x4187A0
void choice_free(void)
{
    layer_free(&g_choice_title);
    layer_free_n(&g_choice_lit[0], 3);
    layer_free_n(&g_choice_plain[0], 3);
}

// FUNCTION 0x4187D0
void choice_free_one(int a1)
{
    if (a1 == -1) {
        layer_free(&g_choice_title);
        layer_free_n(&g_choice_lit[0], 3);
        layer_free_n(&g_choice_plain[0], 3);
        return;
    }
    layer_free(&g_choice_lit[a1]);
    layer_free(&g_choice_plain[a1]);
}

// FUNCTION 0x418830
void choice_draw(void)
{
    if (g_choice_shown && g_panels_on) {
        layer_show(&g_choice_title);
        layer_show_n(&g_choice_lit[0], 3);
        layer_show_n(&g_choice_plain[0], 3);
    }
}

// FUNCTION 0x418870
int choice_add(int n, BYTE *s)
{
    if (n == 0) {
        choice_free_one(-1);
        layer_alloc(528, 24, &g_choice_title);
        box_set(&g_choice_title_box, s, 0, 0, &g_choice_title, 0, 1);
        talk_text(&g_choice_title_box);
        return g_choice_title_box.p - s;
    } else {
        n--;
        layer_alloc(480, 24, &g_choice_lit[n]);
        box_set(&g_choice_lit_box, s, 0, 0, &g_choice_lit[n], 0, 1);
        talk_text(&g_choice_lit_box);
        layer_alloc(480, 24, &g_choice_plain[n]);
        box_set(&g_choice_plain_box, s, 0, 0, &g_choice_plain[n], 0, 1);
        talk_text(&g_choice_plain_box);
        return g_choice_lit_box.p - s;
    }
}

// FUNCTION 0x418960
void choice_light(int from, int now)
{
    int i, j;

    g_choice_title.on = 1;
    g_choice_title.x = 60;
    g_choice_title.y = 362;
    for (i = 0; i < 3; i++) {
        g_choice_lit[i].on = 0;
        g_choice_plain[i].on = 0;
    }
    j = 0;
    for (i = from; i < 3; i++) {
        if (g_choice_lit[i].data) {
            if (i == now) {
                g_choice_lit[i].on = 1;
                g_choice_plain[i].on = 0;
            } else {
                g_choice_lit[i].on = 0;
                g_choice_plain[i].on = 1;
            }
            g_choice_lit[i].x = g_choice_plain[i].x = 84;
            g_choice_lit[i].y = g_choice_plain[i].y = j * 26 + 388;
            j++;
            if (j == 3) break;
        }
    }
}

// FUNCTION 0x418A20
int choice_mouse(void)
{
    int m, n, i;

    g_choice_at = -1;
    n = g_mouse_x;
    m = g_mouse_y;
    for (i = 0; i < 3; i++) {
        if ((g_choice_lit[i].on || g_choice_plain[i].on) && n >= g_choice_lit[i].x && n <= g_choice_lit[i].x + 480 && m >= g_choice_lit[i].y && m <= g_choice_lit[i].y + 24) {
            g_choice_at = i;
            return i;
        }
    }
    return -1;
}

// FUNCTION 0x418A90
int choice_key(int down, int on)
{
    if (on) {
        if (g_choice_at != -1) {
            switch (down) {
            case 0:
                do {
                    g_choice_at--;
                    if (g_choice_at < 0) g_choice_at = 2;
                } while (g_choice_lit[g_choice_at].on == 0 && g_choice_plain[g_choice_at].on == 0);
                break;
            case 1:
                do {
                    g_choice_at++;
                    if (g_choice_at == 3) g_choice_at = 0;
                } while (g_choice_lit[g_choice_at].on == 0 && g_choice_plain[g_choice_at].on == 0);
                break;
            }
        } else {
            do {
                g_choice_at++;
                if (g_choice_at == 3) g_choice_at = 0;
            } while (g_choice_lit[g_choice_at].on == 0 && g_choice_plain[g_choice_at].on == 0);
        }
    }
    return g_choice_at;
}

// FUNCTION 0x418B40
int choice_wait_log(void)
{
    DWORD page;
    int paged, own, older, newer, held;
    int on_newer, on_older, on_own;
    int i, now, last, x, y;

    page = 0;
    paged = 0;
    own = 0;
    older = 0;
    newer = 0;
    held = 0;
    g_log_back_pic = 0;
    g_log_on_pic = 0;
    g_log_close_pic = 0;
    for (i = 0; i < 3; i++) {
        if (g_choice_lit[i].data) break;
    }
    if (i == 3) return 0;
    g_choice_at = -1;
    choice_light(0, -1);
    now = g_choice_at;
    last = -1;
    x = g_mouse_x;
    y = g_mouse_y;
    input_reset(0);
    g_frame_whole = 1;
    while (1) {
        if (g_scene_left) break;
        input_take(&g_held, &g_down, &g_up);
        if (paged) now = -1;
        if (g_mouse_x != x || g_mouse_y != y) {
            x = g_mouse_x;
            y = g_mouse_y;
            if (paged == 0) now = choice_mouse();
        }
        on_newer = 0;
        on_older = 0;
        on_own = 0;
        if (now == -1) {
            if (g_mouse_x >= 13 && g_mouse_x <= 47 && g_mouse_y >= 358 && g_mouse_y <= 410) on_newer = 1;
            if (g_mouse_x >= 13 && g_mouse_x <= 47 && g_mouse_y >= 415 && g_mouse_y <= 467) on_older = 1;
            if (g_mouse_x >= 593 && g_mouse_x <= 627 && g_mouse_y >= 358 && g_mouse_y <= 466) on_own = 1;
        }
        if (g_held & 32) {
            if (held == 0) {
                if (on_newer) held = 1;
                else if (on_older) held = 2;
                else held = on_own ? 3 : 4;
            }
            if (held == 1) newer = on_newer ? 1 : 2;
            else if (held == 2) older = on_older ? 1 : 2;
            else if (held == 3) own = on_own ? 1 : 2;
        }
        if (g_up & 32) {
            if (now != -1) {
                sound_play(0, 0);
                break;
            }
            if (held == 1) {
                newer = on_newer ? 3 : 2;
            } else if (held == 2) {
                older = on_older ? 3 : 2;
            } else if (held == 3) {
                own = on_own ? 3 : 2;
            } else if (paged) {
                sound_play(6, 0);
                paged = 0;
                page = 0;
                talk_log(0);
                g_choice_shown = 1;
                g_log_back_pic = 0;
                g_log_on_pic = 0;
                g_log_close_pic = 0;
                talk_redraw();
            }
            held = 0;
        }
        if ((g_up & 16) && g_right_button_on) {
            sound_play(1, 0);
            if (sys_menu(1)) break;
        } else if ((g_up & 1) && paged == 0) {
            now = choice_key(0, 1);
            sound_play(3, 0);
        } else if ((g_up & 4) && paged == 0) {
            now = choice_key(1, 1);
            sound_play(3, 0);
        } else if (g_held & 8) {
            newer = 1;
        } else if (g_up & 8) {
            newer = 3;
        } else if (g_held & 2) {
            older = 1;
        } else if (g_up & 2) {
            older = 3;
        } else if (g_held & 64) {
            own = 1;
        } else if (g_up & 64) {
            own = 3;
        }
        switch (newer) {
        case 3:
            if (g_log_n) {
                if (page < g_log_n) {
                    sound_play(5, 0);
                    paged = 1;
                    page++;
                    g_choice_shown = 0;
                    talk_log(page);
                    g_log_on_pic = 2;
                    g_log_back_pic = page == g_log_n ? 0 : 2;
                    talk_redraw_left();
                } else {
                    sound_play(2, 0);
                    g_log_back_pic = 0;
                    talk_redraw_left();
                }
            } else {
                sound_play(2, 0);
                g_log_back_pic = 0;
                talk_redraw_left();
            }
            break;
        case 2:
            if (g_log_back_pic == 1) {
                g_log_back_pic = 0;
                talk_redraw_left();
            } else if (g_log_back_pic == 3) {
                g_log_back_pic = 2;
                talk_redraw_left();
            }
            break;
        case 1:
            if (g_log_back_pic == 0) {
                g_log_back_pic = 1;
                talk_redraw_left();
            } else if (g_log_back_pic == 2) {
                g_log_back_pic = 3;
                talk_redraw_left();
            }
            break;
        }
        switch (older) {
        case 3:
            if (g_log_n) {
                if (page > 1) {
                    sound_play(5, 0);
                    paged = 1;
                    page--;
                    g_choice_shown = 0;
                    talk_log(page);
                    g_log_back_pic = 2;
                    g_log_on_pic = page == 0 ? 0 : 2;
                    talk_redraw_left();
                } else {
                    sound_play(2, 0);
                    g_log_on_pic = 0;
                    talk_redraw_left();
                }
            } else {
                sound_play(2, 0);
                g_log_on_pic = 0;
                talk_redraw_left();
            }
            break;
        case 2:
            if (g_log_on_pic == 1) {
                g_log_on_pic = 0;
                talk_redraw_left();
            } else if (g_log_on_pic == 3) {
                g_log_on_pic = 2;
                talk_redraw_left();
            }
            break;
        case 1:
            if (g_log_on_pic == 0) {
                g_log_on_pic = 1;
                talk_redraw_left();
            } else if (g_log_on_pic == 2) {
                g_log_on_pic = 3;
                talk_redraw_left();
            }
            break;
        }
        switch (own) {
        case 3:
            g_log_close_pic = 0;
            talk_redraw_right();
            wait_bare();
            break;
        case 2:
            g_log_close_pic = 0;
            talk_redraw_right();
            break;
        case 1:
            g_log_close_pic = 1;
            talk_redraw_right();
            break;
        }
        own = older = newer = 0;
        if (now != last) {
            last = now;
            g_frame_whole = 1;
            choice_light(0, now);
        }
        if (g_font_new == 1) {
            font_size(-1);
            frame_show(0, 300, 639, 479, 1, 0);
        }
        frame_show(0, 300, 639, 479, 0, 0);
    }
    g_log_back_pic = 0;
    g_log_on_pic = 0;
    g_log_close_pic = 0;
    return now;
}

// FUNCTION 0x419150
int choice_run_log(int a1)
{
    int n;

    g_window_shown = 1;
    g_choice_shown = 1;
    n = choice_wait_log(0);
    g_choice_shown = 0;
    frame_show(0, 300, 639, 479, 1, 0);
    choice_free_one(-1);
    return n;
}

// FUNCTION 0x4191B0
int choice_wait(int *keys)
{
    int i, now, old;
    int a, b, c, stop, held;
    int up;

    for (i = 0; i < 3; i++) {
        if (g_choice_lit[i].data) break;
    }
    if (i == 3) return 0;
    old = -1;
    g_choice_at = -1;
    choice_light(0, -1);
    now = g_choice_at;
    input_reset(0);
    g_frame_whole = 1;
    a = 0;
    b = 0;
    c = 0;
    while (1) {
        if (g_scene_left) break;
        demo_keys(&a, &b, keys, &c, &held, &stop, &up);
        if (stop) break;
        if ((up & 32) && now != -1) {
            sound_play(0, 0);
            break;
        }
        if ((up & 16) && g_right_button_on) {
            sound_play(1, 0);
            if (sys_menu(1)) break;
        } else if (up & 1) {
            now = choice_key(0, 1);
            sound_play(3, 0);
        } else if (up & 4) {
            now = choice_key(1, 1);
            sound_play(3, 0);
        } else if (up & 64) wait_bare();
        if (now != old) {
            old = now;
            g_frame_whole = 1;
            choice_light(0, now);
        }
        if (g_font_new == 1) {
            font_size(-1);
            frame_show(0, 300, 639, 479, 1, 0);
        }
        frame_show(0, 300, 639, 479, 0, 0);
    }
    return now;
}

// FUNCTION 0x419350
int choice_run(int n)
{
    int r;

    g_window_shown = 1;
    g_choice_shown = 1;
    if (n == 0) { r = choice_wait(g_choice_demo); } else { r = *(volatile int *)&n; }
    g_choice_shown = 0;
    frame_show(0, 300, 639, 479, 1, 0);
    choice_free_one(-1);
    return r;
}

// FUNCTION 0x4193C0
void pick_clear(void)
{
    g_pick_shown = 0;
    layer_init_n(&g_pick_lit[0], 4);
    layer_init_n(&g_pick_plain[0], 4);
    box_reset(&g_pick_lit_box, 24, 0, 3, 2, 0, 0, 21, 1);
    box_reset(&g_pick_plain_box, 24, 0, 1, 2, 0, 0, 21, 1);
}

// FUNCTION 0x419430
void pick_free(void)
{
    layer_free_n(&g_pick_lit[0], 4);
    layer_free_n(&g_pick_plain[0], 4);
}

// FUNCTION 0x419450
void pick_free_one(int a1)
{
    if (a1 == -1) {
        layer_free_n(&g_pick_lit[0], 4);
        layer_free_n(&g_pick_plain[0], 4);
        return;
    }
    layer_free(&g_pick_lit[a1]);
    layer_free(&g_pick_plain[a1]);
}

// FUNCTION 0x4194B0
void pick_draw(void)
{
    if (g_pick_shown && g_panels_on) {
        layer_show_n(&g_pick_lit[0], 4);
        layer_show_n(&g_pick_plain[0], 4);
    }
}

// FUNCTION 0x4194F0
int pick_add(int a1, int a2)
{
    if (a1 == 0) pick_free_one(-1);
    layer_alloc(528, 24, &g_pick_lit[a1]);
    box_set(&g_pick_lit_box, a2, 0, 0, &g_pick_lit[a1], 0, 1);
    talk_text(&g_pick_lit_box);
    layer_alloc(528, 24, &g_pick_plain[a1]);
    box_set(&g_pick_plain_box, a2, 0, 0, &g_pick_plain[a1], 0, 1);
    talk_text(&g_pick_plain_box);
    return g_453b2c - a2;
}

// FUNCTION 0x419590
void pick_light(int from, int now)
{
    int i, j;

    for (i = 0; i < 4; i++) {
        g_pick_lit[i].on = 0;
        g_pick_plain[i].on = 0;
    }
    j = 0;
    for (i = from; i < 4; i++) {
        if (g_pick_lit[i].data) {
            if (i == now) {
                g_pick_lit[i].on = 1;
                g_pick_plain[i].on = 0;
            } else {
                g_pick_lit[i].on = 0;
                g_pick_plain[i].on = 1;
            }
            g_pick_lit[i].x = g_pick_plain[i].x = 60;
            g_pick_lit[i].y = g_pick_plain[i].y = j * 26 + 362;
            j++;
            if (j == 3) break;
        }
    }
}

// FUNCTION 0x419630
int pick_mouse(void)
{
    int m, n, i;

    g_pick_at = -1;
    n = g_mouse_x;
    m = g_mouse_y;
    for (i = 0; i < 4; i++) {
        if ((g_pick_lit[i].on || g_pick_plain[i].on) && n >= g_pick_lit[i].x && n <= g_pick_lit[i].x + 528 && m >= g_pick_lit[i].y && m <= g_pick_lit[i].y + 24) {
            g_pick_at = i;
            return i;
        }
    }
    return -1;
}

// FUNCTION 0x4196A0
int pick_key(int down, int on)
{
    if (on) {
        if (g_pick_at != -1) {
            switch (down) {
            case 0:
                do {
                    g_pick_at--;
                    if (g_pick_at < 0) g_pick_at = 3;
                } while (g_pick_lit[g_pick_at].on == 0 && g_pick_plain[g_pick_at].on == 0);
                break;
            case 1:
                do {
                    g_pick_at++;
                    if (g_pick_at == 4) g_pick_at = 0;
                } while (g_pick_lit[g_pick_at].on == 0 && g_pick_plain[g_pick_at].on == 0);
                break;
            }
        } else {
            do {
                g_pick_at++;
                if (g_pick_at == 4) g_pick_at = 0;
            } while (g_pick_lit[g_pick_at].on == 0 && g_pick_plain[g_pick_at].on == 0);
        }
    }
    return g_pick_at;
}

// FUNCTION 0x419750
int pick_wait(void)
{
    int i, now, old, x, y;

    for (i = 0; i < 4; i++) {
        if (g_pick_lit[i].data) break;
    }
    if (i == 4) return 0;
    g_pick_at = -1;
    pick_light(0, -1);
    now = g_pick_at;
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
            now = pick_mouse();
        }
        if (g_up & 32) {
            if (now != -1) {
                sound_play(0, 0);
                break;
            }
        } else if (g_up & 1) {
            now = pick_key(0, 1);
            sound_play(3, 0);
        } else if (g_up & 4) {
            now = pick_key(1, 1);
            sound_play(3, 0);
        } else if (g_up & 64) {
            wait_bare();
        }
        if (now != old) {
            old = now;
            g_frame_whole = 1;
            pick_light(0, now);
        }
        if (g_font_new == 1) {
            font_size(-1);
            frame_show(0, 360, 639, 479, 1, 0);
        }
        frame_show(0, 360, 639, 479, 0, 0);
    }
    return now;
}

// FUNCTION 0x4198C0
int pick_run(void)
{
    int n;

    g_pick_shown = 1;
    n = pick_wait(0);
    g_pick_shown = 0;
    frame_show(0, 360, 639, 479, 1, 0);
    pick_free_one(-1);
    return n;
}
