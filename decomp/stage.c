/* The light of the screen, and how one picture gives way to the next. */
#include "wa.h"
#include "game.h"
#include "effect.h"
#include "frame.h"

// SYMBOL 0x4400C8 g_shake_n
// SYMBOL 0x4400E0 g_shake_x
// SYMBOL 0x4400F8 g_shake_y
// SYMBOL 0x440138 g_show_7_n
// SYMBOL 0x440150 g_show_7_all
// SYMBOL 0x440164 g_show_2_to
// SYMBOL 0x44B0C0 g_talk_steps
// SYMBOL 0x4512E0 g_show_2_from
// SYMBOL 0x4512E4 g_show_2_back
// SYMBOL 0x468900 g_window_kind

extern int g_shake_n[];
extern int g_shake_x[];
extern int g_shake_y[];
extern int g_show_7_n[];
extern int g_show_7_all[];
extern int g_show_2_to[];
static int g_show_2_from[1];
static int g_show_2_back[1];
extern int g_window_kind;
extern int g_fast_palette;
extern int g_no_wait;
extern int g_shift_x;
extern int g_shift_y;
extern int g_talk_steps[][3][3];

void tint_set(int a1, int a2, int a3);

// FUNCTION 0x40B8F0
void screen_shake(int n)
{
    int i, m, *x, *y;

    if (n > 4) n = 4;
    m = g_shake_n[n];
    x = (int *)g_shake_x[n];
    y = (int *)g_shake_y[n];
    i = 0;
    n = 0;
    while (1) {
        if (g_no_wait) break;
        if (timer_wait(30, n) == 0) {
            g_shift_x = *x++;
            g_shift_y = *y++;
            if (++i == m) break;
            timer_start(&n);
        }
        frame_show(-1, 0, 0, 0, 1, 0);
        win_idle();
    }
    g_shift_x = 0;
    g_shift_y = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
}

// FUNCTION 0x40B9A0
void tint_start(void)
{
    if (g_window_kind) {
        if (g_window_kind <= 0 || g_window_kind > 2) {
            pal_fade_start();
            pal_mask_all(1);
            return;
        }
        pal_fade_start();
        pal_mask_all(1);
        pal_mask_range(0, 14, 0);
        return;
    }
    pal_fade_start();
    pal_mask_all(1);
    pal_mask_range(0, 36, 0);
}

// FUNCTION 0x40BA00
void tint_flash(int dark)
{
    tint_start();
    switch (dark) {
    case 1:
        if (g_fast_palette == 0) {
            pal_tint_next(200, 1, 1, 1, 0);
            fade_next(3);
            tint_set(g_game.at_471428, 3, 1);
        }
        break;
    case 0:
        if (g_fast_palette == 0) {
            pal_tint_next(230, 1, 1, 1, 0);
            fade_next(0);
            wait_ms(100, 0);
            tint_set(g_game.at_471428, 3, 1);
        }
        break;
    }
}

// FUNCTION 0x40BAA0
void tint_set(int a1, int a2, int a3)
{
    if (g_game.at_471428 != a1 || a3) {
        g_game.at_471428 = a1;
        tint_start();
        switch (a1) {
        case 0:
            fade_next(a2);
            break;
        case 1:
            pal_tint_next(255, 1, 1, 1, 1);
            fade_next(a2);
            break;
        case 2:
            pal_tint_next(255, 1, 1, 1, 0);
            fade_next(a2);
            break;
        case 3:
            pal_tint_next(120, 1, 1, 1, 0);
            fade_next(a2);
            break;
        case 4:
            pal_tint_next(130, 1, 0, 0, 0);
            pal_tint_next(60, 1, 1, 1, 0);
            fade_next(a2);
            break;
        case 5:
            pal_tint_next(120, 1, 1, 0, 0);
            fade_next(a2);
            break;
        case 6:
            pal_tint_next(120, 0, 0, 1, 0);
            pal_tint_next(70, 1, 1, 1, 0);
            fade_next(a2);
            break;
        case 7:
            pal_tint_next(120, 0, 1, 0, 0);
            pal_tint_next(30, 1, 1, 1, 0);
            fade_next(a2);
            break;
        case 8:
            pal_tint_next(50, 1, 1, 1, 1);
            fade_next(a2);
            break;
        case 9:
            pal_tint_next(60, 0, 1, 1, 1);
            fade_next(a2);
            break;
        case 10:
            pal_tint_next(70, 0, 0, 1, 1);
            pal_tint_next(50, 1, 1, 1, 1);
            fade_next(a2);
            break;
        case 11:
            pal_tint_next(50, 1, 1, 0, 1);
            fade_next(a2);
            break;
        case 12:
            pal_tint_next(50, 1, 0, 1, 1);
            pal_tint_next(30, 1, 1, 1, 1);
            fade_next(a2);
            break;
        case 13:
            pal_tint_next(255, 1, 1, 1, 2);
            fade_next(a2);
            break;
        case 14:
            pal_tint_next(255, 1, 1, 1, 2);
            pal_tint_next(40, 1, 1, 0, 0);
            pal_tint_next(60, 1, 0, 0, 0);
            pal_tint_next(80, 0, 0, 1, 1);
            fade_next(a2);
            break;
        case 15:
            pal_tint_next(255, 1, 1, 1, 2);
            pal_tint_next(255, 1, 1, 1, 3);
            pal_tint_next(30, 1, 1, 0, 1);
            pal_tint_next(30, 0, 0, 1, 0);
            fade_next(a2);
            break;
        case 16:
            pal_tint_next(255, 1, 1, 1, 2);
            pal_tint_next(0, 1, 1, 0, 0);
            pal_tint_next(20, 0, 1, 0, 0);
            pal_tint_next(120, 0, 0, 1, 1);
            fade_next(a2);
            break;
        case 17:
            pal_tint_next(120, 1, 1, 0, 1);
            pal_tint_next(120, 1, 1, 1, 1);
            fade_next(a2);
            break;
        }
    }
}

// FUNCTION 0x40BE00
void tint_next(int a1)
{
    g_game.at_471428 = a1;
    tint_start();
    switch (a1) {
    case 0:
        break;
    case 1:
        pal_tint_next(255, 1, 1, 1, 1);
        break;
    case 2:
        pal_tint_next(255, 1, 1, 1, 0);
        break;
    case 3:
        pal_tint_next(120, 1, 1, 1, 0);
        break;
    case 4:
        pal_tint_next(130, 1, 0, 0, 0);
        pal_tint_next(60, 1, 1, 1, 0);
        break;
    case 5:
        pal_tint_next(120, 1, 1, 0, 0);
        break;
    case 6:
        pal_tint_next(120, 0, 0, 1, 0);
        pal_tint_next(70, 1, 1, 1, 0);
        break;
    case 7:
        pal_tint_next(120, 0, 1, 0, 0);
        pal_tint_next(30, 1, 1, 1, 0);
        break;
    case 8:
        pal_tint_next(50, 1, 1, 1, 1);
        break;
    case 9:
        pal_tint_next(60, 0, 1, 1, 1);
        break;
    case 10:
        pal_tint_next(70, 0, 0, 1, 1);
        pal_tint_next(50, 1, 1, 1, 1);
        break;
    case 11:
        pal_tint_next(50, 1, 1, 0, 1);
        break;
    case 12:
        pal_tint_next(50, 1, 0, 1, 1);
        pal_tint_next(30, 1, 1, 1, 1);
        break;
    case 13:
        pal_tint_next(255, 1, 1, 1, 2);
        break;
    case 14:
        pal_tint_next(255, 1, 1, 1, 2);
        pal_tint_next(40, 1, 1, 0, 0);
        pal_tint_next(60, 1, 0, 0, 0);
        pal_tint_next(80, 0, 0, 1, 1);
        break;
    case 15:
        pal_tint_next(255, 1, 1, 1, 2);
        pal_tint_next(255, 1, 1, 1, 3);
        pal_tint_next(30, 1, 1, 0, 1);
        pal_tint_next(30, 0, 0, 1, 0);
        break;
    case 16:
        pal_tint_next(255, 1, 1, 1, 2);
        pal_tint_next(0, 1, 1, 0, 0);
        pal_tint_next(20, 0, 1, 0, 0);
        pal_tint_next(120, 0, 0, 1, 1);
        break;
    case 17:
        pal_tint_next(120, 1, 1, 0, 1);
        pal_tint_next(120, 1, 1, 1, 1);
        break;
    }
}

// FUNCTION 0x40C0D0
void show_1(int a1, int a2)
{
    tint_next(a1);
    g_game.effect = 1;
    g_game.at_4713fc = 0;
    g_game.at_471400 = 0;
    if (a2 == 0) {
        effect_run(3, 150, 250, 15, 200, 0);
    } else {
        effect_run(3, 250, 150, 15, 250, 1);
    }
    g_game.effect = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
}

// FUNCTION 0x40C160
void show_2(int a1, int a2)
{
    tint_next(a1);
    g_game.effect = 2;
    g_game.at_4713fc = 320;
    g_game.at_471400 = 240;
    if (a2 == 0) {
        effect_run(3, 0, 200, 7, 100, 0);
    } else {
        effect_run(3, 200, 0, 7, 200, 1);
    }
    g_game.effect = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
}

// FUNCTION 0x40C1E0
void show_5(int a1, int a2)
{
    tint_next(a1);
    g_game.effect = 5;
    g_game.at_4713fc = 320;
    g_game.at_471400 = 240;
    if (a2 == 0) {
        effect_run(3, 0, 200, 7, 100, 0);
    } else {
        effect_run(3, 200, 0, 7, 200, 1);
    }
    g_game.effect = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
}

// FUNCTION 0x40C260
void show_2_slow(int a1, int a2)
{
    tint_next(a1);
    g_game.effect = 2;
    g_game.at_4713fc = 320;
    g_game.at_471400 = 240;
    if (a2 == 0) {
        effect_run(2, 0, 200, 4, 100, 0);
    } else {
        effect_run(2, 200, 0, 4, 200, 1);
    }
    g_game.effect = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
}

// FUNCTION 0x40C2E0
void show_3(int a1, int a2, int a3)
{
    tint_next(a1);
    g_game.effect = 3;
    g_game.at_4713fc = 0;
    if (a3 == 0) {
        if (a2 == 0) {
            effect_run(0, 0, 640, 1, 640, 0);
        } else {
            effect_run(0, -640, 0, 1, -640, 0);
        }
    } else {
        if (a2 == 0) {
            effect_run(0, 0, -640, 1, -640, 1);
        } else {
            effect_run(0, 640, 0, 1, 640, 1);
        }
    }
    g_game.effect = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
}

// FUNCTION 0x40C380
void show_4(int a1, int a2, int a3)
{
    tint_next(a1);
    g_game.effect = 4;
    g_game.at_4713fc = 0;
    if (a3 == 0) {
        if (a2 == 0) {
            effect_run(0, 0, 480, 1, 480, 0);
        } else {
            effect_run(0, -480, 0, 1, -480, 0);
        }
    } else {
        if (a2 == 0) {
            effect_run(0, 0, -480, 1, -480, 1);
        } else {
            effect_run(0, 480, 0, 1, 480, 1);
        }
    }
    g_game.effect = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
}

// FUNCTION 0x40C420
void show_6(int a1, int a2)
{
    tint_next(a1);
    g_game.effect = 6;
    timer_start(&g_game.at_4713fc);
    g_game.at_471400 = 1;
    if (a2 == 0) {
        effect_run_wave(4, 0, 150, 50, 150, 0);
    } else {
        effect_run_wave(4, 150, 0, 50, 150, 1);
    }
    g_game.effect = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
}

// FUNCTION 0x40C4B0
void show_7(int a1, int a2)
{
    tint_next(a1);
    g_game.effect = 7;
    if (a2 == 0) {
        effect_run(4, 0, 640, 2, 0, 0);
    } else {
        effect_run(4, 640, 0, 2, 640, 1);
    }
    g_game.effect = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
}

// FUNCTION 0x40C520
void show_7_shake(int n)
{
    int i, m, *p;

    if (n < 0) m = 0;
    else if (n > 4) m = 4;
    else m = n;
    g_game.effect = 7;
    p = (int *)g_show_7_all[m];
    for (i = 0; i < g_show_7_n[m]; p++, i++) {
        effect_run(0, 0, *p, 30, -1, 0);
        effect_run(0, *p, 0, 30, -1, 1);
    }
    g_game.effect = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
}

// FUNCTION 0x40C5C0
void show_2_once(int unused)
{
    int i;

    g_game.effect = 2;
    g_game.at_4713fc = 320;
    g_game.at_471400 = 240;
    for (i = 0; i < 1; i++) {
        effect_run(0, g_show_2_from[i], g_show_2_to[i], 1, -1, 0);
        effect_run(0, g_show_2_to[i], g_show_2_back[i], 2, -1, 1);
    }
    g_game.effect = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
}
