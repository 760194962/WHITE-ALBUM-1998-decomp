/* The menu of the right button, a line of text that waits for a key, and "yes or no". */
#include "wa.h"
#include "font.h"
#include "line.h"
#include "game.h"
#include "effect.h"
#include "frame.h"

// SYMBOL 0x401D80 cg_keep
// SYMBOL 0x40BE00 tint_next
// SYMBOL 0x412430 slots_run
// SYMBOL 0x425040 wait_key
// SYMBOL 0x4251A0 fade_next
// SYMBOL 0x435AD0 pal_mask_all
// SYMBOL 0x435AF0 pal_mask_range
// SYMBOL 0x435C40 pal_tint_next
// SYMBOL 0x441610 g_sys_to_title
// SYMBOL 0x44166C g_cg_kept_new
// SYMBOL 0x44167C g_cg_kept_before
// SYMBOL 0x441694 g_cg_kept_full
// SYMBOL 0x467DE4 g_panels_on
// SYMBOL 0x4684F8 g_scene_left
// SYMBOL 0x4712FC g_skip_read
// SYMBOL 0x4415E0 g_sys_words
// SYMBOL 0x4415F8 g_sys_words_y
// SYMBOL 0x4416AC g_notice_y
// SYMBOL 0x4416B0 g_really_title
// SYMBOL 0x4416B4 g_really_title_y
// SYMBOL 0x4416B8 g_really_words
// SYMBOL 0x4416C0 g_really_words_y
// SYMBOL 0x453C60 g_sys_at
// SYMBOL 0x453C68 g_sys_lit
// SYMBOL 0x453D10 g_sys_plain
// SYMBOL 0x453DB8 g_sys_shown
// SYMBOL 0x453DC0 g_notice_shown
// SYMBOL 0x453DC8 g_notice_pic
// SYMBOL 0x453DE8 g_really_at
// SYMBOL 0x453DEC g_really_mx
// SYMBOL 0x453DF0 g_really_my
// SYMBOL 0x453DF8 g_really_lit
// SYMBOL 0x453E30 g_really_plain
// SYMBOL 0x453E68 g_really_shown
// SYMBOL 0x453E6C g_really_now
// SYMBOL 0x453E70 g_really_title_pic
// SYMBOL 0x453E90 g_really_line
// SYMBOL 0x453EAC g_really_drawn
// SYMBOL 0x455EA8 g_kana_name_lit
// SYMBOL 0x455F50 g_kana_name_plain
// SYMBOL 0x4684F4 g_frame_whole

extern int g_sys_words_y[];
extern int g_notice_y;
extern ADDR g_really_title[];
extern int g_really_title_y[];
extern ADDR g_really_words[];
extern int g_really_words_y[];
LOCAL int g_sys_at;
static int g_sys_shown;
static int g_notice_shown;
static Layer g_notice_pic;
LOCAL int g_really_at;
static int g_really_mx;
static int g_really_my;
static Layer g_really_lit[2];
static Layer g_really_plain[2];
static int g_really_shown;
static int g_really_now;
static Layer g_really_title_pic[1];
static Layer g_really_line;
static int g_really_drawn;
extern int g_frame_whole;
extern BYTE g_down;
extern int g_font_new;
extern BYTE g_held;
extern int g_mouse_x;
extern int g_mouse_y;
extern BYTE g_up;
void input_reset(int pad);
void input_take(BYTE *held, BYTE *down, BYTE *up);
static Layer g_sys_lit[6], g_sys_plain[6];
extern BYTE *g_sys_words[6];

extern char g_sys_to_title[];           /* back to the title */
extern char g_cg_kept_new[];           /* it was put into the album */
extern char g_cg_kept_before[];           /* it is there already */
extern char g_cg_kept_full[];           /* there is no more room */
extern int g_panels_on;
extern int g_scene_left;
extern int g_skip_read;
int cg_keep(int n);
int slots_run(int kind, int unused);
void tint_next(int on);
void notice(ADDR text);
int really(ADDR text);
#ifdef WA_PORT
extern int g_sys_opens;                 /* src/port/overlay.c */
void hist_run(void);                    /* src/port/history.c */
void hist_draw(void);
#endif
void notice_clear(void);
void notice_free(void);
void notice_draw(void);
void really_clear(void);
void really_free(void);
void really_draw(void);


// FUNCTION 0x419910
void sys_clear(void)
{
    layer_init_n(&g_sys_lit[0], 6);
    layer_init_n(&g_sys_plain[0], 6);
    notice_clear();
    really_clear();
}

// FUNCTION 0x419940
void sys_free(void)
{
    layer_free_n(&g_sys_lit[0], 6);
    layer_free_n(&g_sys_plain[0], 6);
    g_sys_shown = 0;
    notice_free();
    really_free();
}

// FUNCTION 0x419980
void sys_make(void)
{
    int i, w;

    for (i = 0; i < 6; i++) {
        w = (str_size(g_sys_words[i]) >> 1) * 24;
        layer_alloc(w, 24, &g_sys_lit[i]);
        layer_alloc(w, 24, &g_sys_plain[i]);
        g_sys_lit[i].x = g_sys_plain[i].x = (640 - w) >> 1;
        g_sys_lit[i].y = g_sys_plain[i].y = i * 48 + 128;
        text_draw(g_sys_words[i], 0, 0, 3, 2, 24, &g_sys_lit[i], 1);
        text_draw(g_sys_words[i], 0, 0, 1, 2, 24, &g_sys_plain[i], 1);
    }
}

// FUNCTION 0x419A50
void sys_draw(void)
{
    int i;

    if (g_sys_shown) {
        for (i = 0; i < 6; i++) {
            if (g_sys_lit[i].on == 1) layer_show(&g_sys_lit[i]);
            else layer_show(&g_sys_plain[i]);
        }
    }
    notice_draw();
    really_draw();
#ifdef WA_PORT
    hist_draw();
#endif
}

// FUNCTION 0x419AA0
void sys_light(void)
{
    int i;

    for (i = 0; i < 6; i++) {
        g_sys_lit[i].on = 0;
        g_sys_plain[i].on = 1;
    }
    if (g_sys_at != -1) {
        g_sys_lit[g_sys_at].on = 1;
        g_sys_plain[g_sys_at].on = 0;
    }
}

// FUNCTION 0x419AF0
int sys_mouse(void)
{
    int i;

    for (i = 0; i < 6; i++) {
        if (g_mouse_x >= 212 && g_mouse_x <= 428 && g_mouse_y >= g_sys_words_y[i] && g_mouse_y <= g_sys_words_y[i] + 24) {
            g_sys_at = i;
            sys_light();
            return i;
        }
    }
    g_sys_at = -1;
    sys_light();
    return -1;
}

// FUNCTION 0x419B60
int sys_keys(int a1, int a2)
{
    if (a2) {
        if (g_sys_at != -1) {
            switch (a1) {
            case 1:
                g_sys_at++;
                if (g_sys_at > 5) {
                    g_sys_at = 0;
                    sys_light();
                    return g_sys_at;
                }
                break;
            case 0:
                g_sys_at--;
                if (g_sys_at < 0) {
                    g_sys_at = 5;
                    sys_light();
                    return g_sys_at;
                }
                break;
            }
            sys_light();
            return g_sys_at;
        }
        g_sys_at = 0;
        sys_light();
        return g_sys_at;
    }
    sys_light();
    return g_sys_at;
}

// FUNCTION 0x419BD0
int sys_wait(int back)
{
    int x, y, now, old;

    old = -1;
    now = g_sys_at;
    x = g_mouse_x;
    y = g_mouse_y;
    
    input_reset(0);
    g_frame_whole = 1;
    while (1) {
        input_take(&g_held, &g_down, &g_up);
        if (g_mouse_x != x || g_mouse_y != y) {
            x = g_mouse_x;
            y = g_mouse_y;
            now = sys_mouse();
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
            now = sys_keys(0, 1);
            sound_play(3, 0);
        } else if (g_up & 4) {
            now = sys_keys(1, 1);
            sound_play(3, 0);
        }
        if (now != old) {
            old = now;
            g_frame_whole = 1;
        }
        if (g_font_new == 1) {
            font_size(-1);
            frame_show(200, 126, 440, 394, 1, 0);
        }
        frame_show(200, 126, 440, 394, 0, 0);
    }
    return now;
}

/* The menu itself; 1: the scene ends here (a save was loaded, or back to the title).
 * With a palette tint on (in_scene) it is taken off and put back around the menu. */
// FUNCTION 0x419D10
int sys_menu(int in_scene)
{
    int done;
#ifdef WA_PORT
    int i;
#endif

    g_panels_on = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
    if (in_scene) {
        tint_next(g_game.tint);
        pal_mask_all(1);
        pal_mask_range(0, 6, 0);
        pal_tint_next(150, 1, 1, 1, 1);
        fade_next(1);
    }
    sys_clear();
    sys_make();
    g_sys_at = -1;
#ifdef WA_PORT
    if (g_sys_opens) {                  /* the port's buttons: 1 straight to the save screen, 2 the messages */
        i = g_sys_opens;
        g_sys_opens = 0;
        if (i == 1) slots_run(1, 0);
        else hist_run();
    } else
#endif
    do {
        sys_light();
        g_sys_shown = 1;
        frame_show(-1, 0, 0, 0, 1, 0);
        input_reset(0);
        done = 0;
        switch (sys_wait(1)) {
        case 0:                             /* the picture alone, until a key */
            g_sys_shown = 0;
            frame_show(-1, 0, 0, 0, 1, 0);
            if (in_scene) {
                tint_next(g_game.tint);
                pal_mask_all(1);
                pal_mask_range(0, 6, 0);
                fade_next(1);
            }
            wait_key();
            if (in_scene) {
                tint_next(g_game.tint);
                pal_mask_all(1);
                pal_mask_range(0, 6, 0);
                pal_tint_next(150, 1, 1, 1, 1);
                fade_next(1);
            }
            continue;
        case 1:                             /* skip what was read */
            g_skip_read = 1;
            done = 1;
            continue;
        case -1:
            break;
        case 2:
            g_sys_shown = 0;
            slots_run(1, 0);
            continue;
        case 3:
            g_sys_shown = 0;
            if (slots_run(2, 0) != -1) {
                g_scene_left = 1;
                return 1;
            }
            continue;
        case 4:
            g_sys_shown = 0;
            switch (cg_keep(1)) {
            case 0:
                notice((ADDR)g_cg_kept_new);
                break;
            case 1:
                notice((ADDR)g_cg_kept_before);
                break;
            case 2:
                notice((ADDR)g_cg_kept_full);
                break;
            }
            continue;
        case 5:
            g_sys_shown = 0;
            if (really((ADDR)g_sys_to_title)) {
                g_scene_left = 1;
                return 1;
            }
            continue;
        default:                        /* always true, but the test shows in the order of the code */
            if (!done) continue;
        }
        done = 1;
    } while (!done);
    g_sys_shown = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
    sys_free();
    if (in_scene) {
        tint_next(g_game.tint);
        pal_mask_all(1);
        pal_mask_range(0, 6, 0);
        fade_next(1);
    }
    g_panels_on = 1;
    frame_show(-1, 0, 0, 0, 1, 0);
    return 0;
}

// FUNCTION 0x419FA0
void notice_clear(void)
{
    layer_init_n(&g_notice_pic, 1);
    g_notice_shown = 0;
}

// FUNCTION 0x419FC0
void notice_free(void)
{
    layer_free_n(&g_notice_pic, 1);
    g_notice_shown = 0;
}

// FUNCTION 0x419FE0
void notice_make(ADDR a1)
{
    int n;

    n = str_size(a1);
    layer_alloc((n >> 1) * 24, 24, &g_notice_pic);
    g_notice_pic.on = 1;
    g_notice_pic.x = ((-(n >> 1) * 24 + 640) >> 1);
    g_notice_pic.y = g_notice_y;
    text_draw(a1, 0, 0, 1, 2, 24, &g_notice_pic, 1);
}

// FUNCTION 0x41A050
void notice_draw(void)
{
    if (g_notice_shown) layer_show_n(&g_notice_pic, 1);
}

// FUNCTION 0x41A070
void notice(ADDR a1)
{
    notice_clear();
    notice_make(a1);
    g_notice_shown = 1;
    frame_show(-1, 0, 0, 0, 1, 0);
    note_wait();
    g_notice_shown = 0;
    notice_free();
}

// FUNCTION 0x41A0C0
void really_clear(void)
{
    layer_init(&g_really_line);
    layer_init_n(&g_really_title_pic, 1);
    layer_init_n(&g_really_plain[0], 2);
    layer_init_n(&g_really_lit[0], 2);
    g_really_shown = 0;
}

// FUNCTION 0x41A110
void really_free(void)
{
    layer_free(&g_really_line);
    layer_free_n(&g_really_title_pic, 1);
    layer_free_n(&g_really_plain[0], 2);
    layer_free_n(&g_really_lit[0], 2);
    g_really_shown = 0;
}

// FUNCTION 0x41A160
void really_make(ADDR a1)
{
    int i, k, n, m, c;

    n = str_size(a1);
    layer_alloc((n >> 1) * 24, 24, &g_really_line);
    g_really_line.on = 1;
    g_really_line.x = ((-(n >> 1) * 24 + 640) >> 1);
    g_really_line.y = 80;
    text_draw(a1, 0, 0, 1, 2, 24, &g_really_line, 1);
    for (i = 0; i < 1; i++) {
        m = str_size(g_really_title[i]);
        layer_alloc((m >> 1) * 24, 24, &g_really_title_pic[i]);
        g_really_title_pic[i].on = 1;
        g_really_title_pic[i].x = ((-(m >> 1) * 24 + 640) >> 1);
        g_really_title_pic[i].y = g_really_title_y[i];
        text_draw(g_really_title[i], 0, 0, 1, 2, 24, &g_really_title_pic[i], 1);
    }
    for (k = 0; k < 2; k++) {
        c = str_size(g_really_words[k]);
        layer_alloc((c >> 1) * 24, 24, &g_really_plain[k]);
        layer_alloc((c >> 1) * 24, 24, &g_really_lit[k]);
        g_really_plain[k].on = 1;
        g_really_lit[k].x = ((-(c >> 1) * 24 + 640) >> 1);
        g_really_plain[k].x = g_really_lit[k].x;
        g_really_lit[k].y = g_really_words_y[k];
        g_really_plain[k].y = g_really_lit[k].y;
        text_draw(g_really_words[k], 0, 0, 1, 2, 24, &g_really_plain[k], 1);
        text_draw(g_really_words[k], 0, 0, 3, 2, 24, &g_really_lit[k], 1);
    }
}

// FUNCTION 0x41A2F0
void really_draw(void)
{
    if (g_really_shown) {
        layer_show(&g_really_line);
        layer_show_n(&g_really_title_pic, 1);
        layer_show_n(&g_really_plain[0], 2);
        layer_show_n(&g_really_lit[0], 2);
    }
}

// FUNCTION 0x41A340
void really_redraw(void)
{
    if (g_really_drawn != -1) {
        frame_show(g_really_plain[g_really_drawn].x - 2, g_really_plain[g_really_drawn].y - 2, g_really_plain[g_really_drawn].w + g_really_plain[g_really_drawn].x + 2, g_really_plain[g_really_drawn].h + g_really_plain[g_really_drawn].y + 2, 1, 0);
    }
    if (g_really_at != -1) {
        frame_show(g_really_plain[g_really_at].x - 2, g_really_plain[g_really_at].y - 2, g_really_plain[g_really_at].w + g_really_plain[g_really_at].x + 2, g_really_plain[g_really_at].h + g_really_plain[g_really_at].y + 2, 1, 0);
    }
}

// FUNCTION 0x41A3E0
void really_light(int a1)
{
    int i;

    if (g_really_drawn != g_really_at) {
        for (i = 0; i < 2; i++) {
            if (i == g_really_at) {
                g_really_plain[i].on = 0;
                g_really_lit[i].on = 1;
            } else {
                g_really_plain[i].on = 1;
                g_really_lit[i].on = 0;
            }
        }
        g_really_now = g_really_at;
        if (a1) really_redraw();
        g_really_drawn = g_really_at;
    }
}

// FUNCTION 0x41A450
void really_mouse(void)
{
    int n, m, i;

    n = g_mouse_x;
    m = g_mouse_y;
    if (n != g_really_mx || m != g_really_my) {
        g_really_mx = n;
        g_really_my = m;
        for (i = 0, g_really_at = -1; i < 2; i++) {
            if (n >= g_really_plain[i].x - 2 && n <= g_really_plain[i].w + g_really_plain[i].x + 2 && m >= g_really_plain[i].y - 2 && m <= g_really_plain[i].h + g_really_plain[i].y + 2) {
                g_really_at = i;
                return;
            }
        }
        return;
    }
}

// FUNCTION 0x41A4D0
void really_keys(void)
{
    if ((g_up & 1)) {
        sound_play(3, 0);
        if (g_really_at == -1) {
            g_really_at = 0;
        } else {
            g_really_at--;
            if (g_really_at < 0) g_really_at = 1;
        }
    }
    if ((g_up & 4)) {
        sound_play(3, 0);
        if (g_really_at != -1) {
            g_really_at++;
            if (g_really_at > 1) g_really_at = 0;
        } else {
            g_really_at = 0;
        }
    }
}

// FUNCTION 0x41A550
int really_wait(void)
{
    g_really_at = -1;
    g_really_drawn = -1;
    while (1) {
        win_idle();
        input_take(&g_held, &g_down, &g_up);
        really_mouse();
        really_keys();
        really_light(1);
        if ((g_up & 32)) {
            if (g_really_at != -1) {
                sound_play(0, 0);
                if (g_really_at == 0) return 1;
                if (g_really_at == 1) return 0;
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

// FUNCTION 0x41A5F0
int really(ADDR a1)
{
    int n;

    really_clear();
    really_make(a1);
    g_really_shown = 1;
    g_really_now = -1;
    frame_show(-1, 0, 0, 0, 1, 0);
    n = really_wait();
    g_really_shown = 0;
    really_free();
    return n;
}
