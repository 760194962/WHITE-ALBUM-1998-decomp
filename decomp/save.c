/* The screen of the save files, and the question whether to write over one.
 * slots_: the five files; sure_: yes or no; reset_: everything back to the beginning. */
#include "wa.h"
#include "font.h"
#include "line.h"
#include "game.h"
#include "effect.h"
#include "frame.h"

/* what is shown of a save file */
typedef struct {
    int n, used, date[5];
    char names[4][14];
    int gap[21];
} Slot;

// SYMBOL 0x41A070 notice
// SYMBOL 0x4403A0 g_save_titles
// SYMBOL 0x4403AC g_save_none
// SYMBOL 0x4403B0 g_save_rows_y
// SYMBOL 0x4403C8 g_save_slots_y
// SYMBOL 0x4404C8 g_sure_titles
// SYMBOL 0x4404D4 g_sure_none
// SYMBOL 0x4404D8 g_sure_asks
// SYMBOL 0x4404E0 g_sure_words
// SYMBOL 0x4404E8 g_sure_words_y
// SYMBOL 0x4512E8 g_4512e8
// SYMBOL 0x4512EC g_4512ec
// SYMBOL 0x4512F0 g_4512f0
// SYMBOL 0x451328 g_451328
// SYMBOL 0x451348 g_451348
// SYMBOL 0x451690 g_451690
// SYMBOL 0x451720 g_451720
// SYMBOL 0x4517B0 g_4517b0
// SYMBOL 0x451840 g_451840
// SYMBOL 0x4518D0 g_4518d0
// SYMBOL 0x451960 g_451960
// SYMBOL 0x4519EC g_4519ec
// SYMBOL 0x4519F0 g_4519f0
// SYMBOL 0x4519F4 g_4519f4
// SYMBOL 0x4519F8 g_4519f8
// SYMBOL 0x451A00 g_451a00
// SYMBOL 0x451A38 g_451a38
// SYMBOL 0x451A70 g_451a70
// SYMBOL 0x451A8C g_451a8c
// SYMBOL 0x451A90 g_451a90
// SYMBOL 0x451A98 g_451a98
// SYMBOL 0x451AB8 g_451ab8
// SYMBOL 0x451AD8 g_451ad8
// SYMBOL 0x451AF8 g_451af8
// SYMBOL 0x451B14 g_451b14
// SYMBOL 0x451B18 g_451b18
// SYMBOL 0x451B4C g_451b4c
// SYMBOL 0x4684F4 g_4684f4
// SYMBOL 0x472ADC g_472adc
// SYMBOL 0x474394 g_474394

void notice(int);
void sure_draw(void);
extern int g_save_slots_y[];
extern int g_sure_titles[];
extern int g_sure_none;
extern int g_sure_asks[];
extern int g_sure_words[];
extern int g_sure_words_y[];
static int g_4512e8;
static int g_4512ec;
static Pict g_4512f0;
static int g_4519ec;
static int g_4519f0;
static int g_4519f4;
static int g_4519f8;
static Layer g_451a00[2];
static Layer g_451a38[2];
static Layer g_451a70;
static int g_451a8c;
static int g_451a90;
static Layer g_451a98;
static Layer g_451ab8;
static Layer g_451ad8;
static Layer g_451af8;
static int g_451b14;
static Pict g_451b18;
static int g_451b4c;
extern int g_4684f4;
extern int g_472adc;
extern int g_474394;
extern BYTE g_down;
extern int g_font_new;
extern BYTE g_held;
extern int g_mouse_x;
extern int g_mouse_y;
extern int g_part;
extern BYTE g_up;
void game_new(int full);
void input_reset(int pad);
void input_take(BYTE *held, BYTE *down, BYTE *up);
int save_delete(int n);
int save_load(int n, void *data);
int save_write(int n, void *data);
void system_load(void);
static Slot g_451348[5];
static Layer g_451328, g_4518d0[5], g_451720[5], g_451840[5], g_451690[5], g_451960[5], g_4517b0[5];
extern char *g_save_none;
extern char *g_save_titles[3];
extern int g_save_rows_y[5];

void sure_clear(void);
void sure_free(void);
int sure_run(int a1, int a2, int a3);

// FUNCTION 0x411AC0
void slots_clear(void)
{
    layer_init(&g_451328);
    layer_init_n(&g_4518d0[0], 5);
    layer_init_n(&g_451840[0], 5);
    layer_init_n(&g_451960[0], 5);
    layer_init_n(&g_451720[0], 5);
    layer_init_n(&g_451690[0], 5);
    layer_init_n(&g_4517b0[0], 5);
    g_4519ec = 0;
    sure_clear();
    pict_clear(&g_4512f0);
}

// FUNCTION 0x411B50
void slots_free(void)
{
    layer_free(&g_451328);
    layer_free_n(&g_4518d0[0], 5);
    layer_free_n(&g_451840[0], 5);
    layer_free_n(&g_451960[0], 5);
    layer_free_n(&g_451720[0], 5);
    layer_free_n(&g_451690[0], 5);
    layer_free_n(&g_4517b0[0], 5);
    g_4519ec = 0;
    sure_free();
    pict_free(&g_4512f0);
}

// FUNCTION 0x411BE0
void slots_make(void)
{
    Game g;
    int i;

    for (i = 0; i < 5; i++) {
        g_451348[i].n = i + 1;
        if (save_load(i, &g) && g.head[0]) {
            g_451348[i].used = 1;
            g_451348[i].date[0] = g.head[1];
            g_451348[i].date[1] = g.head[2];
            g_451348[i].date[2] = g.head[3];
            g_451348[i].date[3] = g.head[4];
            g_451348[i].date[4] = g.head[5];
            str_copy(g_451348[i].names[0], g.names[0]);
            str_copy(g_451348[i].names[1], g.names[1]);
        } else {
            g_451348[i].used = 0;
        }
    }
    if (g_4512ec == 0 || g_4512ec == 3) {
        pict_load_n(&g_4512f0, "wasys2.pak", "n2s2g%03d.grp", 0, 1);
        g_4512f0.on = 1;
    }
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 0, 0);
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 1, 0);
    pal_changed(1);
}

// FUNCTION 0x411CF0
void slot_make(int kind)
{
    char s[100];
    int i, w;

    w = (str_size(g_save_titles[kind]) >> 1) * 24;
    layer_alloc(w, 24, &g_451328);
    g_451328.y = 32;
    g_451328.x = (640 - w) >> 1;
    g_451328.on = 1;
    text_draw(g_save_titles[kind], 0, 0, 1, 2, 24, &g_451328, 1);
    for (i = 0; i < 5; i++) {
        str_format(s, "\202\265\202\250\202\350%!d", i + 1);
        w = (str_size(s) >> 1) * 24;
        layer_alloc(w, 24, &g_4518d0[i]);
        layer_alloc(w, 24, &g_451720[i]);
        g_4518d0[i].x = g_451720[i].x = 52;
        g_4518d0[i].y = g_451720[i].y = g_save_rows_y[i] + 7;
        text_draw(s, 0, 0, 3, 2, 24, &g_4518d0[i], 1);
        text_draw(s, 0, 0, 1, 2, 24, &g_451720[i], 1);
        if (g_451348[i].used) {
            str_format(s, "%s%s", g_451348[i].names[0], g_451348[i].names[1]);
            w = (str_size(s) >> 1) * 24;
            if (w) {
                layer_alloc(w, 24, &g_451840[i]);
                layer_alloc(w, 24, &g_451690[i]);
                g_451840[i].x = g_451690[i].x = 172;
                g_451840[i].y = g_451690[i].y = g_save_rows_y[i] + 7;
                text_draw(s, 0, 0, 3, 2, 24, &g_451840[i], 1);
                text_draw(s, 0, 0, 1, 2, 24, &g_451690[i], 1);
            } else {
                layer_free(&g_451840[i]);
                layer_free(&g_451690[i]);
            }
        }
        if (g_451348[i].used) {
            str_format(s, "%!d\224\116%!02d\214\216%!02d\223\372%!02d\216\236%!02d\225\252", g_451348[i].date[0], g_451348[i].date[1], g_451348[i].date[2], g_451348[i].date[3], g_451348[i].date[4]);
        } else {
            str_copy(s, g_save_none);
        }
        w = (str_size(s) >> 1) * 24;
        layer_alloc(w, 24, &g_451960[i]);
        layer_alloc(w, 24, &g_4517b0[i]);
        g_451960[i].x = g_4517b0[i].x = 172;
        g_451960[i].y = g_4517b0[i].y = g_save_rows_y[i] + 35;
        text_draw(s, 0, 0, 3, 2, 24, &g_451960[i], 1);
        text_draw(s, 0, 0, 1, 2, 24, &g_4517b0[i], 1);
    }
}

/* The five places for saves, each with its frame; the one with the light in colour 3 */
// FUNCTION 0x412020
void slots_draw(void)
{
    int i, y, h;
    BYTE c;

    if (g_4512ec == 0 || g_4512ec == 3)
        pict_show(&g_4512f0);
    if (g_4519ec) {
        layer_show(&g_451328);
        for (i = 0; i < 5; i++) {
            y = g_save_rows_y[i];
            h = y + 65;
            if (g_4518d0[i].on) {
                layer_show(&g_4518d0[i]);
                layer_show(&g_451840[i]);
                layer_show(&g_451960[i]);
                c = 3;
            } else {
                layer_show(&g_451720[i]);
                layer_show(&g_451690[i]);
                layer_show(&g_4517b0[i]);
                c = 1;
            }
            box_draw(44, y, 595, h, c);
            box_draw(45, y + 1, 594, h - 1, c);
            box_draw(46, y + 2, 593, h - 2, c);
        }
    }
    sure_draw();
}

// FUNCTION 0x412180
void slots_light(void)
{
    int i;

    for (i = 0; i < 5; i++) {
        g_4518d0[i].on = 0;
        g_451720[i].on = 1;
        if (g_451348[i].used) {
            g_451840[i].on = 0;
            g_451690[i].on = 1;
        }
        g_451960[i].on = 0;
        g_4517b0[i].on = 1;
    }
    if (g_4512e8 != -1) {
        g_4518d0[g_4512e8].on = 1;
        g_451720[g_4512e8].on = 0;
        if (g_451348[g_4512e8].used) {
            g_451840[g_4512e8].on = 1;
            g_451690[g_4512e8].on = 0;
        }
        g_451960[g_4512e8].on = 1;
        g_4517b0[g_4512e8].on = 0;
    }
}

// FUNCTION 0x412220
int slots_mouse(void)
{
    int i;

    for (i = 0; i < 5; i++) {
        if (g_mouse_x >= 44 && g_mouse_x <= 596 && g_mouse_y >= g_save_slots_y[i] && g_mouse_y <= g_save_slots_y[i] + 66) {
            g_4512e8 = i;
            slots_light();
            return i;
        }
    }
    g_4512e8 = -1;
    slots_light();
    return -1;
}

// FUNCTION 0x412280
int slots_key(int a1, int a2)
{
    if (a2) {
        if (g_4512e8 != -1) {
            switch (a1) {
            case 1:
                g_4512e8++;
                if (g_4512e8 > 4) {
                    g_4512e8 = 0;
                    slots_light();
                    return g_4512e8;
                }
                break;
            case 0:
                g_4512e8--;
                if (g_4512e8 < 0) {
                    g_4512e8 = 4;
                    slots_light();
                    return g_4512e8;
                }
                break;
            }
            slots_light();
            return g_4512e8;
        }
        g_4512e8 = 0;
        slots_light();
        return g_4512e8;
    }
    slots_light();
    return g_4512e8;
}

// FUNCTION 0x4122F0
int slots_wait(int back)
{
    int x, y, now, old;

    old = -1;
    now = g_4512e8;
    x = g_mouse_x;
    y = g_mouse_y;
    input_reset(0);
    frame_show(-1, 0, 0, 0, 1, 0);
    while (1) {
        input_take(&g_held, &g_down, &g_up);
        if (g_mouse_x != x || g_mouse_y != y) {
            x = g_mouse_x;
            y = g_mouse_y;
            now = slots_mouse();
        }
        if (g_up & 32) {
            if (now != -1) {
                sound_play(0, 0);
                break;
            }
        } else if (g_up & 16) {
            if (back) {
                now = -1;
                sound_play(1, 0);
                break;
            }
        } else if (g_up & 1) {
            now = slots_key(0, 1);
            sound_play(3, 0);
        } else if (g_up & 4) {
            now = slots_key(1, 1);
            sound_play(3, 0);
        }
        if (now != old) {
            old = now;
            g_4684f4 = 1;
        }
        if (g_font_new == 1) {
            font_size(-1);
            frame_show(44, 72, 596, 434, 1, 0);
        }
        frame_show(44, 72, 596, 434, 0, 0);
    }
    return now;
}

// FUNCTION 0x412430
int slots_run(int kind)
{
    int n;

    g_4519ec = 1;
    g_4512ec = kind;
    slots_clear();
    slots_make();
    switch (kind) {
    case 1: slot_make(1); break;
    case 0: case 2: slot_make(0); break;
    case 3: slot_make(2); break;
    }
    g_4512e8 = -1;
    if (kind == 0 || kind == 3) {
        frame_show(-1, 0, 0, 0, 1, 0);
        fade_from_black(10);
    }
    while (1) {
        slots_light();
        g_4519ec = 1;
        input_reset(0);
        n = slots_wait(1);
        g_4519ec = 0;
        if (n == -1) break;
        if (kind == 0) {
            if (g_451348[n].used) {
                if (sure_run(0, 0, &g_451348[n]) == 1) {
                    save_load(n, &g_game);
                    break;
                }
            } else if (sure_run(2, 0, &g_451348[n]) == 1) {
                n = -2;
                break;
            }
        } else if (kind == 1) {
            if (sure_run(1, 0, &g_451348[n]) == 1) {
                save_write(n, &g_game_kept);
                save_write(99, &g_system);
                slots_make();
                slot_make(1);
                notice("\203\132\201\133\203\165\202\265\202\334\202\265\202\275");
            }
        } else if (kind == 2) {
            if (g_451348[n].used) {
                if (sure_run(0, 0, &g_451348[n]) == 1) {
                    g_474394 = n;
                    break;
                }
            } else if (sure_run(2, 0, &g_451348[n]) == 1) {
                g_474394 = -2;
                break;
            }
        } else if (kind == 3) {
            if (g_451348[n].used) {
                if (sure_run(2, 0, &g_451348[n]) == 1) {
                    int r = sure_run(2, 1, &g_451348[n]);
                    if (r == 0) {
                        save_load(n, &g_game);
                        g_472adc = 0;
                        break;
                    } else if (r == 1) {
                        save_load(n, &g_game);
                        g_472adc = 1;
                        break;
                    }
                }
            } else if (sure_run(2, 0, &g_451348[n]) == 1) {
                n = -2;
                break;
            }
        }
    }

    if (kind && kind != 3) {
        frame_show(-1, 0, 0, 0, 1, 0);
        slots_free();
    } else {
        fade_to_black(10);
        screen_show_clear(0);
        slots_free();
    }
    return n;
}

// FUNCTION 0x4126F0
void sure_clear(void)
{
    layer_init(&g_451a98);
    layer_init(&g_451a70);
    layer_init(&g_451ad8);
    layer_init(&g_451ab8);
    layer_init(&g_451af8);
    layer_init_n(&g_451a38[0], 2);
    layer_init_n(&g_451a00[0], 2);
    g_451a90 = 0;
}

// FUNCTION 0x412760
void sure_free(void)
{
    layer_free(&g_451a98);
    layer_free(&g_451a70);
    layer_free(&g_451ad8);
    layer_free(&g_451ab8);
    layer_free(&g_451af8);
    layer_free_n(&g_451a38[0], 2);
    layer_free_n(&g_451a00[0], 2);
    g_451a90 = 0;
}

// FUNCTION 0x4127D0
void sure_make(int a1, int a2, int a3)
{
    int w;
    char n[100];
    int i;

    w = (str_size(g_sure_asks[a2]) >> 1) * 24;
    layer_alloc(w, 24, &g_451a98);
    g_451a98.on = 1;
    g_451a98.x = ((640 - w) >> 1);
    g_451a98.y = 285;
    text_draw(g_sure_asks[a2], 0, 0, 1, 2, 24, &g_451a98, 1);
    w = (str_size(g_sure_titles[a1]) >> 1) * 24;
    layer_alloc(w, 24, &g_451a70);
    g_451a70.on = 1;
    g_451a70.x = ((640 - w) >> 1);
    g_451a70.y = 100;
    text_draw(g_sure_titles[a1], 0, 0, 1, 2, 24, &g_451a70, 1);
    str_format(n, "\202\265\202\250\202\350%!d", ((int *)a3)[0]);
    w = (str_size(n) >> 1) * 24;
    layer_alloc(w, 24, &g_451ad8);
    g_451ad8.on = 1;
    g_451ad8.x = 52;
    g_451ad8.y = 167;
    text_draw(n, 0, 0, 1, 2, 24, &g_451ad8, 1);
    if (((int *)a3)[1]) {
        str_format(n, "%s%s", a3 + 28, a3 + 42);
        w = (str_size(n) >> 1) * 24;
        layer_alloc(w, 24, &g_451ab8);
        g_451ab8.on = 1;
        g_451ab8.x = 172;
        g_451ab8.y = 167;
        text_draw(n, 0, 0, 1, 2, 24, &g_451ab8, 1);
        if (((int *)a3)[1]) {
            str_format(n, "%!d\224\116%!02d\214\216%!02d\223\372%!02d\216\236%!02d\225\252", ((int *)a3)[2], ((int *)a3)[3], ((int *)a3)[4], ((int *)a3)[5], ((int *)a3)[6]);
        } else {
L_4129d7:
            str_copy(n, g_sure_none);
        }
    } else {
        goto L_4129d7;
    }
    w = (str_size(n) >> 1) * 24;
    layer_alloc(w, 24, &g_451af8);
    g_451af8.on = 1;
    g_451af8.x = 172;
    g_451af8.y = 195;
    text_draw(n, 0, 0, 1, 2, 24, &g_451af8, 1);
    for (i = 0; i < 2; i++) {
        w = (str_size(g_sure_words[i]) >> 1) * 24;
        layer_alloc(w, 24, &g_451a38[i]);
        layer_alloc(w, 24, &g_451a00[i]);
        g_451a38[i].on = 1;
        g_451a00[i].x = ((640 - w) >> 1);
        g_451a38[i].x = g_451a00[i].x;
        g_451a00[i].y = g_sure_words_y[i];
        g_451a38[i].y = g_451a00[i].y;
        text_draw(g_sure_words[i], 0, 0, 1, 2, 24, &g_451a38[i], 1);
        text_draw(g_sure_words[i], 0, 0, 3, 2, 24, &g_451a00[i], 1);
    }
}

// FUNCTION 0x412B00
void sure_draw(void)
{
    if (g_451a90) {
        layer_show(&g_451a98);
        layer_show(&g_451a70);
        layer_show(&g_451ad8);
        layer_show(&g_451ab8);
        layer_show(&g_451af8);
        box_draw(44, 160, 595, 225, 1);
        box_draw(45, 161, 594, 224, 1);
        box_draw(46, 162, 593, 223, 1);
        layer_show_n(&g_451a38[0], 2);
        layer_show_n(&g_451a00[0], 2);
    }
}

// FUNCTION 0x412BC0
void sure_redraw(void)
{
    if (g_451b14 != -1) {
        frame_show(g_451a38[g_451b14].x - 2, g_451a38[g_451b14].y - 2, g_451a38[g_451b14].w + g_451a38[g_451b14].x + 2, g_451a38[g_451b14].h + g_451a38[g_451b14].y + 2, 1, 0);
    }
    if (g_4519f0 != -1) {
        frame_show(g_451a38[g_4519f0].x - 2, g_451a38[g_4519f0].y - 2, g_451a38[g_4519f0].w + g_451a38[g_4519f0].x + 2, g_451a38[g_4519f0].h + g_451a38[g_4519f0].y + 2, 1, 0);
    }
}

// FUNCTION 0x412C60
void sure_light(int a1)
{
    int i;

    if (g_451b14 != g_4519f0) {
        for (i = 0; i < 2; i++) {
            if (i == g_4519f0) {
                g_451a38[i].on = 0;
                g_451a00[i].on = 1;
            } else {
                g_451a38[i].on = 1;
                g_451a00[i].on = 0;
            }
        }
        g_451a8c = g_4519f0;
        if (a1) sure_redraw();
        g_451b14 = g_4519f0;
    }
}

// FUNCTION 0x412CD0
void sure_mouse(void)
{
    int n, m, i;

    n = g_mouse_x;
    m = g_mouse_y;
    if (n != g_4519f4 || m != g_4519f8) {
        g_4519f4 = n;
        g_4519f8 = m;
        for (i = 0, g_4519f0 = -1; i < 2; i++) {
            if (n >= g_451a38[i].x - 2 && n <= g_451a38[i].w + g_451a38[i].x + 2 && m >= g_451a38[i].y - 2 && m <= g_451a38[i].h + g_451a38[i].y + 2) {
                g_4519f0 = i;
                return;
            }
        }
        return;
    }
}

// FUNCTION 0x412D50
void sure_keys(void)
{
    if ((g_up & 1)) {
        sound_play(3, 0);
        if (g_4519f0 == -1) {
            g_4519f0 = 0;
        } else {
            g_4519f0--;
            if (g_4519f0 < 0) g_4519f0 = 1;
        }
    }
    if ((g_up & 4)) {
        sound_play(3, 0);
        if (g_4519f0 != -1) {
            g_4519f0++;
            if (g_4519f0 > 1) g_4519f0 = 0;
        } else {
            g_4519f0 = 0;
        }
    }
}

// FUNCTION 0x412DD0
int sure_wait(void)
{
    g_4519f0 = -1;
    g_451b14 = -1;
    while (1) {
        win_idle();
        input_take(&g_held, &g_down, &g_up);
        sure_mouse();
        sure_keys();
        sure_light(1);
        if (g_up & 32) {
            if (g_4519f0 != -1) {
                sound_play(0, 0);
                if (g_4519f0 == 0) return 1;
                if (g_4519f0 == 1) return 0;
            }
        } else if (g_up & 16) {
            sound_play(1, 0);
            return -1;
        }
        frame_show(-1, 0, 0, 0, 0, 0);
    }
}

// FUNCTION 0x412E80
int sure_run(int a1, int a2, int a3)
{
    int n;

    sure_clear();
    sure_make(a1, a2, a3);
    g_451a90 = 1;
    g_451a8c = -1;
    frame_show(-1, 0, 0, 0, 1, 0);
    n = sure_wait();
    g_451a90 = 0;
    sure_free();
    return n;
}

// FUNCTION 0x412EE0
void reset_clear(void)
{
    pict_clear(&g_451b18);
    g_451b4c = 0;
    yesno_clear();
}

// FUNCTION 0x412F00
void reset_free(void)
{
    pict_free(&g_451b18);
    g_451b4c = 0;
    yesno_free();
}

// FUNCTION 0x412F20
void reset_make(void)
{
    pict_load_n(&g_451b18, "wasys2.pak", "n2s2g%03d.grp", 0, 1);
    g_451b18.on = 1;
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 0, 0);
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 1, 0);
    pal_changed(1);
}

// FUNCTION 0x412F80
void reset_draw(void)
{
    if (g_451b4c) {
        if (g_451b18.on) {
            pict_show(&g_451b18);
        } else {
            box_fill(0, 0, 639, 479, 2);
        }
        yesno_draw();
        return;
    }
}

// FUNCTION 0x412FC0
void reset_run(void)
{
    int n, m;

    fade_from_black(0);
    n = g_part;
    g_part = 12;
    reset_clear();
    reset_make();
    pal_fade_start();
    pal_mask_all(1);
    pal_tint_next(255, 1, 1, 1, 1);
    fade_next(0);
    g_451b4c = 1;
    frame_show(-1, 0, 0, 0, 1, 0);
    pal_fade_start();
    pal_mask_all(1);
    fade_next(1);
    m = yesno_run("{s\201\167\202\265\202\250\202\350\201\170\202\360\217\211\212\372\211\273\202\265\202\334\202\267\201\102rr\201\105\202\267\202\327\202\304\202\314\203\132\201\133\203\165\203\146\201\133\203\136\202\252\216\270\202\355\202\352\202\334\202\267\201\102r\201\105\201\167\216\166\202\242\217\157\202\314\203\101\203\213\203\157\203\200\201\170\202\340\217\211\212\372\211\273\202\263\202\352\202\334\202\267\201\102r\201\105\210\352\223\170\214\251\202\275\203\201\203\142\203\132\201\133\203\127\202\340\214\251\202\304\202\242\202\310\202\242\216\226\202\311\202\310\201\100\202\350\202\334\202\267\201\102r}e");
    frame_show(-1, 0, 0, 0, 1, 0);
    if (m) {
        save_delete(0);
        save_delete(1);
        save_delete(2);
        save_delete(3);
        save_delete(4);
        save_delete(99);
        game_new(1);
        system_load();
    }
    g_451b4c = 0;
    g_part = n;
    reset_free();
}
