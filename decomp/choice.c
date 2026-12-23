/* The answers to choose from: three in the window of the text, four for the plan of the week. */
#include "wa.h"
#include "font.h"
#include "line.h"
#include "game.h"
#include "effect.h"
#include "frame.h"

// SYMBOL 0x406C60 demo_keys
// SYMBOL 0x418B40 choice_wait_log
// SYMBOL 0x419750 pick_wait
// SYMBOL 0x419D10 f_419d10
// SYMBOL 0x4415A8 g_4415a8
// SYMBOL 0x453378 g_453378
// SYMBOL 0x453478 g_453478
// SYMBOL 0x453550 g_453550
// SYMBOL 0x453668 g_453668
// SYMBOL 0x453670 g_453670
// SYMBOL 0x4536C8 g_4536c8
// SYMBOL 0x453720 g_453720
// SYMBOL 0x453740 g_453740
// SYMBOL 0x453818 g_453818
// SYMBOL 0x4538F0 g_4538f0
// SYMBOL 0x4539C8 g_4539c8
// SYMBOL 0x4539D0 g_4539d0
// SYMBOL 0x453A40 g_453a40
// SYMBOL 0x453AB0 g_453ab0
// SYMBOL 0x453B2C g_453b2c
// SYMBOL 0x453B88 g_453b88
// SYMBOL 0x467DE4 g_467de4
// SYMBOL 0x467E00 g_467e00
// SYMBOL 0x467E0C g_467e0c
// SYMBOL 0x468284 g_468284
// SYMBOL 0x4684F4 g_4684f4
// SYMBOL 0x4684F8 g_4684f8
// SYMBOL 0x468904 g_468904

void demo_keys(int, int, int, int, int, int, int);
int choice_wait_log(int);
int pick_wait(int);
int f_419d10(int);
extern int g_453668;
extern int g_4539c8;
extern TextBox g_453ab0;
extern int g_453b2c;
extern TextBox g_453b88;
extern int g_467de4;
extern int g_467e00;
extern int g_467e0c;
extern int g_468284;
extern int g_4684f4;
extern int g_4684f8;
extern int g_468904;
extern int g_font_new;
extern int g_mouse_x;
extern int g_mouse_y;
void input_reset(int pad);
extern TextBox g_453478, g_453740, g_453818, g_4538f0;
extern Layer g_453550, g_453378, g_453720, g_453670[3], g_4536c8[3];
extern Layer g_4539d0[4], g_453a40[4];
extern int g_4415a8[];



// FUNCTION 0x418710
void choice_clear(void)
{
    g_467e00 = 0;
    layer_init(&g_453720);
    layer_init_n(&g_453670[0], 3);
    layer_init_n(&g_4536c8[0], 3);
    box_reset(&g_453740, 24, 0, 1, 2, 0, 0, 21, 1);
    box_reset(&g_453818, 24, 0, 3, 2, 0, 0, 21, 1);
    box_reset(&g_4538f0, 24, 0, 1, 2, 0, 0, 21, 1);
}

// FUNCTION 0x4187A0
void choice_free(void)
{
    layer_free(&g_453720);
    layer_free_n(&g_453670[0], 3);
    layer_free_n(&g_4536c8[0], 3);
}

// FUNCTION 0x4187D0
void choice_free_one(int a1)
{
    if (a1 == -1) {
        layer_free(&g_453720);
        layer_free_n(&g_453670[0], 3);
        layer_free_n(&g_4536c8[0], 3);
        return;
    }
    layer_free(&g_453670[a1]);
    layer_free(&g_4536c8[a1]);
}

// FUNCTION 0x418830
void choice_draw(void)
{
    if (g_467e00 && g_467de4) {
        layer_show(&g_453720);
        layer_show_n(&g_453670[0], 3);
        layer_show_n(&g_4536c8[0], 3);
    }
}

// FUNCTION 0x418870
int choice_add(int n, BYTE *s)
{
    if (n == 0) {
        choice_free_one(-1);
        layer_alloc(528, 24, &g_453720);
        box_set(&g_453740, s, 0, 0, &g_453720, 0, 1);
        talk_text(&g_453740);
        return g_453740.p - s;
    } else {
        n--;
        layer_alloc(480, 24, &g_453670[n]);
        box_set(&g_453818, s, 0, 0, &g_453670[n], 0, 1);
        talk_text(&g_453818);
        layer_alloc(480, 24, &g_4536c8[n]);
        box_set(&g_4538f0, s, 0, 0, &g_4536c8[n], 0, 1);
        talk_text(&g_4538f0);
        return g_453818.p - s;
    }
}

// FUNCTION 0x418960
void choice_light(int from, int now)
{
    int i, j;

    g_453720.on = 1;
    g_453720.x = 60;
    g_453720.y = 362;
    for (i = 0; i < 3; i++) {
        g_453670[i].on = 0;
        g_4536c8[i].on = 0;
    }
    j = 0;
    for (i = from; i < 3; i++) {
        if (g_453670[i].data) {
            if (i == now) {
                g_453670[i].on = 1;
                g_4536c8[i].on = 0;
            } else {
                g_453670[i].on = 0;
                g_4536c8[i].on = 1;
            }
            g_453670[i].x = g_4536c8[i].x = 84;
            g_453670[i].y = g_4536c8[i].y = j * 26 + 388;
            j++;
            if (j == 3) break;
        }
    }
}

// FUNCTION 0x418A20
int choice_mouse(void)
{
    int m, n, i;

    g_453668 = -1;
    n = g_mouse_x;
    m = g_mouse_y;
    for (i = 0; i < 3; i++) {
        if ((g_453670[i].on || g_4536c8[i].on) && n >= g_453670[i].x && n <= g_453670[i].x + 480 && m >= g_453670[i].y && m <= g_453670[i].y + 24) {
            g_453668 = i;
            return i;
        }
    }
    return -1;
}

// FUNCTION 0x418A90
int choice_key(int down, int on)
{
    if (on) {
        if (g_453668 != -1) {
            switch (down) {
            case 0:
                do {
                    g_453668--;
                    if (g_453668 < 0) g_453668 = 2;
                } while (g_453670[g_453668].on == 0 && g_4536c8[g_453668].on == 0);
                break;
            case 1:
                do {
                    g_453668++;
                    if (g_453668 == 3) g_453668 = 0;
                } while (g_453670[g_453668].on == 0 && g_4536c8[g_453668].on == 0);
                break;
            }
        } else {
            do {
                g_453668++;
                if (g_453668 == 3) g_453668 = 0;
            } while (g_453670[g_453668].on == 0 && g_4536c8[g_453668].on == 0);
        }
    }
    return g_453668;
}

// FUNCTION 0x419150
int choice_run_log(int a1)
{
    int n;

    g_468904 = 1;
    g_467e00 = 1;
    n = choice_wait_log(0);
    g_467e00 = 0;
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
        if (g_453670[i].data) break;
    }
    if (i == 3) return 0;
    old = -1;
    g_453668 = -1;
    choice_light(0, -1);
    now = g_453668;
    input_reset(0);
    g_4684f4 = 1;
    a = 0;
    b = 0;
    c = 0;
    while (1) {
        if (g_4684f8) break;
        demo_keys(&a, &b, keys, &c, &held, &stop, &up);
        if (stop) break;
        if ((up & 32) && now != -1) {
            sound_play(0, 0);
            break;
        }
        if ((up & 16) && g_467e0c) {
            sound_play(1, 0);
            if (f_419d10(1)) break;
        } else if (up & 1) {
            now = choice_key(0, 1);
            sound_play(3, 0);
        } else if (up & 4) {
            now = choice_key(1, 1);
            sound_play(3, 0);
        } else if (up & 64) wait_bare();
        if (now != old) {
            old = now;
            g_4684f4 = 1;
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

    g_468904 = 1;
    g_467e00 = 1;
    if (n == 0) { r = choice_wait(g_4415a8); } else { r = *(volatile int *)&n; }
    g_467e00 = 0;
    frame_show(0, 300, 639, 479, 1, 0);
    choice_free_one(-1);
    return r;
}

// FUNCTION 0x4193C0
void pick_clear(void)
{
    g_468284 = 0;
    layer_init_n(&g_4539d0[0], 4);
    layer_init_n(&g_453a40[0], 4);
    box_reset(&g_453ab0, 24, 0, 3, 2, 0, 0, 21, 1);
    box_reset(&g_453b88, 24, 0, 1, 2, 0, 0, 21, 1);
}

// FUNCTION 0x419430
void pick_free(void)
{
    layer_free_n(&g_4539d0[0], 4);
    layer_free_n(&g_453a40[0], 4);
}

// FUNCTION 0x419450
void pick_free_one(int a1)
{
    if (a1 == -1) {
        layer_free_n(&g_4539d0[0], 4);
        layer_free_n(&g_453a40[0], 4);
        return;
    }
    layer_free(&g_4539d0[a1]);
    layer_free(&g_453a40[a1]);
}

// FUNCTION 0x4194B0
void pick_draw(void)
{
    if (g_468284 && g_467de4) {
        layer_show_n(&g_4539d0[0], 4);
        layer_show_n(&g_453a40[0], 4);
    }
}

// FUNCTION 0x4194F0
int pick_add(int a1, int a2)
{
    if (a1 == 0) pick_free_one(-1);
    layer_alloc(528, 24, &g_4539d0[a1]);
    box_set(&g_453ab0, a2, 0, 0, &g_4539d0[a1], 0, 1);
    talk_text(&g_453ab0);
    layer_alloc(528, 24, &g_453a40[a1]);
    box_set(&g_453b88, a2, 0, 0, &g_453a40[a1], 0, 1);
    talk_text(&g_453b88);
    return g_453b2c - a2;
}

// FUNCTION 0x419590
void pick_light(int from, int now)
{
    int i, j;

    for (i = 0; i < 4; i++) {
        g_4539d0[i].on = 0;
        g_453a40[i].on = 0;
    }
    j = 0;
    for (i = from; i < 4; i++) {
        if (g_4539d0[i].data) {
            if (i == now) {
                g_4539d0[i].on = 1;
                g_453a40[i].on = 0;
            } else {
                g_4539d0[i].on = 0;
                g_453a40[i].on = 1;
            }
            g_4539d0[i].x = g_453a40[i].x = 60;
            g_4539d0[i].y = g_453a40[i].y = j * 26 + 362;
            j++;
            if (j == 3) break;
        }
    }
}

// FUNCTION 0x419630
int pick_mouse(void)
{
    int m, n, i;

    g_4539c8 = -1;
    n = g_mouse_x;
    m = g_mouse_y;
    for (i = 0; i < 4; i++) {
        if ((g_4539d0[i].on || g_453a40[i].on) && n >= g_4539d0[i].x && n <= g_4539d0[i].x + 528 && m >= g_4539d0[i].y && m <= g_4539d0[i].y + 24) {
            g_4539c8 = i;
            return i;
        }
    }
    return -1;
}

// FUNCTION 0x4196A0
int pick_key(int down, int on)
{
    if (on) {
        if (g_4539c8 != -1) {
            switch (down) {
            case 0:
                do {
                    g_4539c8--;
                    if (g_4539c8 < 0) g_4539c8 = 3;
                } while (g_4539d0[g_4539c8].on == 0 && g_453a40[g_4539c8].on == 0);
                break;
            case 1:
                do {
                    g_4539c8++;
                    if (g_4539c8 == 4) g_4539c8 = 0;
                } while (g_4539d0[g_4539c8].on == 0 && g_453a40[g_4539c8].on == 0);
                break;
            }
        } else {
            do {
                g_4539c8++;
                if (g_4539c8 == 4) g_4539c8 = 0;
            } while (g_4539d0[g_4539c8].on == 0 && g_453a40[g_4539c8].on == 0);
        }
    }
    return g_4539c8;
}

// FUNCTION 0x4198C0
int pick_run(void)
{
    int n;

    g_468284 = 1;
    n = pick_wait(0);
    g_468284 = 0;
    frame_show(0, 360, 639, 479, 1, 0);
    pick_free_one(-1);
    return n;
}
