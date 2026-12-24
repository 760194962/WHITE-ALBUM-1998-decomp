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
// SYMBOL 0x467DE4 g_467de4
// SYMBOL 0x4684F8 g_4684f8
// SYMBOL 0x4712FC g_4712fc
// SYMBOL 0x4415E0 g_sys_words
// SYMBOL 0x4415F8 g_sys_words_y
// SYMBOL 0x4416AC g_notice_y
// SYMBOL 0x4416B0 g_really_title
// SYMBOL 0x4416B4 g_really_title_y
// SYMBOL 0x4416B8 g_really_words
// SYMBOL 0x4416C0 g_really_words_y
// SYMBOL 0x453C60 g_453c60
// SYMBOL 0x453C68 g_453c68
// SYMBOL 0x453D10 g_453d10
// SYMBOL 0x453DB8 g_453db8
// SYMBOL 0x453DC0 g_453dc0
// SYMBOL 0x453DC8 g_453dc8
// SYMBOL 0x453DE8 g_453de8
// SYMBOL 0x453DEC g_453dec
// SYMBOL 0x453DF0 g_453df0
// SYMBOL 0x453DF8 g_453df8
// SYMBOL 0x453E30 g_453e30
// SYMBOL 0x453E68 g_453e68
// SYMBOL 0x453E6C g_453e6c
// SYMBOL 0x453E70 g_453e70
// SYMBOL 0x453E90 g_453e90
// SYMBOL 0x453EAC g_453eac
// SYMBOL 0x455EA8 g_455ea8
// SYMBOL 0x455F50 g_455f50
// SYMBOL 0x4684F4 g_4684f4

extern int g_sys_words_y[];
extern int g_notice_y;
extern int g_really_title[];
extern int g_really_title_y[];
extern int g_really_words[];
extern int g_really_words_y[];
static int g_453c60;
static int g_453db8;
static int g_453dc0;
static Layer g_453dc8;
static int g_453de8;
static int g_453dec;
static int g_453df0;
static Layer g_453df8[2];
static Layer g_453e30[2];
static int g_453e68;
static int g_453e6c;
static Layer g_453e70[1];
static Layer g_453e90;
static int g_453eac;
extern int g_4684f4;
extern BYTE g_down;
extern int g_font_new;
extern BYTE g_held;
extern int g_mouse_x;
extern int g_mouse_y;
extern BYTE g_up;
void input_reset(int pad);
void input_take(BYTE *held, BYTE *down, BYTE *up);
static Layer g_453c68[6], g_453d10[6];
extern BYTE *g_sys_words[6];

extern char g_sys_to_title[];           /* back to the title */
extern char g_cg_kept_new[];           /* it was put into the album */
extern char g_cg_kept_before[];           /* it is there already */
extern char g_cg_kept_full[];           /* there is no more room */
extern int g_467de4;
extern int g_4684f8;
extern int g_4712fc;
int cg_keep(int n);
int slots_run(int kind, int unused);
void tint_next(int on);
void notice(int text);
int really(int text);
void notice_clear(void);
void notice_free(void);
void notice_draw(void);
void really_clear(void);
void really_free(void);
void really_draw(void);


// FUNCTION 0x419910
void sys_clear(void)
{
    layer_init_n(&g_453c68[0], 6);
    layer_init_n(&g_453d10[0], 6);
    notice_clear();
    really_clear();
}

// FUNCTION 0x419940
void sys_free(void)
{
    layer_free_n(&g_453c68[0], 6);
    layer_free_n(&g_453d10[0], 6);
    g_453db8 = 0;
    notice_free();
    really_free();
}

// FUNCTION 0x419980
void sys_make(void)
{
    int i, w;

    for (i = 0; i < 6; i++) {
        w = (str_size(g_sys_words[i]) >> 1) * 24;
        layer_alloc(w, 24, &g_453c68[i]);
        layer_alloc(w, 24, &g_453d10[i]);
        g_453c68[i].x = g_453d10[i].x = (640 - w) >> 1;
        g_453c68[i].y = g_453d10[i].y = i * 48 + 128;
        text_draw(g_sys_words[i], 0, 0, 3, 2, 24, &g_453c68[i], 1);
        text_draw(g_sys_words[i], 0, 0, 1, 2, 24, &g_453d10[i], 1);
    }
}

// FUNCTION 0x419A50
void sys_draw(void)
{
    int i;

    if (g_453db8) {
        for (i = 0; i < 6; i++) {
            if (g_453c68[i].on == 1) layer_show(&g_453c68[i]);
            else layer_show(&g_453d10[i]);
        }
    }
    notice_draw();
    really_draw();
}

// FUNCTION 0x419AA0
void sys_light(void)
{
    int i;

    for (i = 0; i < 6; i++) {
        g_453c68[i].on = 0;
        g_453d10[i].on = 1;
    }
    if (g_453c60 != -1) {
        g_453c68[g_453c60].on = 1;
        g_453d10[g_453c60].on = 0;
    }
}

// FUNCTION 0x419AF0
int sys_mouse(void)
{
    int i;

    for (i = 0; i < 6; i++) {
        if (g_mouse_x >= 212 && g_mouse_x <= 428 && g_mouse_y >= g_sys_words_y[i] && g_mouse_y <= g_sys_words_y[i] + 24) {
            g_453c60 = i;
            sys_light();
            return i;
        }
    }
    g_453c60 = -1;
    sys_light();
    return -1;
}

// FUNCTION 0x419B60
int sys_keys(int a1, int a2)
{
    if (a2) {
        if (g_453c60 != -1) {
            switch (a1) {
            case 1:
                g_453c60++;
                if (g_453c60 > 5) {
                    g_453c60 = 0;
                    sys_light();
                    return g_453c60;
                }
                break;
            case 0:
                g_453c60--;
                if (g_453c60 < 0) {
                    g_453c60 = 5;
                    sys_light();
                    return g_453c60;
                }
                break;
            }
            sys_light();
            return g_453c60;
        }
        g_453c60 = 0;
        sys_light();
        return g_453c60;
    }
    sys_light();
    return g_453c60;
}

// FUNCTION 0x419BD0
int sys_wait(int back)
{
    int x, y, now, old;

    old = -1;
    now = g_453c60;
    x = g_mouse_x;
    y = g_mouse_y;
    
    input_reset(0);
    g_4684f4 = 1;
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
            g_4684f4 = 1;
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

    g_467de4 = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
    if (in_scene) {
        tint_next(g_game.at_471428);
        pal_mask_all(1);
        pal_mask_range(0, 6, 0);
        pal_tint_next(150, 1, 1, 1, 1);
        fade_next(1);
    }
    sys_clear();
    sys_make();
    g_453c60 = -1;
again:
    sys_light();
    g_453db8 = 1;
    frame_show(-1, 0, 0, 0, 1, 0);
    input_reset(0);
    done = 0;
    switch (sys_wait(1)) {
    case 0:                             /* the picture alone, until a key */
        g_453db8 = 0;
        frame_show(-1, 0, 0, 0, 1, 0);
        if (in_scene) {
            tint_next(g_game.at_471428);
            pal_mask_all(1);
            pal_mask_range(0, 6, 0);
            fade_next(1);
        }
        wait_key();
        if (in_scene) {
            tint_next(g_game.at_471428);
            pal_mask_all(1);
            pal_mask_range(0, 6, 0);
            pal_tint_next(150, 1, 1, 1, 1);
            fade_next(1);
        }
        goto check;
    case 1:                             /* skip what was read */
        g_4712fc = 1;
    case -1:
        done = 1;
        break;
    case 2:
        g_453db8 = 0;
        slots_run(1, 0);
        break;
    case 3:
        g_453db8 = 0;
        if (slots_run(2, 0) != -1) {
            g_4684f8 = 1;
            return 1;
        }
        goto again;
    case 4:
        g_453db8 = 0;
        switch (cg_keep(1)) {
        case 0:
            notice((int)g_cg_kept_new);
            break;
        case 1:
            notice((int)g_cg_kept_before);
            break;
        case 2:
            notice((int)g_cg_kept_full);
            break;
        }
        break;
    case 5:
        g_453db8 = 0;
        if (really((int)g_sys_to_title)) {
            g_4684f8 = 1;
            return 1;
        }
        goto again;
    }
next:                                   /* not used, but without it the code comes out otherwise */
check:
    if (!done)
        goto again;
    g_453db8 = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
    sys_free();
    if (in_scene) {
        tint_next(g_game.at_471428);
        pal_mask_all(1);
        pal_mask_range(0, 6, 0);
        fade_next(1);
    }
    g_467de4 = 1;
    frame_show(-1, 0, 0, 0, 1, 0);
    return 0;
}

// FUNCTION 0x419FA0
void notice_clear(void)
{
    layer_init_n(&g_453dc8, 1);
    g_453dc0 = 0;
}

// FUNCTION 0x419FC0
void notice_free(void)
{
    layer_free_n(&g_453dc8, 1);
    g_453dc0 = 0;
}

// FUNCTION 0x419FE0
void notice_make(int a1)
{
    int n;

    n = str_size(a1);
    layer_alloc((n >> 1) * 24, 24, &g_453dc8);
    g_453dc8.on = 1;
    g_453dc8.x = ((-(n >> 1) * 24 + 640) >> 1);
    g_453dc8.y = g_notice_y;
    text_draw(a1, 0, 0, 1, 2, 24, &g_453dc8, 1);
}

// FUNCTION 0x41A050
void notice_draw(void)
{
    if (g_453dc0) layer_show_n(&g_453dc8, 1);
}

// FUNCTION 0x41A070
void notice(int a1)
{
    notice_clear();
    notice_make(a1);
    g_453dc0 = 1;
    frame_show(-1, 0, 0, 0, 1, 0);
    note_wait();
    g_453dc0 = 0;
    notice_free();
}

// FUNCTION 0x41A0C0
void really_clear(void)
{
    layer_init(&g_453e90);
    layer_init_n(&g_453e70, 1);
    layer_init_n(&g_453e30[0], 2);
    layer_init_n(&g_453df8[0], 2);
    g_453e68 = 0;
}

// FUNCTION 0x41A110
void really_free(void)
{
    layer_free(&g_453e90);
    layer_free_n(&g_453e70, 1);
    layer_free_n(&g_453e30[0], 2);
    layer_free_n(&g_453df8[0], 2);
    g_453e68 = 0;
}

// FUNCTION 0x41A160
void really_make(int a1)
{
    int i, k, n, m, c;

    n = str_size(a1);
    layer_alloc((n >> 1) * 24, 24, &g_453e90);
    g_453e90.on = 1;
    g_453e90.x = ((-(n >> 1) * 24 + 640) >> 1);
    g_453e90.y = 80;
    text_draw(a1, 0, 0, 1, 2, 24, &g_453e90, 1);
    for (i = 0; i < 1; i++) {
        m = str_size(g_really_title[i]);
        layer_alloc((m >> 1) * 24, 24, &g_453e70[i]);
        g_453e70[i].on = 1;
        g_453e70[i].x = ((-(m >> 1) * 24 + 640) >> 1);
        g_453e70[i].y = g_really_title_y[i];
        text_draw(g_really_title[i], 0, 0, 1, 2, 24, &g_453e70[i], 1);
    }
    for (k = 0; k < 2; k++) {
        c = str_size(g_really_words[k]);
        layer_alloc((c >> 1) * 24, 24, &g_453e30[k]);
        layer_alloc((c >> 1) * 24, 24, &g_453df8[k]);
        g_453e30[k].on = 1;
        g_453df8[k].x = ((-(c >> 1) * 24 + 640) >> 1);
        g_453e30[k].x = g_453df8[k].x;
        g_453df8[k].y = g_really_words_y[k];
        g_453e30[k].y = g_453df8[k].y;
        text_draw(g_really_words[k], 0, 0, 1, 2, 24, &g_453e30[k], 1);
        text_draw(g_really_words[k], 0, 0, 3, 2, 24, &g_453df8[k], 1);
    }
}

// FUNCTION 0x41A2F0
void really_draw(void)
{
    if (g_453e68) {
        layer_show(&g_453e90);
        layer_show_n(&g_453e70, 1);
        layer_show_n(&g_453e30[0], 2);
        layer_show_n(&g_453df8[0], 2);
    }
}

// FUNCTION 0x41A340
void really_redraw(void)
{
    if (g_453eac != -1) {
        frame_show(g_453e30[g_453eac].x - 2, g_453e30[g_453eac].y - 2, g_453e30[g_453eac].w + g_453e30[g_453eac].x + 2, g_453e30[g_453eac].h + g_453e30[g_453eac].y + 2, 1, 0);
    }
    if (g_453de8 != -1) {
        frame_show(g_453e30[g_453de8].x - 2, g_453e30[g_453de8].y - 2, g_453e30[g_453de8].w + g_453e30[g_453de8].x + 2, g_453e30[g_453de8].h + g_453e30[g_453de8].y + 2, 1, 0);
    }
}

// FUNCTION 0x41A3E0
void really_light(int a1)
{
    int i;

    if (g_453eac != g_453de8) {
        for (i = 0; i < 2; i++) {
            if (i == g_453de8) {
                g_453e30[i].on = 0;
                g_453df8[i].on = 1;
            } else {
                g_453e30[i].on = 1;
                g_453df8[i].on = 0;
            }
        }
        g_453e6c = g_453de8;
        if (a1) really_redraw();
        g_453eac = g_453de8;
    }
}

// FUNCTION 0x41A450
void really_mouse(void)
{
    int n, m, i;

    n = g_mouse_x;
    m = g_mouse_y;
    if (n != g_453dec || m != g_453df0) {
        g_453dec = n;
        g_453df0 = m;
        for (i = 0, g_453de8 = -1; i < 2; i++) {
            if (n >= g_453e30[i].x - 2 && n <= g_453e30[i].w + g_453e30[i].x + 2 && m >= g_453e30[i].y - 2 && m <= g_453e30[i].h + g_453e30[i].y + 2) {
                g_453de8 = i;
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
        if (g_453de8 == -1) {
            g_453de8 = 0;
        } else {
            g_453de8--;
            if (g_453de8 < 0) g_453de8 = 1;
        }
    }
    if ((g_up & 4)) {
        sound_play(3, 0);
        if (g_453de8 != -1) {
            g_453de8++;
            if (g_453de8 > 1) g_453de8 = 0;
        } else {
            g_453de8 = 0;
        }
    }
}

// FUNCTION 0x41A550
int really_wait(void)
{
    g_453de8 = -1;
    g_453eac = -1;
    while (1) {
        win_idle();
        input_take(&g_held, &g_down, &g_up);
        really_mouse();
        really_keys();
        really_light(1);
        if ((g_up & 32)) {
            if (g_453de8 != -1) {
                sound_play(0, 0);
                if (g_453de8 == 0) return 1;
                if (g_453de8 == 1) return 0;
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
int really(int a1)
{
    int n;

    really_clear();
    really_make(a1);
    g_453e68 = 1;
    g_453e6c = -1;
    frame_show(-1, 0, 0, 0, 1, 0);
    n = really_wait();
    g_453e68 = 0;
    really_free();
    return n;
}
