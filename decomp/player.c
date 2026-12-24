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
// SYMBOL 0x451B50 g_451b50
// SYMBOL 0x451B54 g_451b54
// SYMBOL 0x451B58 g_451b58
// SYMBOL 0x451B60 g_451b60
// SYMBOL 0x451B98 g_451b98
// SYMBOL 0x451BD0 g_451bd0
// SYMBOL 0x451BD4 g_451bd4
// SYMBOL 0x451BD8 g_451bd8
// SYMBOL 0x451CB0 g_451cb0
// SYMBOL 0x451CD0 g_451cd0
// SYMBOL 0x451CEC g_451cec
// SYMBOL 0x451CF0 g_451cf0
// SYMBOL 0x451D24 g_451d24
// SYMBOL 0x451D38 g_451d38
// SYMBOL 0x451EC0 g_451ec0
// SYMBOL 0x452058 g_452058
// SYMBOL 0x452074 g_452074
// SYMBOL 0x452120 g_452120
// SYMBOL 0x4524C0 g_4524c0
// SYMBOL 0x452868 g_452868
// SYMBOL 0x45288C g_45288c
// SYMBOL 0x452898 g_452898
// SYMBOL 0x45289C g_45289c
// SYMBOL 0x4528A0 g_4528a0
// SYMBOL 0x4528A4 g_4528a4
// SYMBOL 0x4528A8 g_4528a8
// SYMBOL 0x452950 g_452950
// SYMBOL 0x4529F8 g_4529f8
// SYMBOL 0x4529FC g_4529fc
// SYMBOL 0x452A00 g_452a00
// SYMBOL 0x452A04 g_452a04
// SYMBOL 0x452A08 g_452a08
// SYMBOL 0x452A10 g_452a10
// SYMBOL 0x452A2C g_452a2c
// SYMBOL 0x452A30 g_452a30
// SYMBOL 0x452A34 g_452a34
// SYMBOL 0x452A38 g_452a38
// SYMBOL 0x452A3C g_452a3c
// SYMBOL 0x452A40 g_452a40
// SYMBOL 0x452A48 g_452a48
// SYMBOL 0x452B28 g_452b28
// SYMBOL 0x452C08 g_452c08
// SYMBOL 0x452C0C g_452c0c
// SYMBOL 0x452C10 g_452c10
// SYMBOL 0x452C18 g_452c18
// SYMBOL 0x452C50 g_452c50
// SYMBOL 0x452C58 g_452c58
// SYMBOL 0x452C60 g_452c60
// SYMBOL 0x452C68 g_452c68
// SYMBOL 0x452C6C g_452c6c
// SYMBOL 0x452C70 g_452c70
// SYMBOL 0x452C74 g_452c74
// SYMBOL 0x452C78 g_452c78
// SYMBOL 0x452CB0 g_452cb0
// SYMBOL 0x452CB8 g_452cb8
// SYMBOL 0x452CF0 g_452cf0
// SYMBOL 0x452E40 g_452e40
// SYMBOL 0x452F90 g_452f90
// SYMBOL 0x4530E0 g_4530e0
// SYMBOL 0x453230 g_453230
// SYMBOL 0x453234 g_453234
// SYMBOL 0x453238 g_453238
// SYMBOL 0x453240 g_453240
// SYMBOL 0x45325C g_45325c

void sum_keys(void);
int birth_run(void);
void kana_clear(void);
void kana_free(void);
void kana_make(void);
void kana_draw(void);
int kana_run(int, int);
extern int g_yesno_title[];
extern int g_yesno_title_y[];
extern int g_yesno_words[];
extern int g_yesno_words_y[];
extern int g_star_from[];
extern int g_blood_title[];
extern int g_blood_title_y[];
extern int g_blood_words[];
extern int g_blood_x[];
extern int g_blood_y[];
extern int g_blood_grid_x[];
extern int g_blood_grid_y[];
extern int g_birth_title_y[];
extern int g_birth_words_x[];
extern int g_birth_words_y[];
extern int g_birth_signs_x[];
extern int g_birth_signs_y[];
static int g_451b50;
static int g_451b54;
static int g_451b58;
static Layer g_451b60[2];
static Layer g_451b98[2];
static int g_451bd0;
static int g_451bd4;
static TextBox g_451bd8;
static Layer g_451cb0[1];
static Layer g_451cd0;
static int g_451cec;
static Pict g_451cf0;
static int g_451d24;
static Layer g_451d38[14];
static Layer g_451ec0[14];
static Layer g_452058;
static int g_452074;
static Layer g_452120[33];
static Layer g_4524c0[33];
static Layer g_452868;
static int g_45288c;
static int g_452898;
static int g_45289c;
static int g_4528a0;
static int g_4528a4;
static Layer g_4528a8[6];
static Layer g_452950[6];
static int g_4529f8;
static int g_4529fc;
static int g_452a00;
static int g_452a04;
static int g_452a08;
static Layer g_452a10[1];
static int g_452a2c;
static int g_452a34;
static int g_452a38;
static int g_452a3c;
static int g_452a40;
static int g_452c0c, g_452c08, g_452a30;
extern int g_sum_grid[][1], g_sum_grid_x[], g_sum_grid_y[];
static int g_452c10;
static int g_452c50;
static int g_452c58[2];
static int g_452c60[2];
extern int g_452c68;
static int g_452c6c;
static int g_452c70;
static int g_452c74;
static int g_452cb0;
static int g_453230;
static int g_453234;
static int g_453238;
static int g_45325c;
extern BYTE g_down;
extern char *g_first_names[];
extern BYTE g_held;
extern int g_mouse_x;
extern int g_mouse_y;
extern int g_part;
extern BYTE g_up;
void input_take(BYTE *held, BYTE *down, BYTE *up);
extern int g_blood_grid[][4];
static Layer g_452c18[2], g_452b28[8], g_452a48[8];
extern char *g_sum_titles[2], *g_sum_words[8], *g_sign_names[12], *g_birth_title[1], *g_birth_words[2], *g_birth_spans[12];
extern int g_sum_titles_y[2], g_sum_blood[4], g_sum_x[8], g_sum_y[8];
static Layer g_453240[1], g_452cb8[2], g_452c78[2], g_4530e0[12], g_452f90[12], g_452e40[12], g_452cf0[12];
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
int sum_run(int a1, int a2, int a3, int a4, int a5, int a6);
void birth_clear(void);
void birth_free(void);
void birth_draw(void);
// SYMBOL 0x440F88 g_birth_words_col
// SYMBOL 0x440FC0 g_birth_signs_col
// SYMBOL 0x440FF0 g_birth_signs_row
// SYMBOL 0x453260 g_453260
extern int g_birth_words_col[], g_birth_signs_col[], g_birth_signs_row[], g_453260[];


// FUNCTION 0x4130E0
void yesno_clear(void)
{
    layer_init(&g_451cd0);
    layer_init_n(&g_451cb0, 1);
    layer_init_n(&g_451b98[0], 2);
    layer_init_n(&g_451b60[0], 2);
    g_451bd0 = 0;
}

// FUNCTION 0x413130
void yesno_free(void)
{
    layer_free(&g_451cd0);
    layer_free_n(&g_451cb0, 1);
    layer_free_n(&g_451b98[0], 2);
    layer_free_n(&g_451b60[0], 2);
    g_451bd0 = 0;
}

// FUNCTION 0x413180
void yesno_make(int a1)
{
    int i, k, n, m;

    layer_alloc(520, 308, &g_451cd0);
    g_451cd0.on = 1;
    g_451cd0.x = 60;
    g_451cd0.y = 80;
    box_reset(&g_451bd8, 24, 0, 1, 2, 4, 2, 19, 10);
    box_set(&g_451bd8, a1, 0, 0, &g_451cd0, 0, 1);
    talk_text(&g_451bd8);
    for (i = 0; i < 1; i++) {
        n = str_size(g_yesno_title[i]);
        layer_alloc((n >> 1) * 24, 24, &g_451cb0[i]);
        g_451cb0[i].on = 1;
        g_451cb0[i].x = ((-(n >> 1) * 24 + 640) >> 1);
        g_451cb0[i].y = g_yesno_title_y[i];
        text_draw(g_yesno_title[i], 0, 0, 1, 2, 24, &g_451cb0[i], 1);
    }
    for (k = 0; k < 2; k++) {
        m = str_size(g_yesno_words[k]);
        layer_alloc((m >> 1) * 24, 24, &g_451b98[k]);
        layer_alloc((m >> 1) * 24, 24, &g_451b60[k]);
        g_451b98[k].on = 1;
        g_451b60[k].x = ((-(m >> 1) * 24 + 640) >> 1);
        g_451b98[k].x = g_451b60[k].x;
        g_451b60[k].y = g_yesno_words_y[k];
        g_451b98[k].y = g_451b60[k].y;
        text_draw(g_yesno_words[k], 0, 0, 1, 2, 24, &g_451b98[k], 1);
        text_draw(g_yesno_words[k], 0, 0, 3, 2, 24, &g_451b60[k], 1);
    }
}

// FUNCTION 0x413330
void yesno_draw(void)
{
    if (g_451bd0) {
        layer_show(&g_451cd0);
        layer_show_n(&g_451cb0, 1);
        layer_show_n(&g_451b98[0], 2);
        layer_show_n(&g_451b60[0], 2);
    }
}

// FUNCTION 0x413380
void yesno_redraw(void)
{
    if (g_451cec != -1) {
        frame_show(g_451b98[g_451cec].x - 2, g_451b98[g_451cec].y - 2, g_451b98[g_451cec].w + g_451b98[g_451cec].x + 2, g_451b98[g_451cec].h + g_451b98[g_451cec].y + 2, 1, 0);
    }
    if (g_451b50 != -1) {
        frame_show(g_451b98[g_451b50].x - 2, g_451b98[g_451b50].y - 2, g_451b98[g_451b50].w + g_451b98[g_451b50].x + 2, g_451b98[g_451b50].h + g_451b98[g_451b50].y + 2, 1, 0);
    }
}

// FUNCTION 0x413420
void yesno_light(int a1)
{
    int i;

    if (g_451cec != g_451b50) {
        for (i = 0; i < 2; i++) {
            if (i == g_451b50) {
                g_451b98[i].on = 0;
                g_451b60[i].on = 1;
            } else {
                g_451b98[i].on = 1;
                g_451b60[i].on = 0;
            }
        }
        g_451bd4 = g_451b50;
        if (a1) yesno_redraw();
        g_451cec = g_451b50;
    }
}

// FUNCTION 0x413490
void yesno_mouse(void)
{
    int n, m, i;

    n = g_mouse_x;
    m = g_mouse_y;
    if (n != g_451b54 || m != g_451b58) {
        g_451b54 = n;
        g_451b58 = m;
        for (i = 0, g_451b50 = -1; i < 2; i++) {
            if (n >= g_451b98[i].x - 2 && n <= g_451b98[i].w + g_451b98[i].x + 2 && m >= g_451b98[i].y - 2 && m <= g_451b98[i].h + g_451b98[i].y + 2) {
                g_451b50 = i;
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
        if (g_451b50 == -1) {
            g_451b50 = 0;
        } else {
            g_451b50--;
            if (g_451b50 < 0) g_451b50 = 1;
        }
    }
    if ((g_up & 4)) {
        sound_play(3, 0);
        if (g_451b50 != -1) {
            g_451b50++;
            if (g_451b50 > 1) g_451b50 = 0;
        } else {
            g_451b50 = 0;
        }
    }
}

// FUNCTION 0x413590
int yesno_wait(void)
{
    g_451b50 = -1;
    g_451cec = -1;
    while (1) {
        win_idle();
        input_take(&g_held, &g_down, &g_up);
        yesno_mouse();
        yesno_keys();
        yesno_light(1);
        if ((g_up & 32)) {
            if (g_451b50 != -1) {
                sound_play(0, 0);
                if (g_451b50 == 0) return 1;
                if (g_451b50 == 1) return 0;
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
int yesno_run(int a1)
{
    int n;

    yesno_clear();
    yesno_make(a1);
    g_451bd0 = 1;
    g_451bd4 = -1;
    frame_show(-1, 0, 0, 0, 1, 0);
    n = yesno_wait();
    g_451bd0 = 0;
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
    pict_clear(&g_451cf0);
    g_451d24 = 0;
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
    pict_free(&g_451cf0);
    g_451d24 = 0;
}

// FUNCTION 0x413710
void player_make(void)
{
    pict_load_n(&g_451cf0, "wasys2.pak", "n2s2g%03d.grp", 0, 1);
    g_451cf0.on = 1;
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 0, 0);
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 1, 0);
    pal_changed(0);
    kana_make();
}

// FUNCTION 0x413770
void player_draw(void)
{
    if (g_451d24) {
        pict_show(&g_451cf0);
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
int star_sign(int a1, int a2)
{
    int n;

    n = g_star_from[a1] + 5;
    if (a2) {
        if (a2 == 1) return n + 1;
        if (a2 == 2) return n + 1;
        if (a2 == 3) n--;
        return n;
    }
    return (n - 1);
}

// FUNCTION 0x4137E0
int player_run(void)
{
    int i, r, month, day, step, done, part;

    player_clear();
    player_make();
    part = g_part;
    g_part = 7;
    g_451d24 = 1;
    month = 0;
    day = 0;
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
                month = r;
                step = 5;
            } else {
                step = 3;
            }
            break;
        case 5:
            r = blood_run();
            if (r != -1) {
                day = r;
                step = 6;
            } else {
                step = 4;
            }
            break;
        case 6:
            while (1) {
                r = sum_run(g_game.names[0], g_game.names[1], g_game.names[2], g_game.names[3], month, day);
                if (r == 0) {
                    done = 1;
                    g_game.at_471748 = star_sign(month, day);
                    g_game.date.month = 4;
                    g_game.date.mday = 1;
                    g_game.at_471734 = month;
                    g_game.at_471738 = day;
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
                    if (r != -1) month = r;
                    break;
                case 7:
                    r = blood_run();
                    if (r != -1) day = r;
                    break;
                }
            }
            break;
        }
        if (done) break;
    }
    g_451d24 = 0;
    g_part = part;
    frame_show(-1, 0, 0, 0, 1, 0);
    player_free();
    return done;
}

// FUNCTION 0x413A60
void grid14_clear(void)
{
    layer_init_n(&g_452058, 1);
    layer_init_n(&g_451ec0[0], 14);
    layer_init_n(&g_451d38[0], 14);
    g_452074 = 0;
}

// FUNCTION 0x413AA0
void grid14_free(void)
{
    layer_free_n(&g_452058, 1);
    layer_free_n(&g_451ec0[0], 14);
    layer_free_n(&g_451d38[0], 14);
    g_452074 = 0;
}

// FUNCTION 0x413AE0
void grid14_draw(void)
{
    if (g_452074) {
        layer_show_n(&g_452058, 1);
        layer_show_n(&g_451ec0[0], 14);
        layer_show_n(&g_451d38[0], 14);
    }
}

// FUNCTION 0x413B20
void grid33_clear(void)
{
    layer_init_n(&g_452868, 1);
    layer_init_n(&g_4524c0[0], 33);
    layer_init_n(&g_452120[0], 33);
    g_45288c = 0;
}

// FUNCTION 0x413B60
void grid33_free(void)
{
    layer_free_n(&g_452868, 1);
    layer_free_n(&g_4524c0[0], 33);
    layer_free_n(&g_452120[0], 33);
    g_45288c = 0;
}

// FUNCTION 0x413BA0
void grid33_draw(void)
{
    if (g_45288c) {
        layer_show_n(&g_452868, 1);
        layer_show_n(&g_4524c0[0], 33);
        layer_show_n(&g_452120[0], 33);
    }
}

// FUNCTION 0x413BE0
void blood_clear(void)
{
    layer_init_n(&g_452a10, 1);
    layer_init_n(&g_452950[0], 6);
    layer_init_n(&g_4528a8[0], 6);
    g_4529f8 = 0;
}

// FUNCTION 0x413C20
void blood_free(void)
{
    layer_free_n(&g_452a10, 1);
    layer_free_n(&g_452950[0], 6);
    layer_free_n(&g_4528a8[0], 6);
    g_4529f8 = 0;
}

// FUNCTION 0x413C60
void blood_make(void)
{
    int w;
    int i, k;

    for (i = 0; i < 1; i++) {
        w = (str_size(g_blood_title[i]) >> 1) * 24;
        layer_alloc(w, 24, &g_452a10[i]);
        g_452a10[i].on = 1;
        g_452a10[i].x = ((640 - w) >> 1);
        g_452a10[i].y = g_blood_title_y[i];
        text_draw(g_blood_title[i], 0, 0, 1, 2, 24, &g_452a10[i], 1);
    }
    for (k = 0; k < 6; k++) {
        w = (str_size(g_blood_words[k]) >> 1) * 24;
        layer_alloc(w, 24, &g_452950[k]);
        layer_alloc(w, 24, &g_4528a8[k]);
        g_452950[k].on = 1;
        g_4528a8[k].x = g_blood_x[k];
        g_452950[k].x = g_4528a8[k].x;
        g_4528a8[k].y = g_blood_y[k];
        g_452950[k].y = g_4528a8[k].y;
        text_draw(g_blood_words[k], 0, 0, 1, 2, 24, &g_452950[k], 1);
        text_draw(g_blood_words[k], 0, 0, 3, 2, 24, &g_4528a8[k], 1);
    }
}

// FUNCTION 0x413D90
void blood_draw(void)
{
    if (g_4529f8) {
        layer_show_n(&g_452a10, 1);
        layer_show_n(&g_452950[0], 6);
        layer_show_n(&g_4528a8[0], 6);
    }
}

// FUNCTION 0x413DD0
void blood_redraw(void)
{
    if (g_452a2c != -1) {
        frame_show(g_452950[g_452a2c].x - 2, g_452950[g_452a2c].y - 2, g_452950[g_452a2c].w + g_452950[g_452a2c].x + 2, g_452950[g_452a2c].h + g_452950[g_452a2c].y + 2, 1, 0);
    }
    if (g_45289c != -1) {
        frame_show(g_452950[g_45289c].x - 2, g_452950[g_45289c].y - 2, g_452950[g_45289c].w + g_452950[g_45289c].x + 2, g_452950[g_45289c].h + g_452950[g_45289c].y + 2, 1, 0);
    }
}

// FUNCTION 0x413E70
void blood_light(int a1)
{
    int i;

    if (g_452a2c != g_45289c) {
        for (i = 0; i < 6; i++) {
            if (i == g_45289c) {
                g_452950[i].on = 0;
                g_4528a8[i].on = 1;
            } else {
                g_452950[i].on = 1;
                g_4528a8[i].on = 0;
            }
        }
        g_452a04 = g_45289c;
        if (a1) blood_redraw();
        g_452a2c = g_45289c;
    }
}

// FUNCTION 0x413EE0
void blood_mouse(void)
{
    int n, m, i;

    n = g_mouse_x;
    m = g_mouse_y;
    if (n != g_4528a0 || m != g_4528a4) {
        g_4528a0 = n;
        g_4528a4 = m;
        for (i = 0, g_45289c = -1; i < 6; i++) {
            if (n >= g_452950[i].x - 2 && n <= g_452950[i].w + g_452950[i].x + 2 && m >= g_452950[i].y - 2 && m <= g_452950[i].h + g_452950[i].y + 2) {
                g_45289c = i;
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
        if (g_45289c == -1) {
            g_4529fc = 0;
            g_452a00 = 0;
            g_452898 = 0;
            g_45289c = g_blood_grid[0][0];
        } else {
            g_452898 = g_blood_grid_y[g_45289c];
            if (g_452898 == 1) g_452a00 = g_blood_grid_x[g_45289c];
            else g_4529fc = g_blood_grid_x[g_45289c];
            while (1) {
                g_452898--;
                if (g_452898 < 0) g_452898 = 1;
                if (g_452898 == 1) {
                    if (g_blood_grid[1][g_452a00] != -1) {
                        g_45289c = g_blood_grid[1][g_452a00];
                        break;
                    }
                } else {
                    if (g_blood_grid[g_452898][g_4529fc] != -1) {
                        g_45289c = g_blood_grid[g_452898][g_4529fc];
                        break;
                    }
                }
            }
        }
    }
    if (g_up & 4) {
        sound_play(3, 0);
        if (g_45289c == -1) {
            g_4529fc = 0;
            g_452a00 = 0;
            g_452898 = 0;
            g_45289c = g_blood_grid[0][0];
        } else {
            g_452898 = g_blood_grid_y[g_45289c];
            if (g_452898 == 1) g_452a00 = g_blood_grid_x[g_45289c];
            else g_4529fc = g_blood_grid_x[g_45289c];
            while (1) {
                g_452898++;
                if (g_452898 > 1) g_452898 = 0;
                if (g_452898 == 1) {
                    if (g_blood_grid[1][g_452a00] != -1) {
                        g_45289c = g_blood_grid[1][g_452a00];
                        break;
                    }
                } else {
                    if (g_blood_grid[g_452898][g_4529fc] != -1) {
                        g_45289c = g_blood_grid[g_452898][g_4529fc];
                        break;
                    }
                }
            }
        }
    }
    if (g_up & 8) {
        sound_play(3, 0);
        if (g_45289c == -1) {
            g_4529fc = 0;
            g_452a00 = 0;
            g_452898 = 0;
            g_45289c = g_blood_grid[0][0];
        } else {
            g_452898 = g_blood_grid_y[g_45289c];
            x = g_blood_grid_x[g_45289c];
            if (g_452898 == 1) {
                do {
                    x--;
                    if (x < 0) x = 1;
                } while (g_blood_grid[1][x] == -1);
                g_452a00 = x;
                g_45289c = g_blood_grid[1][x];
            } else {
                do {
                    x--;
                    if (x < 0) x = 3;
                } while (g_blood_grid[g_452898][x] == -1);
                g_4529fc = x;
                g_45289c = g_blood_grid[g_452898][x];
            }
        }
    }
    if (g_up & 2) {
        sound_play(3, 0);
        if (g_45289c == -1) {
            g_4529fc = 0;
            g_452a00 = 0;
            g_452898 = 0;
            g_45289c = g_blood_grid[0][0];
        } else {
            g_452898 = g_blood_grid_y[g_45289c];
            x = g_blood_grid_x[g_45289c];
            if (g_452898 == 1) {
                do {
                    x++;
                    if (x > 1) x = 0;
                } while (g_blood_grid[1][x] == -1);
                g_452a00 = x;
                g_45289c = g_blood_grid[1][x];
            } else {
                do {
                    x++;
                    if (x > 3) x = 0;
                } while (g_blood_grid[g_452898][x] == -1);
                g_4529fc = x;
                g_45289c = g_blood_grid[g_452898][x];
            }
        }
    }
}

// FUNCTION 0x414240
int blood_wait(void)
{
    g_45289c = -1;
    g_452a2c = -1;
    while (1) {
        win_idle();
        input_take(&g_held, &g_down, &g_up);
        blood_mouse();
        blood_keys();
        blood_light(1);
        if ((g_up & 32) && g_45289c != -1) break;
    }
    sound_play(0, 0);
    if (g_45289c == 1) g_452a08 = -1;
    else if (g_45289c == 0) g_452a08 = 0;
    else g_452a08 = g_45289c - 2;
    return g_452a08;
}

// FUNCTION 0x4142D0
int blood_run(void)
{
    int n;

    blood_clear();
    blood_make();
    g_4529f8 = 1;
    g_452a04 = -1;
    g_4529fc = 0;
    g_452a00 = 0;
    g_452898 = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
    n = blood_wait();
    g_4529f8 = 0;
    blood_free();
    return n;
}

// FUNCTION 0x414330
void sum_clear(void)
{
    layer_init_n(&g_452c18[0], 2);
    layer_init_n(&g_452b28[0], 8);
    layer_init_n(&g_452a48[0], 8);
    g_452a38 = 0;
}

// FUNCTION 0x414370
void sum_free(void)
{
    layer_free_n(&g_452c18[0], 2);
    layer_free_n(&g_452b28[0], 8);
    layer_free_n(&g_452a48[0], 8);
    g_452a38 = 0;
}

// FUNCTION 0x4143B0
void sum_make(char *name0, char *name1, char *name2, char *name3, int month, int day)
{
    int i, w;
    char s[8][40];

    for (i = 0; i < 2; i++) {
        w = (str_size(g_sum_titles[i]) >> 1) * 24;
        layer_alloc(w, 24, &g_452c18[i]);
        g_452c18[i].on = 1;
        g_452c18[i].x = (640 - w) >> 1;
        g_452c18[i].y = g_sum_titles_y[i];
        text_draw(g_sum_titles[i], 0, 0, 1, 2, 24, &g_452c18[i], 1);
    }
    str_format(s[2], "%s%s", g_sum_words[2], name0);
    str_format(s[3], "%s%s", g_sum_words[3], name1);
    str_format(s[4], "%s%s", g_sum_words[4], name2);
    str_format(s[5], "%s%s", g_sum_words[5], name3);
    str_format(s[6], "%s%s", g_sum_words[6], g_sign_names[month]);
    str_format(s[7], (char *)0x440e98, g_sum_words[7], g_sum_blood[day]);
    for (i = 0; i < 8; i++) {
        if (i < 2) {
            w = (str_size(g_sum_words[i]) >> 1) * 24;
            layer_alloc(w, 24, &g_452b28[i]);
            layer_alloc(w, 24, &g_452a48[i]);
            g_452b28[i].on = 1;
            g_452b28[i].x = g_452a48[i].x = g_sum_x[i];
            g_452b28[i].y = g_452a48[i].y = g_sum_y[i];
            text_draw(g_sum_words[i], 0, 0, 1, 2, 24, &g_452b28[i], 1);
            text_draw(g_sum_words[i], 0, 0, 3, 2, 24, &g_452a48[i], 1);
        } else {
            layer_alloc(288, 24, &g_452b28[i]);
            layer_alloc(288, 24, &g_452a48[i]);
            g_452b28[i].on = 1;
            g_452b28[i].x = g_452a48[i].x = 176;
            g_452b28[i].y = g_452a48[i].y = g_sum_y[i];
            text_draw(s[i], 0, 0, 1, 2, 24, &g_452b28[i], 1);
            text_draw(s[i], 0, 0, 3, 2, 24, &g_452a48[i], 1);
        }
    }
}

// FUNCTION 0x414670
void sum_draw(void)
{
    if (g_452a38) {
        layer_show_n(&g_452c18[0], 2);
        layer_show_n(&g_452b28[0], 8);
        layer_show_n(&g_452a48[0], 8);
    }
}

// FUNCTION 0x4146B0
void sum_redraw(void)
{
    if (g_452c50 != -1) {
        frame_show(g_452b28[g_452c50].x - 2, g_452b28[g_452c50].y - 2, g_452b28[g_452c50].w + g_452b28[g_452c50].x + 2, g_452b28[g_452c50].h + g_452b28[g_452c50].y + 2, 1, 0);
    }
    if (g_452a34 != -1) {
        frame_show(g_452b28[g_452a34].x - 2, g_452b28[g_452a34].y - 2, g_452b28[g_452a34].w + g_452b28[g_452a34].x + 2, g_452b28[g_452a34].h + g_452b28[g_452a34].y + 2, 1, 0);
    }
}

// FUNCTION 0x414750
void sum_light(int a1)
{
    int i;

    if (g_452c50 != g_452a34) {
        for (i = 0; i < 8; i++) {
            if (i == g_452a34) {
                g_452b28[i].on = 0;
                g_452a48[i].on = 1;
            } else {
                g_452b28[i].on = 1;
                g_452a48[i].on = 0;
            }
        }
        g_452c10 = g_452a34;
        if (a1) sum_redraw();
        g_452c50 = g_452a34;
    }
}

// FUNCTION 0x4147C0
void sum_mouse(void)
{
    int n, m, i;

    n = g_mouse_x;
    m = g_mouse_y;
    if (n != g_452a3c || m != g_452a40) {
        g_452a3c = n;
        g_452a40 = m;
        for (i = 0, g_452a34 = -1; i < 8; i++) {
            if (n >= g_452b28[i].x - 2 && n <= g_452b28[i].w + g_452b28[i].x + 2 && m >= g_452b28[i].y - 2 && m <= g_452b28[i].h + g_452b28[i].y + 2) {
                g_452a34 = i;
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
        if (g_452a34 == -1) {
            g_452c08 = 0;
            g_452c0c = 0;
            g_452a30 = 0;
            g_452a34 = g_sum_grid[0][0];
        } else {
            g_452a30 = g_sum_grid_y[g_452a34];
            if (g_452a30 == 6) g_452c0c = g_sum_grid_x[g_452a34];
            else g_452c08 = g_sum_grid_x[g_452a34];
            while (1) {
                g_452a30--;
                if (g_452a30 < 0) g_452a30 = 6;
                if (g_452a30 == 6) {
                    if (g_sum_grid[6][g_452c0c] != -1) {
                        g_452a34 = g_sum_grid[6][g_452c0c];
                        break;
                    }
                } else {
                    if (g_sum_grid[g_452a30][g_452c08] != -1) {
                        g_452a34 = g_sum_grid[g_452a30][g_452c08];
                        break;
                    }
                }
            }
        }
    }
    if (g_up & 4) {
        sound_play(3, 0);
        if (g_452a34 == -1) {
            g_452c08 = 0;
            g_452c0c = 0;
            g_452a30 = 0;
            g_452a34 = g_sum_grid[0][0];
        } else {
            g_452a30 = g_sum_grid_y[g_452a34];
            if (g_452a30 == 6) g_452c0c = g_sum_grid_x[g_452a34];
            else g_452c08 = g_sum_grid_x[g_452a34];
            while (1) {
                g_452a30++;
                if (g_452a30 > 6) g_452a30 = 0;
                if (g_452a30 == 6) {
                    if (g_sum_grid[6][g_452c0c] != -1) {
                        g_452a34 = g_sum_grid[6][g_452c0c];
                        break;
                    }
                } else {
                    if (g_sum_grid[g_452a30][g_452c08] != -1) {
                        g_452a34 = g_sum_grid[g_452a30][g_452c08];
                        break;
                    }
                }
            }
        }
    }
    if (g_up & 8) {
        sound_play(3, 0);
        if (g_452a34 == -1) {
            g_452c08 = 0;
            g_452c0c = 0;
            g_452a30 = 0;
            g_452a34 = g_sum_grid[0][0];
        } else {
            g_452a30 = g_sum_grid_y[g_452a34];
            if (g_452a30 == 6) {
                g_452c0c = g_sum_grid_x[g_452a34];
                do {
                    g_452c0c--;
                    if (g_452c0c < 0) g_452c0c = 1;
                } while (g_sum_grid[6][g_452c0c] == -1);
                g_452a34 = g_sum_grid[6][g_452c0c];
            } else {
                g_452c08 = g_sum_grid_x[g_452a34];
                do {
                    g_452c08--;
                    if (g_452c08 < 0) g_452c08 = 0;
                } while (g_sum_grid[g_452a30][g_452c08] == -1);
                g_452a34 = g_sum_grid[g_452a30][g_452c08];
            }
        }
    }
    if (g_up & 2) {
        sound_play(3, 0);
        if (g_452a34 == -1) {
            g_452c08 = 0;
            g_452c0c = 0;
            g_452a30 = 0;
            g_452a34 = g_sum_grid[0][0];
        } else {
            g_452a30 = g_sum_grid_y[g_452a34];
            if (g_452a30 == 6) {
                g_452c0c = g_sum_grid_x[g_452a34];
                do {
                    g_452c0c++;
                    if (g_452c0c > 1) g_452c0c = 0;
                } while (g_sum_grid[6][g_452c0c] == -1);
                g_452a34 = g_sum_grid[6][g_452c0c];
            } else {
                g_452c08 = g_sum_grid_x[g_452a34];
                do {
                    g_452c08++;
                    if (g_452c08 > 0) g_452c08 = 0;
                } while (g_sum_grid[g_452a30][g_452c08] == -1);
                g_452a34 = g_sum_grid[g_452a30][g_452c08];
            }
        }
    }
}

// FUNCTION 0x414B20
int sum_wait(void)
{
    g_452a34 = -1;
    g_452c50 = -1;
    while (1) {
        win_idle();
        input_take(&g_held, &g_down, &g_up);
        sum_mouse();
        sum_keys();
        sum_light(1);
        if ((32 & g_up) && g_452a34 != -1) break;
        continue;
    }
    sound_play(0, 0);
    return g_452a34;
}

// FUNCTION 0x414B90
int sum_run(int a1, int a2, int a3, int a4, int a5, int a6)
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
    g_452a38 = 1;
    g_452c10 = -1;
    g_452c08 = 0;
    g_452c0c = 0;
    g_452a30 = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
    x = sum_wait();
    g_452a38 = 0;
    sum_free();
    return x;
}

// FUNCTION 0x414C30
void birth_clear(void)
{
    layer_init_n(&g_453240, 1);
    layer_init_n(&g_452cb8[0], 2);
    layer_init_n(&g_452c78[0], 2);
    layer_init_n(&g_4530e0[0], 12);
    layer_init_n(&g_452f90[0], 12);
    layer_init_n(&g_452e40[0], 12);
    layer_init_n(&g_452cf0[0], 12);
    g_453238 = 0;
}

// FUNCTION 0x414CB0
void birth_free(void)
{
    layer_free_n(&g_453240, 1);
    layer_free_n(&g_452cb8[0], 2);
    layer_free_n(&g_452c78[0], 2);
    layer_free_n(&g_4530e0[0], 12);
    layer_free_n(&g_452f90[0], 12);
    layer_free_n(&g_452e40[0], 12);
    layer_free_n(&g_452cf0[0], 12);
    g_453238 = 0;
}

// FUNCTION 0x414D30
void birth_make(void)
{
    int i, w;

    for (i = 0; i < 1; i++) {
        w = (str_size(g_birth_title[i]) >> 1) * 24;
        layer_alloc(w, 24, &g_453240[i]);
        g_453240[i].on = 1;
        g_453240[i].x = (640 - w) >> 1;
        g_453240[i].y = g_birth_title_y[i];
        text_draw(g_birth_title[i], 0, 0, 1, 2, 24, &g_453240[i], 1);
    }
    for (i = 0; i < 2; i++) {
        w = (str_size(g_birth_words[i]) >> 1) * 24;
        layer_alloc(w, 24, &g_452cb8[i]);
        layer_alloc(w, 24, &g_452c78[i]);
        g_452cb8[i].on = 1;
        g_452cb8[i].x = g_452c78[i].x = g_birth_words_x[i];
        g_452cb8[i].y = g_452c78[i].y = g_birth_words_y[i];
        text_draw(g_birth_words[i], 0, 0, 1, 2, 24, &g_452cb8[i], 1);
        text_draw(g_birth_words[i], 0, 0, 3, 2, 24, &g_452c78[i], 1);
    }
    for (i = 0; i < 12; i++) {
        w = (str_size(g_sign_names[i]) >> 1) * 24;
        layer_alloc(w, 24, &g_4530e0[i]);
        layer_alloc(w, 24, &g_452f90[i]);
        g_4530e0[i].on = 1;
        g_4530e0[i].x = g_452f90[i].x = g_birth_signs_x[i];
        g_4530e0[i].y = g_452f90[i].y = g_birth_signs_y[i];
        text_draw(g_sign_names[i], 0, 0, 1, 2, 24, &g_4530e0[i], 1);
        text_draw(g_sign_names[i], 0, 0, 3, 2, 24, &g_452f90[i], 1);
        w = (str_size(g_birth_spans[i]) >> 1) * 16;
        layer_alloc(w, 16, &g_452e40[i]);
        layer_alloc(w, 16, &g_452cf0[i]);
        g_452e40[i].on = 1;
        g_452e40[i].x = g_452cf0[i].x = g_birth_signs_x[i] + 80;
        g_452e40[i].y = g_452cf0[i].y = g_birth_signs_y[i] + 4;
        text_draw(g_birth_spans[i], 0, 0, 1, 2, 16, &g_452e40[i], 1);
        text_draw(g_birth_spans[i], 0, 0, 3, 2, 16, &g_452cf0[i], 1);
    }
}

// FUNCTION 0x414FC0
void birth_draw(void)
{
    if (g_453238) {
        layer_show_n(&g_453240, 1);
        layer_show_n(&g_452cb8[0], 2);
        layer_show_n(&g_452c78[0], 2);
        layer_show_n(&g_4530e0[0], 12);
        layer_show_n(&g_452f90[0], 12);
        layer_show_n(&g_452e40[0], 12);
        layer_show_n(&g_452cf0[0], 12);
    }
}

// FUNCTION 0x415040
void birth_redraw(int a1, int a2)
{
    if (a1 == -1 || a2 == -1) return;
    switch (a1) {
    case 1:
        frame_show(g_4530e0[a2].x - 2, g_4530e0[a2].y - 2, g_4530e0[a2].x + 262, g_4530e0[a2].y + 26, 1, 0);
        return;
    case 0:
        frame_show(g_452cb8[a2].x - 2, g_452cb8[a2].y - 2, g_452cb8[a2].w + g_452cb8[a2].x + 2, g_452cb8[a2].h + g_452cb8[a2].y + 2, 1, 0);
        break;
    }
}

// FUNCTION 0x4150E0
void birth_light(int a1)
{
    int m, n, x, i, k;

    n = g_452cb0;
    m = g_45325c;
    x = g_452c68;
    if (m != x || g_452c74 != n) {
        for (i = 0; i < 2; i++) {
            if (n || i != x) {
                g_452cb8[i].on = 1;
                g_452c78[i].on = 0;
            } else {
                g_452cb8[i].on = 0;
                g_452c78[i].on = 1;
            }
        }
        for (k = 0; k < 12; k++) {
            if (n != 1 || k != x) {
                g_4530e0[k].on = 1;
                g_452f90[k].on = 0;
                g_452e40[k].on = 1;
                g_452cf0[k].on = 0;
            } else {
                g_4530e0[k].on = 0;
                g_452f90[k].on = 1;
                g_452e40[k].on = 0;
                g_452cf0[k].on = 1;
            }
        }
        g_453230 = x;
        if (a1) {
            birth_redraw(g_452c74, m);
            birth_redraw(g_452cb0, g_452c68);
            x = g_452c68;
            n = g_452cb0;
        }
        g_452c74 = n;
        g_45325c = x;
    }
}

// FUNCTION 0x4151E0
void birth_mouse(void)
{
    int i, x, y;

    x = g_mouse_x;
    y = g_mouse_y;
    if (x != g_452c6c || y != g_452c70) {
        g_452c6c = x;
        g_452c70 = y;
        g_452cb0 = -1;
        g_452c68 = -1;
        for (i = 0; i < 2; i++) {
            if (x >= g_452cb8[i].x - 2 && x <= g_452cb8[i].w + g_452cb8[i].x + 2 && y >= g_452cb8[i].y - 2 && y <= g_452cb8[i].h + g_452cb8[i].y + 2) {
                g_452cb0 = 0;
                g_452c68 = i;
                break;
            }
        }
        if (g_452c68 == -1) {
            for (i = 0; i < 12; i++) {
                if (x >= g_4530e0[i].x - 2 && x <= g_4530e0[i].x + 262 && y >= g_4530e0[i].y - 2 && y <= g_4530e0[i].y + 26) {
                    g_452cb0 = 1;
                    g_452c68 = i;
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

    switch (g_452cb0) {
    case 1:
        n = g_birth_grid_signs[g_452c58[1]][g_452c60[1]];
        if (n == -1) {
            n = g_birth_grid_signs[0][0];
            g_452c60[1] = 0;
            g_452c58[1] = 0;
        }
        break;
    case 0:
        n = g_birth_grid_words[g_452c58[0]][g_452c60[0]];
        if (n == -1) {
            n = g_birth_grid_words[0][0];
            g_452c60[0] = 0;
            g_452c58[0] = 0;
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
        if (g_452c68 == -1) {
            g_452c58[1] = g_452c60[1] = 0;
            g_452cb0 = 1;
            g_452c68 = g_birth_grid_signs[0][0];
            return;
        }
        switch (g_452cb0) {
        case 1:
            g_452c60[1] = g_birth_signs_col[g_453230];
            g_452c58[1] = g_birth_signs_row[g_453230];
            if (g_up & 1) {
                while (1) {
                    g_452c58[1]--;
                    if (g_452c58[1] < 0) {
                        g_452cb0 = g_452c58[1] = 0;
                        g_452c68 = f_4152d0();
                        return;
                    }
                    k = g_452c60[1];
                    if (g_birth_grid_signs[g_452c58[1]][k] != -1) {
                        g_452c68 = g_birth_grid_signs[g_452c58[1]][g_452c60[1]];
                        return;
                    }
                }
            } else if (g_up & 4) {
                while (1) {
                    g_452c58[1]++;
                    if (g_452c58[1] >= 6) {
                        g_452c58[1] = 5;
                        g_452cb0 = 0;
                        g_452c68 = f_4152d0();
                        return;
                    } else {
                        k = g_452c60[1];
                        if (g_birth_grid_signs[g_452c58[1]][k] != -1) {
                            g_452c68 = g_birth_grid_signs[g_452c58[1]][g_452c60[1]];
                            return;
                        }
                    }
                }
            } else if (g_up & 8) {
                do {
                    g_452c60[1]--;
                    if (g_452c60[1] < 0) {
                        g_452c60[1] = 1;
                    }
                } while (g_birth_grid_signs[g_452c58[1]][g_452c60[1]] == -1);
                g_452c68 = g_birth_grid_signs[g_452c58[1]][g_452c60[1]];
            } else if (g_up & 2) {
                do {
                    g_452c60[1]++;
                    if (g_452c60[1] >= 2) {
                        g_452c60[1] = 0;
                    }
                } while (g_birth_grid_signs[g_452c58[1]][g_452c60[1]] == -1);
                g_452c68 = g_birth_grid_signs[g_452c58[1]][g_452c60[1]];
            }
            break;
        case 0:
            g_452c60[0] = g_birth_words_col[g_453230];
            g_452c58[0] = g_453260[g_453230];
            if (g_up & 1) {
                g_452cb0 = 1;
                g_452c58[1] = 5;
                g_452c68 = f_4152d0();
            } else if (g_up & 4) {
                g_452cb0 = 1;
                g_452c58[1] = 0;
                g_452c68 = f_4152d0();
            } else if (g_up & 8) {
                do {
                    g_452c60[0]--;
                    if (g_452c60[0] < 0) {
                        g_452c60[0] = 1;
                    }
                } while (g_birth_grid_words[g_452c58[0]][g_452c60[0]] == -1);
                g_452c68 = g_birth_grid_words[g_452c58[0]][g_452c60[0]];
            } else if (g_up & 2) {
                do {
                    g_452c60[0]++;
                    if (g_452c60[0] >= 2) {
                        g_452c60[0] = 0;
                    }
                } while (g_birth_grid_words[g_452c58[0]][g_452c60[0]] == -1);
                g_452c68 = g_birth_grid_words[g_452c58[0]][g_452c60[0]];
            }
            break;
        }
    }
}

// FUNCTION 0x415570
int birth_wait(void)
{
    int done = 0;

    g_452c68 = -1;
    g_45325c = -1;
    while (1) {
        if (done) break;
        win_idle();
        input_take(&g_held, &g_down, &g_up);
        birth_mouse();
        birth_keys();
        birth_light(1);
        if ((g_up & 32) == 0 || g_452c68 == -1) continue;
        sound_play(0, 0);
        switch (g_452cb0) {
        case 1:
            g_453234 = g_452c68;
            done = 1;
            break;
        case 0:
            switch (g_452c68) {
            case 1:
                g_453234 = -1;
                done = 1;
                break;
            case 0:
                g_453234 = 0;
                done = 1;
                break;
            }
            break;
        }
        continue;
    }
    return g_453234;
}

// FUNCTION 0x415630
int birth_run(void)
{
    int n, i;

    birth_clear();
    birth_make();
    g_453230 = -1;
    g_452cb0 = -1;
    for (i = 0; i < 2; i++)
        g_452c58[i] = 0;
    for (i = 0; i < 2; i++)
        g_452c60[i] = 0;
    g_453238 = 1;
    frame_show(-1, 0, 0, 0, 1, 0);
    n = birth_wait();
    g_453238 = 0;
    birth_free();
    return n;
}
