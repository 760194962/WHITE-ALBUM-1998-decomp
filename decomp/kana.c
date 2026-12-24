/* A name is put in: the table of letters by kind and by reading, the letters found, the name so far. */
#include "wa.h"
#include "font.h"
#include "line.h"
#include "game.h"
#include "effect.h"
#include "frame.h"

typedef struct {            /* one letter to press */
    char    text[4];
    HGLOBAL mem;
    WORD   *data;           /* its picture */
    int     at_c, at_10;
    int     x, y;
    int     on;             /* 0, 1: under the mouse, 2: chosen */
    int     col, row;
} Letter;

typedef struct {            /* rows of them, not all seen at once */
    HGLOBAL mem;
    Letter *items;
    int     n, lines;
    int     y, pitch;
    int     first, rows;    /* the rows that are seen */
} Letters;

// SYMBOL 0x441D28 g_kana_titles
// SYMBOL 0x441D38 g_kana_words
// SYMBOL 0x441D58 g_kana_words_x
// SYMBOL 0x441D78 g_kana_words_y
// SYMBOL 0x441D98 g_kana_words_part
// SYMBOL 0x441DB8 g_kana_name_x
// SYMBOL 0x441DD0 g_kana_grid_kinds
// SYMBOL 0x441DE0 g_kana_grid_pages
// SYMBOL 0x441DE8 g_kana_grid_done
// SYMBOL 0x441DF0 g_kana_words_col
// SYMBOL 0x441E10 g_kana_grid_name
// SYMBOL 0x441E28 g_kana_name_col
// SYMBOL 0x441E40 g_kana_grid_lists
// SYMBOL 0x441EA0 g_kana_blank
// SYMBOL 0x4325F0 str_differs
// SYMBOL 0x441EA4 g_kana_box
// SYMBOL 0x441E48 g_kana_lists_row
// SYMBOL 0x44BD38 g_first_names
// SYMBOL 0x453C68 g_453c68
// SYMBOL 0x453D10 g_453d10
// SYMBOL 0x454D30 g_454d30
// SYMBOL 0x454D50 g_454d50
// SYMBOL 0x454D6C g_454d6c
// SYMBOL 0x454D70 g_454d70
// SYMBOL 0x454D78 g_454d78
// SYMBOL 0x454F08 g_454f08
// SYMBOL 0x455EA8 g_455ea8
// SYMBOL 0x455F50 g_455f50
// SYMBOL 0x455FF8 g_455ff8
// SYMBOL 0x455FFC g_455ffc
// SYMBOL 0x456000 g_456000
// SYMBOL 0x456004 g_456004
// SYMBOL 0x456008 g_456008
// SYMBOL 0x4560E8 g_4560e8
// SYMBOL 0x4561C8 g_4561c8
// SYMBOL 0x4561D0 g_4561d0
// SYMBOL 0x4562B0 g_4562b0
// SYMBOL 0x4562B8 g_4562b8
// SYMBOL 0x456328 g_456328
// SYMBOL 0x456330 g_456330
// SYMBOL 0x456350 g_456350
// SYMBOL 0x456370 g_456370
// SYMBOL 0x457310 g_457310
// SYMBOL 0x4574A0 g_4574a0
// SYMBOL 0x4575C0 g_4575c0
// SYMBOL 0x4578C0 g_4578c0
// SYMBOL 0x4578E0 g_4578e0
// SYMBOL 0x457900 g_457900
// SYMBOL 0x457920 g_457920
// SYMBOL 0x45793C g_45793c
// SYMBOL 0x457940 g_457940
// SYMBOL 0x457944 g_457944
// SYMBOL 0x457948 g_457948
// SYMBOL 0x457958 g_457958
// SYMBOL 0x45795C g_45795c
// SYMBOL 0x457960 g_457960
// SYMBOL 0x457964 g_457964
// SYMBOL 0x457968 g_457968
// SYMBOL 0x457988 g_457988
// SYMBOL 0x4579A0 g_4579a0

extern char g_kana_box[];
void kana_light(void);
void letters_make(Letters *l, int size, int step, int y, int, int, int, int, int, int, BYTE *data, int n);
extern BYTE *g_kana_titles[];
extern BYTE *g_kana_words[];
extern int g_kana_words_x[];
extern int g_kana_words_y[];
extern int g_kana_words_part[];
extern int g_kana_name_x[];
extern int g_kana_words_col[];
extern char *g_first_names[];
static int g_454d6c;
static HGLOBAL g_454d70;
static int g_455ff8;
static int g_455ffc;
static int g_456000;
static int g_456004;
static int g_4561c8;
static int g_4562b0;
static Layer g_4562b8[4];
static int g_456328;
static int g_45793c;
static int g_457940;
static int g_457944;
static int g_457958;
static int g_45795c;
static BYTE *g_457960;
static int g_457964;
static int g_457968[8];
extern BYTE g_down;
extern BYTE g_held;
extern int g_mouse_x;
extern int g_mouse_y;
extern BYTE g_up;
void input_take(BYTE *held, BYTE *down, BYTE *up);
static Layer g_455f50[6], g_455ea8[6];
static char g_457948[16];
extern char g_kana_blank[];           /* the empty letter */
int str_differs(char *a, char *b);
static int g_4574a0[3][24];
static Letters g_4578c0, g_4578e0;
static Layer g_4561d0[8], g_456008[8], g_4560e8[8], g_457920, g_457900, g_456330, g_456350;
extern int g_4575c0[][24], g_kana_grid_name[][6], g_kana_grid_pages[][2], g_kana_grid_kinds[][4], g_kana_grid_done[][2], g_kana_grid_lists[][1];
extern int g_454d50[7], g_454d30[7], g_457988[], g_457310[], g_454d78[], g_456370[], g_454f08[], g_kana_name_col[], g_4579a0[], g_kana_lists_row[];

void kana_entry_clear(void);
void kana_entry_free(void);
void kana_name_make(void);
void kana_letters_make(void);
void kana_readings_grid(void);
void kana_letters_grid(void);
void letter_clear(Letters *l);
void letters_free(Letters *l);
void letters_draw(Letters *l);
int letters_at(Letters *l, int x, int y);


// FUNCTION 0x41B300
void kana_clear(void)
{
    layer_init_n(&g_4562b8[0], 4);
    layer_init_n(&g_4561d0[0], 8);
    layer_init_n(&g_456008[0], 8);
    layer_init_n(&g_4560e8[0], 8);
    layer_init(&g_457920);
    layer_init(&g_457900);
    layer_init(&g_456330);
    layer_init(&g_456350);
    letter_clear(&g_4578e0);
    g_454d70 = 0;
    g_457960 = 0;
    kana_entry_clear();
    g_456328 = 0;
}

// FUNCTION 0x41B3B0
void kana_entry_clear(void)
{
    layer_init_n(&g_455f50[0], 6);
    layer_init_n(&g_455ea8[0], 6);
    letter_clear(&g_4578c0);
    g_456328 = 0;
}

// FUNCTION 0x41B3F0
void kana_free(void)
{
    layer_free_n(&g_4562b8[0], 4);
    layer_free_n(&g_4561d0[0], 8);
    layer_free_n(&g_456008[0], 8);
    layer_free_n(&g_4560e8[0], 8);
    layer_free(&g_457920);
    layer_free(&g_457900);
    layer_free(&g_456330);
    layer_free(&g_456350);
    letters_free(&g_4578e0);
    if (g_454d70) {
        GlobalUnlock(g_454d70);
        GlobalFree(g_454d70);
        g_454d70 = 0;
        g_457960 = 0;
    }
    kana_entry_free();
    g_456328 = 0;
}

// FUNCTION 0x41B4B0
void kana_entry_free(void)
{
    layer_free_n(&g_455f50[0], 6);
    layer_free_n(&g_455ea8[0], 6);
    letters_free(&g_4578c0);
    g_456328 = 0;
}

// FUNCTION 0x41B4F0
void kana_make(void)
{
    int w;
    int i, k;
    BYTE *m;
    Layer *q;

    for (i = 0; i < 4; i++) {
        w = (str_size(g_kana_titles[i]) >> 1) * 24;
        layer_alloc(w, 24, &g_4562b8[i]);
        g_4562b8[i].x = 40;
        g_4562b8[i].y = 25;
        text_draw(g_kana_titles[i], 0, 0, 1, 2, 24, &g_4562b8[i], 1);
    }
    q = g_4560e8;
    for (k = 0; k < 8; k++) {
        w = (str_size(g_kana_words[k]) >> 1) * 24;
        layer_alloc(w, 24, &g_4561d0[k]);
        layer_alloc(w, 24, &g_456008[k]);
        layer_alloc(w, 24, q);
        g_4560e8[k].x = g_kana_words_x[k];
        g_456008[k].x = g_4560e8[k].x;
        g_4561d0[k].x = g_456008[k].x;
        g_4560e8[k].y = g_kana_words_y[k];
        g_456008[k].y = g_4560e8[k].y;
        g_4561d0[k].y = g_456008[k].y;
        text_draw(g_kana_words[k], 0, 0, 1, 2, 24, &g_4561d0[k], 1);
        text_draw(g_kana_words[k], 0, 0, 3, 2, 24, &g_456008[k], 1);
        text_draw(g_kana_words[k], 0, 0, 5, 2, 24, q, 1);
        q++;
    }
    layer_alloc(24, 24, &g_457920);
    layer_alloc(24, 24, &g_457900);
    g_457900.x = 606;
    g_457920.x = 606;
    g_457900.y = 82;
    g_457920.y = 82;
    text_draw("\201\242", 0, 0, 4, 2, 24, &g_457920, 1);
    text_draw("\201\243", 0, 0, 4, 2, 24, &g_457900, 1);
    layer_alloc(24, 24, &g_456330);
    layer_alloc(24, 24, &g_456350);
    g_456350.x = 606;
    g_456330.x = 606;
    g_456350.y = 264;
    g_456330.y = 264;
    text_draw("\201\244", 0, 0, 4, 2, 24, &g_456330, 1);
    text_draw("\201\245", 0, 0, 4, 2, 24, &g_456350, 1);
    pak_load("wames.pak", "n2mes005.mes", 1, &g_454d70, 0);
    m = GlobalLock(g_454d70);
    g_457960 = m;
    letters_make(&g_4578e0, 24, 24, 321, 2, 2, 1, 2, 3, 2, m, 0);
    kana_readings_grid();
}

// FUNCTION 0x41B7B0
void kana_entry_make(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        g_4562b8[i].on = 0;
    }
    g_4562b8[g_457940].on = 1;
    if (g_457940 != 2) {
        g_457958 = 4;
        if (g_457940 == 3) {
L_41b7f0:
            g_457958 = 2;
        }
    } else {
        goto L_41b7f0;
    }
    kana_name_make();
    kana_letters_make();
    kana_light();
}

/* Letter n of the name becomes c; without c the last letter goes. Empty letters at the end
 * are cut off, and g_457944 is the place for the next one. */
// FUNCTION 0x41B810
void kana_set(int n, char *c)
{
    int i, k;
    char s[13];

    if (c) {
        byte_copy(&g_457948[n * 2], c, 2);
        byte_copy(s, g_457948, 13);
        mem_zero(g_457948, 13);
        for (i = 0; i < 6; i++) {
            k = i;
            k += i;
            if (s[k])
                byte_copy(&g_457948[k], &s[k], 2);
            else
                byte_copy(&g_457948[k], g_kana_blank, 2);
        }
        for (i = 5; i >= 0; i--) {
            k = i;
            k += i;
            if (str_differs(&g_457948[k], g_kana_blank))
                break;
            g_457948[k] = 0;
        }
    } else {
        for (i = 5; i >= 0; i--) {
            k = i;
            k += i;
            if (g_457948[k]) {
                g_457948[k] = 0;
                break;
            }
        }
        for (i = 5; i >= 0; i--) {
            k = i;
            k += i;
            if (str_differs(&g_457948[k], g_kana_blank) == 0)
                g_457948[k] = 0;
            else if (g_457948[k])
                break;
        }
        for (i = 0; i < 6; i++) {
            k = i;
            k += i;
            if (g_457948[k] == 0) {
                g_457944 = i;
                break;
            }
            if (i == 5)
                g_457944 = 5;
        }
    }
}

// FUNCTION 0x41B940
void kana_name_make(void)
{
    int i;
    char s[4];

    for (i = 0; i < 6; i++) {
        layer_alloc(24, 24, &g_455f50[i]);
        layer_alloc(24, 24, &g_455ea8[i]);
        g_455f50[i].x = g_455ea8[i].x = g_kana_name_x[i];
        g_455f50[i].y = g_455ea8[i].y = 25;
        if (i < str_size(g_457948) >> 1) byte_copy(s, &g_457948[i * 2], 2);
        else byte_copy(s, g_kana_box, 2);
        s[2] = 0;
        text_draw(s, 0, 0, 1, 2, 24, &g_455f50[i], 1);
        text_draw(s, 0, 0, 3, 2, 24, &g_455ea8[i], 1);
    }
}

// FUNCTION 0x41BA40
void kana_letters_make(void)
{
    letters_make(&g_4578c0, 24, 24, 82, 2, 2, 1, 2, 3, 2, g_457960, g_456004);
    kana_letters_grid();
}

// FUNCTION 0x41BA80
void kana_readings_grid(void)
{
    int i;
    Letter *p;

    memset(g_4574a0, -1, 288);
    i = 0;
    if (g_4578e0.n > 0) {
        p = g_4578e0.items;
        do {
        if (p->row >= g_4578e0.first && p->row < g_4578e0.first + g_4578e0.rows) {
            g_4574a0[p->row - g_4578e0.first][p->col] = i + 5017;
            g_457310[i] = p->col;
            g_454d78[i] = p->row - g_4578e0.first;
        }
        p++;
        i++;
        } while (i < g_4578e0.n);
    }
}

// FUNCTION 0x41BB00
void kana_letters_grid(void)
{
    int i;
    Letter *p;

    memset(g_4575c0, -1, 768);
    i = 0;
    if (g_4578c0.n > 0) {
        p = g_4578c0.items;
        do {
        if (p->row >= g_4578c0.first && p->row < g_4578c0.first + g_4578c0.rows) {
            g_4575c0[p->row - g_4578c0.first][p->col] = i + 17;
            g_456370[i] = p->col;
            g_454f08[i] = p->row - g_4578c0.first;
        }
        p++;
        i++;
        } while (i < g_4578c0.n);
    }
}

// FUNCTION 0x41BB80
void kana_light(void)
{
    int i, *on;

    for (i = 0; i < 8; i++) {
        g_4561d0[i].on = 1;
        g_456008[i].on = 0;
        g_4560e8[i].on = 0;
    }
    g_4561d0[g_454d6c].on = 0;
    g_456008[g_454d6c].on = 0;
    g_4560e8[g_454d6c].on = 1;
    if (g_457940 == 2 || g_457940 == 3) {
        g_4561d0[2].on = 0;
        g_4561d0[3].on = 0;
    }
    for (i = 0; i < 6; i++) {
        g_455f50[i].on = 1;
        g_455ea8[i].on = 0;
    }
    g_457920.on = 0;
    g_457900.on = 0;
    g_456330.on = 0;
    g_456350.on = 0;
    g_45795c = 0;
    if (g_454d6c == 3 && g_4578c0.lines > 8) {
        g_457920.on = 1;
        g_457900.on = 0;
        g_456330.on = 1;
        g_456350.on = 0;
        g_45795c = 1;
    }
    i = 0;
    if (g_4578c0.n > 0) {
        on = &g_4578c0.items->on;
        do {
            *on = 0;
            on += sizeof(Letter) / sizeof(int);
            i++;
        } while (i < g_4578c0.n);
    }
    i = 0;
    if (g_4578e0.n > 0) {
        on = &g_4578e0.items->on;
        do {
            *on = 0;
            on += sizeof(Letter) / sizeof(int);
            i++;
        } while (i < g_4578e0.n);
    }
    if (g_454d6c == 3) {
        g_4578e0.items[g_456004 - 4].on = 2;
    }
    switch (g_4561c8) {
    case 0:
        i = g_45793c - 8;
        g_455f50[i].on = 0;
        g_455ea8[i].on = 1;
        break;
    case 1:
    case 4:
    case 5:
        i = g_45793c;
        g_4561d0[i].on = 0;
        g_456008[i].on = 1;
        g_4560e8[i].on = 0;
        break;
    case 2:
        i = g_45793c - 17;
        g_4578c0.items[i].on = 1;
        break;
    case 3:
        i = g_45793c - 5017;
        g_4578e0.items[i].on = 1;
        break;
    case 6:
        i = g_45793c - 10017;
        if (i == 0) {
            g_457920.on = 0;
            g_457900.on = 1;
        } else {
            g_456330.on = 0;
            g_456350.on = 1;
        }
        break;
    }
}

// FUNCTION 0x41BD90
void kana_line(int a1)
{
    box_fill(22, a1 + 2, 622, a1 + 4, 2);
    box_fill(20, a1, 620, a1 + 2, 1);
}

// FUNCTION 0x41BDD0
void kana_cursor(void)
{
    int x, x1;

    x = g_457944 * 28 + 184;
    x1 = x + 26;
    x -= 2;
    box_fill(x + 2, 54, x1 + 2, 56, 2);
    box_fill(x, 52, x1, 54, 4);
}

// FUNCTION 0x41BE20
void kana_draw(void)
{
    if (g_456328) {
        layer_show_n(&g_4562b8[0], 4);
        kana_line(64);
        letters_draw(&g_4578c0);
        if (g_454d6c == 3) {
            kana_line(303);
            letters_draw(&g_4578e0);
            layer_show(&g_457920);
            layer_show(&g_457900);
            layer_show(&g_456330);
            layer_show(&g_456350);
        }
        kana_line(412);
        kana_cursor();
        layer_show_n(&g_4561d0[0], 8);
        layer_show_n(&g_456008[0], 8);
        layer_show_n(&g_4560e8[0], 8);
        layer_show_n(&g_455f50[0], 6);
        layer_show_n(&g_455ea8[0], 6);
    }
}

// FUNCTION 0x41BF10
void kana_redraw(int kind, int n)
{
    int x, y, x1, y1;
    Letter *p;

    if (n == -1 || kind == -1) return;
    switch (kind) {
    case 0:
        n -= 8;
        x = g_455f50[n].x;
        y = g_455f50[n].y;
        x1 = g_455f50[n].w + x;
        y1 = g_455f50[n].h + y;
        break;
    case 1: case 4: case 5:
        x = g_4561d0[n].x;
        y = g_4561d0[n].y;
        x1 = g_4561d0[n].w + x;
        y1 = g_4561d0[n].h + y;
        break;
    case 2:
        p = &g_4578c0.items[n - 17];
        x = p->x;
        y = p->y;
        x1 = x + 24;
        y1 = y + 24;
        break;
    case 3:
        p = &g_4578e0.items[n - 5017];
        x = p->x;
        y = p->y;
        x1 = x + 24;
        y1 = y + 24;
        break;
    case 6:
        n -= 10017;
        if (n == 0) {
            x = 606;
            y = 82;
            x1 = 630;
            y1 = 106;
        } else {
            x = 606;
            y = 264;
            x1 = 630;
            y1 = 288;
        }
        break;
    }
    frame_show(x - 2, y - 2, x1 + 2, y1 + 2, 1, 0);
}

// FUNCTION 0x41C050
void kana_light_new(int a1)
{
    int n;

    n = g_455ff8;
    if (g_457964 != n || g_4562b0 != g_4561c8) {
        g_45793c = n;
        kana_light();
        if (a1) {
            kana_redraw(g_4562b0, g_457964);
            kana_redraw(g_4561c8, g_455ff8);
        }
        g_457964 = g_455ff8;
        g_4562b0 = g_4561c8;
    }
}

// FUNCTION 0x41C0D0
void kana_mouse(void)
{
    int i;

    if (g_mouse_x != g_455ffc || g_mouse_y != g_456000) {
        g_455ffc = g_mouse_x;
        g_456000 = g_mouse_y;
        g_455ff8 = -1;
        g_4561c8 = -1;
        for (i = 0; i < 8; i++) {
            if (g_4561d0[i].on || g_456008[i].on || g_4560e8[i].on) {
                if (g_mouse_x >= g_4561d0[i].x - 2 && g_mouse_x <= g_4561d0[i].w + g_4561d0[i].x + 2 && g_mouse_y >= g_4561d0[i].y - 2 && g_mouse_y <= g_4561d0[i].h + g_4561d0[i].y + 2) {
                    g_455ff8 = i;
                    g_4561c8 = g_kana_words_part[i];
                    break;
                }
            }
        }
        if (g_455ff8 == -1) {
            for (i = 0; i < 6; i++) {
                if (g_mouse_x >= g_455f50[i].x - 2 && g_mouse_x <= g_455f50[i].w + g_455f50[i].x + 2 && g_mouse_y >= g_455f50[i].y - 2 && g_mouse_y <= g_455f50[i].h + g_455f50[i].y + 2) {
                    g_455ff8 = i + 8;
                    g_4561c8 = 0;
                    break;
                }
            }
        }
        if (g_455ff8 == -1) {
            i = letters_at(&g_4578c0, g_mouse_x, g_mouse_y);
            if (i != -1) {
                g_455ff8 = i + 17;
                g_4561c8 = 2;
            }
        }
        if (g_455ff8 == -1 && g_454d6c == 3) {
            i = letters_at(&g_4578e0, g_mouse_x, g_mouse_y);
            if (i != -1) {
                g_455ff8 = i + 5017;
                g_4561c8 = 3;
            }
        }
        if (g_455ff8 == -1 && (g_457920.on || g_457900.on)) {
            if (g_mouse_x >= 604 && g_mouse_x <= 632 && g_mouse_y >= 80 && g_mouse_y <= 108) {
                g_455ff8 = 10017;
                g_4561c8 = 6;
            }
        }
        if (g_455ff8 == -1 && (g_456330.on || g_456350.on)) {
            if (g_mouse_x >= 604 && g_mouse_x <= 632 && g_mouse_y >= 262 && g_mouse_y <= 290) {
                g_455ff8 = 10018;
                g_4561c8 = 6;
            }
        }
    }
}

// FUNCTION 0x41C330
int kana_grid_item(void)
{
    int n = -1;

    switch (g_4561c8) {
    case 0:
        n = g_kana_grid_name[g_454d30[0]][g_454d50[0]];
        if (n == -1) {
            g_454d50[0] = 0;
            g_454d30[0] = 0;
            n = g_kana_grid_name[0][0];
        }
        break;
    case 1:
        n = g_kana_grid_pages[g_454d30[1]][g_454d50[1]];
        if (n == -1) {
            g_454d50[1] = 0;
            g_454d30[1] = 0;
            n = g_kana_grid_pages[0][0];
        }
        break;
    case 4:
        n = g_kana_grid_kinds[g_454d30[4]][g_454d50[4]];
        if (n == -1) {
            g_454d50[4] = 0;
            g_454d30[4] = 0;
            n = g_kana_grid_kinds[0][0];
        }
        break;
    case 5:
        n = g_kana_grid_done[g_454d30[5]][g_454d50[5]];
        if (n == -1) {
            g_454d50[5] = 0;
            g_454d30[5] = 0;
            n = g_kana_grid_done[0][0];
        }
        break;
    case 2:
        n = g_4575c0[g_454d30[2]][g_454d50[2]];
        if (n == -1) {
            g_454d50[2] = 0;
            g_454d30[2] = 0;
            n = g_4575c0[0][0];
        }
        break;
    case 3:
        n = g_4574a0[g_454d30[3]][g_454d50[3]];
        if (n == -1) {
            g_454d50[3] = 0;
            g_454d30[3] = 0;
            n = g_4574a0[0][0];
        }
        break;
    case 6:
        n = g_kana_grid_lists[g_454d30[6]][g_454d50[6]];
        if (n == -1) {
            g_454d50[6] = 0;
            g_454d30[6] = 0;
            n = g_kana_grid_lists[0][0];
        }
        break;
    }
    return n;
}

// FUNCTION 0x41C4C0
void kana_keys(void)
{
    if ((g_up & 15) == 0) return;
    sound_play(3, 0);
    if (g_455ff8 == -1) {
        g_454d50[2] = 0;
        g_454d30[2] = 0;
        g_4561c8 = 2;
        g_455ff8 = g_4575c0[0][0];
        return;
    }
    switch (g_4561c8) {
    case 0:
        g_454d50[0] = g_kana_name_col[g_45793c - 8];
        g_454d30[0] = g_457988[g_45793c - 8];
        if (g_up & 1) {
            g_4561c8 = 5;
            g_455ff8 = kana_grid_item();
        } else if (g_up & 4) {
            g_4561c8 = 1;
            g_455ff8 = kana_grid_item();
        } else if (g_up & 8) {
            while (1) {
                g_454d50[0]--;
                if (g_454d50[0] < 0) {
                    g_454d50[0] = 0;
                    g_4561c8 = 1;
                    g_454d50[1] = 1;
                    g_455ff8 = kana_grid_item();
                    break;
                }
                if (g_kana_grid_name[g_454d30[0]][g_454d50[0]] != -1) {
                    g_455ff8 = g_kana_grid_name[g_454d30[0]][g_454d50[0]];
                    break;
                }
            }
        } else if (g_up & 2) {
            while (1) {
                g_454d50[0]++;
                if (g_454d50[0] >= 6) {
                    g_454d50[0] = 5;
                    g_4561c8 = 1;
                    g_454d50[1] = 0;
                    g_455ff8 = kana_grid_item();
                    break;
                }
                if (g_kana_grid_name[g_454d30[0]][g_454d50[0]] != -1) {
                    g_455ff8 = g_kana_grid_name[g_454d30[0]][g_454d50[0]];
                    break;
                }
            }
        }
        break;
    case 1:
        g_454d50[1] = g_kana_words_col[g_45793c];
        g_454d30[1] = g_457968[g_45793c];
        if (g_up & 1) {
            g_4561c8 = 0;
            g_455ff8 = kana_grid_item();
        } else if (g_up & 4) {
            g_4561c8 = 2;
            g_454d30[2] = 0;
            while (1) {
                if (g_4575c0[g_454d30[2]][g_454d50[2]] != -1) break;
                if (g_454d30[2] == 7) break;
                g_454d30[2]++;
            }
            g_455ff8 = kana_grid_item();
        } else if (g_up & 8) {
            while (1) {
                g_454d50[1]--;
                if (g_454d50[1] < 0) {
                    g_454d50[1] = 0;
                    g_4561c8 = 0;
                    g_454d50[0] = 5;
                    g_455ff8 = kana_grid_item();
                    break;
                }
                if (g_kana_grid_pages[g_454d30[1]][g_454d50[1]] != -1) {
                    g_455ff8 = g_kana_grid_pages[g_454d30[1]][g_454d50[1]];
                    break;
                }
            }
        } else if (g_up & 2) {
            while (1) {
                g_454d50[1]++;
                if (g_454d50[1] >= 2) {
                    g_454d50[1] = 1;
                    g_4561c8 = 0;
                    g_454d50[0] = 0;
                    g_455ff8 = kana_grid_item();
                    break;
                }
                if (g_kana_grid_pages[g_454d30[1]][g_454d50[1]] != -1) {
                    g_455ff8 = g_kana_grid_pages[g_454d30[1]][g_454d50[1]];
                    break;
                }
            }
        }
        break;
    case 2:
        g_454d50[2] = g_456370[g_45793c - 17];
        g_454d30[2] = g_454f08[g_45793c - 17];
        if (g_up & 1) {
            while (1) {
                g_454d30[2]--;
                if (g_454d30[2] < 0) {
                    g_454d30[2] = 0;
                    g_4561c8 = 1;
                    g_455ff8 = kana_grid_item();
                    break;
                }
                if (g_4575c0[g_454d30[2]][g_454d50[2]] != -1) {
                    g_455ff8 = g_4575c0[g_454d30[2]][g_454d50[2]];
                    break;
                }
            }
        } else if (g_up & 4) {
            while (1) {
                g_454d30[2]++;
                if (g_454d30[2] >= 8) {
                    g_454d30[2] = 7;
                    if (g_454d6c == 3) {
                        g_4561c8 = 3;
                        g_454d30[3] = 0;
                        while (1) {
                            if (g_4574a0[g_454d30[3]][g_454d50[3]] != -1) break;
                            if (g_454d30[3] == 2) break;
                            g_454d30[3]++;
                        }
                        
                    } else {
                        g_4561c8 = 4;
                        
                    }
                    g_455ff8 = kana_grid_item();
                    break;
                }
                if (g_4575c0[g_454d30[2]][g_454d50[2]] != -1) {
                    g_455ff8 = g_4575c0[g_454d30[2]][g_454d50[2]];
                    break;
                }
            }
        } else if (g_up & 8) {
            while (1) {
                g_454d50[2]--;
                if (g_454d50[2] < 0) {
                    if (g_45795c) {
                        g_454d50[2] = 0;
                        g_4561c8 = 6;
                        g_454d50[6] = 0;
                        g_455ff8 = kana_grid_item();
                        return;
                    }
                    g_454d50[2] = 23;
                }
                if (g_4575c0[g_454d30[2]][g_454d50[2]] != -1) {
                    g_455ff8 = g_4575c0[g_454d30[2]][g_454d50[2]];
                    break;
                }
            }
        } else if (g_up & 2) {
            while (1) {
                g_454d50[2]++;
                if (g_454d50[2] >= 24) {
                    if (g_45795c) {
                        g_454d50[2] = 23;
                        g_4561c8 = 6;
                        g_454d50[6] = 0;
                        g_455ff8 = kana_grid_item();
                        return;
                    }
                    g_454d50[2] = 0;
                }
                if (g_4575c0[g_454d30[2]][g_454d50[2]] != -1) {
                    g_455ff8 = g_4575c0[g_454d30[2]][g_454d50[2]];
                    break;
                }
            }
        }
        break;
    case 3:
        g_454d50[3] = g_457310[g_45793c - 5017];
        g_454d30[3] = g_454d78[g_45793c - 5017];
        if (g_up & 1) {
            while (1) {
                g_454d30[3]--;
                if (g_454d30[3] < 0) {
                    g_454d30[3] = 0;
                    g_4561c8 = 2;
                    g_454d30[2] = 7;
                    while (1) {
                        if (g_4575c0[g_454d30[2]][g_454d50[2]] != -1) break;
                        if (g_454d30[2] == 0) break;
                        g_454d30[2]--;
                    }
                    g_455ff8 = kana_grid_item();
                    break;
                }
                if (g_4574a0[g_454d30[3]][g_454d50[3]] != -1) {
                    g_455ff8 = g_4574a0[g_454d30[3]][g_454d50[3]];
                    break;
                }
            }
        } else if (g_up & 4) {
            while (1) {
                g_454d30[3]++;
                if (g_454d30[3] >= 3) {
                    g_454d30[3] = 2;
                    g_4561c8 = 4;
                    g_455ff8 = kana_grid_item();
                    break;
                }
                if (g_4574a0[g_454d30[3]][g_454d50[3]] != -1) {
                    g_455ff8 = g_4574a0[g_454d30[3]][g_454d50[3]];
                    break;
                }
            }
        } else if (g_up & 8) {
            do {
                g_454d50[3]--;
                if (g_454d50[3] < 0) g_454d50[3] = 23;
            } while (g_4574a0[g_454d30[3]][g_454d50[3]] == -1);
            g_455ff8 = g_4574a0[g_454d30[3]][g_454d50[3]];
        } else if (g_up & 2) {
            do {
                g_454d50[3]++;
                if (g_454d50[3] >= 24) g_454d50[3] = 0;
            } while (g_4574a0[g_454d30[3]][g_454d50[3]] == -1);
            g_455ff8 = g_4574a0[g_454d30[3]][g_454d50[3]];
        }
        break;
    case 4:
        g_454d50[4] = g_kana_words_col[g_45793c];
        g_454d30[4] = g_457968[g_45793c];
        if (g_up & 1) {
            if (g_454d6c == 3) {
                g_4561c8 = 3;
                g_454d30[3] = 2;
                while (1) {
                    if (g_4574a0[g_454d30[3]][g_454d50[3]] != -1) break;
                    if (g_454d30[3] == 0) break;
                    g_454d30[3]--;
                }
            } else {
                g_4561c8 = 2;
                g_454d30[2] = 7;
                while (1) {
                    if (g_4575c0[g_454d30[2]][g_454d50[2]] != -1) break;
                    if (g_454d30[2] == 0) break;
                    g_454d30[2]--;
                }
            }
            g_455ff8 = kana_grid_item();
        } else if (g_up & 4) {
            g_4561c8 = 5;
            g_455ff8 = kana_grid_item();
        } else if (g_up & 8) {
            while (1) {
                g_454d50[4]--;
                if (g_454d50[4] < 0) {
                    g_454d50[4] = 0;
                    g_4561c8 = 5;
                    g_454d50[5] = 1;
                    g_455ff8 = kana_grid_item();
                    break;
                }
                if (g_kana_grid_kinds[g_454d30[4]][g_454d50[4]] != -1) {
                    g_455ff8 = g_kana_grid_kinds[g_454d30[4]][g_454d50[4]];
                    break;
                }
            }
        } else if (g_up & 2) {
            while (1) {
                g_454d50[4]++;
                if (g_454d50[4] >= g_457958) {
                    g_454d50[4] = g_457958 - 1;
                    g_4561c8 = 5;
                    g_454d50[5] = 0;
                    g_455ff8 = kana_grid_item();
                    break;
                }
                if (g_kana_grid_kinds[g_454d30[4]][g_454d50[4]] != -1) {
                    g_455ff8 = g_kana_grid_kinds[g_454d30[4]][g_454d50[4]];
                    break;
                }
            }
        }
        break;
    case 5:
        g_454d50[5] = g_kana_words_col[g_45793c];
        g_454d30[5] = g_457968[g_45793c];
        if (g_up & 1) {
            g_4561c8 = 4;
            g_455ff8 = kana_grid_item();
        } else if (g_up & 4) {
            g_4561c8 = 0;
            g_455ff8 = kana_grid_item();
        } else if (g_up & 8) {
            while (1) {
                g_454d50[5]--;
                if (g_454d50[5] < 0) {
                    g_454d50[5] = 0;
                    g_4561c8 = 4;
                    g_454d50[4] = g_457958 - 1;
                    g_455ff8 = kana_grid_item();
                    break;
                }
                if (g_kana_grid_done[g_454d30[5]][g_454d50[5]] != -1) {
                    g_455ff8 = g_kana_grid_done[g_454d30[5]][g_454d50[5]];
                    break;
                }
            }
        } else if (g_up & 2) {
            while (1) {
                g_454d50[5]++;
                if (g_454d50[5] >= 2) {
                    g_454d50[5] = 1;
                    g_4561c8 = 4;
                    g_454d50[4] = 0;
                    g_455ff8 = kana_grid_item();
                    break;
                }
                if (g_kana_grid_done[g_454d30[5]][g_454d50[5]] != -1) {
                    g_455ff8 = g_kana_grid_done[g_454d30[5]][g_454d50[5]];
                    break;
                }
            }
        }
        break;
    case 6:
        g_454d50[6] = g_4579a0[g_45793c - 10017];
        g_454d30[6] = g_kana_lists_row[g_45793c - 10017];
        if (g_up & 1) {
            do {
                g_454d30[6]--;
                if (g_454d30[6] < 0) g_454d30[6] = 1;
            } while (g_kana_grid_lists[g_454d30[6]][g_454d50[6]] == -1);
            g_455ff8 = g_kana_grid_lists[g_454d30[6]][g_454d50[6]];
        } else if (g_up & 4) {
            do {
                g_454d30[6]++;
                if (g_454d30[6] >= 2) g_454d30[6] = 0;
            } while (g_kana_grid_lists[g_454d30[6]][g_454d50[6]] == -1);
            g_455ff8 = g_kana_grid_lists[g_454d30[6]][g_454d50[6]];
        } else if (g_up & 8) {
            while (1) {
                g_454d50[6]--;
                if (g_454d50[6] < 0) {
                    g_454d50[6] = 0;
                    g_4561c8 = 2;
                    g_454d50[2] = 23;
                    while (1) {
                        if (g_4575c0[g_454d30[2]][g_454d50[2]] != -1) break;
                        if (g_454d50[2] == 0) break;
                        g_454d50[2]--;
                    }
                    g_455ff8 = kana_grid_item();
                    break;
                }
                if (g_kana_grid_lists[g_454d30[6]][g_454d50[6]] != -1) {
                    g_455ff8 = g_kana_grid_lists[g_454d30[6]][g_454d50[6]];
                    break;
                }
            }
        } else if (g_up & 2) {
            while (1) {
                g_454d50[6]++;
                if (g_454d50[6] >= 1) {
                    g_454d50[6] = 0;
                    g_4561c8 = 2;
                    g_454d50[2] = 0;
                    while (1) {
                        if (g_4575c0[g_454d30[2]][g_454d50[2]] != -1) break;
                        if (g_454d50[2] == 23) break;
                        g_454d50[2]++;
                    }
                    g_455ff8 = kana_grid_item();
                    break;
                }
                if (g_kana_grid_lists[g_454d30[6]][g_454d50[6]] != -1) {
                    g_455ff8 = g_kana_grid_lists[g_454d30[6]][g_454d50[6]];
                    break;
                }
            }
        }
        break;
    }
}

// FUNCTION 0x41CEB0
int kana_wait(void)
{
    int r, done;

    done = 0;
    while (1) {
        if (done) break;
        win_idle();
        input_take(&g_held, &g_down, &g_up);
        kana_mouse();
        kana_keys();
        kana_light_new(1);
        if ((g_up & 32) && g_455ff8 != -1) {
            if (g_4561c8 == 6) {
                int i = g_45793c - 10017;

                if (i == 0) {
                    if (g_4578c0.first > 0) {
                        sound_play(0, 0);
                        g_4578c0.first--;
                        kana_letters_grid();
                        kana_light();
                    } else {
                        sound_play(2, 0);
                    }
                } else {
                    if (g_4578c0.first < g_4578c0.lines - g_4578c0.rows) {
                        sound_play(0, 0);
                        g_4578c0.first++;
                        kana_letters_grid();
                        kana_light();
                    } else {
                        sound_play(2, 0);
                    }
                }
            } else {
                sound_play(0, 0);
                switch (g_4561c8) {
                case 0:
                    g_457944 = g_45793c - 8;
                    break;
                case 1: case 4: case 5:
                    switch (g_45793c) {
                    case 0: g_454d6c = 0; g_456004 = 1; kana_letters_make(); kana_light(); break;
                    case 1: g_454d6c = 1; g_456004 = 2; kana_letters_make(); kana_light(); break;
                    case 2: g_454d6c = 2; g_456004 = 3; kana_letters_make(); kana_light(); break;
                    case 3: g_454d6c = 3; g_456004 = 4; kana_letters_make(); kana_light(); break;
                    case 4: r = 1; done = 1; break;
                    case 5: r = 0; done = 1; break;
                    case 6: kana_set(0, 0); kana_name_make(); kana_light(); break;
                    case 7:
                        mem_zero(g_457948, 13);
                        str_copy(g_457948, g_first_names[g_457940]);
                        kana_name_make();
                        kana_light();
                        g_457944 = 0;
                        break;
                    }
                    break;
                case 2:
                    kana_set(g_457944, g_4578c0.items[g_45793c - 17].text);
                    kana_name_make();
                    if (g_457944 < 5) g_457944++;
                    kana_light();
                    break;
                case 3:
                    g_456004 = g_45793c - 5013;
                    kana_letters_make();
                    kana_light();
                    break;
                }
            }
            frame_show(-1, 0, 0, 0, 1, 0);
        }
    }
    return r;
}

// FUNCTION 0x41D190
int kana_run(int who, char *name)
{
    int n;

    mem_zero(g_457948, 13);
    str_copy(g_457948, name);
    g_457940 = who;
    g_457944 = 0;
    g_454d6c = 0;
    g_456004 = 1;
    g_45793c = -1;
    g_4561c8 = -1;
    g_455ff8 = -1;
    g_457964 = -1;
    g_456000 = -1;
    g_455ffc = -1;
    kana_entry_clear();
    kana_entry_make();
    kana_mouse();
    kana_light_new(0);
    memset(&g_454d30, 0, 28);
    memset(&g_454d50, 0, 28);
    g_456328 = 1;
    frame_show(-1, 0, 0, 0, 1, 0);
    n = kana_wait();
    if (n) str_copy(name, g_457948);
    g_456328 = 0;
    kana_entry_free();
    return n;
}

// FUNCTION 0x41D280
void letter_clear(Letters *l)
{
    l->mem = 0;
    l->items = 0;
    l->n = 0;
}

/* The letters of page n of a table, each drawn on its own. In the table: s: a gap,
 * r: the next row, e: the end, otherwise the two bytes of a letter. */
// FUNCTION 0x41D290
void letters_make(Letters *l, int size, int x, int y, int x_gap, int y_gap, int colour,
    int colour_on, int colour_chosen, int kind, BYTE *data, int n)
{
    int col, row, x0, pitch, m;
    BYTE *s, *p;
    BYTE c;
    Letter *it;
    char t[8];
    Layer pic;

    letters_free(l);
    l->first = 0;
    l->rows = 8;
    s = 0;
    col = 0;
    row = 0;
    if (data && n < *(int *)data)
        s = data + ((int *)data)[n + 1] + *(int *)data * 4 + 4;
    if (s) {
        layer_free(&pic);
        layer_alloc(size, size, &pic);
        x0 = x;
        l->y = y;
        l->pitch = pitch = size + y_gap;
        p = s;
        l->lines = l->n = 0;
        while (1) {
            c = *p++;
            if (c == 0 || c == 'e')
                break;
            if (c == 's')
                continue;
            if (c == 'r') {
                l->lines++;
                continue;
            }
            p++;
            l->n++;
        }
        l->lines++;
        if (l->n) {
            l->mem = GlobalAlloc(GMEM_SHARE | GHND, l->n * 40);
            l->items = GlobalLock(l->mem);
            it = l->items;
            p = s;
            while (1) {
                c = *p++;
                if (c == 0 || c == 'e')
                    break;
                if (c == 's') {
                    col++;
                    x += size + x_gap;
                    continue;
                }
                if (c == 'r') {
                    col = 0;
                    row++;
                    x = x0;
                    y += pitch;
                    continue;
                }
                it->mem = GlobalAlloc(GMEM_SHARE | GHND, size * size + 4);
                it->data = GlobalLock(it->mem);
                t[0] = c;
                t[1] = *p++;
                t[2] = 0;
                text_draw(t, 0, 0, colour, 0, size, &pic, 1);
                mem_copy(it->data, pic.data, size * size + 4);
                it->x = x;
                it->y = y;
                it->col = col;
                it->row = row;
                str_copy(it->text, t);
                col++;
                x += size + x_gap;
                it++;
            }
        }
        layer_free(&pic);
    }
}

// FUNCTION 0x41D4A0
void letters_free(Letters *l)
{
    int i;
    Letter *q;

    if (l->mem) {
        q = l->items;
        for (i = 0; i < l->n; i++) {
            if (q->mem) {
                GlobalUnlock(q->mem);
                GlobalFree(q->mem);
            }
            q++;
        }
        GlobalUnlock(l->mem);
        GlobalFree(l->mem);
        l->mem = 0;
        l->items = 0;
        l->n = 0;
    }
}

// FUNCTION 0x41D500
void letters_draw(Letters *l)
{
    int i, w, h, c, y;
    Letter *q;
    WORD *p;

    q = l->items;
    if (q && l->n) {
        for (i = 0; i < l->n; i++) {
            p = q->data;
            if (p && q->row >= l->first && q->row < l->first + l->rows) {
                switch (q->on) {
                case 2: c = 5; break;
                case 1: c = 3; break;
                case 0: c = 1; break;
                }
                w = *p++;
                y = (q->row - l->first) * l->pitch + l->y;
                h = *p++;
                q->y = y;
                pict_draw(p, w, h, 0, 0, q->x + 2, y + 2, 1, 0, -1, 2, 0, 0);
                pict_draw(p, w, h, 0, 0, q->x, y, 1, 0, -1, c, 0, 0);
            }
            q++;
        }
    }
}

// FUNCTION 0x41D620
int letters_at(Letters *l, int x, int y)
{
    int i;
    Letter *q;

    if (l->items && l->n) {
        q = l->items;
        for (i = 0; i < l->n; i++) {
            if (q->data && q->row >= l->first && q->row < l->first + l->rows) {
                q->y = (q->row - l->first) * l->pitch + l->y;
                if (x >= q->x - 2 && x <= q->x + 26 && y >= q->y - 2 && y <= q->y + 26) return i;
            }
            q++;
        }
    }
    return -1;
}
