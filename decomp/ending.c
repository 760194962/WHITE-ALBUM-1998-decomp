/* The end of a story: end_ runs one of the endings, over it cast_ (who took part, moving past),
 * staff_ (the names, rolling up), words_ (lines that fade in and out), run_ (someone running). */
#include "wa.h"
#include "font.h"
#include "game.h"
#include "day.h"
#include "effect.h"
#include "frame.h"
#include "line.h"
#include "weather.h"
#include "gallery.h"

// SYMBOL 0x404DC0 view_change
// SYMBOL 0x43D740 g_album_grid
// SYMBOL 0x43D790 g_album_grid_x
// SYMBOL 0x43D7B8 g_album_grid_y
// SYMBOL 0x43D970 g_chara_x
// SYMBOL 0x43DFB0 g_chara_size
// SYMBOL 0x43F8B0 g_pal_hour
// SYMBOL 0x43F8C8 g_dress
// SYMBOL 0x43F980 g_cast_0
// SYMBOL 0x43F998 g_cast_1
// SYMBOL 0x43F9B0 g_cast_2
// SYMBOL 0x43F9C8 g_cast_3
// SYMBOL 0x43F9E0 g_cast_4
// SYMBOL 0x43F9F8 g_cast_5
// SYMBOL 0x43FA10 g_cast_6
// SYMBOL 0x43FA38 g_cast_words
// SYMBOL 0x43FEF4 g_staff_all
// SYMBOL 0x43FF50 g_run_ms
// SYMBOL 0x44F220 g_cast_pals
// SYMBOL 0x44F248 g_cast_who
// SYMBOL 0x44F270 g_cast_last
// SYMBOL 0x44F274 g_cast_moved
// SYMBOL 0x44F278 g_cast_now
// SYMBOL 0x44F280 g_cast_mems
// SYMBOL 0x44F2A8 g_cast_by
// SYMBOL 0x44F2B0 g_cast
// SYMBOL 0x44F4B8 g_cast_moves
// SYMBOL 0x44F4BC g_cast_timer
// SYMBOL 0x44F4C0 g_cast_ids
// SYMBOL 0x44F4E8 g_staff_up
// SYMBOL 0x44F4F0 g_staff_timers
// SYMBOL 0x44F680 g_staff_on
// SYMBOL 0x44F810 g_staff_busy
// SYMBOL 0x44F818 g_staff
// SYMBOL 0x450C68 g_staff_timer
// SYMBOL 0x450C70 g_words_timers
// SYMBOL 0x450CC0 g_words_state
// SYMBOL 0x450D10 g_words
// SYMBOL 0x451120 g_run_data
// SYMBOL 0x451128 g_run_timer
// SYMBOL 0x451130 g_run
// SYMBOL 0x451234 g_run_pic
// SYMBOL 0x451238 g_run_stage
// SYMBOL 0x45123C g_run_part
// SYMBOL 0x451240 g_run_part_timer
// SYMBOL 0x451244 g_run_shown
// SYMBOL 0x451248 g_script
// SYMBOL 0x451260 g_script_mem
// SYMBOL 0x451274 g_script_from
// SYMBOL 0x451278 g_script_at
// SYMBOL 0x4684F4 g_frame_whole
// SYMBOL 0x46FE44 g_ends_n
// SYMBOL 0x46FE48 g_ends_seen
// SYMBOL 0x4712FC g_skip_read
// SYMBOL 0x4755F4 g_end_can_skip
// SYMBOL 0x4755F8 g_end_skip
// SYMBOL 0x4755FC g_end_timer
// SYMBOL 0x475600 g_end_on

void view_change(int, int, int, int, int);
void cast_draw(void);
extern int g_cast_0;
extern int g_cast_1;
extern int g_cast_2;
extern int g_cast_3;
extern int g_cast_4;
extern int g_cast_5;
extern int g_cast_6;
extern int g_cast_words;
extern ADDR g_staff_all[];
extern int g_run_ms[];
static int g_cast_last;
extern int g_cast_moved;
static int g_cast_now;
static int g_cast_by;
static int g_cast_moves;
static int g_cast_timer;
static int g_staff_up;
static int g_staff_busy;
static int g_staff_timer;
static Data g_run_data;
static int g_run_timer;
static Pict g_run[5];
static int g_run_pic;
static int g_run_stage;
static int g_run_part;
static int g_run_part_timer;
static int g_run_shown;
extern int g_frame_whole;
extern int g_ends_n;
extern int g_ends_seen[];
extern int g_skip_read;
extern int g_end_can_skip;
extern int g_end_skip;
extern int g_end_timer;
extern int g_end_on;
extern BYTE g_down;
extern int g_fast_back;
extern int g_fast_palette;
extern BYTE g_held;
extern int g_no_wait;
extern int g_screen_h;
extern BYTE g_up;
void input_reset(int pad);
void input_take(BYTE *held, BYTE *down, BYTE *up);
extern int g_chara_size[][40];
extern int g_chara_x[][10];
extern int g_dress[][4];
extern int g_pal_hour[];
extern HGLOBAL g_cast_mems[];
static ADDR g_cast_pals[10];
static Pict g_cast[10];
static int g_cast_who[10];
static int g_cast_ids[10];
static Pict g_staff[100];
static int g_staff_on[100];
static DWORD g_staff_timers[100];
static Pict g_words[20];
static int g_words_state[20];
static DWORD g_words_timers[20];
extern ADDR g_script[];
extern HGLOBAL g_script_mem[];
extern int *g_script_from;
extern int *g_script_at;
extern int g_album_grid[][5];
extern int g_album_grid_x[];
extern int g_album_grid_y[];

void cast_clear(void);
void cast_free(void);
int cast_step(void);
void cast_run(void);
void staff_clear(void);
void staff_free(void);
void staff_pal(void);
void staff_run(int a1);
void staff_draw(void);
int staff_step(void);
void words_clear(void);
void words_free(void);
void words_load_all(int *p);
void words_pal(void);
void words_draw(void);
void words_next(int a1);
int words_step(void);
void run_clear(void);
void run_free(void);
void run_draw(void);
void run_start(void);
int run_step(void);

// FUNCTION 0x406E90
void end_clear(void)
{
    g_end_on = 0;
    g_end_skip = 0;
    cast_clear();
    staff_clear();
    words_clear();
    run_clear();
}

// FUNCTION 0x406EB0
void end_free(void)
{
    g_end_on = 0;
    g_end_skip = 0;
    cast_free();
    staff_free();
    words_free();
    run_free();
}

// FUNCTION 0x406ED0
void end_step(ADDR a1, int a2, int a3, int a4)
{
    if (g_end_on) {
        if (cast_step()) {
            ((int *)a1)[0] = -1;
            g_frame_whole = 1;
        }
        if (staff_step()) {
            ((int *)a1)[0] = -1;
            g_frame_whole = 1;
        }
        if (words_step()) {
            ((int *)a1)[0] = -1;
            g_frame_whole = 1;
        }
        if (run_step()) {
            ((int *)a1)[0] = -1;
            g_frame_whole = 1;
        }
    }
}

// FUNCTION 0x406F40
void end_draw(void)
{
    if (g_end_on) {
        run_draw();
        words_draw();
        cast_draw();
        return;
    }
}

// FUNCTION 0x406F60
void end_draw_over(void)
{
    if (g_end_on) {
        staff_draw();
        return;
    }
}

// FUNCTION 0x406F70
void end_wait(DWORD ms)
{
    DWORD now, t;

    if (g_end_skip == 0) {
        timer_start(&now);
        t = now - g_end_timer; if (t <= ms) wait_ms(ms - t, 0);
    }
}

// FUNCTION 0x406FB0
void end_run(int a1)
{
    int n, m, x;

    cursor_show(0);
    n = 0;
    if (g_ends_n) n = 1;
    g_skip_read = 0;
    g_ends_n++;
    g_ends_seen[a1] = 1;
    g_no_wait = 0;
    m = g_fast_back;
    g_fast_back = 0;
    x = g_fast_palette;
    g_fast_palette = 0;
    end_clear();
    g_end_can_skip = 0;
    g_end_skip = 0;
    g_end_on = 1;
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 0, 0);
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 1, 1);
    view_change(0, 41, 0, 1, 3);
    cd_play(g_hwnd, 24, 0, 0, 0, 1);
    timer_start(&g_end_timer);
    end_wait(5000);
    if (n) g_end_can_skip = 1;
    end_wait(10000);
    run_start();
    end_wait(25000);
    view_change(20, 0, 3, 1, 3);
    end_wait(27000);
    words_pal();
    cast_run();
    view_change(1400, 3, 0, 1, 0);
    end_wait(0x1c714);
    blow_start(2, 0);
    view_scroll(0, -960, 0);
    view_change(1400, 0, 41, 1, 0);
    view_scroll(0, 0, 16);
    end_wait(0x21728);
    view_change(8, 41, 0, 1, 3);
    end_wait(0x226c8);
    view_change(21, 0, 3, 1, 3);
    staff_pal();
    end_wait(0x22e98);
    view_change(16, 3, 41, 1, 3);
    staff_run(0);
    end_wait(0x493e0);
    pal_fade_start();
    pal_mask_all(1);
    pal_tint_next(255, 1, 1, 1, 0);
    fade_next(15);
    g_game.fade_wipe_kind = 12;
    g_game.fade_wipe_colour = 1;
    frame_show(-1, 0, 0, 0, 1, 0);
    cast_free();
    staff_free();
    words_free();
    run_free();
    cd_stop(g_hwnd, 1);
    view_change(19, 0, 41, 1, 3);
    snow_start(2, 0);
    wait_ms(1000, 0);
    wait_ms(-1, 1);
    fade_to_black(20);
    screen_show_clear(0);
    end_free();
    g_fast_back = m;
    g_fast_palette = x;
    g_end_on = 0;
    cursor_show(1);
}

// FUNCTION 0x4072A0
void cast_clear(void)
{
    g_cast_moves = 0;
    pict_clear_n(&g_cast[0], 10);
    memset(&g_cast_pals, 0, sizeof g_cast_pals);
    memset(&g_cast_mems, 0, 10 * sizeof(HGLOBAL));
    g_cast_last = -1;
    g_cast_now = -1;
}

// FUNCTION 0x4072F0
void cast_free(void)
{
    int i;

    g_cast_moves = 0;
    pict_free_n(g_cast, 10);
    g_game.chara = -1;
    for (i = 0; i < 10; i++) {
        if (g_cast_mems[i]) {
            GlobalUnlock(&g_cast_mems[i]);
            GlobalFree(&g_cast_mems[i]);
            g_cast_mems[i] = 0;
            g_cast_pals[i] = 0;
        }
    }
    g_cast_last = -1;
    g_cast_now = -1;
}

// FUNCTION 0x407370
void cast_load(int slot, int n)
{
    char s[32];

    if (g_end_skip == 0) {
        g_cast_ids[slot] = n;
        if (n != -1) {
            pict_load_n(&g_cast[slot], "wach.pak", "n2ch%04d.grp", n, 0);
            if (g_cast[slot].data) {
                g_cast[slot].y = g_screen_h - g_cast[slot].data[1];
                if (n / 100 < 40 && n % 100 < 40) g_cast[slot].x = g_chara_x[n / 100][g_chara_size[n / 100][n % 100]];
                else g_cast[slot].x = g_chara_x[0][g_chara_size[0][0]];
                g_cast[slot].mode = 1;
                g_game.chara = n;
                str_format(s, "n2ch%04d.grp", n);
                name_set_ext(s, "c16");
                pal_load_raw("wach.pak", s, &g_cast_mems[slot]);
                g_cast_pals[slot] = (ADDR)GlobalLock(g_cast_mems[slot]);
                pal_changed(0);
            }
        }
    }
}

// FUNCTION 0x4074C0
void cast_load_all(int *p)
{
    int i, n;

    if (g_end_skip == 0) {
        n = *p++;
        for (i = 0; i < n; i++) {
            cast_load(i, *p++);
            g_cast_who[i] = *p++;
        }
    }
}

// FUNCTION 0x407510
void cast_show(int slot, int ms)
{
    DWORD t;

    if (g_end_skip) return;
    if (g_cast_last != -1 && g_cast_ids[g_cast_last] / 100 == g_cast_ids[slot] / 100) {
        if (g_cast_last != slot) {
            g_cast_now = slot;
            g_cast[slot].on = 1;
            g_cast[g_cast_last].pattern = 1;
            g_cast[slot].pattern = 103;
            g_cast[g_cast_last].under = 0;
            g_cast[slot].under = 0;
            t = 0;
            while (1) {
                if (g_no_wait) break;
                if (g_end_skip) return;
                if (timer_wait(ms, t) == 0) {
                    g_cast[g_cast_last].pattern++;
                    g_cast[g_cast_now].pattern--;
                    if (g_cast[g_cast_last].pattern == 8) break;
                    timer_start(&t);
                }
                frame_show(-1, 0, 0, 0, 1, 0);
            }
            if (g_end_skip) return;
            pict_free(&g_cast[g_cast_last]);
            g_cast_last = g_cast_now;
            g_cast[g_cast_last].pattern = -1;
            g_cast[g_cast_last].under = -1;
            g_cast_now = -1;
            frame_show(-1, 0, 0, 0, 1, 0);
        }
    } else {
        if (g_cast_last != -1) {
            g_cast[g_cast_last].pattern = 0;
            g_cast[g_cast_last].under = 0;
            t = 0;
            while (1) {
                if (g_no_wait) break;
                if (g_end_skip) return;
                if (timer_wait(ms, t) == 0) {
                    g_cast[g_cast_last].pattern++;
                    if (g_cast[g_cast_last].pattern == 8) break;
                    timer_start(&t);
                }
                frame_show(-1, 0, 0, 0, 1, 0);
            }
            if (g_end_skip) return;
            pict_free(&g_cast[g_cast_last]);
            g_cast_last = -1;
            frame_show(-1, 0, 0, 0, 1, 0);
        }
        g_cast_last = slot;
        g_cast[slot].on = 1;
        if (g_cast_pals[slot]) {
            pal_set((BYTE *)g_cast_pals[slot]);
            pal_changed(0);
        }
        g_cast[g_cast_last].pattern = 8;
        g_cast[g_cast_last].under = 0;
        t = 0;
        while (1) {
            if (g_no_wait) break;
            if (g_end_skip) return;
            if (timer_wait(ms, t) == 0) {
                g_cast[g_cast_last].pattern--;
                if (g_cast[g_cast_last].pattern == 0) break;
                timer_start(&t);
            }
            frame_show(-1, 0, 0, 0, 1, 0);
        }
        if (g_end_skip) return;
        g_cast[g_cast_last].pattern = -1;
        g_cast[g_cast_last].under = -1;
        frame_show(-1, 0, 0, 0, 1, 0);
    }
}

// FUNCTION 0x407870
void cast_leave(int ms)
{
    DWORD t;

    if (g_end_skip) return;
    if (g_cast[g_cast_last].data) {
        g_cast[g_cast_last].pattern = 0;
        g_cast[g_cast_last].under = 0;
        t = 0;
        while (1) {
            if (g_no_wait) break;
            if (g_end_skip) return;
            if (timer_wait(ms, t) == 0) {
                g_cast[g_cast_last].pattern++;
                if (g_cast[g_cast_last].pattern == 8) break;
                timer_start(&t);
            }
            frame_show(-1, 0, 0, 0, 1, 0);
        }
        if (g_end_skip) return;
        pict_free(&g_cast[g_cast_last]);
        g_cast_last = -1;
        if (g_end_skip) return;
        frame_show(-1, 0, 0, 0, 1, 0);
    }
}

// FUNCTION 0x407980
void cast_draw(void)
{
    int x[10];
    int i, n;

    for (i = 0; i < 10; i++) {
        x[i] = g_cast[i].x;
        if (g_cast_who[i] && g_cast_moves) {
            switch (g_cast_moves) {
            case 2:
                g_cast[i].x += g_cast_by - g_cast_moved;
                break;
            case 1:
                n = g_cast_moved;
                g_cast[i].x += g_cast_by + n;
                break;
            }
        }
    }
    pict_show_n(g_cast, 10);
    for (i = 0; i < 10; i++) g_cast[i].x = x[i];
}

// FUNCTION 0x407A10
void cast_move(int a1, int a2)
{
    if (g_end_skip == 0) {
        g_cast_moves = a2;
        g_cast_by = a1;
        g_cast_moved = 0;
        timer_start(&g_cast_timer);
    }
}

// FUNCTION 0x407A50
int cast_step(void)
{
    DWORD now;

    if (g_end_skip == 0 && g_cast_moves) {
        timer_start(&now);
        if ((now - g_cast_timer) / 17 != g_cast_moved) {
            g_cast_moved = (now - g_cast_timer) / 17;
            return 1;
        }
    }
    return 0;
}

// FUNCTION 0x407AA0
void cast_shift(int a1, int a2)
{
    g_cast[a1].x += a2;
}

// FUNCTION 0x407AC0
void cast_wait(int a1)
{
    int n;

    n = 0;
    while (1) {
        if (g_end_skip || g_no_wait || g_cast_moved >= a1) break;
        input_take(&g_held, &g_down, &g_up);
        frame_show(0, 0, 0, 0, 0, 0);
        win_idle();
        if (g_end_on == 0 || g_end_can_skip == 0) continue;
        if ((g_up & 32) && n) {
            g_end_skip = 1;
            break;
        }
        n = 1;
        continue;
    }
}

// FUNCTION 0x407B50
void cast_two(int a1, int a2)
{
    if (g_end_skip == 0) {
        cast_move(260, 2);
        words_next(a1);
        cast_show(0, 120);
        cast_wait(180);
        cast_leave(120);
        cast_wait(260);
        words_next(a2);
        cast_show(1, 120);
        cast_wait(440);
        cast_leave(120);
        words_next(a1);
        words_next(a2);
    }
}

// FUNCTION 0x407BF0
void cast_one(int a1, int a2, int a3, int a4)
{
    if (g_end_skip == 0) {
        cast_shift(a1, a2);
        words_next(a3);
        words_next(a4);
        cast_show(a1, 100);
        wait_ms(2100, 0);
        cast_leave(100);
        words_next(a3);
        words_next(a4);
    }
}

// FUNCTION 0x407C70
void cast_run(void)
{
    words_load_all(&g_cast_words);
    view_change(0, 3, 3, 2, 3);
    cast_load_all(&g_cast_0);
    cast_two(0, 1);
    view_change(1, 3, 3, 2, 3);
    cast_load_all(&g_cast_1);
    cast_two(2, 3);
    view_change(2, 3, 3, 2, 3);
    cast_load_all(&g_cast_2);
    cast_two(4, 5);
    view_change(3, 3, 3, 2, 3);
    cast_load_all(&g_cast_3);
    cast_two(6, 7);
    view_change(4, 3, 3, 2, 3);
    cast_load_all(&g_cast_4);
    cast_two(8, 9);
    view_change(5, 3, 3, 2, 3);
    cast_load_all(&g_cast_5);
    cast_two(10, 11);
    cast_move(0, 0);
    view_change(6, 3, 3, 2, 3);
    cast_load_all(&g_cast_6);
    cast_one(0, 130, 12, 13);
    view_change(7, 3, 3, 2, 3);
    cast_one(1, -130, 14, 15);
    view_change(8, 3, 3, 2, 3);
    cast_one(2, 130, 16, 17);
    view_change(9, 3, 3, 2, 3);
    cast_one(3, 0, 18, 19);
    wait_ms(1000, 0);
}

// FUNCTION 0x407E40
void staff_clear(void)
{
    pict_clear_n(&g_staff[0], 100);
    memset(&g_staff_on, 0, 400);
}

// FUNCTION 0x407E60
void staff_free(void)
{
    pict_free_n(&g_staff[0], 100);
}

// FUNCTION 0x407E70
void staff_load(int a1, int a2, int a3, int a4)
{
    if (g_end_skip == 0 && a1 < 100) {
        pict_load_n(&g_staff[a1], "wastf.pak", "n2stf%03d.grp", a2, 0);
        g_staff[a1].x = a3;
        g_staff[a1].y = a4;
        g_staff_on[a1] = 0;
    }
}

// FUNCTION 0x407ED0
void staff_load_all(int *p)
{
    int i, n, a, b, c, d;

    n = *p++;
    for (i = 0; i < n; i++) {
        a = *p++; b = *p++; c = *p++; d = *p++;
        staff_load(a, b, c, d);
    }
}

// FUNCTION 0x407F10
void staff_pal(void)
{
    g_staff_busy = 0;
    g_staff_up = 0;
    pal_load("wastf.pak", "n2stf000.c16");
    pal_changed(0);
}

// FUNCTION 0x407F50
void staff_wait(int a1, int a2)
{
    int n;

    input_reset(0);
    n = 0;
    while (1) {
        if (g_end_skip) {
            staff_free();
            return;
        }
        if (g_staff[a1].y - g_staff_up < a2) return;
        if (g_end_on == 0 || g_end_can_skip == 0) {
L_407faf:
            input_take(&g_held, &g_down, &g_up);
            frame_show(0, 0, 0, 0, 0, 0);
            win_idle();
            continue;
        }
        if ((g_up & 32) && n) break;
        n = 1;
        goto L_407faf;
    }
    g_end_skip = 1;
}

// FUNCTION 0x408000
void staff_run(int a1)
{
    staff_load_all(g_staff_all[a1]);
    timer_start(&g_staff_timer);
    g_staff_busy = 1;
    g_staff_up = 0;
    staff_wait(8, 480);
    view_change(14, 41, 41, 1, 3);
    staff_wait(11, 480);
    view_change(12, 41, 41, 1, 3);
    staff_wait(18, 480);
    view_change(11, 41, 41, 1, 3);
    staff_wait(21, 480);
    view_change(10, 41, 41, 1, 3);
    staff_wait(31, 480);
    view_change(15, 41, 41, 1, 3);
    staff_wait(43, 480);
    view_change(13, 41, 41, 1, 3);
    staff_wait(53, 480);
    view_change(17, 41, 41, 1, 3);
    staff_wait(54, 480);
    view_change(18, 41, 41, 1, 3);
}

// FUNCTION 0x408140
void staff_draw(void)
{
    int y[100];
    int i;

    if (g_staff_busy == 0) return;
    for (i = 0; i < 100; i++) {
        if (i == 54) {
            y[i] = g_staff[i].y;
            g_staff[i].y -= g_staff_up;
            if (g_staff[i].y <= 220) g_staff[i].y = 220;
        } else {
            y[i] = g_staff[i].y;
            g_staff[i].y -= g_staff_up;
        }
    }
    pict_show_n(g_staff, 100);
    for (i = 0; i < 100; i++) g_staff[i].y = y[i];
}

// FUNCTION 0x4081E0
int staff_step(void)
{
    int i, ret, busy;
    DWORD now;
    int n;

    if (g_end_skip) return 0;
    ret = 0;
    if (g_staff_busy) {
        busy = 0;
        timer_start(&now);
        n = (now - g_staff_timer) / 33;
        if (n != g_staff_up) {
            ret = 1;
            g_staff_up = n;
        }
        for (i = 0; i < 100; i++) {
            switch (g_staff_on[i]) {
            case 0:
                if (g_staff[i].y - g_staff_up <= 440) g_staff_on[i] = 1;
                busy = 1;
                break;
            case 1:
                timer_start(&g_staff_timers[i]);
                g_staff[i].pattern = 8;
                g_staff[i].under = 0;
                g_staff[i].on = 1;
                g_staff_on[i] = 2;
                busy = 1;
                break;
            case 2:
                if (timer_wait(160, g_staff_timers[i]) == 0) {
                    timer_start(&g_staff_timers[i]);
                    g_staff[i].pattern--;
                    if (g_staff[i].pattern == 0) {
                        g_staff[i].pattern = -1;
                        g_staff[i].under = -1;
                        g_staff_on[i] = 3;
                    }
                    ret = 1;
                }
                busy = 1;
                break;
            case 3:
                if (g_staff[i].y - g_staff_up <= 40) g_staff_on[i] = 4;
                busy = 1;
                break;
            case 4:
                timer_start(&g_staff_timers[i]);
                g_staff[i].pattern = 0;
                g_staff[i].under = 0;
                g_staff_on[i] = 5;
                busy = 1;
                break;
            case 5:
                if (timer_wait(160, g_staff_timers[i]) == 0) {
                    timer_start(&g_staff_timers[i]);
                    g_staff[i].pattern++;
                    if (g_staff[i].pattern == 8) {
                        g_staff[i].pattern = -1;
                        g_staff[i].under = -1;
                        g_staff[i].on = 0;
                        g_staff_on[i] = 6;
                        pict_free(&g_staff[i]);
                    }
                    ret = 1;
                }
                busy = 1;
                break;
            }
        }
        if (busy == 0) g_staff_busy = 0;
    }
    return ret;
}

// FUNCTION 0x408400
void words_clear(void)
{
    pict_clear_n(&g_words[0], 20);
    memset(&g_words_state, 0, 80);
}

// FUNCTION 0x408420
void words_free(void)
{
    pict_free_n(&g_words[0], 20);
}

// FUNCTION 0x408430
void words_load(int a1, int a2, int a3, int a4)
{
    if (g_end_skip == 0 && a1 < 20) {
        pict_load_n(&g_words[a1], "wacat.pak", "n2cat%03d.grp", a2, 0);
        g_words[a1].mode = 1;
        g_words[a1].x = a3;
        g_words[a1].y = a4;
        g_words_state[a1] = 0;
    }
}

// FUNCTION 0x4084A0
void words_load_all(int *p)
{
    int i, n, a, b, c, d;

    n = *p++;
    for (i = 0; i < n; i++) {
        a = *p++; b = *p++; c = *p++; d = *p++;
        words_load(a, b, c, d);
    }
}

// FUNCTION 0x4084E0
void words_pal(void)
{
    pal_load("wacat.pak", "n2cat000.c16");
    pal_changed(0);
}

// FUNCTION 0x408500
void words_draw(void)
{
    pict_show_n(&g_words[0], 20);
}

// FUNCTION 0x408510
void words_next(int a1)
{
    if (g_end_skip || g_words[a1].data == 0) return;
    switch (g_words_state[a1]) {
    case 0:
        g_words_state[a1] = 1;
        return;
    case 1: case 2:
        pict_free(&g_words[a1]);
        return;
    case 3:
        g_words_state[a1] = 4;
        return;
    case 4: case 5:
        pict_free(&g_words[a1]);
        break;
    }
}

// FUNCTION 0x4085A0
int words_step(void)
{
    int i, ret;

    if (g_end_skip) return 0;
    ret = 0;
    for (i = 0; i < 20; i++) {
        switch (g_words_state[i]) {
        case 1:
            timer_start(&g_words_timers[i]);
            g_words[i].pattern = 8;
            g_words[i].under = 0;
            g_words[i].on = 1;
            g_words_state[i] = 2;
            break;
        case 2:
            if (timer_wait(60, g_words_timers[i]) == 0) {
                timer_start(&g_words_timers[i]);
                g_words[i].pattern--;
                if (g_words[i].pattern == 0) {
                    g_words[i].pattern = -1;
                    g_words[i].under = -1;
                    g_words_state[i] = 3;
                }
                ret = 1;
            }
            break;
        case 3:
            break;
        case 4:
            timer_start(&g_words_timers[i]);
            g_words[i].pattern = 0;
            g_words[i].under = 0;
            g_words_state[i] = 5;
            break;
        case 5:
            if (timer_wait(60, g_words_timers[i]) == 0) {
                timer_start(&g_words_timers[i]);
                g_words[i].pattern++;
                if (g_words[i].pattern == 8) {
                    g_words[i].pattern = -1;
                    g_words[i].under = -1;
                    g_words[i].on = 0;
                    g_words_state[i] = 0;
                    pict_free(&g_words[i]);
                }
                ret = 1;
            }
            break;
        }
    }
    return ret;
}

// FUNCTION 0x408700
void run_clear(void)
{
    pict_clear_n(&g_run[0], 5);
    data_clear(&g_run_data);
    g_run_shown = 0;
}

// FUNCTION 0x408730
void run_free(void)
{
    pict_free_n(&g_run[0], 5);
    data_free(&g_run_data);
    g_run_shown = 0;
}

// FUNCTION 0x408760
void run_load(void)
{
    if (g_end_skip == 0) {
        pict_load_n(&g_run[0], "waop.pak", "n2op%03d.grp", 21, 0);
        pict_load_n(&g_run[1], "waop.pak", "n2op%03d.grp", 22, 0);
        pict_load_n(&g_run[2], "waop.pak", "n2op%03d.grp", 23, 0);
        pict_load_n(&g_run[3], "waop.pak", "n2op%03d.grp", 24, 0);
        pict_load_n(&g_run[4], "waop.pak", "n2op%03d.grp", 25, 0);
        data_load_n(&g_run_data, "waop.pak", "n2opa%03d.gad", 0, 1);
        pal_changed(0);
    }
}

// FUNCTION 0x408820
void run_put(int a1)
{
    g_run[a1].on = 1;
    pict_show(&g_run[a1]);
    g_run[a1].on = 0;
    item_draw(&g_run_data, g_run_pic * 5 + a1, 240, 64, 0, -1, -1);
}

// FUNCTION 0x408880
void run_put_pale(int a1)
{
    g_run[a1].on = 1;
    g_run[a1].pattern = 4;
    g_run[a1].under = 0;
    pict_show(&g_run[a1]);
    item_draw(&g_run_data, g_run_pic * 5 + a1, 240, 64, 0, 4, 0);
    g_run[a1].on = 0;
    g_run[a1].pattern = -1;
    g_run[a1].under = -1;
}

// FUNCTION 0x408900
void run_draw(void)
{
    if (g_run_shown) {
        switch (g_run_part) {
        case 0:
            run_put(0);
            return;
        case 1:
            run_put(1);
            run_put_pale(0);
            return;
        case 3:
            run_put(2);
            run_put_pale(1);
            return;
        case 5:
            run_put(3);
            run_put_pale(2);
            return;
        case 7:
            run_put(4);
            run_put_pale(3);
            return;
        case 8:
            run_put(4);
            return;
        case 9:
            run_put(3);
            run_put_pale(4);
            return;
        case 6: case 10:
            run_put(3);
            return;
        case 11:
            run_put(2);
            run_put_pale(3);
            return;
        case 4: case 12:
            run_put(2);
            return;
        case 13:
            run_put(1);
            run_put_pale(2);
            return;
        case 2: case 14:
            run_put(1);
            return;
        case 15:
            run_put(0);
            run_put_pale(1);
            break;
        }
        return;
    }
}

// FUNCTION 0x408A50
void run_start(void)
{
    run_load();
    g_run_shown = 1;
    g_run_part = 0;
    g_run_pic = 0;
    g_run_stage = 0;
    pal_fade_start();
    pal_mask_all(1);
    pal_tint_next(255, 1, 1, 1, 0);
    fade_next(0);
    pal_fade_start();
    pal_mask_all(1);
    g_game.fade_wipe_kind = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
    timer_start(&g_run_part_timer);
    fade_next(20);
    end_wait(21000);
    g_run_stage = 1;
    pal_fade_start();
    pal_mask_all(1);
    pal_tint_next(255, 1, 1, 1, 0);
    fade_next(4);
    g_game.fade_wipe_kind = 12;
    run_free();
    frame_show(-1, 0, 0, 0, 1, 0);
}

// FUNCTION 0x408B50
int run_step(void)
{
    int ret;

    if (g_end_skip) {
        g_run_shown = 0;
        return 0;
    }
    if (g_run_shown == 0) return 0;
    ret = 0;
    if (timer_wait(g_run_ms[g_run_part], g_run_part_timer) == 0) {
        timer_start(&g_run_part_timer);
        ret = 1;
        g_run_part++;
        if (g_run_part == 16) g_run_part = 0;
    }
    switch (g_run_stage) {
    case 1:
        timer_start(&g_run_timer);
        g_run_stage = 2;
        break;
    case 2:
        if (timer_wait(80, g_run_timer) == 0) {
            timer_start(&g_run_timer);
            ret = 1;
            g_run_pic++;
            if (g_run_pic == 4) g_run_stage = 3;
        }
        break;
    }
    return ret;
}
