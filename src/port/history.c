/* The messages read so far, on a screen of their own. The original only turns its text window back a
 * page at a time, and forgets the pages at the end of each scene (log_alloc in game_play); here they
 * are copied as the game puts them away (log_page), and stay until the title or a load.
 *
 * It opens in place of the game's right-click menu (sys_menu), which darkens the picture, and is
 * drawn with the game's own letters. */
#include "overlay.h"
#include "port.h"
#include "../../decomp/wa.h"
#include "../../decomp/game.h"
#include "../../decomp/font.h"
#include "../../decomp/line.h"
#include "../../decomp/frame.h"

#include <stdlib.h>
#include <string.h>

extern BYTE *g_talk_names[], *g_talk_other_names[];
extern BYTE *g_log;
extern int  *g_log_index;
extern UINT  g_log_n;
extern BYTE  g_held, g_down, g_up;
void input_reset(int pad);
void input_take(BYTE *held, BYTE *down, BYTE *up);
void pal_set_one(int n, PALETTEENTRY *c);
void pal_get_one(PALETTEENTRY *c, int n);
void __cyg_profile_func_enter(void *fn, void *from);
void __cyg_profile_func_exit(void *fn, void *from);

/* ---- the messages ---- */
enum { COLS = 20, LINES = 14 };             /* letters in a line; one more may hang over the end */
typedef struct { uint16_t code; uint8_t colour, sign; } Letter;     /* sign: code is a number for sign_draw */
typedef struct {
    char    name[20];
    int     lines, from[LINES + 1];         /* where each line begins */
    Letter *text;
} Message;

#define KEPT 2000
static Message s_all[KEPT + 1];             /* the last one: the page still in the window, while the screen is open */
static int s_n;

/* not at the beginning of a line (as text_run has it, and closing brackets), and not at the end */
static int no_start(int c) {
    static const uint16_t k[] = {
        0x8141, 0x8142, 0x8148, 0x8149, 0x815b, 0x8163, 0x8170, 0x816a, 0x816e, 0x8172, 0x8174, 0x8176, 0x8178, 0x817a,
        0x829f, 0x82a1, 0x82a3, 0x82a5, 0x82a7, 0x82c1, 0x82e1, 0x82e3, 0x82e5, 0x82ec,
        0x8340, 0x8342, 0x8344, 0x8346, 0x8348, 0x8362, 0x8383, 0x8385, 0x8387, 0x838e, 0x8395, 0x8396 };
    for (int i = 0; i < (int)(sizeof k / sizeof k[0]); i++) if (k[i] == c) return 1;
    return 0;
}
static int no_end(int c) { return c == 0x8169 || c == 0x816d || c == 0x8171 || c == 0x8173 || c == 0x8175 || c == 0x8177 || c == 0x8179; }

static void new_line(Message *m, int at) {
    if (m->lines < LINES) m->from[m->lines++] = at;
}

/* Lays out letters a to b, which the text has on a line of its own. */
static void wrap(Message *m, int a, int b) {
    while (b - a > COLS) {
        int e = a + COLS;
        if (no_start(m->text[e].code)) {
            if (e + 1 == b || !no_start(m->text[e + 1].code)) e++;      /* over the end */
            else while (e > a + 1 && no_start(m->text[e].code)) e--;
        }
        while (e > a + 1 && e < b && no_end(m->text[e - 1].code)) e--;
        if (e >= b) break;
        new_line(m, a);
        a = e;
    }
    new_line(m, a);
}

/* Reads a page as log.c wrote it: {sv#nameNfNcNbNxNyN ... e}. 0: nothing in it. */
static int read_page(const BYTE *p, Message *m) {
    int n = 0, colour = 1, y = 0, line_y = -1, begun = 0, k, v, row = 0;
    memset(m, 0, sizeof *m);
    m->text = malloc((strlen((const char *)p) + 1) * sizeof *m->text);
    if (!m->text) return 0;
    while (*p && *p != '}') {
        int c = *p++, sign = 0;
        if (c == '#') {
            const char *s = 0;
            if (memcmp(p, "name", 4)) continue;
            p += 4;
            k = number_read((BYTE *)p, &v);
            p += k;
            if (k) s = v == 8 ? g_game.names[1] : v >= 0 && v < 8 ? (char *)g_talk_names[v] : v >= 9 && v < 17 ? (char *)g_talk_other_names[v - 9] : 0;
            if (s) strncpy(m->name, s, sizeof m->name - 1);
            continue;
        }
        if (c < 0x80) {
            k = number_read((BYTE *)p, &v);
            p += k;
            if (c == 'c' && k) colour = v;
            if (c == 'y' && k) y = v;
            if (c != 'z') continue;
            c = v; sign = 1;
        } else if ((c < 0xa0 || c > 0xdf) && c < 0xfe) {
            c = c << 8 | *p;
            if (*p) p++;
        }
        /* a line of the text window that is full went on by itself: on this screen the two are one */
        if (y != line_y) {
            if (line_y >= 0 && row < 21) { wrap(m, begun, n); begun = n; }
            line_y = y; row = 0;
        }
        m->text[n].code = (uint16_t)c; m->text[n].colour = (uint8_t)colour; m->text[n].sign = (uint8_t)sign;
        n++; row++;
    }
    if (!n) { free(m->text); m->text = 0; return 0; }
    wrap(m, begun, n);
    m->from[m->lines] = n;
    return 1;
}

void hist_clear(void) {
    while (s_n) free(s_all[--s_n].text);
}

/* The game has done with this page. */
void hist_page(const unsigned char *page) {
    if (s_n == KEPT) {
        int drop = KEPT / 4;
        for (int i = 0; i < drop; i++) free(s_all[i].text);
        memmove(s_all, s_all + drop, (KEPT - drop) * sizeof *s_all);
        s_n -= drop;
    }
    s_n += read_page(page, &s_all[s_n]);
}

int hist_any(void) { return s_n || (g_log && g_log_index && strlen((char *)g_log + g_log_index[g_log_n]) > 5); }

/* ---- the screen ---- */
enum { TOP = 40, BOTTOM = 446, LINE = 30, GAP = 14, NAME_X = 20, RULE_X = 112, TEXT_X = 128,
       BLUE = 5 };                          /* the colour lent to the names: the picture has none of the first six */
int g_hist_at = -1;                         /* the message in red */
static int s_shown, s_top, s_count;
static Layer s_layer;

/* The last message that fits on the screen under the first one. */
static int last_from(int top) {
    int y = TOP, i = top;
    for (; i < s_count; i++) {
        y += s_all[i].lines * LINE;
        if (y > BOTTOM + LINE - 24) break;
        y += GAP;
    }
    return i > top ? i - 1 : top;
}
/* The first message of a screen that ends with this one. */
static int top_for(int last) {
    int t = last;
    while (t > 0 && last_from(t - 1) >= last) t--;
    return t;
}

static void write_all(WORD *signs) {
    int last = last_from(s_top), y = TOP;
    layer_clear(&s_layer);
    font_size(24);
    for (int i = s_top; i <= last; i++) {
        Message *m = &s_all[i];
        int lit = i == g_hist_at, x = NAME_X, n = (int)strlen(m->name) / 2, size = n > 3 ? (RULE_X - NAME_X) / n : 24;
        if (size < 24) font_size(size);     /* the player's own name can be longer than the others' */
        for (const BYTE *s = (const BYTE *)m->name; *s; x += size) {
            int c = *s++;
            if (c >= 0x80 && (c < 0xa0 || c > 0xdf) && *s) c = c << 8 | *s++;
            letter_draw(c, x, y + 24 - size, 0, 0, size, lit ? 3 : BLUE, 2, &s_layer, 1);
        }
        if (size < 24) font_size(24);
        for (int l = 0; l < m->lines; l++, y += LINE)
            for (int k = m->from[l]; k < m->from[l + 1]; k++) {
                Letter *t = &m->text[k];
                x = TEXT_X + (k - m->from[l]) * 24;
                if (t->sign) sign_draw(signs, t->code, x, y, 0, 0, lit ? 3 : t->colour, 2, &s_layer, 1);
                else letter_draw(t->code, x, y, 0, 0, 24, lit ? 3 : t->colour, 2, &s_layer, 1);
            }
        y += GAP;
    }
}

void hist_draw(void) {                      /* from sys_draw */
    if (!s_shown) return;
    line_draw(RULE_X, TOP - 4, RULE_X, BOTTOM, BLUE);
    layer_show(&s_layer);
}

/* From sys_menu, with the picture darkened. Up and down go by a message, left and right by a
 * screen; a key held goes on. Cancel leaves. */
void hist_run(void) {
    static const int k_bits[4] = { 1, 4, 8, 2 };        /* up, down, left, right */
    PALETTEENTRY was, blue;
    Pict signs;
    int held = -1;
    uint32_t next = 0;

    __cyg_profile_func_enter((void *)hist_run, 0);      /* for overlay.c to know where the game is */
    s_count = s_n;
    if (g_log && g_log_index) s_count += read_page(g_log + g_log_index[g_log_n], &s_all[s_n]);
    if (s_count) {
        pal_get_one(&was, BLUE);
        blue = was; blue.peRed = 176; blue.peGreen = 190; blue.peBlue = 225;
        pal_set_one(BLUE, &blue);
        pict_clear(&signs);
        pict_load_n(&signs, "wasys1.pak", "n2moj%03d.grp", 0, 0);
        layer_init(&s_layer);
        layer_alloc(640, 480, &s_layer);
        s_layer.x = s_layer.y = 0;
        s_layer.on = 1;
        g_hist_at = s_count - 1;
        s_top = top_for(g_hist_at);
        write_all(signs.data);
        s_shown = 1;
        input_reset(0);
        frame_show(-1, 0, 0, 0, 1, 0);
        while (1) {
            int go = -1, at = g_hist_at, top = s_top, last;
            input_take(&g_held, &g_down, &g_up);
            if (g_up & 16) { sound_play(1, 0); break; }
            uint32_t now = SDL_GetTicks();
            int h = -1;
            for (int i = 0; i < 4; i++) if (g_held & k_bits[i]) h = i;
            if (h != held) { held = go = h; next = now + 400; }
            else if (h >= 0 && (int32_t)(now - next) >= 0) { go = h; next = now + 90; }
            last = last_from(top);
            if (go == 0 && at > 0) { if (--at < top) top = at; }
            else if (go == 1 && at < s_count - 1) { if (++at > last) top = top_for(at); }
            else if (go == 2 && at > 0) { if (top) { top = top_for(top - 1); } at = top; }
            else if (go == 3 && at < s_count - 1) {
                if (last < s_count - 1) { top = last + 1; at = last_from(top); if (at == s_count - 1) top = top_for(at); }
                else at = s_count - 1;
            }
            if (at != g_hist_at || top != s_top) {
                sound_play(go < 2 ? 3 : 5, 0);
                g_hist_at = at; s_top = top;
                write_all(signs.data);
                frame_show(-1, 0, 0, 0, 1, 0);
            } else frame_show(-1, 0, 0, 0, 0, 0);
        }
        s_shown = 0;
        g_hist_at = -1;
        layer_free(&s_layer);
        pict_free(&signs);
        pal_set_one(BLUE, &was);
        if (s_count > s_n) free(s_all[s_n].text);
    }
    __cyg_profile_func_exit((void *)hist_run, 0);
}
