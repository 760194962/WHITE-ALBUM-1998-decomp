/* The title menu: five lines, chosen with the mouse or the keys */
#include "wa.h"
#include "font.h"
#include "win.h"
#include "title.h"

// SYMBOL 0x459C08 g_title_data
// SYMBOL 0x459C18 g_title_items
// SYMBOL 0x459CA4 g_title_at
// SYMBOL 0x459CA8 g_title_a_pic
// SYMBOL 0x459CC4 g_title_a_shown
// SYMBOL 0x459CD8 g_title_b_lit
// SYMBOL 0x459D10 g_title_b_plain
// SYMBOL 0x459D4C g_title_b_shown
// SYMBOL 0x459D50 g_title_b_title_pic
// SYMBOL 0x459D70 g_title_b_line
// SYMBOL 0x467DA9 g_held
// SYMBOL 0x467DAA g_down
// SYMBOL 0x467DAB g_up
// SYMBOL 0x4682A0 g_pal_state
// SYMBOL 0x4684F4 g_frame_whole
// SYMBOL 0x4684FC g_font_new
// SYMBOL 0x468908 g_mouse_y
// SYMBOL 0x468910 g_mouse_x
// SYMBOL 0x46FEA8 g_part

typedef struct {        /* a line of the menu (0x1c bytes) */
    int on;
    int x0, y0, x1, y1;
    int pict, pict_on;  /* in the second file */
} TitleItem;

extern BYTE g_held, g_down, g_up;
extern int  g_pal_state, g_frame_whole, g_font_new, g_mouse_x, g_mouse_y;
extern int  g_part;     /* of the game: 6 the title */

Data      g_title_data[2];
TitleItem g_title_items[5];
int       g_title_at;       /* the line that is lit, -1: none */
Layer     g_title_a_pic[1];
int       g_title_a_shown;
Layer     g_title_b_lit[2], g_title_b_plain[2];
int       g_title_b_shown;
Layer     g_title_b_title_pic[1], g_title_b_line;

void sound_play(int a, int b);
void item_draw(Data *d, UINT n, int x, int y, int mode, int pattern, int under);

// FUNCTION 0x428800
void title_init(void)
{
    int i;

    data_clear_n(g_title_data, 2);
    for (i = 0; i < 5; i++) {
        g_title_items[i].on = 0;
        g_title_items[i].x0 = 178;
        g_title_items[i].y0 = 240 + 42 * i;
        g_title_items[i].x1 = 458;
        g_title_items[i].y1 = g_title_items[i].y0 + 38;
        g_title_items[i].pict = i << 1;
        g_title_items[i].pict_on = (i << 1) + 1;
    }
    title_a_init();
    title_b_init();
}

// FUNCTION 0x428870
void title_free(void)
{
    data_free_n(g_title_data, 2);
    title_a_free();
    title_b_free();
}

// FUNCTION 0x428890
void title_load(void)
{
    data_load_n(&g_title_data[0], "watit.pak", "n2tit%03d.gad", 0, 1);
    data_load_n(&g_title_data[1], "watit.pak", "n2tit%03d.gad", 1, 1);
    pal_refresh();
}

// FUNCTION 0x4288D0
void title_open(int unused)
{
    frame_show(-1, 0, 0, 0, 1, 0);
    fade_from_black(10);
}

// FUNCTION 0x4288F0
void title_none(void)
{
    int i;

    for (i = 0; i < 5; i++)
        g_title_items[i].on = 0;
}

/* The line under the mouse. 5: a hidden place, 21 x 19 points */
// FUNCTION 0x428910
int title_mouse(void)
{
    int i;

    title_none();
    for (i = 0; i < 5; i++) {
        if (g_mouse_x >= g_title_items[i].x0 && g_mouse_x <= g_title_items[i].x1 && g_mouse_y >= g_title_items[i].y0 && g_mouse_y <= g_title_items[i].y1) {
            g_title_at = i;
            g_title_items[i].on = 1;
            return i;
        }
    }
    if (g_mouse_x >= 310 && g_mouse_x <= 330 && g_mouse_y >= 76 && g_mouse_y <= 94) {
        g_title_at = -1;
        return 5;
    }
    g_title_at = -1;
    return -1;
}

/* One line up (0) or down (1) */
// FUNCTION 0x4289A0
int title_move(int down, int move)
{
    title_none();
    if (move) {
        if (g_title_at != -1) {
            switch (down) {
            case 1:
                g_title_at++;
                if (g_title_at > 4)
                    g_title_at = 0;
                break;
            case 0:
                g_title_at--;
                if (g_title_at < 0)
                    g_title_at = 4;
                break;
            }
        } else
            g_title_at = 0;
    }
    if (g_title_at != -1)
        g_title_items[g_title_at].on = 1;
    return g_title_at;
}

/* Waits for a choice: 0..5, or -1 for the right button if it may be used */
// FUNCTION 0x428A00
int title_choose(int cancel)
{
    int at, last, x, y;

    title_none();
    at = g_title_at;
    if (at != -1)
        g_title_items[at].on = 1;
    x = g_mouse_x;
    y = g_mouse_y;
    last = -1;
    input_reset(0);
    while (1) {
        input_take(&g_held, &g_down, &g_up);
        if (g_mouse_x != x || g_mouse_y != y) {
            x = g_mouse_x;
            y = g_mouse_y;
            at = title_mouse();
        }
        if (g_up & 0x20) {
            if (at != -1) {
                sound_play(0, 0);
                break;
            }
        } else if (g_up & 0x10) {
            if (cancel) {
                at = -1;
                break;
            }
        } else if (g_up & 1) {
            at = title_move(0, 1);
            sound_play(3, 0);
        } else if (g_up & 4) {
            at = title_move(1, 1);
            sound_play(3, 0);
        }
        if (at != last) {
            last = at;
            g_frame_whole = 1;
        }
        if (g_font_new == 1) {
            font_size(-1);
            frame_show(-1, 0, 0, 0, 1, 0);
        }
        frame_show(178, 240, 458, 450, 0, 0);
    }
    return at;
}

// FUNCTION 0x428B40
int title_run(int unused)
{
    int part, r;

    part = g_part;
    fade_to_black(10);
    screen_show_clear(0);
    g_pal_state = 0;
    title_init();
    title_load();
    g_part = 6;
    title_open(unused);
    r = title_choose(1);
    g_part = part;
    fade_to_black(10);
    screen_show_clear(0);
    title_free();
    return r;
}

// FUNCTION 0x428BC0
void title_draw(void)
{
    int i;

    item_draw(&g_title_data[0], 0, 0, 0, 0, 0, -1);
    for (i = 0; i < 5; i++) {
        if (!g_title_items[i].on)
            item_draw(&g_title_data[1], g_title_items[i].pict, g_title_items[i].x0, g_title_items[i].y0, 1, 0, -1);
        else
            item_draw(&g_title_data[1], g_title_items[i].pict_on, g_title_items[i].x0, g_title_items[i].y0, 1, 0, -1);
    }
    title_a_draw();
    title_b_draw();
}

/* Two groups of layers that nothing in the title turns on */
// FUNCTION 0x428C20
void title_a_init(void)
{
    layer_init_n(g_title_a_pic, 1);
    g_title_a_shown = 0;
}

// FUNCTION 0x428C40
void title_a_free(void)
{
    layer_free_n(g_title_a_pic, 1);
    g_title_a_shown = 0;
}

// FUNCTION 0x428C60
void title_a_draw(void)
{
    if (g_title_a_shown)
        layer_show_n(g_title_a_pic, 1);
}

// FUNCTION 0x428C80
void title_b_init(void)
{
    layer_init(&g_title_b_line);
    layer_init_n(g_title_b_title_pic, 1);
    layer_init_n(g_title_b_plain, 2);
    layer_init_n(g_title_b_lit, 2);
    g_title_b_shown = 0;
}

// FUNCTION 0x428CD0
void title_b_free(void)
{
    layer_free(&g_title_b_line);
    layer_free_n(g_title_b_title_pic, 1);
    layer_free_n(g_title_b_plain, 2);
    layer_free_n(g_title_b_lit, 2);
    g_title_b_shown = 0;
}

// FUNCTION 0x428D20
void title_b_draw(void)
{
    if (g_title_b_shown) {
        layer_show(&g_title_b_line);
        layer_show_n(g_title_b_title_pic, 1);
        layer_show_n(g_title_b_plain, 2);
        layer_show_n(g_title_b_lit, 2);
    }
}
