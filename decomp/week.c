/* The plan for the next seven days. 77 places to press in three columns; which are seen depends on the page:
 * 0 what to do, 1 the free ones, 2 the promises. */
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
// SYMBOL 0x420C50 week_close
// SYMBOL 0x4212B0 week_wait
// SYMBOL 0x423600 state_slide
// SYMBOL 0x440280 g_440280
// SYMBOL 0x441F28 g_441f28
// SYMBOL 0x442128 g_442128
// SYMBOL 0x442148 g_442148
// SYMBOL 0x442168 g_442168
// SYMBOL 0x4421A8 g_4421a8
// SYMBOL 0x4421C8 g_4421c8
// SYMBOL 0x4421E8 g_4421e8
// SYMBOL 0x442340 g_442340
// SYMBOL 0x442350 g_442350
// SYMBOL 0x442354 g_442354
// SYMBOL 0x442370 g_442370
// SYMBOL 0x442390 g_442390
// SYMBOL 0x4423B0 g_4423b0
// SYMBOL 0x442450 g_442450
// SYMBOL 0x4425B4 g_4425b4
// SYMBOL 0x44B4E0 g_44b4e0
// SYMBOL 0x44B500 g_44b500
// SYMBOL 0x44B8C0 g_day_wday
// SYMBOL 0x44BD48 g_44bd48
// SYMBOL 0x457AE8 g_457ae8
// SYMBOL 0x457FC8 g_457fc8
// SYMBOL 0x457FCC g_457fcc
// SYMBOL 0x457FD0 g_grid
// SYMBOL 0x458008 g_458008
// SYMBOL 0x458048 g_458048
// SYMBOL 0x45804C g_45804c
// SYMBOL 0x458050 g_458050
// SYMBOL 0x458054 g_458054
// SYMBOL 0x458058 g_458058
// SYMBOL 0x458074 g_458074
// SYMBOL 0x458078 g_458078
// SYMBOL 0x458080 g_cells_x
// SYMBOL 0x4580B0 g_4580b0
// SYMBOL 0x4580E0 g_4580e0
// SYMBOL 0x458100 g_458100
// SYMBOL 0x4581A0 g_4581a0
// SYMBOL 0x4581A8 g_4581a8
// SYMBOL 0x4581C8 g_4581c8
// SYMBOL 0x45829C g_45829c
// SYMBOL 0x4582A0 g_4582a0
// SYMBOL 0x458340 g_458340
// SYMBOL 0x458344 g_458344
// SYMBOL 0x458348 g_458348
// SYMBOL 0x458350 g_458350
// SYMBOL 0x4584C0 g_cells
// SYMBOL 0x459330 g_459330
// SYMBOL 0x467DE4 g_467de4
// SYMBOL 0x467E0C g_467e0c
// SYMBOL 0x4684F4 g_4684f4
// SYMBOL 0x4684F8 g_4684f8
// SYMBOL 0x4689A0 g_dither
// SYMBOL 0x474340 g_474340

void demo_keys(int, int, int, int, int, int, int);
int sys_menu(int);
void week_close(void);
void week_wait(int, int);
void state_slide(int, int);
extern int g_45804c;
extern int g_458054;
extern int g_458074;
extern int g_458078;
extern int g_4580b0[];
extern TextBox g_4581c8;
extern int g_459330;
extern int g_467de4;
extern int g_467e0c;
extern int g_4684f4;
extern int g_4684f8;
extern int g_dither;
extern Data g_474340[10];
extern int g_font_new;
extern int g_mouse_x;
extern int g_mouse_y;
extern int g_no_wait;
void input_reset(int pad);
extern Cell g_cells[77];
extern int g_442340[], g_442350[], g_cells_x[3][8], g_442354[], g_442370[], g_442390[], g_4582a0[], g_grid[2][7];
extern Data g_458008[8];
extern Pict g_458350[7];
extern Layer g_4581a8;
extern char *g_44bd48[];
extern int g_457fcc, g_457fc8, g_458050, g_458048, g_4581a0, g_45829c, g_458340, g_458344, g_458348;
extern int g_458058[7], g_4580e0[7], g_458100[], g_day_wday[], g_4423b0[];
extern char g_440280[], g_4425b4[];
extern int g_442450[];


// FUNCTION 0x41FF50
void week_clear(void)
{
    g_458074 = 0;
    layer_init(&g_4581a8);
    box_reset(&g_4581c8, 24, 0, 1, 2, 0, 0, 24, 4);
    data_clear_n(&g_458008[0], 8);
    pict_clear_n(&g_458350[0], 7);
}

// FUNCTION 0x41FFB0
void week_free(void)
{
    g_458074 = 0;
    layer_free(&g_4581a8);
    mes_free(1);
    data_free_n(&g_458008[0], 8);
    pict_free_n(&g_458350[0], 7);
}

// FUNCTION 0x41FFF0
void week_end(void)
{
    g_458074 = 0;
    layer_free(&g_4581a8);
    mes_free(1);
    data_free_n(&g_458008[0], 8);
    pict_free_n(&g_458350[0], 7);
}

// FUNCTION 0x420030
void week_load(void)
{
    int i, k;

    layer_alloc(600, 120, &g_4581a8);
    g_4581a8.on = 1;
    g_4581a8.x = 24;
    g_4581a8.y = 376;
    mes_load(1, 1);
    data_load_n(&g_458008[0], "wasys1.pak", "n2spn%03d.gad", 0, 1);
    for (i = 1; i < 8; i++) {
        data_load_n(&g_458008[i], "wasys1.pak", "n2spn%03d.gad", i, 0);
    }
    pak_open("waswp.pak");
    for (k = 0; k < g_458340; k++) {
        pict_load_n(&g_458350[k], "waswp.pak", "n2swp%03d.grp", k + g_game.day_from + 1, 0);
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
    g_cells[n].x = g_442340[col];
    g_cells[n].y = g_442350[row];
    g_cells[n].what = what;
}

// FUNCTION 0x420260
void week_make(void)
{
    int i, j, n, day;

    for (i = 0; i < 77; i++) week_cell(i, 0, 0, 0, 0, 0, -1, 0, 0, 0, -1);
    g_45829c = 0;
    for (i = 0; i < 7; i++) g_458058[i] = -1;
    g_458348 = 0;
    for (i = 0; i < 7; i++) g_4580e0[i] = 3;
    for (i = 0; i < g_458340; i++) {
        if (i < g_458054) {
            g_4580e0[i] = 0;
        } else {
            day = i + g_game.day_from + 1;
            g_4580e0[i] = 1;
            if (day == 28 || day == 29) g_4580e0[i] = 4;
            for (j = 0; j < 40; j++) {
                if (g_game.at_471ce8[j] == 1 && g_game.days[j] == day) {
                    if (j != 9) {
                        g_4582a0[g_45829c] = j;
                        g_458100[j] = i;
                        g_45829c++;
                        g_4580e0[i] = 2;
                    }
                    if (g_458058[i] == -1) g_458058[i] = j + 37;
                }
            }
            if (day == 53) {
                if (g_458058[i] == 46) g_4580e0[i] = 7;
                else if (g_game.flag[902]) g_4580e0[i] = 5;
            }
            if (day == 61) g_4580e0[i] = 6;
        }
    }
    week_cell(0, 2, 0, 1, 0, 0, -1, 0, 0, 0, -1);
    week_cell(1, 2, 1, 1, 0, 0, -1, 0, 1, 0, -1);
    week_cell(2, 2, 2, 1, 0, 0, -1, 0, 2, 0, -1);
    week_cell(3, 2, 3, 0, 0, 0, -1, 0, 2, 0, -1);
    week_cell(4, 2, 4, 0, 0, 0, -1, 0, 2, 0, -1);
    for (i = 0; i < g_458340; i++) week_cell(i + 5, 0, i, 1, i + 20, 0, -1, 1, 0, i + 1, -1);
    for (i = 0; i < g_458340; i++) {
        switch (g_4580e0[i]) {
        case 0: week_cell(i + 12, 3, 0, 1, 1, 1, -1, 2, 1, i + 1, 28); break;
        case 1: week_cell(i + 12, 3, 0, 1, 1, 1, -1, 2, 1, i + 1, -1); break;
        case 2: week_cell(i + 12, 3, 1, 1, 1, 1, -1, 2, 1, i + 1, g_458058[i]); break;
        case 4: week_cell(i + 12, 3, 0, 1, 1, 1, -1, 2, 1, i + 1, 29); break;
        case 5: week_cell(i + 12, 3, 1, 1, 1, 1, -1, 2, 1, i + 1, 30); break;
        case 6: week_cell(i + 12, 3, 0, 1, 1, 1, -1, 2, 1, i + 1, 31); break;
        case 7: week_cell(i + 12, 3, 1, 1, 1, 1, -1, 2, 1, i + 1, 32); break;
        }
    }
    week_cell(19, 4, 0, 1, 40, 1, -1, 0, 2, 4, -1);
    if (g_45829c) week_cell(20, 4, 1, 1, 41, 1, -1, 0, 2, 5, -1);
    week_cell(21, 4, 2, 0, 42, 1, -1, 0, 2, 6, -1);
    week_cell(22, 4, 3, 0, 43, 1, -1, 0, 2, 7, -1);
    week_cell(23, 4, 4, 1, 44, 1, -1, 0, 2, 7, -1);
    week_cell(24, 5, 0, 1, 50, 1, -1, 0, 2, 1, -1);
    week_cell(25, 5, 1, 1, 51, 1, -2, 0, 2, 2, -1);
    week_cell(26, 5, 2, 1, 52, 1, -1, 0, 2, 3, -1);
    if (g_45829c) week_cell(27, 5, 3, 1, 53, 1, 2, 0, 2, 6, -1);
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
        week_cell(i + 37, 7, g_4423b0[i], 0, i + 70, 1, n, 0, 2, 0, -1);
    }
}

// FUNCTION 0x4207C0
void week_help(int a1, int a2)
{
    if (a1 == -1 || a2 == -1) {
        layer_clear(&g_4581a8);
        return;
    }
    box_set(&g_4581c8, data_item_after(&g_474340[a1], a2), 0, 0, &g_4581a8, 0, 1);
    talk_text(&g_4581c8);
}

// FUNCTION 0x420820
int week_can(int a1)
{
    if (g_cells[a1].what == 28 || g_cells[a1].what == 30 || g_cells[a1].what == 31 || g_cells[a1].what == 32 || g_4580b0[a1] == 3) {
        return 0;
    }
    return 1;
}

// FUNCTION 0x420860
int week_today(int a1)
{
    return g_4581a0;
}

// FUNCTION 0x420870
void week_draw(void)
{
    int all, i, j, cur, now, x;
    Pict *p;

    if (g_458074 == 0 || g_467de4 == 0) return;
    all = 1;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 8; j++) {
            if (g_cells_x[i][j] != 0) {
                all = 0;
                break;
            }
        }
    }
    if (all && g_458078) {
        box_dither(16, 368, 624, 464, &g_dither);
        item_draw(&g_458008[0], 0, 13, 365, 1, 0, -1);
        layer_show(&g_4581a8);
    }
    cur = week_today(g_458050) - 12;
    for (j = 2; j >= 0; j--) {
        for (i = 0; i < 77; i++) {
            if (g_cells[i].col == j && g_cells[i].on) {
                x = g_cells_x[g_cells[i].col][g_cells[i].row];
                switch (g_cells[i].type) {
                case 2:
                    if (g_cells[i].what != -1) item_draw(&g_458008[g_cells[g_cells[i].what].list], g_cells[g_cells[i].what].pic, g_cells[i].x + x, g_cells[i].y, 1, 0, -1);
                    item_draw(&g_458008[g_cells[i].list], g_cells[i].pic, g_cells[i].x + x, g_cells[i].y, 1, 0, -1);
                    break;
                case 1:
                    p = &g_458350[g_cells[i].pic];
                    if (p->data) pict_draw((BYTE *)(p->data + 2), p->data[0], p->data[1], 0, 0, g_cells[i].x + x, g_cells[i].y, 1, 0, -1, -1, 0, 0);
                    break;
                case 0:
                    if (g_cells[i].only != cur && g_cells[i].only != -1 && (g_cells[i].only != -2 || cur == 6)) item_draw(&g_458008[g_cells[i].list], g_cells[i].pic, g_cells[i].x + x, g_cells[i].y, 1, 4, 2);
                    else item_draw(&g_458008[g_cells[i].list], g_cells[i].pic, g_cells[i].x + x, g_cells[i].y, 1, 0, -1);
                    break;
                }
            }
        }
    }
    now = week_today(g_458050);
    if (all && now != -1) {
        item_draw(&g_458008[1], g_442370[g_45804c], g_cells[now].x - 5, g_cells[now].y - 5, 1, 0, -1);
        g_458048 = now;
    }
    if (all && g_458050 != -1) item_draw(&g_458008[1], g_442390[g_45804c], g_cells[g_458050].x - 5, g_cells[g_458050].y - 5, 1, 0, -1);
}

// FUNCTION 0x420B40
void week_open(void)
{
    int i, j, x;
    DWORD old, now;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 8; j++) g_cells_x[i][j] = j * 40 - g_442340[i] + 740;
    }
    g_458074 = 1;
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
    g_458078 = 1;
    frame_show(-1, 0, 0, 0, 1, 0);
}

// FUNCTION 0x420DC0
int week_tick(void)
{
    if (g_458074 == 0 || g_467de4 == 0 || timer_wait(100, g_459330)) return 0;
    timer_start(&g_459330);
    g_45804c++;
    if (g_45804c == 8) g_45804c = 0;
    return 1;
}

// FUNCTION 0x420E20
void week_redraw(int x0, int y0, int x1, int y1, int part)
{
    int x, y, r, b;

    if (week_tick() == 0) return;
    if (part) {
        if (x0 == -1) return;
        x = g_cells[g_458048].x - 5;
        y = g_cells[g_458048].y - 5;
        r = x + 148;
        b = y + 44;
        if (x0 > x || x1 < r || y0 > y || y1 < b) frame_part(x, y, r, b);
        x = g_cells[g_458050].x - 5;
        y = g_cells[g_458050].y - 5;
        r = x + 148;
        b = y + 44;
        if (x0 > x || x1 < r || y0 > y || y1 < b) frame_part(x, y, r, b);
    } else {
        x = g_cells[g_458048].x - 5;
        y = g_cells[g_458048].y - 5;
        r = x + 148;
        b = y + 44;
        frame_part(x, y, r, b);
        x = g_cells[g_458050].x - 5;
        y = g_cells[g_458050].y - 5;
        r = x + 148;
        b = y + 44;
        frame_part(x, y, r, b);
    }
}

// FUNCTION 0x420F50
void week_group(int n, int *from, int *at)
{
    if (n >= 12 && n < g_458340 + 12) {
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
    answer_text(0, g_44bd48[what]);
    answer_text(1, g_440280);
    answer_text(2, g_4425b4);
    if (answer_run(1) == 0) {
        g_game.at_471ce8[what] = 2;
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
        if (g_458050 != -1) {
            g_457fcc = g_cells[g_458050].col - 1;
            g_457fc8 = g_cells[g_458050].row - 1;
            switch (dir) {
            case 0:
                do {
                    g_457fc8--;
                    if (g_457fc8 < 0) g_457fc8 = 6;
                } while (g_grid[g_457fcc][g_457fc8] == -1);
                break;
            case 1:
                do {
                    g_457fc8++;
                    if (g_457fc8 > 6) g_457fc8 = 0;
                } while (g_grid[g_457fcc][g_457fc8] == -1);
                break;
            case 2:
                do {
                    g_457fcc--;
                    if (g_457fcc < 0) g_457fcc = 1;
                } while (g_grid[g_457fcc][g_457fc8] == -1);
                break;
            case 3:
                do {
                    g_457fcc++;
                    if (g_457fcc > 1) g_457fcc = 0;
                } while (g_grid[g_457fcc][g_457fc8] == -1);
                break;
            }
        } else {
            g_457fcc = 1;
            g_457fc8 = 0;
        }
    }
    return g_grid[g_457fcc][g_457fc8];
}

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

    g_458344 = mode;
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
    for (i = 0; i < g_45829c; i++) g_cells[g_4582a0[i] + 37].on = 0;
    for (i = 34; i < 37; i++) g_cells[i].on = 0;
    switch (mode) {
    case 2:
        g_cells[3].on = 1;
        g_cells[22].on = 1;
        if (g_45829c < 7) {
            n = 6;
        } else {
            g_cells[21].on = 1;
            n = 5;
        }
        j = 0;
        for (i = g_458348; i < g_45829c; i++) {
            g_cells[g_4582a0[i] + 37].on = 1;
            g_cells[g_4582a0[i] + 37].y = g_442354[j];
            g_cells[g_4582a0[i] + 37].row = j + 1;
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
        if (g_4581a0 != -1) day = g_4581a0 + g_game.day_from - 11;
        else day = -1;
        g_cells[19].on = 1;
        if (g_45829c) g_cells[20].on = 1;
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
    g_458054 = (g_game.date.today - 1) % 7;
    g_game.day_from = g_game.date.today - g_458054;
    g_458340 = 119 - g_game.day_from;
    if (g_458340 > 7) g_458340 = 7;
    week_load();
    week_make();
    pal_fade_start();
    pal_mask_all(0);
    pal_mask_range(36, 144, 1);
    pal_tint_next(150, 1, 1, 1, 1);
    fade_next(1);
    g_4581a0 = -1;
    g_458050 = -1;
    g_45804c = 0;
    g_457fcc = 0;
    g_457fc8 = 0;
    shown = g_game.at_471444;
    if (shown == 0) state_slide(1, 0);
    g_4581a0 = 12;
    while (1) {
        if (week_can(g_4581a0) && g_cells[g_4581a0].on) break;
        g_4581a0++;
        if (g_4581a0 == g_458340 + 12) {
            g_4581a0 = 12;
            done = 2;
            break;
        }
    }
    week_page(0);
    week_open();
    while (1) {
        if (done) break;
        week_wait(&from, &at);
        if (g_4684f8 || from == -1) break;
        switch (from) {
        case 12:
            g_4581a0 = at + from;
            if (g_458344 == 0) week_page(0);
            break;
        case 19:
            switch (at) {
            case 0:
                week_page(1);
                g_458050 = 34;
                g_457fcc = 0;
                g_457fc8 = 0;
                break;
            case 1:
                g_458348 = 0;
                week_page(2);
                g_457fcc = 0;
                g_457fc8 = 0;
                g_458050 = g_4582a0[g_458348] + 37;
                break;
            case 2:
                switch (g_458344) {
                case 2:
                    g_458348 += 5;
                    if (g_458348 >= g_45829c) g_458348 = 0;
                    week_page(2);
                    break;
                }
                break;
            case 3:
                switch (g_458344) {
                case 1:
                    week_page(0);
                    g_458050 = 23;
                    g_457fcc = 0;
                    g_457fc8 = 6;
                    break;
                case 2:
                    week_page(0);
                    g_458050 = 23;
                    g_457fcc = 0;
                    g_457fc8 = 6;
                    break;
                }
                break;
            case 4:
                done = 1;
                break;
            }
            break;
        case 24:
            g_cells[g_4581a0].what = at + from;
            while (1) {
                g_4581a0++;
                if (g_4581a0 == g_458340 + 12) g_4581a0 = 12;
                if (week_can(g_4581a0) && g_cells[g_4581a0].on) break;
            }
            week_page(0);
            break;
        case 34:
            g_cells[g_4581a0].what = at + from;
            while (1) {
                g_4581a0++;
                if (g_4581a0 == g_458340 + 12) g_4581a0 = 12;
                if (week_can(g_4581a0) && g_cells[g_4581a0].on) break;
            }
            break;
        case 37:
            g_cells[g_458100[at] + 12].what = at + from;
            g_game.at_471ce8[at] = 1;
            while (1) {
                g_4581a0++;
                if (g_4581a0 == g_458340 + 12) g_4581a0 = 12;
                if (week_can(g_4581a0) && g_cells[g_4581a0].on) break;
            }
            break;
        }
    }
    if (done == 1) {
        for (i = 0; i < g_458340; i++) g_game.plan[i + g_game.day_from + 1] = week_place(g_cells[i + 12].what);
    }
    week_close();
    week_end();
    if (shown == 0) state_slide(0, 0);
    if (g_4684f8 == 0) {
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

    now = g_458050;
    over = g_458050;
    was = -1;
    old = -1;
    input_reset(0);
    g_4684f4 = 1;
    while (1) {
        if (g_4684f8) break;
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
                        if (g_45829c == 0) {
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
                        for (i = 12; i < g_458340 + 12; i++) {
                            if (g_cells[i].what == -1) break;
                        }
                        if (i != g_458340 + 12) {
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
                    if (g_4581a0 == -1) {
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
            if (g_458344) {
                *from = 19;
                *at = 3;
                sound_play(1, 0);
                break;
            }
            if (g_467e0c) {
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
            g_458050 = now;
            g_4684f4 = 1;
        }
        if (g_font_new == 1) {
            font_size(-1);
            frame_show(325, 19, 640, 362, 1, 0);
        }
        frame_show(325, 19, 640, 362, 0, 0);
        if (over != was) {
            was = over;
            if (over == -1) {
                switch (g_458344) {
                case 0:
                    if (g_4581a0 == -1) week_help(1, 0);
                    else week_help(1, 1);
                    break;
                case 1:
                    if (g_4581a0 == -1) week_help(1, 0);
                    else week_help(1, 6);
                    break;
                case 2:
                    week_help(1, 4);
                    break;
                }
            } else if (over >= 12 && over < g_458340 + 12) {
                if (g_4581a0 == -1) {
                    week_help(1, 0);
                } else if (g_cells[over].what == -1) {
                    switch (g_458344) {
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
    g_458054 = 0;
    g_game.day_from = 8;
    g_458340 = 7;
    week_load();
    week_make();
    pal_fade_start();
    pal_mask_all(0);
    pal_mask_range(36, 144, 1);
    pal_tint_next(150, 1, 1, 1, 1);
    fade_next(1);
    week_page(0);
    g_4581a0 = -1;
    g_458050 = -1;
    g_45804c = 0;
    g_457fcc = 0;
    g_457fc8 = 0;
    if (g_game.at_471444 == 0) state_slide(1, 0);
    week_open();
    a = 0;
    c = 0;
    b = 0;
    if (keys == 0) keys = g_442450;
    g_4581a0 = 12;
    while (1) {
        if (week_can(g_4581a0) && g_cells[g_4581a0].on) break;
        g_4581a0++;
        if (g_4581a0 == g_458340 + 12) {
            g_4581a0 = 12;
            done = 2;
            break;
        }
    }
    while (1) {
        if (done) break;
        week_wait_demo(&from, &at, &a, &b, keys, &c, &down, &stop, &up);
        if (g_4684f8 || from == -1) break;
        switch (from) {
        case 12:
            g_4581a0 = at + from;
            break;
        case 19:
            switch (at) {
            case 0:
                week_page(1);
                g_458050 = 34;
                g_457fcc = 0;
                g_457fc8 = 0;
                break;
            case 1:
                g_458348 = 0;
                week_page(2);
                g_457fcc = 0;
                g_457fc8 = 0;
                g_458050 = g_4582a0[g_458348] + 37;
                break;
            case 2:
                switch (g_458344) {
                case 2:
                    g_458348 += 5;
                    if (g_458348 >= g_45829c) g_458348 = 0;
                    week_page(2);
                    break;
                }
                break;
            case 3:
                switch (g_458344) {
                case 2:
                    week_page(0);
                    g_458050 = 20;
                    g_457fcc = 0;
                    g_457fc8 = 4;
                    break;
                case 1:
                    week_page(0);
                    g_458050 = 19;
                    g_457fcc = 0;
                    g_457fc8 = 3;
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
                g_4581a0 = 14;
                g_cells[g_4581a0].what = at + from;
            } else {
                g_cells[g_4581a0].what = at + from;
                while (1) {
                    g_4581a0++;
                    if (g_4581a0 == g_458340 + 12) g_4581a0 = 12;
                    if (week_can(g_4581a0) && g_cells[g_4581a0].on) break;
                }
            }
            break;
        case 34:
            if (at == 2) {
                g_4581a0 = 16;
                g_cells[g_4581a0].what = at + from;
            } else {
                g_cells[g_4581a0].what = at + from;
                while (1) {
                    g_4581a0++;
                    if (g_4581a0 == g_458340 + 12) g_4581a0 = 12;
                    if (week_can(g_4581a0) && g_cells[g_4581a0].on) break;
                }
            }
            break;
        case 37:
            g_cells[g_458100[at] + 12].what = at + from;
            g_4581a0 = g_458100[at] + 12;
            break;
        }
    }
    if (done == 1) {
        for (i = 0; i < g_458340; i++) g_game.plan[i + g_game.day_from + 1] = week_place(g_cells[i + 12].what);
    }
    week_end();
}
