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
// SYMBOL 0x4512E8 g_slots_at
// SYMBOL 0x4512EC g_slots_kind
// SYMBOL 0x4512F0 g_slots_pict
// SYMBOL 0x451328 g_slots_title_pic
// SYMBOL 0x451348 g_slots
// SYMBOL 0x451690 g_slots_line_plain
// SYMBOL 0x451720 g_slots_number_plain
// SYMBOL 0x4517B0 g_slots_when_plain
// SYMBOL 0x451840 g_slots_line_lit
// SYMBOL 0x4518D0 g_slots_number_lit
// SYMBOL 0x451960 g_slots_when_lit
// SYMBOL 0x4519EC g_slots_shown
// SYMBOL 0x4519F0 g_sure_at
// SYMBOL 0x4519F4 g_sure_mx
// SYMBOL 0x4519F8 g_sure_my
// SYMBOL 0x451A00 g_sure_lit
// SYMBOL 0x451A38 g_sure_plain
// SYMBOL 0x451A70 g_sure_title_pic
// SYMBOL 0x451A8C g_sure_now
// SYMBOL 0x451A90 g_sure_shown
// SYMBOL 0x451A98 g_sure_ask_pic
// SYMBOL 0x451AB8 g_sure_line_2
// SYMBOL 0x451AD8 g_sure_line_1
// SYMBOL 0x451AF8 g_sure_line_3
// SYMBOL 0x451B14 g_sure_drawn
// SYMBOL 0x451B18 g_reset_pict
// SYMBOL 0x451B4C g_reset_shown
// SYMBOL 0x4684F4 g_frame_whole
// SYMBOL 0x472ADC g_slot_answer
// SYMBOL 0x474394 g_slot_chosen

void notice(ADDR);
void sure_draw(void);
extern int g_save_slots_y[];
extern ADDR g_sure_titles[];
extern ADDR g_sure_none;
extern ADDR g_sure_asks[];
extern ADDR g_sure_words[];
extern int g_sure_words_y[];
LOCAL int g_slots_at;
static int g_slots_kind;
static Pict g_slots_pict;
static int g_slots_shown;
LOCAL int g_sure_at;
static int g_sure_mx;
static int g_sure_my;
static Layer g_sure_lit[2];
static Layer g_sure_plain[2];
static Layer g_sure_title_pic;
static int g_sure_now;
static int g_sure_shown;
static Layer g_sure_ask_pic;
static Layer g_sure_line_2;
static Layer g_sure_line_1;
static Layer g_sure_line_3;
static int g_sure_drawn;
static Pict g_reset_pict;
static int g_reset_shown;
extern int g_frame_whole;
#ifdef WA_PORT
extern int g_sure_loads;            /* src/port/overlay.c */
extern int g_slots_more;            /* the same: the button for copying and deleting was pressed */
static int g_slots_asked;           /* slots_wait ended on that button */
static int g_slots_from = -1;       /* the save to copy, while the place for it is chosen */
int save_copy(int from, int to);
void more_draw(void);
#endif
extern int g_slot_answer;
extern int g_slot_chosen;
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
static Slot g_slots[5];
static Layer g_slots_title_pic, g_slots_number_lit[5], g_slots_number_plain[5], g_slots_line_lit[5], g_slots_line_plain[5], g_slots_when_lit[5], g_slots_when_plain[5];
extern char *g_save_none;
extern char *g_save_titles[3];
extern int g_save_rows_y[5];

void sure_clear(void);
void sure_free(void);
int sure_run(int a1, int a2, ADDR a3);

// FUNCTION 0x411AC0
void slots_clear(void)
{
    layer_init(&g_slots_title_pic);
    layer_init_n(&g_slots_number_lit[0], 5);
    layer_init_n(&g_slots_line_lit[0], 5);
    layer_init_n(&g_slots_when_lit[0], 5);
    layer_init_n(&g_slots_number_plain[0], 5);
    layer_init_n(&g_slots_line_plain[0], 5);
    layer_init_n(&g_slots_when_plain[0], 5);
    g_slots_shown = 0;
    sure_clear();
    pict_clear(&g_slots_pict);
}

// FUNCTION 0x411B50
void slots_free(void)
{
    layer_free(&g_slots_title_pic);
    layer_free_n(&g_slots_number_lit[0], 5);
    layer_free_n(&g_slots_line_lit[0], 5);
    layer_free_n(&g_slots_when_lit[0], 5);
    layer_free_n(&g_slots_number_plain[0], 5);
    layer_free_n(&g_slots_line_plain[0], 5);
    layer_free_n(&g_slots_when_plain[0], 5);
    g_slots_shown = 0;
    sure_free();
    pict_free(&g_slots_pict);
}

// FUNCTION 0x411BE0
void slots_make(void)
{
    Game g;
    int i;

    for (i = 0; i < 5; i++) {
        g_slots[i].n = i + 1;
        if (save_load(i, &g) && g.head[0]) {
            g_slots[i].used = 1;
            g_slots[i].date[0] = g.head[1];
            g_slots[i].date[1] = g.head[2];
            g_slots[i].date[2] = g.head[3];
            g_slots[i].date[3] = g.head[4];
            g_slots[i].date[4] = g.head[5];
            str_copy(g_slots[i].names[0], g.names[0]);
            str_copy(g_slots[i].names[1], g.names[1]);
        } else {
            g_slots[i].used = 0;
        }
    }
    if (g_slots_kind == 0 || g_slots_kind == 3) {
        pict_load_n(&g_slots_pict, "wasys2.pak", "n2s2g%03d.grp", 0, 1);
        g_slots_pict.on = 1;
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
    layer_alloc(w, 24, &g_slots_title_pic);
    g_slots_title_pic.y = 32;
    g_slots_title_pic.x = (640 - w) >> 1;
    g_slots_title_pic.on = 1;
    text_draw(g_save_titles[kind], 0, 0, 1, 2, 24, &g_slots_title_pic, 1);
    for (i = 0; i < 5; i++) {
        str_format(s, "\202\265\202\250\202\350%!d", i + 1);
        w = (str_size(s) >> 1) * 24;
        layer_alloc(w, 24, &g_slots_number_lit[i]);
        layer_alloc(w, 24, &g_slots_number_plain[i]);
        g_slots_number_lit[i].x = g_slots_number_plain[i].x = 52;
        g_slots_number_lit[i].y = g_slots_number_plain[i].y = g_save_rows_y[i] + 7;
        text_draw(s, 0, 0, 3, 2, 24, &g_slots_number_lit[i], 1);
        text_draw(s, 0, 0, 1, 2, 24, &g_slots_number_plain[i], 1);
        if (g_slots[i].used) {
            str_format(s, "%s%s", g_slots[i].names[0], g_slots[i].names[1]);
            w = (str_size(s) >> 1) * 24;
            if (w) {
                layer_alloc(w, 24, &g_slots_line_lit[i]);
                layer_alloc(w, 24, &g_slots_line_plain[i]);
                g_slots_line_lit[i].x = g_slots_line_plain[i].x = 172;
                g_slots_line_lit[i].y = g_slots_line_plain[i].y = g_save_rows_y[i] + 7;
                text_draw(s, 0, 0, 3, 2, 24, &g_slots_line_lit[i], 1);
                text_draw(s, 0, 0, 1, 2, 24, &g_slots_line_plain[i], 1);
            } else {
                layer_free(&g_slots_line_lit[i]);
                layer_free(&g_slots_line_plain[i]);
            }
        }
        if (g_slots[i].used) {
            str_format(s, "%!d\224\116%!02d\214\216%!02d\223\372%!02d\216\236%!02d\225\252", g_slots[i].date[0], g_slots[i].date[1], g_slots[i].date[2], g_slots[i].date[3], g_slots[i].date[4]);
        } else {
            str_copy(s, g_save_none);
        }
        w = (str_size(s) >> 1) * 24;
        layer_alloc(w, 24, &g_slots_when_lit[i]);
        layer_alloc(w, 24, &g_slots_when_plain[i]);
        g_slots_when_lit[i].x = g_slots_when_plain[i].x = 172;
        g_slots_when_lit[i].y = g_slots_when_plain[i].y = g_save_rows_y[i] + 35;
        text_draw(s, 0, 0, 3, 2, 24, &g_slots_when_lit[i], 1);
        text_draw(s, 0, 0, 1, 2, 24, &g_slots_when_plain[i], 1);
    }
}

/* The five places for saves, each with its frame; the one with the light in colour 3 */
// FUNCTION 0x412020
void slots_draw(void)
{
    int i, y, h;
    BYTE c;

    if (g_slots_kind == 0 || g_slots_kind == 3)
        pict_show(&g_slots_pict);
    if (g_slots_shown) {
        layer_show(&g_slots_title_pic);
        for (i = 0; i < 5; i++) {
            y = g_save_rows_y[i];
            h = y + 65;
            if (g_slots_number_lit[i].on) {
                layer_show(&g_slots_number_lit[i]);
                layer_show(&g_slots_line_lit[i]);
                layer_show(&g_slots_when_lit[i]);
                c = 3;
            } else {
                layer_show(&g_slots_number_plain[i]);
                layer_show(&g_slots_line_plain[i]);
                layer_show(&g_slots_when_plain[i]);
                c = 1;
            }
            box_draw(44, y, 595, h, c);
            box_draw(45, y + 1, 594, h - 1, c);
            box_draw(46, y + 2, 593, h - 2, c);
        }
    }
#ifdef WA_PORT
    more_draw();
#endif
    sure_draw();
}

// FUNCTION 0x412180
void slots_light(void)
{
    int i;

    for (i = 0; i < 5; i++) {
        g_slots_number_lit[i].on = 0;
        g_slots_number_plain[i].on = 1;
        if (g_slots[i].used) {
            g_slots_line_lit[i].on = 0;
            g_slots_line_plain[i].on = 1;
        }
        g_slots_when_lit[i].on = 0;
        g_slots_when_plain[i].on = 1;
    }
    if (g_slots_at != -1) {
        g_slots_number_lit[g_slots_at].on = 1;
        g_slots_number_plain[g_slots_at].on = 0;
        if (g_slots[g_slots_at].used) {
            g_slots_line_lit[g_slots_at].on = 1;
            g_slots_line_plain[g_slots_at].on = 0;
        }
        g_slots_when_lit[g_slots_at].on = 1;
        g_slots_when_plain[g_slots_at].on = 0;
    }
}

// FUNCTION 0x412220
int slots_mouse(void)
{
    int i;

    for (i = 0; i < 5; i++) {
        if (g_mouse_x >= 44 && g_mouse_x <= 596 && g_mouse_y >= g_save_slots_y[i] && g_mouse_y <= g_save_slots_y[i] + 66) {
            g_slots_at = i;
            slots_light();
            return i;
        }
    }
    g_slots_at = -1;
    slots_light();
    return -1;
}

// FUNCTION 0x412280
int slots_key(int a1, int a2)
{
    if (a2) {
        if (g_slots_at != -1) {
            switch (a1) {
            case 1:
                g_slots_at++;
                if (g_slots_at > 4) {
                    g_slots_at = 0;
                    slots_light();
                    return g_slots_at;
                }
                break;
            case 0:
                g_slots_at--;
                if (g_slots_at < 0) {
                    g_slots_at = 4;
                    slots_light();
                    return g_slots_at;
                }
                break;
            }
            slots_light();
            return g_slots_at;
        }
        g_slots_at = 0;
        slots_light();
        return g_slots_at;
    }
    slots_light();
    return g_slots_at;
}

// FUNCTION 0x4122F0
int slots_wait(int back)
{
    int x, y, now, old;

    old = -1;
    now = g_slots_at;
    x = g_mouse_x;
    y = g_mouse_y;
    input_reset(0);
#ifdef WA_PORT
    g_slots_more = g_slots_asked = 0;
#endif
    frame_show(-1, 0, 0, 0, 1, 0);
    while (1) {
        input_take(&g_held, &g_down, &g_up);
        if (g_mouse_x != x || g_mouse_y != y) {
            x = g_mouse_x;
            y = g_mouse_y;
            now = slots_mouse();
        }
#ifdef WA_PORT
        if (g_slots_more) {     /* on a save, in the lists for saving and loading */
            g_slots_more = 0;
            if (now != -1 && g_slots[now].used && g_slots_kind != 3 && g_slots_from == -1) {
                sound_play(0, 0);
                g_slots_asked = 1;
                break;
            }
        }
        if (now != -1 && now == g_slots_from && (g_up & 32)) g_up &= ~32;     /* not onto itself */
#endif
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
#ifdef WA_PORT
        if (now != -1 && now == g_slots_from && (g_up & 5)) now = slots_key(!(g_up & 1), 1);
#endif
        if (now != old) {
            old = now;
            g_frame_whole = 1;
        }
        if (g_font_new == 1) {
            font_size(-1);
            frame_show(44, 72, 596, 434, 1, 0);
        }
        frame_show(44, 72, 596, 434, 0, 0);
    }
    return now;
}

#ifdef WA_PORT
/* Copying and deleting saves, which the original cannot do: a small menu beside the save that is lit. */
#define MORE_X 464
#define MORE_W 120
#define MORE_H 110
int g_more_at;                      /* the line that is lit */
static int g_more_shown, g_more_y;
static Layer g_more_plain[3], g_more_lit[3];
static char *g_more_words[3] = {
    "\203\122\203\163\201\133",  /* コピー */
    "\215\355\217\234",  /* 削除 */
    "\226\337\202\351",  /* 戻る */
};

static void more_light(void)
{
    int i;

    for (i = 0; i < 3; i++) {
        g_more_lit[i].on = i == g_more_at;
        g_more_plain[i].on = i != g_more_at;
    }
}

void more_draw(void)
{
    int i;

    if (!g_more_shown) return;
    box_fill(MORE_X, g_more_y, MORE_X + MORE_W - 1, g_more_y + MORE_H - 1, 2);
    for (i = 0; i < 3; i++)
        box_draw(MORE_X + i, g_more_y + i, MORE_X + MORE_W - 1 - i, g_more_y + MORE_H - 1 - i, 3);
    layer_show_n(&g_more_plain[0], 3);
    layer_show_n(&g_more_lit[0], 3);
}

/* 0: copy, 1: delete, 2: back */
int more_wait(void)
{
    int i, x, y, old;

    x = g_mouse_x;
    y = g_mouse_y;
    old = -1;
    input_reset(0);
    while (1) {
        win_idle();
        input_take(&g_held, &g_down, &g_up);
        if (g_mouse_x != x || g_mouse_y != y) {
            x = g_mouse_x;
            y = g_mouse_y;
            g_more_at = -1;
            for (i = 0; i < 3; i++)
                if (x >= MORE_X && x < MORE_X + MORE_W && y >= g_more_lit[i].y - 2 && y <= g_more_lit[i].y + 26) g_more_at = i;
        }
        if (g_up & 32) {
            if (g_more_at != -1) {
                sound_play(g_more_at == 2, 0);
                return g_more_at;
            }
        } else if (g_up & 16) {
            sound_play(1, 0);
            return 2;
        } else if (g_up & 1) {
            g_more_at = g_more_at <= 0 ? 2 : g_more_at - 1;
            sound_play(3, 0);
        } else if (g_up & 4) {
            g_more_at = g_more_at == 2 ? 0 : g_more_at + 1;
            sound_play(3, 0);
        }
        if (g_more_at != old) {
            old = g_more_at;
            more_light();
            frame_show(-1, 0, 0, 0, 1, 0);
        } else {
            frame_show(-1, 0, 0, 0, 0, 0);
        }
    }
}

/* What the file holds now, after a change; slot_make then writes the list again */
static void slot_again(int n)
{
    Game g;

    layer_free(&g_slots_line_lit[n]);
    layer_free(&g_slots_line_plain[n]);
    g_slots[n].used = save_load(n, &g) && g.head[0];
    if (g_slots[n].used) {
        mem_copy(g_slots[n].date, &g.head[1], sizeof g_slots[n].date);
        str_copy(g_slots[n].names[0], g.names[0]);
        str_copy(g_slots[n].names[1], g.names[1]);
    }
}

static void more_run(int n)
{
    int i, w, what, to;

    g_more_y = n < 4 ? g_save_rows_y[n] + 69 : g_save_rows_y[n] - 4 - MORE_H;    /* leaves the save in sight */
    for (i = 0; i < 3; i++) {
        layer_init(&g_more_lit[i]);
        layer_init(&g_more_plain[i]);
        w = (str_size(g_more_words[i]) >> 1) * 24;
        layer_alloc(w, 24, &g_more_lit[i]);
        layer_alloc(w, 24, &g_more_plain[i]);
        g_more_lit[i].x = g_more_plain[i].x = MORE_X + (MORE_W - w) / 2;
        g_more_lit[i].y = g_more_plain[i].y = g_more_y + 11 + i * 32;
        text_draw(g_more_words[i], 0, 0, 3, 2, 24, &g_more_lit[i], 1);
        text_draw(g_more_words[i], 0, 0, 1, 2, 24, &g_more_plain[i], 1);
    }
    g_more_at = 0;
    g_more_shown = 1;
    what = more_wait();
    g_more_shown = 0;
    layer_free_n(&g_more_lit[0], 3);
    layer_free_n(&g_more_plain[0], 3);

    if (what == 1) {
        g_slots_shown = 0;
        if (sure_run(3, 0, &g_slots[n]) == 1) {
            save_delete(n);
            slot_again(n);
        }
    } else if (what == 0) {
        slot_make(3);
        g_slots_from = n;
        for (i = 1; i < 5 && g_slots[(n + i) % 5].used; i++) ;
        g_slots_at = (n + (i < 5 ? i : 1)) % 5;      /* an empty place, if there is one */
        while (1) {
            slots_light();
            g_slots_shown = 1;
            to = slots_wait(1);
            if (to == -1) {
                g_slots_at = n;
                break;
            }
            g_slots_shown = 0;
            if (!g_slots[to].used || sure_run(4, 0, &g_slots[to]) == 1) {
                save_copy(n, to);
                slot_again(to);
                break;
            }
        }
        g_slots_from = -1;
    }
    slot_make(g_slots_kind == 1);
}
#endif

// FUNCTION 0x412430
int slots_run(int kind)
{
    int n;

    g_slots_shown = 1;
    g_slots_kind = kind;
    slots_clear();
    slots_make();
    switch (kind) {
    case 1: slot_make(1); break;
    case 0: case 2: slot_make(0); break;
    case 3: slot_make(2); break;
    }
    g_slots_at = -1;
    if (kind == 0 || kind == 3) {
        frame_show(-1, 0, 0, 0, 1, 0);
        fade_from_black(10);
    }
    while (1) {
        slots_light();
        g_slots_shown = 1;
        input_reset(0);
        n = slots_wait(1);
#ifdef WA_PORT
        if (g_slots_asked) {
            more_run(n);
            continue;
        }
#endif
        g_slots_shown = 0;
        if (n == -1) break;
        if (kind == 0) {
            if (g_slots[n].used) {
                if (sure_run(0, 0, &g_slots[n]) == 1) {
                    save_load(n, &g_game);
                    break;
                }
            } else if (sure_run(2, 0, &g_slots[n]) == 1) {
                n = -2;
                break;
            }
        } else if (kind == 1) {
            if (sure_run(1, 0, &g_slots[n]) == 1) {
                save_write(n, &g_game_kept);
                save_write(99, &g_system);
                slots_make();
                slot_make(1);
                notice("\203\132\201\133\203\165\202\265\202\334\202\265\202\275");
            }
        } else if (kind == 2) {
            if (g_slots[n].used) {
                if (sure_run(0, 0, &g_slots[n]) == 1) {
                    g_slot_chosen = n;
                    break;
                }
            } else if (sure_run(2, 0, &g_slots[n]) == 1) {
                g_slot_chosen = -2;
                break;
            }
        } else if (kind == 3) {
            if (g_slots[n].used) {
                if (sure_run(2, 0, &g_slots[n]) == 1) {
                    int r = sure_run(2, 1, &g_slots[n]);
                    if (r == 0) {
                        save_load(n, &g_game);
                        g_slot_answer = 0;
                        break;
                    } else if (r == 1) {
                        save_load(n, &g_game);
                        g_slot_answer = 1;
                        break;
                    }
                }
            } else if (sure_run(2, 0, &g_slots[n]) == 1) {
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
    layer_init(&g_sure_ask_pic);
    layer_init(&g_sure_title_pic);
    layer_init(&g_sure_line_1);
    layer_init(&g_sure_line_2);
    layer_init(&g_sure_line_3);
    layer_init_n(&g_sure_plain[0], 2);
    layer_init_n(&g_sure_lit[0], 2);
    g_sure_shown = 0;
}

// FUNCTION 0x412760
void sure_free(void)
{
    layer_free(&g_sure_ask_pic);
    layer_free(&g_sure_title_pic);
    layer_free(&g_sure_line_1);
    layer_free(&g_sure_line_2);
    layer_free(&g_sure_line_3);
    layer_free_n(&g_sure_plain[0], 2);
    layer_free_n(&g_sure_lit[0], 2);
    g_sure_shown = 0;
}

// FUNCTION 0x4127D0
void sure_make(int a1, int a2, ADDR a3)
{
    int w;
    char n[100];
    int i;

    w = (str_size(g_sure_asks[a2]) >> 1) * 24;
    layer_alloc(w, 24, &g_sure_ask_pic);
    g_sure_ask_pic.on = 1;
    g_sure_ask_pic.x = ((640 - w) >> 1);
    g_sure_ask_pic.y = 285;
    text_draw(g_sure_asks[a2], 0, 0, 1, 2, 24, &g_sure_ask_pic, 1);
    w = (str_size(g_sure_titles[a1]) >> 1) * 24;
    layer_alloc(w, 24, &g_sure_title_pic);
    g_sure_title_pic.on = 1;
    g_sure_title_pic.x = ((640 - w) >> 1);
    g_sure_title_pic.y = 100;
    text_draw(g_sure_titles[a1], 0, 0, 1, 2, 24, &g_sure_title_pic, 1);
    str_format(n, "\202\265\202\250\202\350%!d", ((int *)a3)[0]);
    w = (str_size(n) >> 1) * 24;
    layer_alloc(w, 24, &g_sure_line_1);
    g_sure_line_1.on = 1;
    g_sure_line_1.x = 52;
    g_sure_line_1.y = 167;
    text_draw(n, 0, 0, 1, 2, 24, &g_sure_line_1, 1);
    if (((int *)a3)[1]) {
        str_format(n, "%s%s", a3 + 28, a3 + 42);
        w = (str_size(n) >> 1) * 24;
        layer_alloc(w, 24, &g_sure_line_2);
        g_sure_line_2.on = 1;
        g_sure_line_2.x = 172;
        g_sure_line_2.y = 167;
        text_draw(n, 0, 0, 1, 2, 24, &g_sure_line_2, 1);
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
    layer_alloc(w, 24, &g_sure_line_3);
    g_sure_line_3.on = 1;
    g_sure_line_3.x = 172;
    g_sure_line_3.y = 195;
    text_draw(n, 0, 0, 1, 2, 24, &g_sure_line_3, 1);
    for (i = 0; i < 2; i++) {
        w = (str_size(g_sure_words[i]) >> 1) * 24;
        layer_alloc(w, 24, &g_sure_plain[i]);
        layer_alloc(w, 24, &g_sure_lit[i]);
        g_sure_plain[i].on = 1;
        g_sure_lit[i].x = ((640 - w) >> 1);
        g_sure_plain[i].x = g_sure_lit[i].x;
        g_sure_lit[i].y = g_sure_words_y[i];
        g_sure_plain[i].y = g_sure_lit[i].y;
        text_draw(g_sure_words[i], 0, 0, 1, 2, 24, &g_sure_plain[i], 1);
        text_draw(g_sure_words[i], 0, 0, 3, 2, 24, &g_sure_lit[i], 1);
    }
}

// FUNCTION 0x412B00
void sure_draw(void)
{
    if (g_sure_shown) {
        layer_show(&g_sure_ask_pic);
        layer_show(&g_sure_title_pic);
        layer_show(&g_sure_line_1);
        layer_show(&g_sure_line_2);
        layer_show(&g_sure_line_3);
        box_draw(44, 160, 595, 225, 1);
        box_draw(45, 161, 594, 224, 1);
        box_draw(46, 162, 593, 223, 1);
        layer_show_n(&g_sure_plain[0], 2);
        layer_show_n(&g_sure_lit[0], 2);
    }
}

// FUNCTION 0x412BC0
void sure_redraw(void)
{
    if (g_sure_drawn != -1) {
        frame_show(g_sure_plain[g_sure_drawn].x - 2, g_sure_plain[g_sure_drawn].y - 2, g_sure_plain[g_sure_drawn].w + g_sure_plain[g_sure_drawn].x + 2, g_sure_plain[g_sure_drawn].h + g_sure_plain[g_sure_drawn].y + 2, 1, 0);
    }
    if (g_sure_at != -1) {
        frame_show(g_sure_plain[g_sure_at].x - 2, g_sure_plain[g_sure_at].y - 2, g_sure_plain[g_sure_at].w + g_sure_plain[g_sure_at].x + 2, g_sure_plain[g_sure_at].h + g_sure_plain[g_sure_at].y + 2, 1, 0);
    }
}

// FUNCTION 0x412C60
void sure_light(int a1)
{
    int i;

    if (g_sure_drawn != g_sure_at) {
        for (i = 0; i < 2; i++) {
            if (i == g_sure_at) {
                g_sure_plain[i].on = 0;
                g_sure_lit[i].on = 1;
            } else {
                g_sure_plain[i].on = 1;
                g_sure_lit[i].on = 0;
            }
        }
        g_sure_now = g_sure_at;
        if (a1) sure_redraw();
        g_sure_drawn = g_sure_at;
    }
}

// FUNCTION 0x412CD0
void sure_mouse(void)
{
    int n, m, i;

    n = g_mouse_x;
    m = g_mouse_y;
    if (n != g_sure_mx || m != g_sure_my) {
        g_sure_mx = n;
        g_sure_my = m;
        for (i = 0, g_sure_at = -1; i < 2; i++) {
            if (n >= g_sure_plain[i].x - 2 && n <= g_sure_plain[i].w + g_sure_plain[i].x + 2 && m >= g_sure_plain[i].y - 2 && m <= g_sure_plain[i].h + g_sure_plain[i].y + 2) {
                g_sure_at = i;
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
        if (g_sure_at == -1) {
            g_sure_at = 0;
        } else {
            g_sure_at--;
            if (g_sure_at < 0) g_sure_at = 1;
        }
    }
    if ((g_up & 4)) {
        sound_play(3, 0);
        if (g_sure_at != -1) {
            g_sure_at++;
            if (g_sure_at > 1) g_sure_at = 0;
        } else {
            g_sure_at = 0;
        }
    }
}

// FUNCTION 0x412DD0
int sure_wait(void)
{
    g_sure_at = -1;
    g_sure_drawn = -1;
    while (1) {
        win_idle();
        input_take(&g_held, &g_down, &g_up);
        sure_mouse();
        sure_keys();
        sure_light(1);
        if (g_up & 32) {
            if (g_sure_at != -1) {
                sound_play(0, 0);
                if (g_sure_at == 0) return 1;
                if (g_sure_at == 1) return 0;
            }
        } else if (g_up & 16) {
            sound_play(1, 0);
            return -1;
        }
        frame_show(-1, 0, 0, 0, 0, 0);
    }
}

// FUNCTION 0x412E80
int sure_run(int a1, int a2, ADDR a3)
{
    int n;

#ifdef WA_PORT      /* loading loses nothing: there the yes is lit first */
    g_sure_loads = a1 == 0;
#endif
    sure_clear();
    sure_make(a1, a2, a3);
    g_sure_shown = 1;
    g_sure_now = -1;
    frame_show(-1, 0, 0, 0, 1, 0);
    n = sure_wait();
    g_sure_shown = 0;
    sure_free();
    return n;
}

// FUNCTION 0x412EE0
void reset_clear(void)
{
    pict_clear(&g_reset_pict);
    g_reset_shown = 0;
    yesno_clear();
}

// FUNCTION 0x412F00
void reset_free(void)
{
    pict_free(&g_reset_pict);
    g_reset_shown = 0;
    yesno_free();
}

// FUNCTION 0x412F20
void reset_make(void)
{
    pict_load_n(&g_reset_pict, "wasys2.pak", "n2s2g%03d.grp", 0, 1);
    g_reset_pict.on = 1;
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 0, 0);
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 1, 0);
    pal_changed(1);
}

// FUNCTION 0x412F80
void reset_draw(void)
{
    if (g_reset_shown) {
        if (g_reset_pict.on) {
            pict_show(&g_reset_pict);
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
    g_reset_shown = 1;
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
    g_reset_shown = 0;
    g_part = n;
    reset_free();
}
