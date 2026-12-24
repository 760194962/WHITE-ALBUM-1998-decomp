/* The plan for the next seven days. 77 places to press in three columns; which are seen depends on the page:
 * 0 what to do, 1 the free ones, 2 the promises. */
#include "wa.h"
#include "font.h"
#include "line.h"
#include "game.h"
#include "effect.h"
#include "frame.h"

#ifdef WA_PORT
#define g_cells_x g_week_slide       /* two names for one place */
#endif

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

// SYMBOL 0x440280 g_ask_change
// SYMBOL 0x442340 g_week_cols_x
// SYMBOL 0x442350 g_week_rows_y
// SYMBOL 0x442370 g_week_mark
// SYMBOL 0x442390 g_week_mark_all
// SYMBOL 0x4423B0 g_week_kinds
// SYMBOL 0x4425B4 g_ask_stop
// SYMBOL 0x44B8C0 g_day_wday
// SYMBOL 0x44BD48 g_week_notes
// SYMBOL 0x457FC8 g_week_row
// SYMBOL 0x457FCC g_week_col
// SYMBOL 0x457FD0 g_grid
// SYMBOL 0x458008 g_week_data
// SYMBOL 0x458048 g_week_drawn
// SYMBOL 0x45804C g_week_mark_at
// SYMBOL 0x458050 g_week_at
// SYMBOL 0x458054 g_week_first
// SYMBOL 0x458058 g_week_promise
// SYMBOL 0x458074 g_week_shown
// SYMBOL 0x458078 g_week_opened
// SYMBOL 0x458080 g_cells_x
// SYMBOL 0x458080 g_week_slide
// SYMBOL 0x4580B0 g_week_shut
// SYMBOL 0x4580E0 g_week_day_kinds
// SYMBOL 0x458100 g_week_order
// SYMBOL 0x4581A0 g_week_today_cell
// SYMBOL 0x4581A8 g_week_help_layer
// SYMBOL 0x4581C8 g_week_help_box
// SYMBOL 0x45829C g_week_list_n
// SYMBOL 0x4582A0 g_week_list
// SYMBOL 0x458340 g_week_days_left
// SYMBOL 0x458348 g_week_list_first
// SYMBOL 0x458350 g_week_people
// SYMBOL 0x4584C0 g_cells
// SYMBOL 0x459330 g_week_timer
// SYMBOL 0x467DE4 g_panels_on
// SYMBOL 0x4689A0 g_dither
// SYMBOL 0x474340 g_mes

static int g_week_slide[3][8];
extern int g_week_mark_at;
extern int g_week_first;
static int g_week_shown;
static int g_week_opened;
#ifndef WA_PORT
static int g_week_shut[12];
#else       /* asked for 12 to 18 only: the first 12 places belong to g_cells_x */
#define g_week_shut (g_week_day_kinds - 12)
#endif
static TextBox g_week_help_box;
static int g_week_timer;
extern int g_panels_on;
extern int g_dither;
extern Data g_mes[10];
extern int g_mouse_x;
extern int g_mouse_y;
extern int g_no_wait;
extern Cell g_cells[77];
extern int g_week_cols_x[], g_week_rows_y[], g_cells_x[3][8], g_week_mark[], g_week_mark_all[], g_week_list[], g_grid[2][7];
static Data g_week_data[8];
static Pict g_week_people[7];
static Layer g_week_help_layer;
extern char *g_week_notes[];
extern int g_week_col, g_week_row, g_week_at, g_week_drawn, g_week_today_cell, g_week_list_n, g_week_days_left, g_week_list_first;
extern int g_week_promise[7], g_week_day_kinds[7], g_week_order[], g_day_wday[], g_week_kinds[];
extern char g_ask_change[], g_ask_stop[];
// SYMBOL 0x421820 week_page
// SYMBOL 0x432ED0 input_take
// SYMBOL 0x432FF0 input_reset
// SYMBOL 0x458344 g_week_mode
// SYMBOL 0x467DA9 g_held
// SYMBOL 0x467DAA g_down
// SYMBOL 0x467DAB g_up
// SYMBOL 0x467E0C g_right_button_on
// SYMBOL 0x4684F4 g_frame_whole
// SYMBOL 0x4684F8 g_scene_left
// SYMBOL 0x4684FC g_font_new
// SYMBOL 0x468908 g_mouse_y
// SYMBOL 0x468910 g_mouse_x
void input_reset(int pad);
void week_page(int mode);
void input_take(BYTE *held, BYTE *down, BYTE *up);
extern int g_mouse_x, g_mouse_y;
extern BYTE g_held, g_down, g_up;
void input_take(BYTE *held, BYTE *down, BYTE *up);
// SYMBOL 0x419D10 sys_menu
extern int g_frame_whole, g_week_mode, g_scene_left, g_right_button_on, g_font_new;
int sys_menu(int in_scene);


// FUNCTION 0x41FF50
void week_clear(void)
{
    g_week_shown = 0;
    layer_init(&g_week_help_layer);
    box_reset(&g_week_help_box, 24, 0, 1, 2, 0, 0, 24, 4);
    data_clear_n(&g_week_data[0], 8);
    pict_clear_n(&g_week_people[0], 7);
}

// FUNCTION 0x41FFB0
void week_free(void)
{
    g_week_shown = 0;
    layer_free(&g_week_help_layer);
    mes_free(1);
    data_free_n(&g_week_data[0], 8);
    pict_free_n(&g_week_people[0], 7);
}

// FUNCTION 0x41FFF0
void week_end(void)
{
    g_week_shown = 0;
    layer_free(&g_week_help_layer);
    mes_free(1);
    data_free_n(&g_week_data[0], 8);
    pict_free_n(&g_week_people[0], 7);
}

// FUNCTION 0x420030
void week_load(void)
{
    int i, k;

    layer_alloc(600, 120, &g_week_help_layer);
    g_week_help_layer.on = 1;
    g_week_help_layer.x = 24;
    g_week_help_layer.y = 376;
    mes_load(1, 1);
    data_load_n(&g_week_data[0], "wasys1.pak", "n2spn%03d.gad", 0, 1);
    for (i = 1; i < 8; i++) {
        data_load_n(&g_week_data[i], "wasys1.pak", "n2spn%03d.gad", i, 0);
    }
    pak_open("waswp.pak");
    for (k = 0; k < g_week_days_left; k++) {
        pict_load_n(&g_week_people[k], "waswp.pak", "n2swp%03d.grp", k + g_game.day_from + 1, 0);
    }
    pak_close();
    pal_changed(0);
}

// FUNCTION 0x420110
int week_place(int n)
{
    int m;

    switch (n) {
    case 30: case 31: case 32: return 1;
    case 26: return 2;
    case 24: return 3;
    case 25: return 4;
    case 29: return 4;
    case 36: return 5;
    case 35: return 6;
    case 34: return 7;
    case 27: return 8;
    case -1: return 0;
    case 28: return 0;
    }
    m = n - 37;
    if (m >= 0 && m < 40) return m + 9;
    return 0;
}

// FUNCTION 0x4201D0
int week_cell(int n, int list, int pic, int on, int help, int pick, int only, int type, int col, int row, int what)
{
    g_cells[n].list = list;
    g_cells[n].pic = pic;
    g_cells[n].on = on;
    g_cells[n].help = help;
    g_cells[n].pick = pick;
    g_cells[n].only = only;
    g_cells[n].type = type;
    g_cells[n].col = col;
    g_cells[n].row = row;
    g_cells[n].x = g_week_cols_x[col];
    g_cells[n].y = g_week_rows_y[row];
    g_cells[n].what = what;
}

// FUNCTION 0x420260
void week_make(void)
{
    int i, j, n, day;

    for (i = 0; i < 77; i++) week_cell(i, 0, 0, 0, 0, 0, -1, 0, 0, 0, -1);
    g_week_list_n = 0;
    for (i = 0; i < 7; i++) g_week_promise[i] = -1;
    g_week_list_first = 0;
    for (i = 0; i < 7; i++) g_week_day_kinds[i] = 3;
    for (i = 0; i < g_week_days_left; i++) {
        if (i < g_week_first) {
            g_week_day_kinds[i] = 0;
        } else {
            day = i + g_game.day_from + 1;
            g_week_day_kinds[i] = 1;
            if (day == 28 || day == 29) g_week_day_kinds[i] = 4;
            for (j = 0; j < 40; j++) {
                if (g_game.promise_state[j] == 1 && g_game.days[j] == day) {
                    if (j != 9) {
                        g_week_list[g_week_list_n] = j;
                        g_week_order[j] = i;
                        g_week_list_n++;
                        g_week_day_kinds[i] = 2;
                    }
                    if (g_week_promise[i] == -1) g_week_promise[i] = j + 37;
                }
            }
            if (day == 53) {
                if (g_week_promise[i] == 46) g_week_day_kinds[i] = 7;
                else if (g_game.flag[902]) g_week_day_kinds[i] = 5;
            }
            if (day == 61) g_week_day_kinds[i] = 6;
        }
    }
    week_cell(0, 2, 0, 1, 0, 0, -1, 0, 0, 0, -1);
    week_cell(1, 2, 1, 1, 0, 0, -1, 0, 1, 0, -1);
    week_cell(2, 2, 2, 1, 0, 0, -1, 0, 2, 0, -1);
    week_cell(3, 2, 3, 0, 0, 0, -1, 0, 2, 0, -1);
    week_cell(4, 2, 4, 0, 0, 0, -1, 0, 2, 0, -1);
    for (i = 0; i < g_week_days_left; i++) week_cell(i + 5, 0, i, 1, i + 20, 0, -1, 1, 0, i + 1, -1);
    for (i = 0; i < g_week_days_left; i++) {
        switch (g_week_day_kinds[i]) {
        case 0: week_cell(i + 12, 3, 0, 1, 1, 1, -1, 2, 1, i + 1, 28); break;
        case 1: week_cell(i + 12, 3, 0, 1, 1, 1, -1, 2, 1, i + 1, -1); break;
        case 2: week_cell(i + 12, 3, 1, 1, 1, 1, -1, 2, 1, i + 1, g_week_promise[i]); break;
        case 4: week_cell(i + 12, 3, 0, 1, 1, 1, -1, 2, 1, i + 1, 29); break;
        case 5: week_cell(i + 12, 3, 1, 1, 1, 1, -1, 2, 1, i + 1, 30); break;
        case 6: week_cell(i + 12, 3, 0, 1, 1, 1, -1, 2, 1, i + 1, 31); break;
        case 7: week_cell(i + 12, 3, 1, 1, 1, 1, -1, 2, 1, i + 1, 32); break;
        }
    }
    week_cell(19, 4, 0, 1, 40, 1, -1, 0, 2, 4, -1);
    if (g_week_list_n) week_cell(20, 4, 1, 1, 41, 1, -1, 0, 2, 5, -1);
    week_cell(21, 4, 2, 0, 42, 1, -1, 0, 2, 6, -1);
    week_cell(22, 4, 3, 0, 43, 1, -1, 0, 2, 7, -1);
    week_cell(23, 4, 4, 1, 44, 1, -1, 0, 2, 7, -1);
    week_cell(24, 5, 0, 1, 50, 1, -1, 0, 2, 1, -1);
    week_cell(25, 5, 1, 1, 51, 1, -2, 0, 2, 2, -1);
    week_cell(26, 5, 2, 1, 52, 1, -1, 0, 2, 3, -1);
    if (g_week_list_n) week_cell(27, 5, 3, 1, 53, 1, 2, 0, 2, 6, -1);
    else week_cell(27, 5, 3, 1, 53, 1, 2, 0, 2, 5, -1);
    week_cell(28, 5, 4, 0, 54, 0, -1, 0, 0, 0, -1);
    week_cell(29, 5, 5, 0, 55, 1, -1, 0, 2, 2, -1);
    week_cell(30, 5, 6, 0, 56, 0, -1, 0, 0, 0, -1);
    week_cell(31, 5, 7, 0, 57, 0, -1, 0, 0, 0, -1);
    week_cell(32, 5, 8, 0, 58, 0, -1, 0, 0, 0, -1);
    week_cell(33, 5, 9, 0, 59, 1, -1, 0, 2, 2, -1);
    week_cell(34, 6, 0, 0, 60, 1, -1, 0, 2, 1, -1);
    week_cell(35, 6, 1, 0, 61, 1, -1, 0, 2, 2, -1);
    week_cell(36, 6, 2, 0, 62, 1, 4, 0, 2, 3, -1);
    for (i = 0; i < 40; i++) {
        n = g_day_wday[g_game.days[i]] - 1;
        if (n == -1) n = 6;
        week_cell(i + 37, 7, g_week_kinds[i], 0, i + 70, 1, n, 0, 2, 0, -1);
    }
}

// FUNCTION 0x4207C0
void week_help(int a1, int a2)
{
    if (a1 == -1 || a2 == -1) {
        layer_clear(&g_week_help_layer);
        return;
    }
    box_set(&g_week_help_box, data_item_after(&g_mes[a1], a2), 0, 0, &g_week_help_layer, 0, 1);
    talk_text(&g_week_help_box);
}

// FUNCTION 0x420820
int week_can(int a1)
{
    if (g_cells[a1].what == 28 || g_cells[a1].what == 30 || g_cells[a1].what == 31 || g_cells[a1].what == 32 || g_week_shut[a1] == 3) {
        return 0;
    }
    return 1;
}

// FUNCTION 0x420860
int week_today(int a1)
{
    return g_week_today_cell;
}

// FUNCTION 0x420870
void week_draw(void)
{
    int all, i, j, cur, now, x;
    Pict *p;

    if (g_week_shown == 0 || g_panels_on == 0) return;
    all = 1;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 8; j++) {
            if (g_cells_x[i][j] != 0) {
                all = 0;
                break;
            }
        }
    }
    if (all && g_week_opened) {
        box_dither(16, 368, 624, 464, &g_dither);
        item_draw(&g_week_data[0], 0, 13, 365, 1, 0, -1);
        layer_show(&g_week_help_layer);
    }
    cur = week_today(g_week_at) - 12;
    for (j = 2; j >= 0; j--) {
        for (i = 0; i < 77; i++) {
            if (g_cells[i].col == j && g_cells[i].on) {
                x = g_cells_x[g_cells[i].col][g_cells[i].row];
                switch (g_cells[i].type) {
                case 2:
                    if (g_cells[i].what != -1) item_draw(&g_week_data[g_cells[g_cells[i].what].list], g_cells[g_cells[i].what].pic, g_cells[i].x + x, g_cells[i].y, 1, 0, -1);
                    item_draw(&g_week_data[g_cells[i].list], g_cells[i].pic, g_cells[i].x + x, g_cells[i].y, 1, 0, -1);
                    break;
                case 1:
                    p = &g_week_people[g_cells[i].pic];
                    if (p->data) pict_draw((BYTE *)(p->data + 2), p->data[0], p->data[1], 0, 0, g_cells[i].x + x, g_cells[i].y, 1, 0, -1, -1, 0, 0);
                    break;
                case 0:
                    if (g_cells[i].only != cur && g_cells[i].only != -1 && (g_cells[i].only != -2 || cur == 6)) item_draw(&g_week_data[g_cells[i].list], g_cells[i].pic, g_cells[i].x + x, g_cells[i].y, 1, 4, 2);
                    else item_draw(&g_week_data[g_cells[i].list], g_cells[i].pic, g_cells[i].x + x, g_cells[i].y, 1, 0, -1);
                    break;
                }
            }
        }
    }
    now = week_today(g_week_at);
    if (all && now != -1) {
        item_draw(&g_week_data[1], g_week_mark[g_week_mark_at], g_cells[now].x - 5, g_cells[now].y - 5, 1, 0, -1);
        g_week_drawn = now;
    }
    if (all && g_week_at != -1) item_draw(&g_week_data[1], g_week_mark_all[g_week_mark_at], g_cells[g_week_at].x - 5, g_cells[g_week_at].y - 5, 1, 0, -1);
}

// FUNCTION 0x420B40
void week_open(void)
{
    int i, j, x;
    DWORD old, now;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 8; j++) g_cells_x[i][j] = j * 40 - g_week_cols_x[i] + 740;
    }
    g_week_shown = 1;
    timer_start(&old);
    while (1) {
        if (g_no_wait) break;
        timer_start(&now);
        if ((int)now < (int)old) now = old;
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 8; j++) {
                g_cells_x[i][j] += old - now;
                if (g_cells_x[i][j] < 0) g_cells_x[i][j] = 0;
            }
        }
        if (g_cells_x[0][7] == 0) break;
        frame_show(100, 0, 639, 420, 1, 0);
        win_idle();
        old = now;
    }
    memset(g_cells_x, 0, 96);
    g_week_opened = 1;
    frame_show(-1, 0, 0, 0, 1, 0);
}

// FUNCTION 0x420C50
void week_close(void)
{
    int i, j;
    DWORD old, now;
    int to[3][8];
    int x, d;

    g_week_opened = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 8; j++) {
            g_week_slide[i][j] = 0;
            to[i][j] = 740 - g_week_cols_x[i];
        }
    }
    timer_start(&old);
    while (1) {
        if (g_no_wait) break;
        timer_start(&now);
        if ((int)now < (int)old) now = old;
        g_week_slide[0][0] += now - old;
        for (j = 0; j < 8; j++) {
            g_week_slide[0][j] = g_week_slide[0][0] - j * 40;
            if (g_week_slide[0][j] > 0) {
                x = g_week_cols_x[0];
                if (x + g_week_slide[0][j] > g_week_cols_x[1]) {
                    g_week_slide[1][j] = g_week_cols_x[0] - g_week_cols_x[1] + g_week_slide[0][j];
                }
                if (g_week_cols_x[0] + g_week_slide[0][j] > g_week_cols_x[2]) {
                    d = g_week_cols_x[0] - g_week_cols_x[2];
                    g_week_slide[2][j] = g_week_slide[0][j] + d;
                }
            } else {
                g_week_slide[0][j] = 0;
            }
        }
        if (g_week_slide[0][7] > to[0][7]) break;
        frame_show(100, 0, 639, 420, 1, 0);
        win_idle();
        old = now;
    }
    g_week_shown = 0;
    memset(g_week_slide, 0, 96);
    frame_show(-1, 0, 0, 0, 1, 0);
}

// FUNCTION 0x420DC0
int week_tick(void)
{
    if (g_week_shown == 0 || g_panels_on == 0 || timer_wait(100, g_week_timer)) return 0;
    timer_start(&g_week_timer);
    g_week_mark_at++;
    if (g_week_mark_at == 8) g_week_mark_at = 0;
    return 1;
}

// FUNCTION 0x420E20
void week_redraw(int x0, int y0, int x1, int y1, int part)
{
    int x, y, r, b;

    if (week_tick() == 0) return;
    if (part) {
        if (x0 == -1) return;
        x = g_cells[g_week_drawn].x - 5;
        y = g_cells[g_week_drawn].y - 5;
        r = x + 148;
        b = y + 44;
        if (x0 > x || x1 < r || y0 > y || y1 < b) frame_part(x, y, r, b);
        x = g_cells[g_week_at].x - 5;
        y = g_cells[g_week_at].y - 5;
        r = x + 148;
        b = y + 44;
        if (x0 > x || x1 < r || y0 > y || y1 < b) frame_part(x, y, r, b);
    } else {
        x = g_cells[g_week_drawn].x - 5;
        y = g_cells[g_week_drawn].y - 5;
        r = x + 148;
        b = y + 44;
        frame_part(x, y, r, b);
        x = g_cells[g_week_at].x - 5;
        y = g_cells[g_week_at].y - 5;
        r = x + 148;
        b = y + 44;
        frame_part(x, y, r, b);
    }
}

// FUNCTION 0x420F50
void week_group(int n, int *from, int *at)
{
    if (n >= 12 && n < g_week_days_left + 12) {
        *from = 12;
        *at = n - 12;
    } else if (n >= 19 && n < 24) {
        *from = 19;
        *at = n - 19;
    } else if (n >= 24 && n < 34) {
        *from = 24;
        *at = n - 24;
    } else if (n >= 34 && n < 37) {
        *from = 34;
        *at = n - 34;
    } else if (n >= 37 && n < 77) {
        *from = 37;
        *at = n - 37;
    } else {
        *from = -1;
        *at = -1;
    }
}

// FUNCTION 0x421010
int week_ask(int n)
{
    int now, what;

    now = week_today(n);
    what = g_cells[now].what;
    if (now == -1 || what < 37 || what >= 77 || n == what) return -1;
    sound_play(6, 0);
    what -= 37;
    week_help(-1, -1);
    answer_text(0, g_week_notes[what]);
    answer_text(1, g_ask_change);
    answer_text(2, g_ask_stop);
    if (answer_run(1) == 0) {
        g_game.promise_state[what] = 2;
        return 1;
    }
    return 0;
}

// FUNCTION 0x4210C0
int week_mouse(void)
{
    int i, x, y;

    x = g_mouse_x;
    y = g_mouse_y;
    for (i = 0; i < 77; i++) {
        if (g_cells[i].pick && g_cells[i].on && x >= g_cells[i].x - 4 && x <= g_cells[i].x + 142 && y >= g_cells[i].y - 4 && y <= g_cells[i].y + 38) return i;
    }
    return -1;
}

// FUNCTION 0x421120
int week_mouse_help(void)
{
    int i, x, y;

    x = g_mouse_x;
    y = g_mouse_y;
    for (i = 0; i < 77; i++) {
        if (g_cells[i].help && g_cells[i].on && x >= g_cells[i].x - 4 && x <= g_cells[i].x + 142 && y >= g_cells[i].y - 4 && y <= g_cells[i].y + 38) return i;
    }
    return -1;
}

// FUNCTION 0x421180
int week_keys(int dir, int on)
{
    if (on) {
        if (g_week_at != -1) {
            g_week_col = g_cells[g_week_at].col - 1;
            g_week_row = g_cells[g_week_at].row - 1;
            switch (dir) {
            case 0:
                do {
                    g_week_row--;
                    if (g_week_row < 0) g_week_row = 6;
                } while (g_grid[g_week_col][g_week_row] == -1);
                break;
            case 1:
                do {
                    g_week_row++;
                    if (g_week_row > 6) g_week_row = 0;
                } while (g_grid[g_week_col][g_week_row] == -1);
                break;
            case 2:
                do {
                    g_week_col--;
                    if (g_week_col < 0) g_week_col = 1;
                } while (g_grid[g_week_col][g_week_row] == -1);
                break;
            case 3:
                do {
                    g_week_col++;
                    if (g_week_col > 1) g_week_col = 0;
                } while (g_grid[g_week_col][g_week_row] == -1);
                break;
            }
        } else {
            g_week_col = 1;
            g_week_row = 0;
        }
    }
    return g_grid[g_week_col][g_week_row];
}

// FUNCTION 0x4212B0
void week_wait(int *from, int *at)
{
    int now, over, old, was, x, y, cur, i, done, r;

    now = g_week_at;
    over = g_week_at;
    was = -2;
    old = -2;
    x = g_mouse_x;
    y = g_mouse_y;
    input_reset(0);
    g_frame_whole = 1;
    week_page(g_week_mode);
    if (g_week_at != -1) {
        g_week_col = g_cells[g_week_at].col - 1;
        g_week_row = g_cells[g_week_at].row - 1;
        now = week_keys(0, 0);
        over = now;
    } else {
        g_week_col = 1;
        g_week_row = 0;
    }
    while (1) {
        if (g_scene_left) {
            break;
        }
        input_take(&g_held, &g_down, &g_up);
        if (g_mouse_x != x || g_mouse_y != y) {
            x = g_mouse_x;
            y = g_mouse_y;
            now = week_mouse();
            over = week_mouse_help();
        }
        if (g_up & 32) {
            cur = week_today(g_week_at) - 12;
            if (now != -1 && (g_cells[now].only == cur || g_cells[now].only == -1 || g_cells[now].only == -2 && cur != 6)) {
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
                            if (g_cells[i].what == -1) {
                                break;
                            }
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
                    } else if (*at == 9) {
                        sound_play(2, 0);
                    } else {
                        r = week_ask(g_week_at);
                        switch (r) {
                        case -1:
                            sound_play(0, 0);
                            done = 1;
                            break;
                        case 1:
                            done = 1;
                            break;
                        }
                    }
                    break;
                case 34:
                case 37:
                    r = week_ask(g_week_at);
                    switch (r) {
                    case -1:
                        sound_play(0, 0);
                        done = 1;
                        break;
                    case 1:
                        done = 1;
                        break;
                    }
                    break;
                }
                if (done) {
                    break;
                }
            } else {
                sound_play(6, 0);
                week_help(1, 7);
            }
        } else if (g_up & 16) {
            if (g_week_mode) {
                *from = 19;
                *at = 3;
                sound_play(1, 0);
                break;
            }
            if (g_right_button_on) {
                sound_play(1, 0);
                if (sys_menu(0)) {
                    break;
                }
            }
        } else if (g_up & 1) {
            now = week_keys(0, 1);
            over = now;
            sound_play(3, 0);
        } else if (g_up & 4) {
            now = week_keys(1, 1);
            over = now;
            sound_play(3, 0);
        } else if (g_up & 8) {
            now = week_keys(2, 1);
            over = now;
            sound_play(3, 0);
        } else if (g_up & 2) {
            now = week_keys(3, 1);
            over = now;
            sound_play(3, 0);
        } else if (g_up & 64) {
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
                    if (g_week_today_cell == -1) {
                        week_help(1, 0);
                    } else {
                        week_help(1, 1);
                    }
                    break;
                case 1:
                    if (g_week_today_cell == -1) {
                        week_help(1, 0);
                    } else {
                        week_help(1, 6);
                    }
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
                    case 0:
                        week_help(1, 1);
                        break;
                    case 1:
                        week_help(1, 6);
                        break;
                    case 2:
                        week_help(1, 4);
                        break;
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
