/* Who is playing: the names, the birthday, the blood type.
 * blood_, birth_: to choose; sum_: all of it once more, to be changed or taken. */
#include "wa.h"
#include "font.h"
#include "line.h"
#include "game.h"
#include "effect.h"
#include "frame.h"

// SYMBOL 0x41B300 kana_clear
// SYMBOL 0x41B3F0 kana_free
// SYMBOL 0x41B4F0 kana_make
// SYMBOL 0x41BE20 kana_draw
// SYMBOL 0x41D190 kana_run
// SYMBOL 0x4405E0 g_yesno_title
// SYMBOL 0x4405E4 g_yesno_title_y
// SYMBOL 0x4405E8 g_yesno_words
// SYMBOL 0x4405F0 g_yesno_words_y
// SYMBOL 0x4405F8 g_star_from
// SYMBOL 0x440C28 g_blood_title
// SYMBOL 0x440C2C g_blood_title_y
// SYMBOL 0x440C30 g_blood_words
// SYMBOL 0x440C48 g_blood_x
// SYMBOL 0x440C60 g_blood_y
// SYMBOL 0x440C78 g_blood_grid
// SYMBOL 0x440C90 g_blood_grid_x
// SYMBOL 0x440CA8 g_blood_grid_y
// SYMBOL 0x440D00 g_sum_titles
// SYMBOL 0x440D08 g_sum_titles_y
// SYMBOL 0x440D10 g_sum_blood
// SYMBOL 0x440D20 g_sum_words
// SYMBOL 0x440D40 g_sum_x
// SYMBOL 0x440D60 g_sum_y
// SYMBOL 0x440D80 g_sum_grid
// SYMBOL 0x440DA0 g_sum_grid_x
// SYMBOL 0x440DC0 g_sum_grid_y
// SYMBOL 0x440EA0 g_sign_names
// SYMBOL 0x440ED0 g_birth_title
// SYMBOL 0x440ED4 g_birth_title_y
// SYMBOL 0x440ED8 g_birth_words
// SYMBOL 0x440EE0 g_birth_words_x
// SYMBOL 0x440EE8 g_birth_words_y
// SYMBOL 0x440EF0 g_birth_spans
// SYMBOL 0x440F20 g_birth_signs_x
// SYMBOL 0x440F50 g_birth_signs_y
// SYMBOL 0x440F80 g_birth_grid_words
// SYMBOL 0x440F90 g_birth_grid_signs
// SYMBOL 0x451B50 g_yesno_at
// SYMBOL 0x451B54 g_yesno_mx
// SYMBOL 0x451B58 g_yesno_my
// SYMBOL 0x451B60 g_yesno_lit
// SYMBOL 0x451B98 g_yesno_plain
// SYMBOL 0x451BD0 g_yesno_shown
// SYMBOL 0x451BD4 g_yesno_now
// SYMBOL 0x451BD8 g_yesno_box
// SYMBOL 0x451CB0 g_yesno_title_pic
// SYMBOL 0x451CD0 g_yesno_line
// SYMBOL 0x451CEC g_yesno_drawn
// SYMBOL 0x451CF0 g_player_pict
// SYMBOL 0x451D24 g_player_shown
// SYMBOL 0x451D38 g_grid14_lit
// SYMBOL 0x451EC0 g_grid14_plain
// SYMBOL 0x452058 g_grid14_title_pic
// SYMBOL 0x452074 g_grid14_shown
// SYMBOL 0x452120 g_grid33_lit
// SYMBOL 0x4524C0 g_grid33_plain
// SYMBOL 0x452868 g_grid33_title_pic
// SYMBOL 0x45288C g_grid33_shown
// SYMBOL 0x452898 g_blood_row
// SYMBOL 0x45289C g_blood_at
// SYMBOL 0x4528A0 g_blood_mx
// SYMBOL 0x4528A4 g_blood_my
// SYMBOL 0x4528A8 g_blood_lit
// SYMBOL 0x452950 g_blood_plain
// SYMBOL 0x4529F8 g_blood_shown
// SYMBOL 0x4529FC g_blood_col_types
// SYMBOL 0x452A00 g_blood_col_words
// SYMBOL 0x452A04 g_blood_now
// SYMBOL 0x452A08 g_blood_answer
// SYMBOL 0x452A10 g_blood_title_pic
// SYMBOL 0x452A2C g_blood_drawn
// SYMBOL 0x452A30 g_sum_row
// SYMBOL 0x452A34 g_sum_at
// SYMBOL 0x452A38 g_sum_shown
// SYMBOL 0x452A3C g_sum_mx
// SYMBOL 0x452A40 g_sum_my
// SYMBOL 0x452A48 g_sum_lit
// SYMBOL 0x452B28 g_sum_plain
// SYMBOL 0x452C08 g_sum_col_lines
// SYMBOL 0x452C0C g_sum_col_words
// SYMBOL 0x452C10 g_sum_now
// SYMBOL 0x452C18 g_sum_titles_pics
// SYMBOL 0x452C50 g_sum_drawn
// SYMBOL 0x452C58 g_birth_rows
// SYMBOL 0x452C60 g_birth_cols
// SYMBOL 0x452C68 g_birth_at
// SYMBOL 0x452C6C g_birth_mx
// SYMBOL 0x452C70 g_birth_my
// SYMBOL 0x452C74 g_birth_part_drawn
// SYMBOL 0x452C78 g_birth_words_lit
// SYMBOL 0x452CB0 g_birth_part
// SYMBOL 0x452CB8 g_birth_words_plain
// SYMBOL 0x452CF0 g_birth_spans_lit
// SYMBOL 0x452E40 g_birth_spans_plain
// SYMBOL 0x452F90 g_birth_signs_lit
// SYMBOL 0x4530E0 g_birth_signs_plain
// SYMBOL 0x453230 g_birth_now
// SYMBOL 0x453234 g_birth_answer
// SYMBOL 0x453238 g_birth_shown
// SYMBOL 0x453240 g_birth_title_pic
// SYMBOL 0x45325C g_birth_drawn

void sum_keys(void);
int birth_run(void);
void kana_clear(void);
void kana_free(void);
void kana_make(void);
void kana_draw(void);
int kana_run(int, ADDR);
extern ADDR g_yesno_title[];
extern int g_yesno_title_y[];
extern ADDR g_yesno_words[];
extern int g_yesno_words_y[];
extern ADDR g_star_from[];
extern ADDR g_blood_title[];
extern int g_blood_title_y[];
extern ADDR g_blood_words[];
extern int g_blood_x[];
extern int g_blood_y[];
extern int g_blood_grid_x[];
extern int g_blood_grid_y[];
extern int g_birth_title_y[];
extern int g_birth_words_x[];
extern int g_birth_words_y[];
extern int g_birth_signs_x[];
extern int g_birth_signs_y[];
LOCAL int g_yesno_at;
static int g_yesno_mx;
static int g_yesno_my;
static Layer g_yesno_lit[2];
static Layer g_yesno_plain[2];
static int g_yesno_shown;
static int g_yesno_now;
static TextBox g_yesno_box;
static Layer g_yesno_title_pic[1];
static Layer g_yesno_line;
static int g_yesno_drawn;
static Pict g_player_pict;
static int g_player_shown;
static Layer g_grid14_lit[14];
static Layer g_grid14_plain[14];
static Layer g_grid14_title_pic;
static int g_grid14_shown;
static Layer g_grid33_lit[33];
static Layer g_grid33_plain[33];
static Layer g_grid33_title_pic;
static int g_grid33_shown;
static int g_blood_row;
LOCAL int g_blood_at;
static int g_blood_mx;
static int g_blood_my;
static Layer g_blood_lit[6];
static Layer g_blood_plain[6];
static int g_blood_shown;
static int g_blood_col_types;
static int g_blood_col_words;
static int g_blood_now;
static int g_blood_answer;
static Layer g_blood_title_pic[1];
static int g_blood_drawn;
LOCAL int g_sum_at;
static int g_sum_shown;
static int g_sum_mx;
static int g_sum_my;
static int g_sum_col_words, g_sum_col_lines, g_sum_row;
extern int g_sum_grid[][1], g_sum_grid_x[], g_sum_grid_y[];
static int g_sum_now;
static int g_sum_drawn;
static int g_birth_rows[2];
static int g_birth_cols[2];
extern int g_birth_at;
static int g_birth_mx;
static int g_birth_my;
static int g_birth_part_drawn;
static int g_birth_part;
static int g_birth_now;
static int g_birth_answer;
static int g_birth_shown;
static int g_birth_drawn;
extern BYTE g_down;
extern char *g_first_names[];
extern BYTE g_held;
extern int g_mouse_x;
extern int g_mouse_y;
extern int g_part;
extern BYTE g_up;
void input_take(BYTE *held, BYTE *down, BYTE *up);
extern int g_blood_grid[][4];
static Layer g_sum_titles_pics[2], g_sum_plain[8], g_sum_lit[8];
extern char *g_sum_titles[2], *g_sum_words[8], *g_sign_names[12], *g_birth_title[1], *g_birth_words[2], *g_birth_spans[12];
// SYMBOL 0x440E98 t_fmt_blood
extern char t_fmt_blood[];
extern ADDR g_sum_blood[4]; extern int g_sum_titles_y[2], g_sum_x[8], g_sum_y[8];
static Layer g_birth_title_pic[1], g_birth_words_plain[2], g_birth_words_lit[2], g_birth_signs_plain[12], g_birth_signs_lit[12], g_birth_spans_plain[12], g_birth_spans_lit[12];
extern char *g_first_names[4];
extern int g_birth_grid_signs[6][2];
extern int g_birth_grid_words[1][2];

void grid14_clear(void);
void grid14_free(void);
void grid14_draw(void);
void grid33_clear(void);
void grid33_free(void);
void grid33_draw(void);
void blood_clear(void);
void blood_free(void);
void blood_draw(void);
int blood_run(void);
void sum_clear(void);
void sum_free(void);
void sum_draw(void);
int sum_run(ADDR a1, ADDR a2, ADDR a3, ADDR a4, int a5, int a6);
void birth_clear(void);
void birth_free(void);
void birth_draw(void);
// SYMBOL 0x440F88 g_birth_words_col
// SYMBOL 0x440FC0 g_birth_signs_col
// SYMBOL 0x440FF0 g_birth_signs_row
// SYMBOL 0x453260 g_birth_words_row
extern int g_birth_words_col[], g_birth_signs_col[], g_birth_signs_row[], g_birth_words_row[];


// FUNCTION 0x4130E0
void yesno_clear(void)
{
    layer_init(&g_yesno_line);
    layer_init_n(&g_yesno_title_pic, 1);
    layer_init_n(&g_yesno_plain[0], 2);
    layer_init_n(&g_yesno_lit[0], 2);
    g_yesno_shown = 0;
}

// FUNCTION 0x413130
void yesno_free(void)
{
    layer_free(&g_yesno_line);
    layer_free_n(&g_yesno_title_pic, 1);
    layer_free_n(&g_yesno_plain[0], 2);
    layer_free_n(&g_yesno_lit[0], 2);
    g_yesno_shown = 0;
}

// FUNCTION 0x413180
void yesno_make(ADDR a1)
{
    int i, k, n, m;

    layer_alloc(520, 308, &g_yesno_line);
    g_yesno_line.on = 1;
    g_yesno_line.x = 60;
    g_yesno_line.y = 80;
    box_reset(&g_yesno_box, 24, 0, 1, 2, 4, 2, 19, 10);
    box_set(&g_yesno_box, a1, 0, 0, &g_yesno_line, 0, 1);
    talk_text(&g_yesno_box);
    for (i = 0; i < 1; i++) {
        n = str_size(g_yesno_title[i]);
        layer_alloc((n >> 1) * 24, 24, &g_yesno_title_pic[i]);
        g_yesno_title_pic[i].on = 1;
        g_yesno_title_pic[i].x = ((-(n >> 1) * 24 + 640) >> 1);
        g_yesno_title_pic[i].y = g_yesno_title_y[i];
        text_draw(g_yesno_title[i], 0, 0, 1, 2, 24, &g_yesno_title_pic[i], 1);
    }
    for (k = 0; k < 2; k++) {
        m = str_size(g_yesno_words[k]);
        layer_alloc((m >> 1) * 24, 24, &g_yesno_plain[k]);
        layer_alloc((m >> 1) * 24, 24, &g_yesno_lit[k]);
        g_yesno_plain[k].on = 1;
        g_yesno_lit[k].x = ((-(m >> 1) * 24 + 640) >> 1);
        g_yesno_plain[k].x = g_yesno_lit[k].x;
        g_yesno_lit[k].y = g_yesno_words_y[k];
        g_yesno_plain[k].y = g_yesno_lit[k].y;
        text_draw(g_yesno_words[k], 0, 0, 1, 2, 24, &g_yesno_plain[k], 1);
        text_draw(g_yesno_words[k], 0, 0, 3, 2, 24, &g_yesno_lit[k], 1);
    }
}

// FUNCTION 0x413330
void yesno_draw(void)
{
    if (g_yesno_shown) {
        layer_show(&g_yesno_line);
        layer_show_n(&g_yesno_title_pic, 1);
        layer_show_n(&g_yesno_plain[0], 2);
        layer_show_n(&g_yesno_lit[0], 2);
    }
}

// FUNCTION 0x413380
void yesno_redraw(void)
{
    if (g_yesno_drawn != -1) {
        frame_show(g_yesno_plain[g_yesno_drawn].x - 2, g_yesno_plain[g_yesno_drawn].y - 2, g_yesno_plain[g_yesno_drawn].w + g_yesno_plain[g_yesno_drawn].x + 2, g_yesno_plain[g_yesno_drawn].h + g_yesno_plain[g_yesno_drawn].y + 2, 1, 0);
    }
    if (g_yesno_at != -1) {
        frame_show(g_yesno_plain[g_yesno_at].x - 2, g_yesno_plain[g_yesno_at].y - 2, g_yesno_plain[g_yesno_at].w + g_yesno_plain[g_yesno_at].x + 2, g_yesno_plain[g_yesno_at].h + g_yesno_plain[g_yesno_at].y + 2, 1, 0);
    }
}

// FUNCTION 0x413420
void yesno_light(int a1)
{
    int i;

    if (g_yesno_drawn != g_yesno_at) {
        for (i = 0; i < 2; i++) {
            if (i == g_yesno_at) {
                g_yesno_plain[i].on = 0;
                g_yesno_lit[i].on = 1;
            } else {
                g_yesno_plain[i].on = 1;
                g_yesno_lit[i].on = 0;
            }
        }
        g_yesno_now = g_yesno_at;
        if (a1) yesno_redraw();
        g_yesno_drawn = g_yesno_at;
    }
}

// FUNCTION 0x413490
void yesno_mouse(void)
{
    int n, m, i;

    n = g_mouse_x;
    m = g_mouse_y;
    if (n != g_yesno_mx || m != g_yesno_my) {
        g_yesno_mx = n;
        g_yesno_my = m;
        for (i = 0, g_yesno_at = -1; i < 2; i++) {
            if (n >= g_yesno_plain[i].x - 2 && n <= g_yesno_plain[i].w + g_yesno_plain[i].x + 2 && m >= g_yesno_plain[i].y - 2 && m <= g_yesno_plain[i].h + g_yesno_plain[i].y + 2) {
                g_yesno_at = i;
                return;
            }
        }
        return;
    }
}

// FUNCTION 0x413510
void yesno_keys(void)
{
    if ((g_up & 1)) {
        sound_play(3, 0);
        if (g_yesno_at == -1) {
            g_yesno_at = 0;
        } else {
            g_yesno_at--;
            if (g_yesno_at < 0) g_yesno_at = 1;
        }
    }
    if ((g_up & 4)) {
        sound_play(3, 0);
        if (g_yesno_at != -1) {
            g_yesno_at++;
            if (g_yesno_at > 1) g_yesno_at = 0;
        } else {
            g_yesno_at = 0;
        }
    }
}

// FUNCTION 0x413590
int yesno_wait(void)
{
    g_yesno_at = -1;
    g_yesno_drawn = -1;
    while (1) {
        win_idle();
        input_take(&g_held, &g_down, &g_up);
        yesno_mouse();
        yesno_keys();
        yesno_light(1);
        if ((g_up & 32)) {
            if (g_yesno_at != -1) {
                sound_play(0, 0);
                if (g_yesno_at == 0) return 1;
                if (g_yesno_at == 1) return 0;
                frame_show(-1, 0, 0, 0, 0, 0);
                continue;
            }
            frame_show(-1, 0, 0, 0, 0, 0);
            continue;
        }
        if ((g_up & 16)) {
            sound_play(1, 0);
            return 0;
        }
        frame_show(-1, 0, 0, 0, 0, 0);
        continue;
    }
}

// FUNCTION 0x413630
int yesno_run(ADDR a1)
{
    int n;

    yesno_clear();
    yesno_make(a1);
    g_yesno_shown = 1;
    g_yesno_now = -1;
    frame_show(-1, 0, 0, 0, 1, 0);
    n = yesno_wait();
    g_yesno_shown = 0;
    yesno_free();
    return n;
}

// FUNCTION 0x413690
void player_clear(void)
{
    grid14_clear();
    grid33_clear();
    blood_clear();
    sum_clear();
    birth_clear();
    kana_clear();
    pict_clear(&g_player_pict);
    g_player_shown = 0;
}

// FUNCTION 0x4136D0
void player_free(void)
{
    grid14_free();
    grid33_free();
    blood_free();
    sum_free();
    birth_free();
    kana_free();
    pict_free(&g_player_pict);
    g_player_shown = 0;
}

// FUNCTION 0x413710
void player_make(void)
{
    pict_load_n(&g_player_pict, "wasys2.pak", "n2s2g%03d.grp", 0, 1);
    g_player_pict.on = 1;
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 0, 0);
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 1, 0);
    pal_changed(0);
    kana_make();
}

// FUNCTION 0x413770
void player_draw(void)
{
    if (g_player_shown) {
        pict_show(&g_player_pict);
        grid14_draw();
        grid33_draw();
        blood_draw();
        sum_draw();
        birth_draw();
        kana_draw();
        return;
    }
}

// FUNCTION 0x4137B0
int type_from(int sign, int blood)
{
    int n;

    n = g_star_from[sign] + 5;
    if (blood) {
        if (blood == 1) return n + 1;
        if (blood == 2) return n + 1;
        if (blood == 3) n--;
        return n;
    }
    return (n - 1);
}

// FUNCTION 0x4137E0
int player_run(void)
{
    int i, r, sign, blood, step, done, part;

    player_clear();
    player_make();
    part = g_part;
    g_part = 7;
    g_player_shown = 1;
    sign = 0;
    blood = 0;
    for (i = 0; i < 4; i++) str_copy(g_game.names[i], g_first_names[i]);
    done = 0;
    step = 0;
    while (1) {
        if (step == -1) break;
        switch (step) {
        case 0: r = kana_run(0, g_game.names[0]); if (r) step = 1; else step = -1; break;
        case 1: r = kana_run(1, g_game.names[1]); if (r) step = 2; else step = 0; break;
        case 2: r = kana_run(2, g_game.names[2]); if (r) step = 3; else step = 1; break;
        case 3: r = kana_run(3, g_game.names[3]); if (r) step = 4; else step = 2; break;
        case 4:
            r = birth_run();
            if (r != -1) {
                sign = r;
                step = 5;
            } else {
                step = 3;
            }
            break;
        case 5:
            r = blood_run();
            if (r != -1) {
                blood = r;
                step = 6;
            } else {
                step = 4;
            }
            break;
        case 6:
            while (1) {
                r = sum_run(g_game.names[0], g_game.names[1], g_game.names[2], g_game.names[3], sign, blood);
                if (r == 0) {
                    done = 1;
                    g_game.type_value = type_from(sign, blood);
                    g_game.date.month = 4;
                    g_game.date.mday = 1;
                    g_game.sign = sign;
                    g_game.blood = blood;
                    break;
                }
                if (r == 1) {
                    step = 0;
                    break;
                }
                switch (r) {
                case 2: kana_run(0, g_game.names[0]); break;
                case 3: kana_run(1, g_game.names[1]); break;
                case 4: kana_run(2, g_game.names[2]); break;
                case 5: kana_run(3, g_game.names[3]); break;
                case 6:
                    r = birth_run();
                    if (r != -1) sign = r;
                    break;
                case 7:
                    r = blood_run();
                    if (r != -1) blood = r;
                    break;
                }
            }
            break;
        }
        if (done) break;
    }
    g_player_shown = 0;
    g_part = part;
    frame_show(-1, 0, 0, 0, 1, 0);
    player_free();
    return done;
}

// FUNCTION 0x413A60
void grid14_clear(void)
{
    layer_init_n(&g_grid14_title_pic, 1);
    layer_init_n(&g_grid14_plain[0], 14);
    layer_init_n(&g_grid14_lit[0], 14);
    g_grid14_shown = 0;
}

// FUNCTION 0x413AA0
void grid14_free(void)
{
    layer_free_n(&g_grid14_title_pic, 1);
    layer_free_n(&g_grid14_plain[0], 14);
    layer_free_n(&g_grid14_lit[0], 14);
    g_grid14_shown = 0;
}

// FUNCTION 0x413AE0
void grid14_draw(void)
{
    if (g_grid14_shown) {
        layer_show_n(&g_grid14_title_pic, 1);
        layer_show_n(&g_grid14_plain[0], 14);
        layer_show_n(&g_grid14_lit[0], 14);
    }
}

// FUNCTION 0x413B20
void grid33_clear(void)
{
    layer_init_n(&g_grid33_title_pic, 1);
    layer_init_n(&g_grid33_plain[0], 33);
    layer_init_n(&g_grid33_lit[0], 33);
    g_grid33_shown = 0;
}

// FUNCTION 0x413B60
void grid33_free(void)
{
    layer_free_n(&g_grid33_title_pic, 1);
    layer_free_n(&g_grid33_plain[0], 33);
    layer_free_n(&g_grid33_lit[0], 33);
    g_grid33_shown = 0;
}

// FUNCTION 0x413BA0
void grid33_draw(void)
{
    if (g_grid33_shown) {
        layer_show_n(&g_grid33_title_pic, 1);
        layer_show_n(&g_grid33_plain[0], 33);
        layer_show_n(&g_grid33_lit[0], 33);
    }
}

// FUNCTION 0x413BE0
void blood_clear(void)
{
    layer_init_n(&g_blood_title_pic, 1);
    layer_init_n(&g_blood_plain[0], 6);
    layer_init_n(&g_blood_lit[0], 6);
    g_blood_shown = 0;
}

// FUNCTION 0x413C20
void blood_free(void)
{
    layer_free_n(&g_blood_title_pic, 1);
    layer_free_n(&g_blood_plain[0], 6);
    layer_free_n(&g_blood_lit[0], 6);
    g_blood_shown = 0;
}

// FUNCTION 0x413C60
void blood_make(void)
{
    int w;
    int i, k;

    for (i = 0; i < 1; i++) {
        w = (str_size(g_blood_title[i]) >> 1) * 24;
        layer_alloc(w, 24, &g_blood_title_pic[i]);
        g_blood_title_pic[i].on = 1;
        g_blood_title_pic[i].x = ((640 - w) >> 1);
        g_blood_title_pic[i].y = g_blood_title_y[i];
        text_draw(g_blood_title[i], 0, 0, 1, 2, 24, &g_blood_title_pic[i], 1);
    }
    for (k = 0; k < 6; k++) {
        w = (str_size(g_blood_words[k]) >> 1) * 24;
        layer_alloc(w, 24, &g_blood_plain[k]);
        layer_alloc(w, 24, &g_blood_lit[k]);
        g_blood_plain[k].on = 1;
        g_blood_lit[k].x = g_blood_x[k];
        g_blood_plain[k].x = g_blood_lit[k].x;
        g_blood_lit[k].y = g_blood_y[k];
        g_blood_plain[k].y = g_blood_lit[k].y;
        text_draw(g_blood_words[k], 0, 0, 1, 2, 24, &g_blood_plain[k], 1);
        text_draw(g_blood_words[k], 0, 0, 3, 2, 24, &g_blood_lit[k], 1);
    }
}

// FUNCTION 0x413D90
void blood_draw(void)
{
    if (g_blood_shown) {
        layer_show_n(&g_blood_title_pic, 1);
        layer_show_n(&g_blood_plain[0], 6);
        layer_show_n(&g_blood_lit[0], 6);
    }
}

// FUNCTION 0x413DD0
void blood_redraw(void)
{
    if (g_blood_drawn != -1) {
        frame_show(g_blood_plain[g_blood_drawn].x - 2, g_blood_plain[g_blood_drawn].y - 2, g_blood_plain[g_blood_drawn].w + g_blood_plain[g_blood_drawn].x + 2, g_blood_plain[g_blood_drawn].h + g_blood_plain[g_blood_drawn].y + 2, 1, 0);
    }
    if (g_blood_at != -1) {
        frame_show(g_blood_plain[g_blood_at].x - 2, g_blood_plain[g_blood_at].y - 2, g_blood_plain[g_blood_at].w + g_blood_plain[g_blood_at].x + 2, g_blood_plain[g_blood_at].h + g_blood_plain[g_blood_at].y + 2, 1, 0);
    }
}

// FUNCTION 0x413E70
void blood_light(int a1)
{
    int i;

    if (g_blood_drawn != g_blood_at) {
        for (i = 0; i < 6; i++) {
            if (i == g_blood_at) {
                g_blood_plain[i].on = 0;
                g_blood_lit[i].on = 1;
            } else {
                g_blood_plain[i].on = 1;
                g_blood_lit[i].on = 0;
            }
        }
        g_blood_now = g_blood_at;
        if (a1) blood_redraw();
        g_blood_drawn = g_blood_at;
    }
}

// FUNCTION 0x413EE0
void blood_mouse(void)
{
    int n, m, i;

    n = g_mouse_x;
    m = g_mouse_y;
    if (n != g_blood_mx || m != g_blood_my) {
        g_blood_mx = n;
        g_blood_my = m;
        for (i = 0, g_blood_at = -1; i < 6; i++) {
            if (n >= g_blood_plain[i].x - 2 && n <= g_blood_plain[i].w + g_blood_plain[i].x + 2 && m >= g_blood_plain[i].y - 2 && m <= g_blood_plain[i].h + g_blood_plain[i].y + 2) {
                g_blood_at = i;
                return;
            }
        }
        return;
    }
}

// FUNCTION 0x413F60
void blood_keys(void)
{
    int x;

    if (g_up & 1) {
        sound_play(3, 0);
        if (g_blood_at == -1) {
            g_blood_col_types = 0;
            g_blood_col_words = 0;
            g_blood_row = 0;
            g_blood_at = g_blood_grid[0][0];
        } else {
            g_blood_row = g_blood_grid_y[g_blood_at];
            if (g_blood_row == 1) g_blood_col_words = g_blood_grid_x[g_blood_at];
            else g_blood_col_types = g_blood_grid_x[g_blood_at];
            while (1) {
                g_blood_row--;
                if (g_blood_row < 0) g_blood_row = 1;
                if (g_blood_row == 1) {
                    if (g_blood_grid[1][g_blood_col_words] != -1) {
                        g_blood_at = g_blood_grid[1][g_blood_col_words];
                        break;
                    }
                } else {
                    if (g_blood_grid[g_blood_row][g_blood_col_types] != -1) {
                        g_blood_at = g_blood_grid[g_blood_row][g_blood_col_types];
                        break;
                    }
                }
            }
        }
    }
    if (g_up & 4) {
        sound_play(3, 0);
        if (g_blood_at == -1) {
            g_blood_col_types = 0;
            g_blood_col_words = 0;
            g_blood_row = 0;
            g_blood_at = g_blood_grid[0][0];
        } else {
            g_blood_row = g_blood_grid_y[g_blood_at];
            if (g_blood_row == 1) g_blood_col_words = g_blood_grid_x[g_blood_at];
            else g_blood_col_types = g_blood_grid_x[g_blood_at];
            while (1) {
                g_blood_row++;
                if (g_blood_row > 1) g_blood_row = 0;
                if (g_blood_row == 1) {
                    if (g_blood_grid[1][g_blood_col_words] != -1) {
                        g_blood_at = g_blood_grid[1][g_blood_col_words];
                        break;
                    }
                } else {
                    if (g_blood_grid[g_blood_row][g_blood_col_types] != -1) {
                        g_blood_at = g_blood_grid[g_blood_row][g_blood_col_types];
                        break;
                    }
                }
            }
        }
    }
    if (g_up & 8) {
        sound_play(3, 0);
        if (g_blood_at == -1) {
            g_blood_col_types = 0;
            g_blood_col_words = 0;
            g_blood_row = 0;
            g_blood_at = g_blood_grid[0][0];
        } else {
            g_blood_row = g_blood_grid_y[g_blood_at];
            x = g_blood_grid_x[g_blood_at];
            if (g_blood_row == 1) {
                do {
                    x--;
                    if (x < 0) x = 1;
                } while (g_blood_grid[1][x] == -1);
                g_blood_col_words = x;
                g_blood_at = g_blood_grid[1][x];
            } else {
                do {
                    x--;
                    if (x < 0) x = 3;
                } while (g_blood_grid[g_blood_row][x] == -1);
                g_blood_col_types = x;
                g_blood_at = g_blood_grid[g_blood_row][x];
            }
        }
    }
    if (g_up & 2) {
        sound_play(3, 0);
        if (g_blood_at == -1) {
            g_blood_col_types = 0;
            g_blood_col_words = 0;
            g_blood_row = 0;
            g_blood_at = g_blood_grid[0][0];
        } else {
            g_blood_row = g_blood_grid_y[g_blood_at];
            x = g_blood_grid_x[g_blood_at];
            if (g_blood_row == 1) {
                do {
                    x++;
                    if (x > 1) x = 0;
                } while (g_blood_grid[1][x] == -1);
                g_blood_col_words = x;
                g_blood_at = g_blood_grid[1][x];
            } else {
                do {
                    x++;
                    if (x > 3) x = 0;
                } while (g_blood_grid[g_blood_row][x] == -1);
                g_blood_col_types = x;
                g_blood_at = g_blood_grid[g_blood_row][x];
            }
        }
    }
}

// FUNCTION 0x414240
int blood_wait(void)
{
    g_blood_at = -1;
    g_blood_drawn = -1;
    while (1) {
        win_idle();
        input_take(&g_held, &g_down, &g_up);
        blood_mouse();
        blood_keys();
        blood_light(1);
        if ((g_up & 32) && g_blood_at != -1) break;
    }
    sound_play(0, 0);
    if (g_blood_at == 1) g_blood_answer = -1;
    else if (g_blood_at == 0) g_blood_answer = 0;
    else g_blood_answer = g_blood_at - 2;
    return g_blood_answer;
}

// FUNCTION 0x4142D0
int blood_run(void)
{
    int n;

    blood_clear();
    blood_make();
    g_blood_shown = 1;
    g_blood_now = -1;
    g_blood_col_types = 0;
    g_blood_col_words = 0;
    g_blood_row = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
    n = blood_wait();
    g_blood_shown = 0;
    blood_free();
    return n;
}

// FUNCTION 0x414330
void sum_clear(void)
{
    layer_init_n(&g_sum_titles_pics[0], 2);
    layer_init_n(&g_sum_plain[0], 8);
    layer_init_n(&g_sum_lit[0], 8);
    g_sum_shown = 0;
}

// FUNCTION 0x414370
void sum_free(void)
{
    layer_free_n(&g_sum_titles_pics[0], 2);
    layer_free_n(&g_sum_plain[0], 8);
    layer_free_n(&g_sum_lit[0], 8);
    g_sum_shown = 0;
}

// FUNCTION 0x4143B0
void sum_make(char *name0, char *name1, char *name2, char *name3, int month, int day)
{
    int i, w;
    char s[8][40];

    for (i = 0; i < 2; i++) {
        w = (str_size(g_sum_titles[i]) >> 1) * 24;
        layer_alloc(w, 24, &g_sum_titles_pics[i]);
        g_sum_titles_pics[i].on = 1;
        g_sum_titles_pics[i].x = (640 - w) >> 1;
        g_sum_titles_pics[i].y = g_sum_titles_y[i];
        text_draw(g_sum_titles[i], 0, 0, 1, 2, 24, &g_sum_titles_pics[i], 1);
    }
    str_format(s[2], "%s%s", g_sum_words[2], name0);
    str_format(s[3], "%s%s", g_sum_words[3], name1);
    str_format(s[4], "%s%s", g_sum_words[4], name2);
    str_format(s[5], "%s%s", g_sum_words[5], name3);
    str_format(s[6], "%s%s", g_sum_words[6], g_sign_names[month]);
    str_format(s[7], t_fmt_blood, g_sum_words[7], g_sum_blood[day]);
    for (i = 0; i < 8; i++) {
        if (i < 2) {
            w = (str_size(g_sum_words[i]) >> 1) * 24;
            layer_alloc(w, 24, &g_sum_plain[i]);
            layer_alloc(w, 24, &g_sum_lit[i]);
            g_sum_plain[i].on = 1;
            g_sum_plain[i].x = g_sum_lit[i].x = g_sum_x[i];
            g_sum_plain[i].y = g_sum_lit[i].y = g_sum_y[i];
            text_draw(g_sum_words[i], 0, 0, 1, 2, 24, &g_sum_plain[i], 1);
            text_draw(g_sum_words[i], 0, 0, 3, 2, 24, &g_sum_lit[i], 1);
        } else {
            layer_alloc(288, 24, &g_sum_plain[i]);
            layer_alloc(288, 24, &g_sum_lit[i]);
            g_sum_plain[i].on = 1;
            g_sum_plain[i].x = g_sum_lit[i].x = 176;
            g_sum_plain[i].y = g_sum_lit[i].y = g_sum_y[i];
            text_draw(s[i], 0, 0, 1, 2, 24, &g_sum_plain[i], 1);
            text_draw(s[i], 0, 0, 3, 2, 24, &g_sum_lit[i], 1);
        }
    }
}

// FUNCTION 0x414670
void sum_draw(void)
{
    if (g_sum_shown) {
        layer_show_n(&g_sum_titles_pics[0], 2);
        layer_show_n(&g_sum_plain[0], 8);
        layer_show_n(&g_sum_lit[0], 8);
    }
}

// FUNCTION 0x4146B0
void sum_redraw(void)
{
    if (g_sum_drawn != -1) {
        frame_show(g_sum_plain[g_sum_drawn].x - 2, g_sum_plain[g_sum_drawn].y - 2, g_sum_plain[g_sum_drawn].w + g_sum_plain[g_sum_drawn].x + 2, g_sum_plain[g_sum_drawn].h + g_sum_plain[g_sum_drawn].y + 2, 1, 0);
    }
    if (g_sum_at != -1) {
        frame_show(g_sum_plain[g_sum_at].x - 2, g_sum_plain[g_sum_at].y - 2, g_sum_plain[g_sum_at].w + g_sum_plain[g_sum_at].x + 2, g_sum_plain[g_sum_at].h + g_sum_plain[g_sum_at].y + 2, 1, 0);
    }
}

// FUNCTION 0x414750
void sum_light(int a1)
{
    int i;

    if (g_sum_drawn != g_sum_at) {
        for (i = 0; i < 8; i++) {
            if (i == g_sum_at) {
                g_sum_plain[i].on = 0;
                g_sum_lit[i].on = 1;
            } else {
                g_sum_plain[i].on = 1;
                g_sum_lit[i].on = 0;
            }
        }
        g_sum_now = g_sum_at;
        if (a1) sum_redraw();
        g_sum_drawn = g_sum_at;
    }
}

// FUNCTION 0x4147C0
void sum_mouse(void)
{
    int n, m, i;

    n = g_mouse_x;
    m = g_mouse_y;
    if (n != g_sum_mx || m != g_sum_my) {
        g_sum_mx = n;
        g_sum_my = m;
        for (i = 0, g_sum_at = -1; i < 8; i++) {
            if (n >= g_sum_plain[i].x - 2 && n <= g_sum_plain[i].w + g_sum_plain[i].x + 2 && m >= g_sum_plain[i].y - 2 && m <= g_sum_plain[i].h + g_sum_plain[i].y + 2) {
                g_sum_at = i;
                return;
            }
        }
        return;
    }
}

// FUNCTION 0x414840
void sum_keys(void)
{
    if (g_up & 1) {
        sound_play(3, 0);
        if (g_sum_at == -1) {
            g_sum_col_lines = 0;
            g_sum_col_words = 0;
            g_sum_row = 0;
            g_sum_at = g_sum_grid[0][0];
        } else {
            g_sum_row = g_sum_grid_y[g_sum_at];
            if (g_sum_row == 6) g_sum_col_words = g_sum_grid_x[g_sum_at];
            else g_sum_col_lines = g_sum_grid_x[g_sum_at];
            while (1) {
                g_sum_row--;
                if (g_sum_row < 0) g_sum_row = 6;
                if (g_sum_row == 6) {
                    if (g_sum_grid[6][g_sum_col_words] != -1) {
                        g_sum_at = g_sum_grid[6][g_sum_col_words];
                        break;
                    }
                } else {
                    if (g_sum_grid[g_sum_row][g_sum_col_lines] != -1) {
                        g_sum_at = g_sum_grid[g_sum_row][g_sum_col_lines];
                        break;
                    }
                }
            }
        }
    }
    if (g_up & 4) {
        sound_play(3, 0);
        if (g_sum_at == -1) {
            g_sum_col_lines = 0;
            g_sum_col_words = 0;
            g_sum_row = 0;
            g_sum_at = g_sum_grid[0][0];
        } else {
            g_sum_row = g_sum_grid_y[g_sum_at];
            if (g_sum_row == 6) g_sum_col_words = g_sum_grid_x[g_sum_at];
            else g_sum_col_lines = g_sum_grid_x[g_sum_at];
            while (1) {
                g_sum_row++;
                if (g_sum_row > 6) g_sum_row = 0;
                if (g_sum_row == 6) {
                    if (g_sum_grid[6][g_sum_col_words] != -1) {
                        g_sum_at = g_sum_grid[6][g_sum_col_words];
                        break;
                    }
                } else {
                    if (g_sum_grid[g_sum_row][g_sum_col_lines] != -1) {
                        g_sum_at = g_sum_grid[g_sum_row][g_sum_col_lines];
                        break;
                    }
                }
            }
        }
    }
    if (g_up & 8) {
        sound_play(3, 0);
        if (g_sum_at == -1) {
            g_sum_col_lines = 0;
            g_sum_col_words = 0;
            g_sum_row = 0;
            g_sum_at = g_sum_grid[0][0];
        } else {
            g_sum_row = g_sum_grid_y[g_sum_at];
            if (g_sum_row == 6) {
                g_sum_col_words = g_sum_grid_x[g_sum_at];
                do {
                    g_sum_col_words--;
                    if (g_sum_col_words < 0) g_sum_col_words = 1;
                } while (g_sum_grid[6][g_sum_col_words] == -1);
                g_sum_at = g_sum_grid[6][g_sum_col_words];
            } else {
                g_sum_col_lines = g_sum_grid_x[g_sum_at];
                do {
                    g_sum_col_lines--;
                    if (g_sum_col_lines < 0) g_sum_col_lines = 0;
                } while (g_sum_grid[g_sum_row][g_sum_col_lines] == -1);
                g_sum_at = g_sum_grid[g_sum_row][g_sum_col_lines];
            }
        }
    }
    if (g_up & 2) {
        sound_play(3, 0);
        if (g_sum_at == -1) {
            g_sum_col_lines = 0;
            g_sum_col_words = 0;
            g_sum_row = 0;
            g_sum_at = g_sum_grid[0][0];
        } else {
            g_sum_row = g_sum_grid_y[g_sum_at];
            if (g_sum_row == 6) {
                g_sum_col_words = g_sum_grid_x[g_sum_at];
                do {
                    g_sum_col_words++;
                    if (g_sum_col_words > 1) g_sum_col_words = 0;
                } while (g_sum_grid[6][g_sum_col_words] == -1);
                g_sum_at = g_sum_grid[6][g_sum_col_words];
            } else {
                g_sum_col_lines = g_sum_grid_x[g_sum_at];
                do {
                    g_sum_col_lines++;
                    if (g_sum_col_lines > 0) g_sum_col_lines = 0;
                } while (g_sum_grid[g_sum_row][g_sum_col_lines] == -1);
                g_sum_at = g_sum_grid[g_sum_row][g_sum_col_lines];
            }
        }
    }
}

// FUNCTION 0x414B20
int sum_wait(void)
{
    g_sum_at = -1;
    g_sum_drawn = -1;
    while (1) {
        win_idle();
        input_take(&g_held, &g_down, &g_up);
        sum_mouse();
        sum_keys();
        sum_light(1);
        if ((32 & g_up) && g_sum_at != -1) break;
        continue;
    }
    sound_play(0, 0);
    return g_sum_at;
}

// FUNCTION 0x414B90
int sum_run(ADDR a1, ADDR a2, ADDR a3, ADDR a4, int a5, int a6)
{
    int n, m, x;

    if (a5 >= 0) {
        n = a5;
        if (n >= 12) n = 0;
    } else {
        n = 0;
    }
    if (a6 >= 0) {
        m = a6;
        if (m >= 4) m = 0;
    } else {
        m = 0;
    }
    sum_clear();
    sum_make(a1, a2, a3, a4, n, m);
    g_sum_shown = 1;
    g_sum_now = -1;
    g_sum_col_lines = 0;
    g_sum_col_words = 0;
    g_sum_row = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
    x = sum_wait();
    g_sum_shown = 0;
    sum_free();
    return x;
}

// FUNCTION 0x414C30
void birth_clear(void)
{
    layer_init_n(&g_birth_title_pic, 1);
    layer_init_n(&g_birth_words_plain[0], 2);
    layer_init_n(&g_birth_words_lit[0], 2);
    layer_init_n(&g_birth_signs_plain[0], 12);
    layer_init_n(&g_birth_signs_lit[0], 12);
    layer_init_n(&g_birth_spans_plain[0], 12);
    layer_init_n(&g_birth_spans_lit[0], 12);
    g_birth_shown = 0;
}

// FUNCTION 0x414CB0
void birth_free(void)
{
    layer_free_n(&g_birth_title_pic, 1);
    layer_free_n(&g_birth_words_plain[0], 2);
    layer_free_n(&g_birth_words_lit[0], 2);
    layer_free_n(&g_birth_signs_plain[0], 12);
    layer_free_n(&g_birth_signs_lit[0], 12);
    layer_free_n(&g_birth_spans_plain[0], 12);
    layer_free_n(&g_birth_spans_lit[0], 12);
    g_birth_shown = 0;
}

// FUNCTION 0x414D30
void birth_make(void)
{
    int i, w;

    for (i = 0; i < 1; i++) {
        w = (str_size(g_birth_title[i]) >> 1) * 24;
        layer_alloc(w, 24, &g_birth_title_pic[i]);
        g_birth_title_pic[i].on = 1;
        g_birth_title_pic[i].x = (640 - w) >> 1;
        g_birth_title_pic[i].y = g_birth_title_y[i];
        text_draw(g_birth_title[i], 0, 0, 1, 2, 24, &g_birth_title_pic[i], 1);
    }
    for (i = 0; i < 2; i++) {
        w = (str_size(g_birth_words[i]) >> 1) * 24;
        layer_alloc(w, 24, &g_birth_words_plain[i]);
        layer_alloc(w, 24, &g_birth_words_lit[i]);
        g_birth_words_plain[i].on = 1;
        g_birth_words_plain[i].x = g_birth_words_lit[i].x = g_birth_words_x[i];
        g_birth_words_plain[i].y = g_birth_words_lit[i].y = g_birth_words_y[i];
        text_draw(g_birth_words[i], 0, 0, 1, 2, 24, &g_birth_words_plain[i], 1);
        text_draw(g_birth_words[i], 0, 0, 3, 2, 24, &g_birth_words_lit[i], 1);
    }
    for (i = 0; i < 12; i++) {
        w = (str_size(g_sign_names[i]) >> 1) * 24;
        layer_alloc(w, 24, &g_birth_signs_plain[i]);
        layer_alloc(w, 24, &g_birth_signs_lit[i]);
        g_birth_signs_plain[i].on = 1;
        g_birth_signs_plain[i].x = g_birth_signs_lit[i].x = g_birth_signs_x[i];
        g_birth_signs_plain[i].y = g_birth_signs_lit[i].y = g_birth_signs_y[i];
        text_draw(g_sign_names[i], 0, 0, 1, 2, 24, &g_birth_signs_plain[i], 1);
        text_draw(g_sign_names[i], 0, 0, 3, 2, 24, &g_birth_signs_lit[i], 1);
        w = (str_size(g_birth_spans[i]) >> 1) * 16;
        layer_alloc(w, 16, &g_birth_spans_plain[i]);
        layer_alloc(w, 16, &g_birth_spans_lit[i]);
        g_birth_spans_plain[i].on = 1;
        g_birth_spans_plain[i].x = g_birth_spans_lit[i].x = g_birth_signs_x[i] + 80;
        g_birth_spans_plain[i].y = g_birth_spans_lit[i].y = g_birth_signs_y[i] + 4;
        text_draw(g_birth_spans[i], 0, 0, 1, 2, 16, &g_birth_spans_plain[i], 1);
        text_draw(g_birth_spans[i], 0, 0, 3, 2, 16, &g_birth_spans_lit[i], 1);
    }
}

// FUNCTION 0x414FC0
void birth_draw(void)
{
    if (g_birth_shown) {
        layer_show_n(&g_birth_title_pic, 1);
        layer_show_n(&g_birth_words_plain[0], 2);
        layer_show_n(&g_birth_words_lit[0], 2);
        layer_show_n(&g_birth_signs_plain[0], 12);
        layer_show_n(&g_birth_signs_lit[0], 12);
        layer_show_n(&g_birth_spans_plain[0], 12);
        layer_show_n(&g_birth_spans_lit[0], 12);
    }
}

// FUNCTION 0x415040
void birth_redraw(int a1, int a2)
{
    if (a1 == -1 || a2 == -1) return;
    switch (a1) {
    case 1:
        frame_show(g_birth_signs_plain[a2].x - 2, g_birth_signs_plain[a2].y - 2, g_birth_signs_plain[a2].x + 262, g_birth_signs_plain[a2].y + 26, 1, 0);
        return;
    case 0:
        frame_show(g_birth_words_plain[a2].x - 2, g_birth_words_plain[a2].y - 2, g_birth_words_plain[a2].w + g_birth_words_plain[a2].x + 2, g_birth_words_plain[a2].h + g_birth_words_plain[a2].y + 2, 1, 0);
        break;
    }
}

// FUNCTION 0x4150E0
void birth_light(int a1)
{
    int m, n, x, i, k;

    n = g_birth_part;
    m = g_birth_drawn;
    x = g_birth_at;
    if (m != x || g_birth_part_drawn != n) {
        for (i = 0; i < 2; i++) {
            if (n || i != x) {
                g_birth_words_plain[i].on = 1;
                g_birth_words_lit[i].on = 0;
            } else {
                g_birth_words_plain[i].on = 0;
                g_birth_words_lit[i].on = 1;
            }
        }
        for (k = 0; k < 12; k++) {
            if (n != 1 || k != x) {
                g_birth_signs_plain[k].on = 1;
                g_birth_signs_lit[k].on = 0;
                g_birth_spans_plain[k].on = 1;
                g_birth_spans_lit[k].on = 0;
            } else {
                g_birth_signs_plain[k].on = 0;
                g_birth_signs_lit[k].on = 1;
                g_birth_spans_plain[k].on = 0;
                g_birth_spans_lit[k].on = 1;
            }
        }
        g_birth_now = x;
        if (a1) {
            birth_redraw(g_birth_part_drawn, m);
            birth_redraw(g_birth_part, g_birth_at);
            x = g_birth_at;
            n = g_birth_part;
        }
        g_birth_part_drawn = n;
        g_birth_drawn = x;
    }
}

// FUNCTION 0x4151E0
void birth_mouse(void)
{
    int i, x, y;

    x = g_mouse_x;
    y = g_mouse_y;
    if (x != g_birth_mx || y != g_birth_my) {
        g_birth_mx = x;
        g_birth_my = y;
        g_birth_part = -1;
        g_birth_at = -1;
        for (i = 0; i < 2; i++) {
            if (x >= g_birth_words_plain[i].x - 2 && x <= g_birth_words_plain[i].w + g_birth_words_plain[i].x + 2 && y >= g_birth_words_plain[i].y - 2 && y <= g_birth_words_plain[i].h + g_birth_words_plain[i].y + 2) {
                g_birth_part = 0;
                g_birth_at = i;
                break;
            }
        }
        if (g_birth_at == -1) {
            for (i = 0; i < 12; i++) {
                if (x >= g_birth_signs_plain[i].x - 2 && x <= g_birth_signs_plain[i].x + 262 && y >= g_birth_signs_plain[i].y - 2 && y <= g_birth_signs_plain[i].y + 26) {
                    g_birth_part = 1;
                    g_birth_at = i;
                    break;
                }
            }
        }
    }
}

// FUNCTION 0x4152D0
int f_4152d0(void)
{
    int n = -1;

    switch (g_birth_part) {
    case 1:
        n = g_birth_grid_signs[g_birth_rows[1]][g_birth_cols[1]];
        if (n == -1) {
            n = g_birth_grid_signs[0][0];
            g_birth_cols[1] = 0;
            g_birth_rows[1] = 0;
        }
        break;
    case 0:
        n = g_birth_grid_words[g_birth_rows[0]][g_birth_cols[0]];
        if (n == -1) {
            n = g_birth_grid_words[0][0];
            g_birth_cols[0] = 0;
            g_birth_rows[0] = 0;
        }
        break;
    }
    return n;
}

// FUNCTION 0x415340
void birth_keys(void)
{
    int k;

    if (g_up & 15) {
        sound_play(3, 0);
        if (g_birth_at == -1) {
            g_birth_rows[1] = g_birth_cols[1] = 0;
            g_birth_part = 1;
            g_birth_at = g_birth_grid_signs[0][0];
            return;
        }
        switch (g_birth_part) {
        case 1:
            g_birth_cols[1] = g_birth_signs_col[g_birth_now];
            g_birth_rows[1] = g_birth_signs_row[g_birth_now];
            if (g_up & 1) {
                while (1) {
                    g_birth_rows[1]--;
                    if (g_birth_rows[1] < 0) {
                        g_birth_part = g_birth_rows[1] = 0;
                        g_birth_at = f_4152d0();
                        return;
                    }
                    k = g_birth_cols[1];
                    if (g_birth_grid_signs[g_birth_rows[1]][k] != -1) {
                        g_birth_at = g_birth_grid_signs[g_birth_rows[1]][g_birth_cols[1]];
                        return;
                    }
                }
            } else if (g_up & 4) {
                while (1) {
                    g_birth_rows[1]++;
                    if (g_birth_rows[1] >= 6) {
                        g_birth_rows[1] = 5;
                        g_birth_part = 0;
                        g_birth_at = f_4152d0();
                        return;
                    } else {
                        k = g_birth_cols[1];
                        if (g_birth_grid_signs[g_birth_rows[1]][k] != -1) {
                            g_birth_at = g_birth_grid_signs[g_birth_rows[1]][g_birth_cols[1]];
                            return;
                        }
                    }
                }
            } else if (g_up & 8) {
                do {
                    g_birth_cols[1]--;
                    if (g_birth_cols[1] < 0) {
                        g_birth_cols[1] = 1;
                    }
                } while (g_birth_grid_signs[g_birth_rows[1]][g_birth_cols[1]] == -1);
                g_birth_at = g_birth_grid_signs[g_birth_rows[1]][g_birth_cols[1]];
            } else if (g_up & 2) {
                do {
                    g_birth_cols[1]++;
                    if (g_birth_cols[1] >= 2) {
                        g_birth_cols[1] = 0;
                    }
                } while (g_birth_grid_signs[g_birth_rows[1]][g_birth_cols[1]] == -1);
                g_birth_at = g_birth_grid_signs[g_birth_rows[1]][g_birth_cols[1]];
            }
            break;
        case 0:
            g_birth_cols[0] = g_birth_words_col[g_birth_now];
            g_birth_rows[0] = g_birth_words_row[g_birth_now];
            if (g_up & 1) {
                g_birth_part = 1;
                g_birth_rows[1] = 5;
                g_birth_at = f_4152d0();
            } else if (g_up & 4) {
                g_birth_part = 1;
                g_birth_rows[1] = 0;
                g_birth_at = f_4152d0();
            } else if (g_up & 8) {
                do {
                    g_birth_cols[0]--;
                    if (g_birth_cols[0] < 0) {
                        g_birth_cols[0] = 1;
                    }
                } while (g_birth_grid_words[g_birth_rows[0]][g_birth_cols[0]] == -1);
                g_birth_at = g_birth_grid_words[g_birth_rows[0]][g_birth_cols[0]];
            } else if (g_up & 2) {
                do {
                    g_birth_cols[0]++;
                    if (g_birth_cols[0] >= 2) {
                        g_birth_cols[0] = 0;
                    }
                } while (g_birth_grid_words[g_birth_rows[0]][g_birth_cols[0]] == -1);
                g_birth_at = g_birth_grid_words[g_birth_rows[0]][g_birth_cols[0]];
            }
            break;
        }
    }
}

// FUNCTION 0x415570
int birth_wait(void)
{
    int done = 0;

    g_birth_at = -1;
    g_birth_drawn = -1;
    while (1) {
        if (done) break;
        win_idle();
        input_take(&g_held, &g_down, &g_up);
        birth_mouse();
        birth_keys();
        birth_light(1);
        if ((g_up & 32) == 0 || g_birth_at == -1) continue;
        sound_play(0, 0);
        switch (g_birth_part) {
        case 1:
            g_birth_answer = g_birth_at;
            done = 1;
            break;
        case 0:
            switch (g_birth_at) {
            case 1:
                g_birth_answer = -1;
                done = 1;
                break;
            case 0:
                g_birth_answer = 0;
                done = 1;
                break;
            }
            break;
        }
        continue;
    }
    return g_birth_answer;
}

// FUNCTION 0x415630
int birth_run(void)
{
    int n, i;

    birth_clear();
    birth_make();
    g_birth_now = -1;
    g_birth_part = -1;
    for (i = 0; i < 2; i++)
        g_birth_rows[i] = 0;
    for (i = 0; i < 2; i++)
        g_birth_cols[i] = 0;
    g_birth_shown = 1;
    frame_show(-1, 0, 0, 0, 1, 0);
    n = birth_wait();
    g_birth_shown = 0;
    birth_free();
    return n;
}
