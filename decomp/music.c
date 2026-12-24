/* The room with the music: three lines on what is chosen and on what plays, and the 25 places to press. */
#include "wa.h"
#include "font.h"
#include "line.h"
#include "game.h"
#include "effect.h"
#include "frame.h"

// SYMBOL 0x4416C8 g_tunes_titles
// SYMBOL 0x4416D8 g_tunes_titles_y
// SYMBOL 0x4416E8 g_tunes_labels
// SYMBOL 0x4416F8 g_tunes_lyrics
// SYMBOL 0x441770 g_tunes_music
// SYMBOL 0x4417F0 g_tunes_names
// SYMBOL 0x441870 g_tunes_words
// SYMBOL 0x4418F0 g_tunes_x
// SYMBOL 0x441970 g_tunes_y
// SYMBOL 0x4419F0 g_tunes_grid
// SYMBOL 0x441A68 g_tunes_grid_x
// SYMBOL 0x441AE8 g_tunes_grid_y
// SYMBOL 0x453EB0 g_453eb0
// SYMBOL 0x453EB8 g_453eb8
// SYMBOL 0x453EF0 g_453ef0
// SYMBOL 0x453EF4 g_453ef4
// SYMBOL 0x453EF8 g_453ef8
// SYMBOL 0x453F00 g_453f00
// SYMBOL 0x4541A0 g_4541a0
// SYMBOL 0x4541A4 g_4541a4
// SYMBOL 0x4541A8 g_4541a8
// SYMBOL 0x4541AC g_4541ac
// SYMBOL 0x4541B0 g_4541b0
// SYMBOL 0x454450 g_454450
// SYMBOL 0x454458 g_454458
// SYMBOL 0x454718 g_454718
// SYMBOL 0x4549D4 g_4549d4
// SYMBOL 0x4549D8 g_4549d8
// SYMBOL 0x454A30 g_454a30
// SYMBOL 0x454A88 g_454a88
// SYMBOL 0x454D28 g_454d28

extern int g_tunes_titles[];
extern int g_tunes_titles_y[];
extern int g_tunes_labels[];
extern int g_tunes_lyrics[];
extern int g_tunes_music[];
extern int g_tunes_names[];
extern int g_tunes_words[];
extern int g_tunes_x[];
extern int g_tunes_y[];
extern int g_tunes_grid_x[];
extern int g_tunes_grid_y[];
static int g_453eb0;
static Pict g_453eb8;
static int g_453ef0;
static int g_453ef4;
static int g_453ef8;
static Layer g_453f00[24];
static int g_4541a0;
static int g_4541a4;
static int g_4541a8;
static int g_4541ac;
static Layer g_4541b0[24];
static int g_454450;
static Layer g_454458[25];
static Layer g_454718[25];
static int g_4549d4;
static Layer g_4549d8[3];
static Layer g_454a30[3];
static Layer g_454a88[24];
static int g_454d28;
extern BYTE g_down;
extern BYTE g_held;
extern int g_mouse_x;
extern int g_mouse_y;
extern int g_part;
extern BYTE g_up;
void input_take(BYTE *held, BYTE *down, BYTE *up);
extern int g_tunes_grid[3][10];

void tunes_clear(void);
void tunes_free(void);
void tunes_draw(void);
void tunes_run(void);


// FUNCTION 0x41A650
void room_clear(void)
{
    tunes_clear();
    pict_clear(&g_453eb8);
    g_453eb0 = 0;
}

// FUNCTION 0x41A670
void room_free(void)
{
    tunes_free();
    pict_free(&g_453eb8);
    g_453eb0 = 0;
}

// FUNCTION 0x41A690
void room_load(void)
{
    pict_load_n(&g_453eb8, "wasys2.pak", "n2s2g%03d.grp", 0, 1);
    g_453eb8.on = 1;
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 0, 0);
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 1, 0);
    pal_changed(1);
}

// FUNCTION 0x41A6F0
void room_draw(void)
{
    if (g_453eb0) {
        if (g_453eb8.on) {
            pict_show(&g_453eb8);
        } else {
            box_fill(0, 0, 639, 479, 2);
        }
        tunes_draw();
        return;
    }
}

// FUNCTION 0x41A730
void music_room(void)
{
    int n;

    fade_from_black(0);
    n = g_part;
    g_part = 9;
    room_clear();
    room_load();
    pal_fade_start();
    pal_mask_all(1);
    pal_tint_next(255, 1, 1, 1, 1);
    fade_next(0);
    g_453eb0 = 1;
    frame_show(-1, 0, 0, 0, 1, 0);
    pal_fade_start();
    pal_mask_all(1);
    fade_next(1);
    tunes_run();
    g_453eb0 = 0;
    g_part = n;
    room_free();
}

// FUNCTION 0x41A7E0
void tunes_clear(void)
{
    layer_init_n(&g_4549d8[0], 3);
    layer_init_n(&g_454a30[0], 3);
    layer_init_n(&g_453f00[0], 24);
    layer_init_n(&g_454a88[0], 24);
    layer_init_n(&g_4541b0[0], 24);
    layer_init_n(&g_454718[0], 25);
    layer_init_n(&g_454458[0], 25);
    g_4541ac = 0;
}

// FUNCTION 0x41A860
void tunes_free(void)
{
    layer_free_n(&g_4549d8[0], 3);
    layer_free_n(&g_454a30[0], 3);
    layer_free_n(&g_453f00[0], 24);
    layer_free_n(&g_454a88[0], 24);
    layer_free_n(&g_4541b0[0], 24);
    layer_free_n(&g_454718[0], 25);
    layer_free_n(&g_454458[0], 25);
    g_4541ac = 0;
}

// FUNCTION 0x41A8E0
void tunes_make(void)
{
    int w;
    int i, k, j, l;

    for (i = 0; i < 3; i++) {
        w = (str_size(g_tunes_titles[i]) >> 1) * 24;
        layer_alloc(w, 24, &g_4549d8[i]);
        g_4549d8[i].on = 1;
        g_4549d8[i].x = ((640 - w) >> 1);
        g_4549d8[i].y = g_tunes_titles_y[i];
        text_draw(g_tunes_titles[i], 0, 0, 1, 2, 24, &g_4549d8[i], 1);
    }
    g_4549d8[1].x = 120;
    g_4549d8[2].x = 120;
    for (k = 0; k < 3; k++) {
        w = (str_size(g_tunes_labels[k]) >> 1) * 24;
        layer_alloc(w, 24, &g_454a30[k]);
        text_draw(g_tunes_labels[k], 0, 0, 1, 2, 24, &g_454a30[k], 1);
    }
    for (j = 0; j < 24; j++) {
        w = (str_size(g_tunes_lyrics[j]) >> 1) * 24;
        layer_alloc(w, 24, &g_453f00[j]);
        text_draw(g_tunes_lyrics[j], 0, 0, 1, 2, 24, &g_453f00[j], 1);
        w = (str_size(g_tunes_music[j]) >> 1) * 24;
        layer_alloc(w, 24, &g_454a88[j]);
        text_draw(g_tunes_music[j], 0, 0, 1, 2, 24, &g_454a88[j], 1);
        w = (str_size(g_tunes_names[j]) >> 1) * 24;
        layer_alloc(w, 24, &g_4541b0[j]);
        text_draw(g_tunes_names[j], 0, 0, 1, 2, 24, &g_4541b0[j], 1);
    }
    for (l = 0; l < 25; l++) {
        w = (str_size(g_tunes_words[l]) >> 1) * 24;
        layer_alloc(w, 24, &g_454718[l]);
        layer_alloc(w, 24, &g_454458[l]);
        g_454718[l].on = 1;
        g_454458[l].x = g_tunes_x[l];
        g_454718[l].x = g_454458[l].x;
        g_454458[l].y = g_tunes_y[l];
        g_454718[l].y = g_454458[l].y;
        text_draw(g_tunes_words[l], 0, 0, 1, 2, 24, &g_454718[l], 1);
        text_draw(g_tunes_words[l], 0, 0, 3, 2, 24, &g_454458[l], 1);
    }
}

// FUNCTION 0x41AB60
void tune_text(Layer *l, int x, int y)
{
    WORD *p;
    int w, h;

    p = l->data;
    if (p) {
        w = *p++;
        h = *p++;
        pict_draw(p, w, h, 0, 0, x, y, 1, 0, -1, -1, 0, 0);
    }
}

// FUNCTION 0x41ABB0
void tunes_draw(void)
{
    int i;

    if (g_4541ac) {
        layer_show_n(&g_4549d8[0], 3);
        tune_text(&g_454a30[0], 144, 110);
        tune_text(&g_454a30[1], 144, 140);
        tune_text(&g_454a30[2], 144, 170);
        tune_text(&g_453f00[g_453ef8 + 1], 216, 110);
        tune_text(&g_454a88[g_453ef8 + 1], 216, 140);
        tune_text(&g_4541b0[g_453ef8 + 1], 216, 170);
        tune_text(&g_454a30[0], 144, 240);
        tune_text(&g_454a30[1], 144, 270);
        tune_text(&g_454a30[2], 144, 300);
        tune_text(&g_453f00[g_454450 + 1], 216, 240);
        tune_text(&g_454a88[g_454450 + 1], 216, 270);
        tune_text(&g_4541b0[g_454450 + 1], 216, 300);
        for (i = 0; i < 25; i++) {
            if (i == g_4549d4) {
                box_draw(g_454718[i].x - 2, g_454718[i].y - 2, g_454718[i].x + g_454718[i].w + 2, g_454718[i].h + g_454718[i].y + 2, 3);
            } else {
                box_draw(g_454718[i].x - 2, g_454718[i].y - 2, g_454718[i].x + g_454718[i].w + 2, g_454718[i].h + g_454718[i].y + 2, 1);
            }
        }
        layer_show_n(&g_454718[0], 25);
        layer_show_n(&g_454458[0], 25);
    }
}

// FUNCTION 0x41ADA0
void tunes_redraw(void)
{
    if (g_454d28 != -1) {
        frame_show(g_454718[g_454d28].x - 2, g_454718[g_454d28].y - 2, g_454718[g_454d28].w + g_454718[g_454d28].x + 2, g_454718[g_454d28].h + g_454718[g_454d28].y + 2, 1, 0);
    }
    if (g_4541a0 != -1) {
        frame_show(g_454718[g_4541a0].x - 2, g_454718[g_4541a0].y - 2, g_454718[g_4541a0].w + g_454718[g_4541a0].x + 2, g_454718[g_4541a0].h + g_454718[g_4541a0].y + 2, 1, 0);
    }
    frame_show(144, 240, 639, 326, 1, 0);
}

// FUNCTION 0x41AE60
void tunes_light(int a1)
{
    int i;

    if (g_454d28 != g_4541a0) {
        for (i = 0; i < 25; i++) {
            if (i == g_4541a0) {
                g_454718[i].on = 0;
                g_454458[i].on = 1;
            } else {
                g_454718[i].on = 1;
                g_454458[i].on = 0;
            }
        }
        g_4549d4 = g_4541a0;
        g_454450 = g_4541a0 - 2;
        if (g_454450 < 0) g_454450 = -1;
        if (a1) tunes_redraw();
        g_454d28 = g_4541a0;
    }
}

// FUNCTION 0x41AEE0
void tunes_mouse(void)
{
    int n, m, i;

    n = g_mouse_x;
    m = g_mouse_y;
    if (n != g_4541a4 || m != g_4541a8) {
        g_4541a4 = n;
        g_4541a8 = m;
        for (i = 0, g_4541a0 = -1; i < 25; i++) {
            if (n >= g_454718[i].x - 2 && n <= g_454718[i].w + g_454718[i].x + 2 && m >= g_454718[i].y - 2 && m <= g_454718[i].h + g_454718[i].y + 2) {
                g_4541a0 = i;
                return;
            }
        }
        return;
    }
}

// FUNCTION 0x41AF60
void tunes_keys(void)
{
    int x, y;

    if (g_up & 1) {
        sound_play(3, 0);
        if (g_4541a0 == -1) {
            g_453ef4 = 0;
            g_453ef0 = 0;
            g_4541a0 = g_tunes_grid[0][0];
        } else {
            x = g_tunes_grid_x[g_4541a0];
            y = g_tunes_grid_y[g_4541a0];
            g_453ef4 = x;
            do {
                y--;
                if (y < 0) y = 2;
            } while (g_tunes_grid[y][x] == -1);
            g_453ef0 = y;
            g_4541a0 = g_tunes_grid[y][x];
        }
    }
    if (g_up & 4) {
        sound_play(3, 0);
        if (g_4541a0 == -1) {
            g_453ef4 = 0;
            g_453ef0 = 0;
            g_4541a0 = g_tunes_grid[0][0];
        } else {
            x = g_tunes_grid_x[g_4541a0];
            y = g_tunes_grid_y[g_4541a0];
            g_453ef4 = x;
            do {
                y++;
                if (y > 2) y = 0;
            } while (g_tunes_grid[y][x] == -1);
            g_453ef0 = y;
            g_4541a0 = g_tunes_grid[y][x];
        }
    }
    if (g_up & 8) {
        sound_play(3, 0);
        if (g_4541a0 == -1) {
            g_453ef4 = 0;
            g_453ef0 = 0;
            g_4541a0 = g_tunes_grid[0][0];
        } else {
            x = g_tunes_grid_x[g_4541a0];
            y = g_tunes_grid_y[g_4541a0];
            g_453ef0 = y;
            do {
                x--;
                if (x < 0) x = 9;
            } while (g_tunes_grid[y][x] == -1);
            g_453ef4 = x;
            g_4541a0 = g_tunes_grid[y][x];
        }
    }
    if (g_up & 2) {
        sound_play(3, 0);
        if (g_4541a0 == -1) {
            g_453ef4 = 0;
            g_453ef0 = 0;
            g_4541a0 = g_tunes_grid[0][0];
        } else {
            x = g_tunes_grid_x[g_4541a0];
            y = g_tunes_grid_y[g_4541a0];
            g_453ef0 = y;
            do {
                x++;
                if (x > 9) x = 0;
            } while (g_tunes_grid[y][x] == -1);
            g_453ef4 = x;
            g_4541a0 = g_tunes_grid[y][x];
        }
    }
}

// FUNCTION 0x41B150
void tunes_wait(void)
{
    g_4541a0 = -1;
    g_454d28 = -1;
    while (1) {
        win_idle();
        input_take(&g_held, &g_down, &g_up);
        tunes_mouse();
        tunes_keys();
        tunes_light(1);
        if ((g_up & 32)) {
            if (g_4541a0 != -1) {
                sound_play(0, 0);
                if (g_4541a0 == 1) break;
                if (g_4541a0) {
                    g_453ef8 = g_4541a0 - 2;
                    frame_show(-1, 0, 0, 0, 1, 0);
                    cd_play(g_hwnd, g_453ef8 + 2, 0, 0, 1, 1);
                } else {
                    g_453ef8 = -1;
                    frame_show(-1, 0, 0, 0, 1, 0);
                    cd_stop(g_hwnd, 0);
                }
                frame_show(-1, 0, 0, 0, 0, 0);
                continue;
            }
            frame_show(-1, 0, 0, 0, 0, 0);
            continue;
        }
        if ((g_up & 16)) {
            sound_play(1, 0);
            break;
        }
        frame_show(-1, 0, 0, 0, 0, 0);
        continue;
    }
}

// FUNCTION 0x41B260
void tunes_run(void)
{
    tunes_clear();
    tunes_make();
    g_4541ac = 1;
    g_4549d4 = -1;
    g_453ef4 = 0;
    g_453ef0 = 0;
    g_453ef8 = -1;
    g_454450 = -1;
    frame_show(-1, 0, 0, 0, 1, 0);
    tunes_wait();
    cd_stop(g_hwnd, 0);
    g_4541ac = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
    tunes_free();
}
