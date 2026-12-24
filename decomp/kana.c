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
// SYMBOL 0x453C68 g_sys_lit
// SYMBOL 0x453D10 g_sys_plain
// SYMBOL 0x454D30 g_kana_rows
// SYMBOL 0x454D50 g_kana_cols
// SYMBOL 0x454D6C g_kana_kind
// SYMBOL 0x454D70 g_kana_mem
// SYMBOL 0x454D78 g_kana_reading_rows
// SYMBOL 0x454F08 g_kana_letter_rows
// SYMBOL 0x455EA8 g_kana_name_lit
// SYMBOL 0x455F50 g_kana_name_plain
// SYMBOL 0x455FF8 g_kana_at
// SYMBOL 0x455FFC g_kana_mx
// SYMBOL 0x456000 g_kana_my
// SYMBOL 0x456004 g_kana_page
// SYMBOL 0x456008 g_kana_words_over
// SYMBOL 0x4560E8 g_kana_words_lit
// SYMBOL 0x4561C8 g_kana_part
// SYMBOL 0x4561D0 g_kana_words_plain
// SYMBOL 0x4562B0 g_kana_part_drawn
// SYMBOL 0x4562B8 g_kana_titles_pics
// SYMBOL 0x456328 g_kana_shown
// SYMBOL 0x456330 g_kana_down_plain
// SYMBOL 0x456350 g_kana_down_lit
// SYMBOL 0x456370 g_kana_letter_cols
// SYMBOL 0x457310 g_kana_reading_cols
// SYMBOL 0x4574A0 g_kana_grid_readings
// SYMBOL 0x4575C0 g_kana_grid_letters
// SYMBOL 0x4578C0 g_kana_letters
// SYMBOL 0x4578E0 g_kana_readings
// SYMBOL 0x457900 g_kana_up_lit
// SYMBOL 0x457920 g_kana_up_plain
// SYMBOL 0x45793C g_kana_now
// SYMBOL 0x457940 g_kana_which
// SYMBOL 0x457944 g_kana_caret
// SYMBOL 0x457948 g_kana_name
// SYMBOL 0x457958 g_kana_kinds_n
// SYMBOL 0x45795C g_kana_scrolls
// SYMBOL 0x457960 g_kana_data
// SYMBOL 0x457964 g_kana_drawn
// SYMBOL 0x457968 g_kana_words_row
// SYMBOL 0x457988 g_kana_name_row
// SYMBOL 0x4579A0 g_kana_lists_col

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
static int g_kana_kind;
static HGLOBAL g_kana_mem;
LOCAL int g_kana_at;
static int g_kana_mx;
static int g_kana_my;
static int g_kana_page;
static int g_kana_part;
static int g_kana_part_drawn;
static Layer g_kana_titles_pics[4];
#ifdef WA_PORT
extern int kana_cols_[], kana_words_[];     /* what lies before a table counts, see src/port/vars.c */
#define g_kana_shown     kana_cols_[0]
#define g_kana_drawn     kana_words_[0]
#define g_kana_words_row (kana_words_ + 1)
#else
static int g_kana_shown;
#endif
static int g_kana_now;
static int g_kana_which;
static int g_kana_caret;
static int g_kana_kinds_n;
static int g_kana_scrolls;
static BYTE *g_kana_data;
#ifndef WA_PORT
static int g_kana_drawn;
static int g_kana_words_row[8];
#endif
extern BYTE g_down;
extern BYTE g_held;
extern int g_mouse_x;
extern int g_mouse_y;
extern BYTE g_up;
void input_take(BYTE *held, BYTE *down, BYTE *up);
static Layer g_kana_name_plain[6], g_kana_name_lit[6];
static char g_kana_name[16];
extern char g_kana_blank[];           /* the empty letter */
int str_differs(char *a, char *b);
static int g_kana_grid_readings[3][24];
static Letters g_kana_letters, g_kana_readings;
static Layer g_kana_words_plain[8], g_kana_words_over[8], g_kana_words_lit[8], g_kana_up_plain, g_kana_up_lit, g_kana_down_plain, g_kana_down_lit;
extern int g_kana_grid_letters[][24], g_kana_grid_name[][6], g_kana_grid_pages[][2], g_kana_grid_kinds[][4], g_kana_grid_done[][2], g_kana_grid_lists[][1];
extern int g_kana_cols[7], g_kana_rows[7], g_kana_name_row[], g_kana_reading_cols[], g_kana_reading_rows[], g_kana_letter_cols[], g_kana_letter_rows[], g_kana_name_col[], g_kana_lists_col[], g_kana_lists_row[];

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
    layer_init_n(&g_kana_titles_pics[0], 4);
    layer_init_n(&g_kana_words_plain[0], 8);
    layer_init_n(&g_kana_words_over[0], 8);
    layer_init_n(&g_kana_words_lit[0], 8);
    layer_init(&g_kana_up_plain);
    layer_init(&g_kana_up_lit);
    layer_init(&g_kana_down_plain);
    layer_init(&g_kana_down_lit);
    letter_clear(&g_kana_readings);
    g_kana_mem = 0;
    g_kana_data = 0;
    kana_entry_clear();
    g_kana_shown = 0;
}

// FUNCTION 0x41B3B0
void kana_entry_clear(void)
{
    layer_init_n(&g_kana_name_plain[0], 6);
    layer_init_n(&g_kana_name_lit[0], 6);
    letter_clear(&g_kana_letters);
    g_kana_shown = 0;
}

// FUNCTION 0x41B3F0
void kana_free(void)
{
    layer_free_n(&g_kana_titles_pics[0], 4);
    layer_free_n(&g_kana_words_plain[0], 8);
    layer_free_n(&g_kana_words_over[0], 8);
    layer_free_n(&g_kana_words_lit[0], 8);
    layer_free(&g_kana_up_plain);
    layer_free(&g_kana_up_lit);
    layer_free(&g_kana_down_plain);
    layer_free(&g_kana_down_lit);
    letters_free(&g_kana_readings);
    if (g_kana_mem) {
        GlobalUnlock(g_kana_mem);
        GlobalFree(g_kana_mem);
        g_kana_mem = 0;
        g_kana_data = 0;
    }
    kana_entry_free();
    g_kana_shown = 0;
}

// FUNCTION 0x41B4B0
void kana_entry_free(void)
{
    layer_free_n(&g_kana_name_plain[0], 6);
    layer_free_n(&g_kana_name_lit[0], 6);
    letters_free(&g_kana_letters);
    g_kana_shown = 0;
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
        layer_alloc(w, 24, &g_kana_titles_pics[i]);
        g_kana_titles_pics[i].x = 40;
        g_kana_titles_pics[i].y = 25;
        text_draw(g_kana_titles[i], 0, 0, 1, 2, 24, &g_kana_titles_pics[i], 1);
    }
    q = g_kana_words_lit;
    for (k = 0; k < 8; k++) {
        w = (str_size(g_kana_words[k]) >> 1) * 24;
        layer_alloc(w, 24, &g_kana_words_plain[k]);
        layer_alloc(w, 24, &g_kana_words_over[k]);
        layer_alloc(w, 24, q);
        g_kana_words_lit[k].x = g_kana_words_x[k];
        g_kana_words_over[k].x = g_kana_words_lit[k].x;
        g_kana_words_plain[k].x = g_kana_words_over[k].x;
        g_kana_words_lit[k].y = g_kana_words_y[k];
        g_kana_words_over[k].y = g_kana_words_lit[k].y;
        g_kana_words_plain[k].y = g_kana_words_over[k].y;
        text_draw(g_kana_words[k], 0, 0, 1, 2, 24, &g_kana_words_plain[k], 1);
        text_draw(g_kana_words[k], 0, 0, 3, 2, 24, &g_kana_words_over[k], 1);
        text_draw(g_kana_words[k], 0, 0, 5, 2, 24, q, 1);
        q++;
    }
    layer_alloc(24, 24, &g_kana_up_plain);
    layer_alloc(24, 24, &g_kana_up_lit);
    g_kana_up_lit.x = 606;
    g_kana_up_plain.x = 606;
    g_kana_up_lit.y = 82;
    g_kana_up_plain.y = 82;
    text_draw("\201\242", 0, 0, 4, 2, 24, &g_kana_up_plain, 1);
    text_draw("\201\243", 0, 0, 4, 2, 24, &g_kana_up_lit, 1);
    layer_alloc(24, 24, &g_kana_down_plain);
    layer_alloc(24, 24, &g_kana_down_lit);
    g_kana_down_lit.x = 606;
    g_kana_down_plain.x = 606;
    g_kana_down_lit.y = 264;
    g_kana_down_plain.y = 264;
    text_draw("\201\244", 0, 0, 4, 2, 24, &g_kana_down_plain, 1);
    text_draw("\201\245", 0, 0, 4, 2, 24, &g_kana_down_lit, 1);
    pak_load("wames.pak", "n2mes005.mes", 1, &g_kana_mem, 0);
    m = GlobalLock(g_kana_mem);
    g_kana_data = m;
    letters_make(&g_kana_readings, 24, 24, 321, 2, 2, 1, 2, 3, 2, m, 0);
    kana_readings_grid();
}

// FUNCTION 0x41B7B0
void kana_entry_make(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        g_kana_titles_pics[i].on = 0;
    }
    g_kana_titles_pics[g_kana_which].on = 1;
    if (g_kana_which != 2) {
        g_kana_kinds_n = 4;
        if (g_kana_which == 3) {
L_41b7f0:
            g_kana_kinds_n = 2;
        }
    } else {
        goto L_41b7f0;
    }
    kana_name_make();
    kana_letters_make();
    kana_light();
}

/* Letter n of the name becomes c; without c the last letter goes. Empty letters at the end
 * are cut off, and g_kana_caret is the place for the next one. */
// FUNCTION 0x41B810
void kana_set(int n, char *c)
{
    int i, k;
    char s[13];

    if (c) {
        byte_copy(&g_kana_name[n * 2], c, 2);
        byte_copy(s, g_kana_name, 13);
        mem_zero(g_kana_name, 13);
        for (i = 0; i < 6; i++) {
            k = i;
            k += i;
            if (s[k])
                byte_copy(&g_kana_name[k], &s[k], 2);
            else
                byte_copy(&g_kana_name[k], g_kana_blank, 2);
        }
        for (i = 5; i >= 0; i--) {
            k = i;
            k += i;
            if (str_differs(&g_kana_name[k], g_kana_blank))
                break;
            g_kana_name[k] = 0;
        }
    } else {
        for (i = 5; i >= 0; i--) {
            k = i;
            k += i;
            if (g_kana_name[k]) {
                g_kana_name[k] = 0;
                break;
            }
        }
        for (i = 5; i >= 0; i--) {
            k = i;
            k += i;
            if (str_differs(&g_kana_name[k], g_kana_blank) == 0)
                g_kana_name[k] = 0;
            else if (g_kana_name[k])
                break;
        }
        for (i = 0; i < 6; i++) {
            k = i;
            k += i;
            if (g_kana_name[k] == 0) {
                g_kana_caret = i;
                break;
            }
            if (i == 5)
                g_kana_caret = 5;
        }
    }
}

// FUNCTION 0x41B940
void kana_name_make(void)
{
    int i;
    char s[4];

    for (i = 0; i < 6; i++) {
        layer_alloc(24, 24, &g_kana_name_plain[i]);
        layer_alloc(24, 24, &g_kana_name_lit[i]);
        g_kana_name_plain[i].x = g_kana_name_lit[i].x = g_kana_name_x[i];
        g_kana_name_plain[i].y = g_kana_name_lit[i].y = 25;
        if (i < str_size(g_kana_name) >> 1) byte_copy(s, &g_kana_name[i * 2], 2);
        else byte_copy(s, g_kana_box, 2);
        s[2] = 0;
        text_draw(s, 0, 0, 1, 2, 24, &g_kana_name_plain[i], 1);
        text_draw(s, 0, 0, 3, 2, 24, &g_kana_name_lit[i], 1);
    }
}

// FUNCTION 0x41BA40
void kana_letters_make(void)
{
    letters_make(&g_kana_letters, 24, 24, 82, 2, 2, 1, 2, 3, 2, g_kana_data, g_kana_page);
    kana_letters_grid();
}

// FUNCTION 0x41BA80
void kana_readings_grid(void)
{
    int i;
    Letter *p;

    memset(g_kana_grid_readings, -1, 288);
    i = 0;
    if (g_kana_readings.n > 0) {
        p = g_kana_readings.items;
        do {
        if (p->row >= g_kana_readings.first && p->row < g_kana_readings.first + g_kana_readings.rows) {
            g_kana_grid_readings[p->row - g_kana_readings.first][p->col] = i + 5017;
            g_kana_reading_cols[i] = p->col;
            g_kana_reading_rows[i] = p->row - g_kana_readings.first;
        }
        p++;
        i++;
        } while (i < g_kana_readings.n);
    }
}

// FUNCTION 0x41BB00
void kana_letters_grid(void)
{
    int i;
    Letter *p;

    memset(g_kana_grid_letters, -1, 768);
    i = 0;
    if (g_kana_letters.n > 0) {
        p = g_kana_letters.items;
        do {
        if (p->row >= g_kana_letters.first && p->row < g_kana_letters.first + g_kana_letters.rows) {
            g_kana_grid_letters[p->row - g_kana_letters.first][p->col] = i + 17;
            g_kana_letter_cols[i] = p->col;
            g_kana_letter_rows[i] = p->row - g_kana_letters.first;
        }
        p++;
        i++;
        } while (i < g_kana_letters.n);
    }
}

// FUNCTION 0x41BB80
void kana_light(void)
{
    int i, *on;

    for (i = 0; i < 8; i++) {
        g_kana_words_plain[i].on = 1;
        g_kana_words_over[i].on = 0;
        g_kana_words_lit[i].on = 0;
    }
    g_kana_words_plain[g_kana_kind].on = 0;
    g_kana_words_over[g_kana_kind].on = 0;
    g_kana_words_lit[g_kana_kind].on = 1;
    if (g_kana_which == 2 || g_kana_which == 3) {
        g_kana_words_plain[2].on = 0;
        g_kana_words_plain[3].on = 0;
    }
    for (i = 0; i < 6; i++) {
        g_kana_name_plain[i].on = 1;
        g_kana_name_lit[i].on = 0;
    }
    g_kana_up_plain.on = 0;
    g_kana_up_lit.on = 0;
    g_kana_down_plain.on = 0;
    g_kana_down_lit.on = 0;
    g_kana_scrolls = 0;
    if (g_kana_kind == 3 && g_kana_letters.lines > 8) {
        g_kana_up_plain.on = 1;
        g_kana_up_lit.on = 0;
        g_kana_down_plain.on = 1;
        g_kana_down_lit.on = 0;
        g_kana_scrolls = 1;
    }
    i = 0;
    if (g_kana_letters.n > 0) {
        on = &g_kana_letters.items->on;
        do {
            *on = 0;
            on += sizeof(Letter) / sizeof(int);
            i++;
        } while (i < g_kana_letters.n);
    }
    i = 0;
    if (g_kana_readings.n > 0) {
        on = &g_kana_readings.items->on;
        do {
            *on = 0;
            on += sizeof(Letter) / sizeof(int);
            i++;
        } while (i < g_kana_readings.n);
    }
    if (g_kana_kind == 3) {
        g_kana_readings.items[g_kana_page - 4].on = 2;
    }
    switch (g_kana_part) {
    case 0:
        i = g_kana_now - 8;
        g_kana_name_plain[i].on = 0;
        g_kana_name_lit[i].on = 1;
        break;
    case 1:
    case 4:
    case 5:
        i = g_kana_now;
        g_kana_words_plain[i].on = 0;
        g_kana_words_over[i].on = 1;
        g_kana_words_lit[i].on = 0;
        break;
    case 2:
        i = g_kana_now - 17;
        g_kana_letters.items[i].on = 1;
        break;
    case 3:
        i = g_kana_now - 5017;
        g_kana_readings.items[i].on = 1;
        break;
    case 6:
        i = g_kana_now - 10017;
        if (i == 0) {
            g_kana_up_plain.on = 0;
            g_kana_up_lit.on = 1;
        } else {
            g_kana_down_plain.on = 0;
            g_kana_down_lit.on = 1;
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

    x = g_kana_caret * 28 + 184;
    x1 = x + 26;
    x -= 2;
    box_fill(x + 2, 54, x1 + 2, 56, 2);
    box_fill(x, 52, x1, 54, 4);
}

// FUNCTION 0x41BE20
void kana_draw(void)
{
    if (g_kana_shown) {
        layer_show_n(&g_kana_titles_pics[0], 4);
        kana_line(64);
        letters_draw(&g_kana_letters);
        if (g_kana_kind == 3) {
            kana_line(303);
            letters_draw(&g_kana_readings);
            layer_show(&g_kana_up_plain);
            layer_show(&g_kana_up_lit);
            layer_show(&g_kana_down_plain);
            layer_show(&g_kana_down_lit);
        }
        kana_line(412);
        kana_cursor();
        layer_show_n(&g_kana_words_plain[0], 8);
        layer_show_n(&g_kana_words_over[0], 8);
        layer_show_n(&g_kana_words_lit[0], 8);
        layer_show_n(&g_kana_name_plain[0], 6);
        layer_show_n(&g_kana_name_lit[0], 6);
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
        x = g_kana_name_plain[n].x;
        y = g_kana_name_plain[n].y;
        x1 = g_kana_name_plain[n].w + x;
        y1 = g_kana_name_plain[n].h + y;
        break;
    case 1: case 4: case 5:
        x = g_kana_words_plain[n].x;
        y = g_kana_words_plain[n].y;
        x1 = g_kana_words_plain[n].w + x;
        y1 = g_kana_words_plain[n].h + y;
        break;
    case 2:
        p = &g_kana_letters.items[n - 17];
        x = p->x;
        y = p->y;
        x1 = x + 24;
        y1 = y + 24;
        break;
    case 3:
        p = &g_kana_readings.items[n - 5017];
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

    n = g_kana_at;
    if (g_kana_drawn != n || g_kana_part_drawn != g_kana_part) {
        g_kana_now = n;
        kana_light();
        if (a1) {
            kana_redraw(g_kana_part_drawn, g_kana_drawn);
            kana_redraw(g_kana_part, g_kana_at);
        }
        g_kana_drawn = g_kana_at;
        g_kana_part_drawn = g_kana_part;
    }
}

// FUNCTION 0x41C0D0
void kana_mouse(void)
{
    int i;

    if (g_mouse_x != g_kana_mx || g_mouse_y != g_kana_my) {
        g_kana_mx = g_mouse_x;
        g_kana_my = g_mouse_y;
        g_kana_at = -1;
        g_kana_part = -1;
        for (i = 0; i < 8; i++) {
            if (g_kana_words_plain[i].on || g_kana_words_over[i].on || g_kana_words_lit[i].on) {
                if (g_mouse_x >= g_kana_words_plain[i].x - 2 && g_mouse_x <= g_kana_words_plain[i].w + g_kana_words_plain[i].x + 2 && g_mouse_y >= g_kana_words_plain[i].y - 2 && g_mouse_y <= g_kana_words_plain[i].h + g_kana_words_plain[i].y + 2) {
                    g_kana_at = i;
                    g_kana_part = g_kana_words_part[i];
                    break;
                }
            }
        }
        if (g_kana_at == -1) {
            for (i = 0; i < 6; i++) {
                if (g_mouse_x >= g_kana_name_plain[i].x - 2 && g_mouse_x <= g_kana_name_plain[i].w + g_kana_name_plain[i].x + 2 && g_mouse_y >= g_kana_name_plain[i].y - 2 && g_mouse_y <= g_kana_name_plain[i].h + g_kana_name_plain[i].y + 2) {
                    g_kana_at = i + 8;
                    g_kana_part = 0;
                    break;
                }
            }
        }
        if (g_kana_at == -1) {
            i = letters_at(&g_kana_letters, g_mouse_x, g_mouse_y);
            if (i != -1) {
                g_kana_at = i + 17;
                g_kana_part = 2;
            }
        }
        if (g_kana_at == -1 && g_kana_kind == 3) {
            i = letters_at(&g_kana_readings, g_mouse_x, g_mouse_y);
            if (i != -1) {
                g_kana_at = i + 5017;
                g_kana_part = 3;
            }
        }
        if (g_kana_at == -1 && (g_kana_up_plain.on || g_kana_up_lit.on)) {
            if (g_mouse_x >= 604 && g_mouse_x <= 632 && g_mouse_y >= 80 && g_mouse_y <= 108) {
                g_kana_at = 10017;
                g_kana_part = 6;
            }
        }
        if (g_kana_at == -1 && (g_kana_down_plain.on || g_kana_down_lit.on)) {
            if (g_mouse_x >= 604 && g_mouse_x <= 632 && g_mouse_y >= 262 && g_mouse_y <= 290) {
                g_kana_at = 10018;
                g_kana_part = 6;
            }
        }
    }
}

// FUNCTION 0x41C330
int kana_grid_item(void)
{
    int n = -1;

    switch (g_kana_part) {
    case 0:
        n = g_kana_grid_name[g_kana_rows[0]][g_kana_cols[0]];
        if (n == -1) {
            g_kana_cols[0] = 0;
            g_kana_rows[0] = 0;
            n = g_kana_grid_name[0][0];
        }
        break;
    case 1:
        n = g_kana_grid_pages[g_kana_rows[1]][g_kana_cols[1]];
        if (n == -1) {
            g_kana_cols[1] = 0;
            g_kana_rows[1] = 0;
            n = g_kana_grid_pages[0][0];
        }
        break;
    case 4:
        n = g_kana_grid_kinds[g_kana_rows[4]][g_kana_cols[4]];
        if (n == -1) {
            g_kana_cols[4] = 0;
            g_kana_rows[4] = 0;
            n = g_kana_grid_kinds[0][0];
        }
        break;
    case 5:
        n = g_kana_grid_done[g_kana_rows[5]][g_kana_cols[5]];
        if (n == -1) {
            g_kana_cols[5] = 0;
            g_kana_rows[5] = 0;
            n = g_kana_grid_done[0][0];
        }
        break;
    case 2:
        n = g_kana_grid_letters[g_kana_rows[2]][g_kana_cols[2]];
        if (n == -1) {
            g_kana_cols[2] = 0;
            g_kana_rows[2] = 0;
            n = g_kana_grid_letters[0][0];
        }
        break;
    case 3:
        n = g_kana_grid_readings[g_kana_rows[3]][g_kana_cols[3]];
        if (n == -1) {
            g_kana_cols[3] = 0;
            g_kana_rows[3] = 0;
            n = g_kana_grid_readings[0][0];
        }
        break;
    case 6:
        n = g_kana_grid_lists[g_kana_rows[6]][g_kana_cols[6]];
        if (n == -1) {
            g_kana_cols[6] = 0;
            g_kana_rows[6] = 0;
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
    if (g_kana_at == -1) {
        g_kana_cols[2] = 0;
        g_kana_rows[2] = 0;
        g_kana_part = 2;
        g_kana_at = g_kana_grid_letters[0][0];
        return;
    }
    switch (g_kana_part) {
    case 0:
        g_kana_cols[0] = g_kana_name_col[g_kana_now - 8];
        g_kana_rows[0] = g_kana_name_row[g_kana_now - 8];
        if (g_up & 1) {
            g_kana_part = 5;
            g_kana_at = kana_grid_item();
        } else if (g_up & 4) {
            g_kana_part = 1;
            g_kana_at = kana_grid_item();
        } else if (g_up & 8) {
            while (1) {
                g_kana_cols[0]--;
                if (g_kana_cols[0] < 0) {
                    g_kana_cols[0] = 0;
                    g_kana_part = 1;
                    g_kana_cols[1] = 1;
                    g_kana_at = kana_grid_item();
                    break;
                }
                if (g_kana_grid_name[g_kana_rows[0]][g_kana_cols[0]] != -1) {
                    g_kana_at = g_kana_grid_name[g_kana_rows[0]][g_kana_cols[0]];
                    break;
                }
            }
        } else if (g_up & 2) {
            while (1) {
                g_kana_cols[0]++;
                if (g_kana_cols[0] >= 6) {
                    g_kana_cols[0] = 5;
                    g_kana_part = 1;
                    g_kana_cols[1] = 0;
                    g_kana_at = kana_grid_item();
                    break;
                }
                if (g_kana_grid_name[g_kana_rows[0]][g_kana_cols[0]] != -1) {
                    g_kana_at = g_kana_grid_name[g_kana_rows[0]][g_kana_cols[0]];
                    break;
                }
            }
        }
        break;
    case 1:
        g_kana_cols[1] = g_kana_words_col[g_kana_now];
        g_kana_rows[1] = g_kana_words_row[g_kana_now];
        if (g_up & 1) {
            g_kana_part = 0;
            g_kana_at = kana_grid_item();
        } else if (g_up & 4) {
            g_kana_part = 2;
            g_kana_rows[2] = 0;
            while (1) {
                if (g_kana_grid_letters[g_kana_rows[2]][g_kana_cols[2]] != -1) break;
                if (g_kana_rows[2] == 7) break;
                g_kana_rows[2]++;
            }
            g_kana_at = kana_grid_item();
        } else if (g_up & 8) {
            while (1) {
                g_kana_cols[1]--;
                if (g_kana_cols[1] < 0) {
                    g_kana_cols[1] = 0;
                    g_kana_part = 0;
                    g_kana_cols[0] = 5;
                    g_kana_at = kana_grid_item();
                    break;
                }
                if (g_kana_grid_pages[g_kana_rows[1]][g_kana_cols[1]] != -1) {
                    g_kana_at = g_kana_grid_pages[g_kana_rows[1]][g_kana_cols[1]];
                    break;
                }
            }
        } else if (g_up & 2) {
            while (1) {
                g_kana_cols[1]++;
                if (g_kana_cols[1] >= 2) {
                    g_kana_cols[1] = 1;
                    g_kana_part = 0;
                    g_kana_cols[0] = 0;
                    g_kana_at = kana_grid_item();
                    break;
                }
                if (g_kana_grid_pages[g_kana_rows[1]][g_kana_cols[1]] != -1) {
                    g_kana_at = g_kana_grid_pages[g_kana_rows[1]][g_kana_cols[1]];
                    break;
                }
            }
        }
        break;
    case 2:
        g_kana_cols[2] = g_kana_letter_cols[g_kana_now - 17];
        g_kana_rows[2] = g_kana_letter_rows[g_kana_now - 17];
        if (g_up & 1) {
            while (1) {
                g_kana_rows[2]--;
                if (g_kana_rows[2] < 0) {
                    g_kana_rows[2] = 0;
                    g_kana_part = 1;
                    g_kana_at = kana_grid_item();
                    break;
                }
                if (g_kana_grid_letters[g_kana_rows[2]][g_kana_cols[2]] != -1) {
                    g_kana_at = g_kana_grid_letters[g_kana_rows[2]][g_kana_cols[2]];
                    break;
                }
            }
        } else if (g_up & 4) {
            while (1) {
                g_kana_rows[2]++;
                if (g_kana_rows[2] >= 8) {
                    g_kana_rows[2] = 7;
                    if (g_kana_kind == 3) {
                        g_kana_part = 3;
                        g_kana_rows[3] = 0;
                        while (1) {
                            if (g_kana_grid_readings[g_kana_rows[3]][g_kana_cols[3]] != -1) break;
                            if (g_kana_rows[3] == 2) break;
                            g_kana_rows[3]++;
                        }
                        
                    } else {
                        g_kana_part = 4;
                        
                    }
                    g_kana_at = kana_grid_item();
                    break;
                }
                if (g_kana_grid_letters[g_kana_rows[2]][g_kana_cols[2]] != -1) {
                    g_kana_at = g_kana_grid_letters[g_kana_rows[2]][g_kana_cols[2]];
                    break;
                }
            }
        } else if (g_up & 8) {
            while (1) {
                g_kana_cols[2]--;
                if (g_kana_cols[2] < 0) {
                    if (g_kana_scrolls) {
                        g_kana_cols[2] = 0;
                        g_kana_part = 6;
                        g_kana_cols[6] = 0;
                        g_kana_at = kana_grid_item();
                        return;
                    }
                    g_kana_cols[2] = 23;
                }
                if (g_kana_grid_letters[g_kana_rows[2]][g_kana_cols[2]] != -1) {
                    g_kana_at = g_kana_grid_letters[g_kana_rows[2]][g_kana_cols[2]];
                    break;
                }
            }
        } else if (g_up & 2) {
            while (1) {
                g_kana_cols[2]++;
                if (g_kana_cols[2] >= 24) {
                    if (g_kana_scrolls) {
                        g_kana_cols[2] = 23;
                        g_kana_part = 6;
                        g_kana_cols[6] = 0;
                        g_kana_at = kana_grid_item();
                        return;
                    }
                    g_kana_cols[2] = 0;
                }
                if (g_kana_grid_letters[g_kana_rows[2]][g_kana_cols[2]] != -1) {
                    g_kana_at = g_kana_grid_letters[g_kana_rows[2]][g_kana_cols[2]];
                    break;
                }
            }
        }
        break;
    case 3:
#ifdef WA_PORT      /* here and in 6 the exe looks far outside when nothing is lit; here it finds 0 */
        if (g_kana_now < 0) g_kana_cols[3] = g_kana_rows[3] = 0; else {
#endif
        g_kana_cols[3] = g_kana_reading_cols[g_kana_now - 5017];
        g_kana_rows[3] = g_kana_reading_rows[g_kana_now - 5017];
#ifdef WA_PORT
        }
#endif
        if (g_up & 1) {
            while (1) {
                g_kana_rows[3]--;
                if (g_kana_rows[3] < 0) {
                    g_kana_rows[3] = 0;
                    g_kana_part = 2;
                    g_kana_rows[2] = 7;
                    while (1) {
                        if (g_kana_grid_letters[g_kana_rows[2]][g_kana_cols[2]] != -1) break;
                        if (g_kana_rows[2] == 0) break;
                        g_kana_rows[2]--;
                    }
                    g_kana_at = kana_grid_item();
                    break;
                }
                if (g_kana_grid_readings[g_kana_rows[3]][g_kana_cols[3]] != -1) {
                    g_kana_at = g_kana_grid_readings[g_kana_rows[3]][g_kana_cols[3]];
                    break;
                }
            }
        } else if (g_up & 4) {
            while (1) {
                g_kana_rows[3]++;
                if (g_kana_rows[3] >= 3) {
                    g_kana_rows[3] = 2;
                    g_kana_part = 4;
                    g_kana_at = kana_grid_item();
                    break;
                }
                if (g_kana_grid_readings[g_kana_rows[3]][g_kana_cols[3]] != -1) {
                    g_kana_at = g_kana_grid_readings[g_kana_rows[3]][g_kana_cols[3]];
                    break;
                }
            }
        } else if (g_up & 8) {
            do {
                g_kana_cols[3]--;
                if (g_kana_cols[3] < 0) g_kana_cols[3] = 23;
            } while (g_kana_grid_readings[g_kana_rows[3]][g_kana_cols[3]] == -1);
            g_kana_at = g_kana_grid_readings[g_kana_rows[3]][g_kana_cols[3]];
        } else if (g_up & 2) {
            do {
                g_kana_cols[3]++;
                if (g_kana_cols[3] >= 24) g_kana_cols[3] = 0;
            } while (g_kana_grid_readings[g_kana_rows[3]][g_kana_cols[3]] == -1);
            g_kana_at = g_kana_grid_readings[g_kana_rows[3]][g_kana_cols[3]];
        }
        break;
    case 4:
        g_kana_cols[4] = g_kana_words_col[g_kana_now];
        g_kana_rows[4] = g_kana_words_row[g_kana_now];
        if (g_up & 1) {
            if (g_kana_kind == 3) {
                g_kana_part = 3;
                g_kana_rows[3] = 2;
                while (1) {
                    if (g_kana_grid_readings[g_kana_rows[3]][g_kana_cols[3]] != -1) break;
                    if (g_kana_rows[3] == 0) break;
                    g_kana_rows[3]--;
                }
            } else {
                g_kana_part = 2;
                g_kana_rows[2] = 7;
                while (1) {
                    if (g_kana_grid_letters[g_kana_rows[2]][g_kana_cols[2]] != -1) break;
                    if (g_kana_rows[2] == 0) break;
                    g_kana_rows[2]--;
                }
            }
            g_kana_at = kana_grid_item();
        } else if (g_up & 4) {
            g_kana_part = 5;
            g_kana_at = kana_grid_item();
        } else if (g_up & 8) {
            while (1) {
                g_kana_cols[4]--;
                if (g_kana_cols[4] < 0) {
                    g_kana_cols[4] = 0;
                    g_kana_part = 5;
                    g_kana_cols[5] = 1;
                    g_kana_at = kana_grid_item();
                    break;
                }
                if (g_kana_grid_kinds[g_kana_rows[4]][g_kana_cols[4]] != -1) {
                    g_kana_at = g_kana_grid_kinds[g_kana_rows[4]][g_kana_cols[4]];
                    break;
                }
            }
        } else if (g_up & 2) {
            while (1) {
                g_kana_cols[4]++;
                if (g_kana_cols[4] >= g_kana_kinds_n) {
                    g_kana_cols[4] = g_kana_kinds_n - 1;
                    g_kana_part = 5;
                    g_kana_cols[5] = 0;
                    g_kana_at = kana_grid_item();
                    break;
                }
                if (g_kana_grid_kinds[g_kana_rows[4]][g_kana_cols[4]] != -1) {
                    g_kana_at = g_kana_grid_kinds[g_kana_rows[4]][g_kana_cols[4]];
                    break;
                }
            }
        }
        break;
    case 5:
        g_kana_cols[5] = g_kana_words_col[g_kana_now];
        g_kana_rows[5] = g_kana_words_row[g_kana_now];
        if (g_up & 1) {
            g_kana_part = 4;
            g_kana_at = kana_grid_item();
        } else if (g_up & 4) {
            g_kana_part = 0;
            g_kana_at = kana_grid_item();
        } else if (g_up & 8) {
            while (1) {
                g_kana_cols[5]--;
                if (g_kana_cols[5] < 0) {
                    g_kana_cols[5] = 0;
                    g_kana_part = 4;
                    g_kana_cols[4] = g_kana_kinds_n - 1;
                    g_kana_at = kana_grid_item();
                    break;
                }
                if (g_kana_grid_done[g_kana_rows[5]][g_kana_cols[5]] != -1) {
                    g_kana_at = g_kana_grid_done[g_kana_rows[5]][g_kana_cols[5]];
                    break;
                }
            }
        } else if (g_up & 2) {
            while (1) {
                g_kana_cols[5]++;
                if (g_kana_cols[5] >= 2) {
                    g_kana_cols[5] = 1;
                    g_kana_part = 4;
                    g_kana_cols[4] = 0;
                    g_kana_at = kana_grid_item();
                    break;
                }
                if (g_kana_grid_done[g_kana_rows[5]][g_kana_cols[5]] != -1) {
                    g_kana_at = g_kana_grid_done[g_kana_rows[5]][g_kana_cols[5]];
                    break;
                }
            }
        }
        break;
    case 6:
#ifdef WA_PORT
        if (g_kana_now < 0) g_kana_now = g_kana_at;
#endif
        g_kana_cols[6] = g_kana_lists_col[g_kana_now - 10017];
        g_kana_rows[6] = g_kana_lists_row[g_kana_now - 10017];
        if (g_up & 1) {
            do {
                g_kana_rows[6]--;
                if (g_kana_rows[6] < 0) g_kana_rows[6] = 1;
            } while (g_kana_grid_lists[g_kana_rows[6]][g_kana_cols[6]] == -1);
            g_kana_at = g_kana_grid_lists[g_kana_rows[6]][g_kana_cols[6]];
        } else if (g_up & 4) {
            do {
                g_kana_rows[6]++;
                if (g_kana_rows[6] >= 2) g_kana_rows[6] = 0;
            } while (g_kana_grid_lists[g_kana_rows[6]][g_kana_cols[6]] == -1);
            g_kana_at = g_kana_grid_lists[g_kana_rows[6]][g_kana_cols[6]];
        } else if (g_up & 8) {
            while (1) {
                g_kana_cols[6]--;
                if (g_kana_cols[6] < 0) {
                    g_kana_cols[6] = 0;
                    g_kana_part = 2;
                    g_kana_cols[2] = 23;
                    while (1) {
                        if (g_kana_grid_letters[g_kana_rows[2]][g_kana_cols[2]] != -1) break;
                        if (g_kana_cols[2] == 0) break;
                        g_kana_cols[2]--;
                    }
                    g_kana_at = kana_grid_item();
                    break;
                }
                if (g_kana_grid_lists[g_kana_rows[6]][g_kana_cols[6]] != -1) {
                    g_kana_at = g_kana_grid_lists[g_kana_rows[6]][g_kana_cols[6]];
                    break;
                }
            }
        } else if (g_up & 2) {
            while (1) {
                g_kana_cols[6]++;
                if (g_kana_cols[6] >= 1) {
                    g_kana_cols[6] = 0;
                    g_kana_part = 2;
                    g_kana_cols[2] = 0;
                    while (1) {
                        if (g_kana_grid_letters[g_kana_rows[2]][g_kana_cols[2]] != -1) break;
                        if (g_kana_cols[2] == 23) break;
                        g_kana_cols[2]++;
                    }
                    g_kana_at = kana_grid_item();
                    break;
                }
                if (g_kana_grid_lists[g_kana_rows[6]][g_kana_cols[6]] != -1) {
                    g_kana_at = g_kana_grid_lists[g_kana_rows[6]][g_kana_cols[6]];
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
        if ((g_up & 32) && g_kana_at != -1) {
            if (g_kana_part == 6) {
                int i = g_kana_now - 10017;

                if (i == 0) {
                    if (g_kana_letters.first > 0) {
                        sound_play(0, 0);
                        g_kana_letters.first--;
                        kana_letters_grid();
                        kana_light();
                    } else {
                        sound_play(2, 0);
                    }
                } else {
                    if (g_kana_letters.first < g_kana_letters.lines - g_kana_letters.rows) {
                        sound_play(0, 0);
                        g_kana_letters.first++;
                        kana_letters_grid();
                        kana_light();
                    } else {
                        sound_play(2, 0);
                    }
                }
            } else {
                sound_play(0, 0);
                switch (g_kana_part) {
                case 0:
                    g_kana_caret = g_kana_now - 8;
                    break;
                case 1: case 4: case 5:
                    switch (g_kana_now) {
                    case 0: g_kana_kind = 0; g_kana_page = 1; kana_letters_make(); kana_light(); break;
                    case 1: g_kana_kind = 1; g_kana_page = 2; kana_letters_make(); kana_light(); break;
                    case 2: g_kana_kind = 2; g_kana_page = 3; kana_letters_make(); kana_light(); break;
                    case 3: g_kana_kind = 3; g_kana_page = 4; kana_letters_make(); kana_light(); break;
                    case 4: r = 1; done = 1; break;
                    case 5: r = 0; done = 1; break;
                    case 6: kana_set(0, 0); kana_name_make(); kana_light(); break;
                    case 7:
                        mem_zero(g_kana_name, 13);
                        str_copy(g_kana_name, g_first_names[g_kana_which]);
                        kana_name_make();
                        kana_light();
                        g_kana_caret = 0;
                        break;
                    }
                    break;
                case 2:
                    kana_set(g_kana_caret, g_kana_letters.items[g_kana_now - 17].text);
                    kana_name_make();
                    if (g_kana_caret < 5) g_kana_caret++;
                    kana_light();
                    break;
                case 3:
                    g_kana_page = g_kana_now - 5013;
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

    mem_zero(g_kana_name, 13);
    str_copy(g_kana_name, name);
    g_kana_which = who;
    g_kana_caret = 0;
    g_kana_kind = 0;
    g_kana_page = 1;
    g_kana_now = -1;
    g_kana_part = -1;
    g_kana_at = -1;
    g_kana_drawn = -1;
    g_kana_my = -1;
    g_kana_mx = -1;
    kana_entry_clear();
    kana_entry_make();
    kana_mouse();
    kana_light_new(0);
    memset(&g_kana_rows, 0, 28);
    memset(&g_kana_cols, 0, 28);
    g_kana_shown = 1;
    frame_show(-1, 0, 0, 0, 1, 0);
    n = kana_wait();
    if (n) str_copy(name, g_kana_name);
    g_kana_shown = 0;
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
            l->mem = GlobalAlloc(GMEM_SHARE | GHND, l->n * sizeof(Letter));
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
