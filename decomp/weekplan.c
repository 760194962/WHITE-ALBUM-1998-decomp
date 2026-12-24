/* The week plan on the screen: its days, what is chosen, and the demonstration of it. */
#include "wa.h"
#include "font.h"
#include "line.h"
#include "game.h"
#include "effect.h"
#include "frame.h"

typedef struct {
    int list, pic;          /* its picture: file and number */
    int on;                 /* seen */
    int help;               /* line of help, 0: none */
    int pick;               /* can be pressed */
    int only;               /* only on that day of the week, -1: any, -2: any but Sunday */
    int type;               /* 0: from the file, 1: a loaded picture, 2: with another below */
    int col, row;
    int x, y;
    int what;               /* for a day: the place that was put there */
} Cell;

// SYMBOL 0x406C60 demo_keys
// SYMBOL 0x419D10 sys_menu
// SYMBOL 0x41FFF0 week_end
// SYMBOL 0x420030 week_load
// SYMBOL 0x420110 week_place
// SYMBOL 0x420260 week_make
// SYMBOL 0x4207C0 week_help
// SYMBOL 0x420820 week_can
// SYMBOL 0x420B40 week_open
// SYMBOL 0x420C50 week_close
// SYMBOL 0x420F50 week_group
// SYMBOL 0x421180 week_keys
// SYMBOL 0x4212B0 week_wait
// SYMBOL 0x423600 state_slide
// SYMBOL 0x442354 g_week_page_y
// SYMBOL 0x442450 g_week_demo_keys
// SYMBOL 0x457FC8 g_week_row
// SYMBOL 0x457FCC g_week_col
// SYMBOL 0x457FD0 g_grid
// SYMBOL 0x45804C g_week_mark_at
// SYMBOL 0x458050 g_week_at
// SYMBOL 0x458054 g_week_first
// SYMBOL 0x458100 g_week_order
// SYMBOL 0x4581A0 g_week_today_cell
// SYMBOL 0x45829C g_week_list_n
// SYMBOL 0x4582A0 g_week_list
// SYMBOL 0x458340 g_week_days_left
// SYMBOL 0x458344 g_week_mode
// SYMBOL 0x458348 g_week_list_first
// SYMBOL 0x4584C0 g_cells
// SYMBOL 0x467E0C g_right_button_on
// SYMBOL 0x4684F4 g_frame_whole
// SYMBOL 0x4684F8 g_scene_left

void demo_keys(ADDR, ADDR, ADDR, ADDR, ADDR, ADDR, ADDR);
int sys_menu(int);
void week_wait(ADDR, ADDR);
void state_slide(int, int);
extern int g_week_mark_at;
extern int g_week_first;
extern int g_right_button_on;
extern int g_frame_whole;
extern int g_scene_left;
extern int g_font_new;
void input_reset(int pad);
extern Cell g_cells[77];
extern int g_week_page_y[], g_week_list[], g_grid[2][7];
extern int g_week_col, g_week_row, g_week_at, g_week_today_cell, g_week_list_n, g_week_days_left, g_week_mode, g_week_list_first;
extern int g_week_order[];
extern int g_week_demo_keys[];
void week_end(void);
void week_load(void);
int week_place(int n);
void week_make(void);
void week_help(int a1, int a2);
int week_can(int a1);
void week_open(void);
void week_close(void);
void week_group(int n, int *from, int *at);
int week_keys(int dir, int on);


// FUNCTION 0x4217E0
void week_grid(void)
{
    int i;

    for (i = 0; i < 77; i++) {
        if (g_cells[i].on && g_cells[i].col > 0 && g_cells[i].row > 0) g_grid[g_cells[i].col - 1][g_cells[i].row - 1] = i;
    }
}

// FUNCTION 0x421820
void week_page(int mode)
{
    int i, j, n, day;

    g_week_mode = mode;
    for (i = 0; i < 7; i++) {
        g_grid[0][i] = -1;
        g_grid[1][i] = -1;
    }
    g_cells[19].on = 0;
    g_cells[20].on = 0;
    g_cells[21].on = 0;
    g_cells[22].on = 0;
    g_cells[23].on = 0;
    g_cells[24].on = 0;
    g_cells[25].on = 0;
    g_cells[29].on = 0;
    g_cells[33].on = 0;
    g_cells[26].on = 0;
    g_cells[27].on = 0;
    g_cells[2].on = 0;
    g_cells[3].on = 0;
    g_cells[4].on = 0;
    g_cells[36].on = 0;
    g_cells[34].on = 0;
    g_cells[35].on = 0;
    for (i = 0; i < g_week_list_n; i++) g_cells[g_week_list[i] + 37].on = 0;
    for (i = 34; i < 37; i++) g_cells[i].on = 0;
    switch (mode) {
    case 2:
        g_cells[3].on = 1;
        g_cells[22].on = 1;
        if (g_week_list_n < 7) {
            n = 6;
        } else {
            g_cells[21].on = 1;
            n = 5;
        }
        j = 0;
        for (i = g_week_list_first; i < g_week_list_n; i++) {
            g_cells[g_week_list[i] + 37].on = 1;
            g_cells[g_week_list[i] + 37].y = g_week_page_y[j];
            g_cells[g_week_list[i] + 37].row = j + 1;
            j++;
            if (j == n) break;
        }
        break;
    case 1:
        g_cells[4].on = 1;
        g_cells[22].on = 1;
        if (week_can(16) && g_game.people[4].on) {
            g_cells[36].on = 1;
            g_cells[34].on = 1;
            g_cells[35].on = 1;
        } else {
            g_cells[34].on = 1;
            g_cells[35].on = 1;
        }
        break;
    case 0:
        if (g_week_today_cell != -1) day = g_week_today_cell + g_game.day_from - 11;
        else day = -1;
        g_cells[19].on = 1;
        if (g_week_list_n) g_cells[20].on = 1;
        g_cells[23].on = 1;
        g_cells[24].on = 1;
        if (day != -1 && (day == 28 || day == 29)) g_cells[29].on = 1;
        else if (day != -1 && day >= 53 && day <= 67) g_cells[33].on = 1;
        else g_cells[25].on = 1;
        g_cells[26].on = 1;
        if (g_game.flag[900] && week_can(14)) g_cells[27].on = 1;
        g_cells[2].on = 1;
        break;
    }
    week_grid();
}

// FUNCTION 0x421A80
void week_run(void)
{
    int done, shown, from, at, i, n;

    if (g_game.date.today == 0) return;
    done = 0;
    g_week_first = (g_game.date.today - 1) % 7;
    g_game.day_from = g_game.date.today - g_week_first;
    g_week_days_left = 119 - g_game.day_from;
    if (g_week_days_left > 7) g_week_days_left = 7;
    week_load();
    week_make();
    pal_fade_start();
    pal_mask_all(0);
    pal_mask_range(36, 144, 1);
    pal_tint_next(150, 1, 1, 1, 1);
    fade_next(1);
    g_week_today_cell = -1;
    g_week_at = -1;
    g_week_mark_at = 0;
    g_week_col = 0;
    g_week_row = 0;
    shown = g_game.status_on;
    if (shown == 0) state_slide(1, 0);
    g_week_today_cell = 12;
    while (1) {
        if (week_can(g_week_today_cell) && g_cells[g_week_today_cell].on) break;
        g_week_today_cell++;
        if (g_week_today_cell == g_week_days_left + 12) {
            g_week_today_cell = 12;
            done = 2;
            break;
        }
    }
    week_page(0);
    week_open();
    while (1) {
        if (done) break;
        week_wait(&from, &at);
        if (g_scene_left || from == -1) break;
        switch (from) {
        case 12:
            g_week_today_cell = at + from;
            if (g_week_mode == 0) week_page(0);
            break;
        case 19:
            switch (at) {
            case 0:
                week_page(1);
                g_week_at = 34;
                g_week_col = 0;
                g_week_row = 0;
                break;
            case 1:
                g_week_list_first = 0;
                week_page(2);
                g_week_col = 0;
                g_week_row = 0;
                g_week_at = g_week_list[g_week_list_first] + 37;
                break;
            case 2:
                switch (g_week_mode) {
                case 2:
                    g_week_list_first += 5;
                    if (g_week_list_first >= g_week_list_n) g_week_list_first = 0;
                    week_page(2);
                    break;
                }
                break;
            case 3:
                switch (g_week_mode) {
                case 1:
                    week_page(0);
                    g_week_at = 23;
                    g_week_col = 0;
                    g_week_row = 6;
                    break;
                case 2:
                    week_page(0);
                    g_week_at = 23;
                    g_week_col = 0;
                    g_week_row = 6;
                    break;
                }
                break;
            case 4:
                done = 1;
                break;
            }
            break;
        case 24:
            g_cells[g_week_today_cell].what = at + from;
            while (1) {
                g_week_today_cell++;
                if (g_week_today_cell == g_week_days_left + 12) g_week_today_cell = 12;
                if (week_can(g_week_today_cell) && g_cells[g_week_today_cell].on) break;
            }
            week_page(0);
            break;
        case 34:
            g_cells[g_week_today_cell].what = at + from;
            while (1) {
                g_week_today_cell++;
                if (g_week_today_cell == g_week_days_left + 12) g_week_today_cell = 12;
                if (week_can(g_week_today_cell) && g_cells[g_week_today_cell].on) break;
            }
            break;
        case 37:
            g_cells[g_week_order[at] + 12].what = at + from;
            g_game.promise_state[at] = 1;
            while (1) {
                g_week_today_cell++;
                if (g_week_today_cell == g_week_days_left + 12) g_week_today_cell = 12;
                if (week_can(g_week_today_cell) && g_cells[g_week_today_cell].on) break;
            }
            break;
        }
    }
    if (done == 1) {
        for (i = 0; i < g_week_days_left; i++) g_game.plan[i + g_game.day_from + 1] = week_place(g_cells[i + 12].what);
    }
    week_close();
    week_end();
    if (shown == 0) state_slide(0, 0);
    if (g_scene_left == 0) {
        pal_fade_start();
        pal_mask_all(0);
        pal_mask_range(36, 144, 1);
        fade_next(1);
    }
}

// FUNCTION 0x421F00
void week_wait_demo(int *from, int *at, int *a, int *b, int *keys, int *c, int *down, int *stop, int *up)
{
    int now, over, old, was, i, done;
    int a1, b1, c1, down1, stop1, up1;

    now = g_week_at;
    over = g_week_at;
    was = -1;
    old = -1;
    input_reset(0);
    g_frame_whole = 1;
    while (1) {
        if (g_scene_left) break;
        a1 = *a;
        b1 = *b;
        c1 = *c;
        down1 = *down;
        stop1 = *stop;
        up1 = *up;
        demo_keys(&a1, &b1, keys, &c1, &down1, &stop1, &up1);
        *a = a1;
        *b = b1;
        *c = c1;
        *down = down1;
        *stop = stop1;
        *up = up1;
        if (*stop) {
            *from = 19;
            *at = 4;
            return;
        }
        if (*up & 32) {
            if (now != -1) {
                week_group(now, from, at);
                done = 0;
                switch (*from) {
                case 12:
                    if (week_can(now) == 0) {
                        sound_play(2, 0);
                    } else {
                        sound_play(0, 0);
                        done = 1;
                    }
                    break;
                case 19:
                    switch (*at) {
                    case 0:
                        sound_play(0, 0);
                        done = 1;
                        break;
                    case 1:
                        if (g_week_list_n == 0) {
                            sound_play(2, 0);
                            week_help(1, 5);
                        } else {
                            sound_play(0, 0);
                            done = 1;
                        }
                        break;
                    case 2:
                        sound_play(0, 0);
                        done = 1;
                        break;
                    case 3:
                        sound_play(0, 0);
                        done = 1;
                        break;
                    case 4:
                        for (i = 12; i < g_week_days_left + 12; i++) {
                            if (g_cells[i].what == -1) break;
                        }
                        if (i != g_week_days_left + 12) {
                            sound_play(2, 0);
                            week_help(1, 2);
                        } else {
                            sound_play(0, 0);
                            done = 1;
                        }
                        break;
                    }
                    break;
                case 24:
                    if (g_week_today_cell == -1) {
                        sound_play(2, 0);
                        week_help(1, 3);
                    } else {
                        sound_play(0, 0);
                        done = 1;
                    }
                    break;
                case 34:
                    sound_play(0, 0);
                    done = 1;
                    break;
                case 37:
                    sound_play(0, 0);
                    done = 1;
                    break;
                }
                if (done) break;
            }
        } else if (*up & 16) {
            if (g_week_mode) {
                *from = 19;
                *at = 3;
                sound_play(1, 0);
                break;
            }
            if (g_right_button_on) {
                sound_play(1, 0);
                if (sys_menu(0)) break;
            }
        } else if (*up & 1) {
            now = week_keys(0, 1);
            over = now;
            sound_play(3, 0);
        } else if (*up & 4) {
            now = week_keys(1, 1);
            over = now;
            sound_play(3, 0);
        } else if (*up & 8) {
            now = week_keys(2, 1);
            over = now;
            sound_play(3, 0);
        } else if (*up & 2) {
            now = week_keys(3, 1);
            over = now;
            sound_play(3, 0);
        } else if (*up & 64) {
            wait_bare();
        }
        if (now != old) {
            old = now;
            g_week_at = now;
            g_frame_whole = 1;
        }
        if (g_font_new == 1) {
            font_size(-1);
            frame_show(325, 19, 640, 362, 1, 0);
        }
        frame_show(325, 19, 640, 362, 0, 0);
        if (over != was) {
            was = over;
            if (over == -1) {
                switch (g_week_mode) {
                case 0:
                    if (g_week_today_cell == -1) week_help(1, 0);
                    else week_help(1, 1);
                    break;
                case 1:
                    if (g_week_today_cell == -1) week_help(1, 0);
                    else week_help(1, 6);
                    break;
                case 2:
                    week_help(1, 4);
                    break;
                }
            } else if (over >= 12 && over < g_week_days_left + 12) {
                if (g_week_today_cell == -1) {
                    week_help(1, 0);
                } else if (g_cells[over].what == -1) {
                    switch (g_week_mode) {
                    case 0: week_help(1, 1); break;
                    case 1: week_help(1, 6); break;
                    case 2: week_help(1, 4); break;
                    }
                } else {
                    week_help(1, g_cells[g_cells[over].what].help);
                }
            } else {
                week_help(1, g_cells[over].help);
            }
        }
    }
}

// FUNCTION 0x422390
void week_demo(int *keys)
{
    int done, from, at, a, b, c, down, stop, up, i;

    cd_play(g_hwnd, 11, 0, 0, 1, 1);
    g_game.date.today = 8;
    done = 0;
    g_week_first = 0;
    g_game.day_from = 8;
    g_week_days_left = 7;
    week_load();
    week_make();
    pal_fade_start();
    pal_mask_all(0);
    pal_mask_range(36, 144, 1);
    pal_tint_next(150, 1, 1, 1, 1);
    fade_next(1);
    week_page(0);
    g_week_today_cell = -1;
    g_week_at = -1;
    g_week_mark_at = 0;
    g_week_col = 0;
    g_week_row = 0;
    if (g_game.status_on == 0) state_slide(1, 0);
    week_open();
    a = 0;
    c = 0;
    b = 0;
    if (keys == 0) keys = g_week_demo_keys;
    g_week_today_cell = 12;
    while (1) {
        if (week_can(g_week_today_cell) && g_cells[g_week_today_cell].on) break;
        g_week_today_cell++;
        if (g_week_today_cell == g_week_days_left + 12) {
            g_week_today_cell = 12;
            done = 2;
            break;
        }
    }
    while (1) {
        if (done) break;
        week_wait_demo(&from, &at, &a, &b, keys, &c, &down, &stop, &up);
        if (g_scene_left || from == -1) break;
        switch (from) {
        case 12:
            g_week_today_cell = at + from;
            break;
        case 19:
            switch (at) {
            case 0:
                week_page(1);
                g_week_at = 34;
                g_week_col = 0;
                g_week_row = 0;
                break;
            case 1:
                g_week_list_first = 0;
                week_page(2);
                g_week_col = 0;
                g_week_row = 0;
                g_week_at = g_week_list[g_week_list_first] + 37;
                break;
            case 2:
                switch (g_week_mode) {
                case 2:
                    g_week_list_first += 5;
                    if (g_week_list_first >= g_week_list_n) g_week_list_first = 0;
                    week_page(2);
                    break;
                }
                break;
            case 3:
                switch (g_week_mode) {
                case 2:
                    week_page(0);
                    g_week_at = 20;
                    g_week_col = 0;
                    g_week_row = 4;
                    break;
                case 1:
                    week_page(0);
                    g_week_at = 19;
                    g_week_col = 0;
                    g_week_row = 3;
                    break;
                }
                break;
            case 4:
                done = 1;
                break;
            }
            break;
        case 24:
            if (at == 3) {
                g_week_today_cell = 14;
                g_cells[g_week_today_cell].what = at + from;
            } else {
                g_cells[g_week_today_cell].what = at + from;
                while (1) {
                    g_week_today_cell++;
                    if (g_week_today_cell == g_week_days_left + 12) g_week_today_cell = 12;
                    if (week_can(g_week_today_cell) && g_cells[g_week_today_cell].on) break;
                }
            }
            break;
        case 34:
            if (at == 2) {
                g_week_today_cell = 16;
                g_cells[g_week_today_cell].what = at + from;
            } else {
                g_cells[g_week_today_cell].what = at + from;
                while (1) {
                    g_week_today_cell++;
                    if (g_week_today_cell == g_week_days_left + 12) g_week_today_cell = 12;
                    if (week_can(g_week_today_cell) && g_cells[g_week_today_cell].on) break;
                }
            }
            break;
        case 37:
            g_cells[g_week_order[at] + 12].what = at + from;
            g_week_today_cell = g_week_order[at] + 12;
            break;
        }
    }
    if (done == 1) {
        for (i = 0; i < g_week_days_left; i++) g_game.plan[i + g_game.day_from + 1] = week_place(g_cells[i + 12].what);
    }
    week_end();
}
