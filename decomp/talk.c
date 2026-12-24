/* The window with the text, the line in the middle and the page full of text. */
#include "wa.h"
#include "font.h"
#include "line.h"
#include "game.h"
#include "effect.h"
#include "frame.h"

// SYMBOL 0x419D10 sys_menu
// SYMBOL 0x4411BC g_talk_wait_pics
// SYMBOL 0x441298 g_talk_speeds
// SYMBOL 0x441370 g_talk_other_names
// SYMBOL 0x441398 g_talk_corner_x
// SYMBOL 0x4413F8 g_talk_corner_x2
// SYMBOL 0x441458 g_talk_corner_y
// SYMBOL 0x4414B8 g_talk_corner_y2
// SYMBOL 0x44BCF0 g_talk_names
// SYMBOL 0x453268 g_window_data
// SYMBOL 0x453278 g_talk_wait_at
// SYMBOL 0x45327C g_talk_name_kind
// SYMBOL 0x453280 g_talk_layer
// SYMBOL 0x4532A0 g_talk_box
// SYMBOL 0x453374 g_talk_waits
// SYMBOL 0x453378 g_talk_name_pic
// SYMBOL 0x453398 g_talk_log_box
// SYMBOL 0x45346C g_talk_wait_x
// SYMBOL 0x453470 g_talk_wait_y
// SYMBOL 0x453474 g_talk_wait_ms
// SYMBOL 0x453478 g_line_box
// SYMBOL 0x453550 g_line_layer
// SYMBOL 0x453570 g_page_box
// SYMBOL 0x453648 g_page_layer
// SYMBOL 0x453670 g_choice_lit
// SYMBOL 0x4536C8 g_choice_plain
// SYMBOL 0x453720 g_choice_title
// SYMBOL 0x453740 g_choice_title_box
// SYMBOL 0x453818 g_choice_lit_box
// SYMBOL 0x4538F0 g_choice_plain_box
// SYMBOL 0x467DB0 g_page_shown
// SYMBOL 0x467DB4 g_line_shown
// SYMBOL 0x467DE4 g_panels_on
// SYMBOL 0x467DFC g_talk_named
// SYMBOL 0x468230 g_text_seen
// SYMBOL 0x468280 g_log_on_pic
// SYMBOL 0x4684EC g_window_was
// SYMBOL 0x4684F8 g_scene_left
// SYMBOL 0x468900 g_window_kind
// SYMBOL 0x468904 g_window_shown
// SYMBOL 0x46B1A8 g_log_back_pic
// SYMBOL 0x4712E0 g_log_close_pic
// SYMBOL 0x471338 g_talk_name_who
// SYMBOL 0x474340 g_mes
// SYMBOL 0x4747A8 g_talk_mode
// SYMBOL 0x4755C0 g_talk_pict

extern int g_talk_wait_pics[];
extern int g_talk_corner_x[];
extern int g_talk_corner_x2[];
extern int g_talk_corner_y[];
extern int g_talk_corner_y2[];
static Data g_window_data[2];
static int g_talk_wait_at;
static int g_talk_name_kind;
static Layer g_talk_layer;
static TextBox g_talk_box;
static int g_talk_waits;
static TextBox g_talk_log_box;
static int g_talk_wait_x;
static int g_talk_wait_y;
static int g_talk_wait_ms;
static TextBox g_page_box;
static Layer g_page_layer;
extern int g_page_shown;
extern int g_line_shown;
extern int g_panels_on;
extern int g_talk_named;
extern int g_text_seen;
extern int g_log_on_pic;
extern int g_window_was;
extern int g_scene_left;
extern int g_window_kind;
extern int g_window_shown;
extern int g_log_back_pic;
extern int g_log_close_pic;
extern int g_talk_name_who;
extern Data g_mes[10];
extern int g_talk_mode;
extern Pict g_talk_pict;
extern BYTE g_dither[];
extern BYTE g_down;
extern int g_fast_message;
extern int g_font_size;
extern BYTE g_held;
extern int g_no_wait;
extern BYTE g_up;
int cd_before(DWORD t);
void input_reset(int pad);
void input_take(BYTE *held, BYTE *down, BYTE *up);
extern int g_talk_speeds[];
extern TextBox g_line_box, g_choice_title_box, g_choice_lit_box, g_choice_plain_box;
extern Layer g_line_layer, g_talk_name_pic, g_choice_title, g_choice_lit[3], g_choice_plain[3];
extern BYTE *g_talk_names[], *g_talk_other_names[];

void talk_say(int a1);
void talk_wait_draw(void);
void talk_redraw(void);
void line_clear(void);
void line_free(void);
void line_say(int a1);
void page_clear(void);
void page_free(void);
void page_say(int a1);
// SYMBOL 0x467DA9 g_held
// SYMBOL 0x467DAA g_down
// SYMBOL 0x467DAB g_up
// SYMBOL 0x467E0C g_right_button_on
// SYMBOL 0x468908 g_mouse_y
// SYMBOL 0x46890C g_fast_message
// SYMBOL 0x468910 g_mouse_x
// SYMBOL 0x4712F8 g_log_n
// SYMBOL 0x4712FC g_skip_read
// SYMBOL 0x471344 g_font_size
// SYMBOL 0x47432C g_no_wait
extern int g_mouse_x, g_mouse_y, g_skip_read, g_right_button_on;
extern DWORD g_log_n;
int sys_menu(int in_scene);
void talk_log(int a1);
void talk_redraw_left(void);
void talk_redraw_right(void);


// FUNCTION 0x416F10
void talk_clear(void)
{
    g_window_shown = 0;
    g_talk_named = 0;
    g_talk_name_kind = 0;
    data_clear_n(&g_mes[0], 10);
    layer_init(&g_talk_layer);
    layer_alloc(528, 130, &g_talk_layer);
    g_talk_layer.on = 1;
    g_talk_layer.x = 60;
    g_talk_layer.y = 362;
    layer_init(&g_talk_name_pic);
    layer_alloc(312, 26, &g_talk_name_pic);
    g_talk_name_pic.on = 1;
    g_talk_name_pic.x = 60;
    g_talk_name_pic.y = 319;
    box_reset(&g_talk_box, 24, 15, 1, 2, 2, 0, 21, 4);
    box_reset(&g_talk_log_box, 24, 0, 1, 2, 2, 0, 0, 0);
    pict_clear(&g_talk_pict);
    pict_load_n(&g_talk_pict, "wasys1.pak", "n2moj%03d.grp", 0, 0);
    g_window_kind = -1;
    data_clear_n(&g_window_data[0], 2);
    data_load_n(&g_window_data[1], "wasys1.pak", "n2cur%03d.gad", 0, 0);
}

// FUNCTION 0x417060
void talk_free(void)
{
    data_free_n(&g_window_data[0], 2);
    g_window_kind = -1;
    data_free_n(&g_mes[0], 10);
    layer_free(&g_talk_layer);
    layer_free(&g_talk_name_pic);
    pict_free(&g_talk_pict);
}

// FUNCTION 0x4170B0
void mes_free(int a1)
{
    data_free(&g_mes[a1]);
    if (a1 == 0) g_game.at_47143c = -1;
}

// FUNCTION 0x4170E0
void window_load(int a1)
{
    if (a1 != g_window_kind) {
        g_window_kind = a1;
        data_load_n(&g_window_data[0], "wasys1.pak", "n2mw%03d.gad", a1, 1);
        g_log_back_pic = 0;
        g_log_on_pic = 0;
        g_log_close_pic = 0;
    }
}

// FUNCTION 0x417120
void window_free(void)
{
    data_free(&g_window_data[0]);
    g_window_kind = -1;
}

// FUNCTION 0x417140
void mes_load(int a1, int a2)
{
    if (a1 != -1) {
        if (a2 == -1) {
            mes_free(a1);
            return;
        }
        data_load_fmt(&g_mes[a1], "wames.pak", 0, "n2mes%03d.mes", a2);
        if (a1 == 0) g_game.at_47143c = a2;
        return;
    }
}

// FUNCTION 0x417190
void talk_scroll(TextBox *b)
{
    int i, d, n;
    DWORD t;

    if (g_no_wait == 0 && g_fast_message == 0) {
        if (b->layer && b->layer->data) {
            d = (b->size0 + b->line_gap) / 2 * b->layer->w;
            n = b->layer->w * b->layer->h - d;
            i = 0;
            timer_start(&t);
            do {
                if (timer_wait(10, t) == 0) {
                    mem_copy((BYTE *)b->layer->data + 4, (BYTE *)b->layer->data + d + 4, n);
                    i++;
                }
                talk_redraw();
            } while (i != 2);
        }
    } else {
        if (b->layer && b->layer->data) {
            d = (b->size0 + b->line_gap) * b->layer->w;
            n = b->layer->w * b->layer->h - d;
            mem_copy((BYTE *)b->layer->data + 4, (BYTE *)b->layer->data + d + 4, n);
            talk_redraw();
        }
    }
}

// FUNCTION 0x417280
void talk_text(TextBox *b)
{
    int i;
    DWORD t;

    g_talk_waits = 0;
    g_talk_wait_at = 0;
    b->end = 0;
    input_reset(0);
    while (1) {
        if (g_scene_left) break;
        if (g_fast_message) b->hurry = 1;
        else b->hurry = 0;
        if ((g_up & 32) || g_no_wait) {
            if (b->key) {
                b->key = 0;
                g_talk_wait_at = 0;
                g_talk_waits = 0;
                frame_show(g_talk_wait_x, g_talk_wait_y, g_talk_wait_x + 24, g_talk_wait_y + 24, 1, 0);
            } else if (b->full == 1 && b->u54 == 0) {
                b->full = 2;
                g_talk_wait_at = 0;
                g_talk_waits = 0;
                frame_show(g_talk_wait_x, g_talk_wait_y, g_talk_wait_x + 24, g_talk_wait_y + 24, 1, 0);
            } else {
                b->hurry = 1;
            }
        } else if (g_up & 16) {
        }
        if (b->key != 1 && (b->full != 1 || b->u54)) {
            if ((((b->wait == 0 && timer_wait(b->gap, b->now)) || (b->wait && cd_before(b->now + b->wait))) && g_no_wait == 0 && b->hurry == 0) == 0) {
                if (b->full) talk_scroll(b);
                font_size(g_font_size);
                text_run(b);
                if (b->u58) {
                    for (i = 0; i < b->u58; i++) talk_scroll(b);
                }
                if (b->u68) talk_redraw();
            }
            frame_show(b->area.left + b->layer->x, b->area.top + b->layer->y, b->area.right + b->layer->x, b->area.bottom + b->layer->y, b->dirty, 0);
        } else {
            g_talk_waits = 1;
            g_talk_wait_x = b->now_x + b->layer->x;
            g_talk_wait_y = b->now_y + b->layer->y;
            if (timer_wait(g_talk_wait_ms, t) == 0) {
                if (g_talk_wait_at == 54) {
                    g_talk_wait_at = 1;
                    g_talk_wait_ms = g_talk_speeds[0];
                } else if (g_talk_wait_at == 0) {
                    g_talk_wait_at = 8;
                    g_talk_wait_ms = g_talk_speeds[7];
                } else {
                    g_talk_wait_at++; g_talk_wait_ms = g_talk_speeds[g_talk_wait_at - 1];
                }
                timer_start(&t);
            }
            frame_show(g_talk_wait_x, g_talk_wait_y, g_talk_wait_x + 24, g_talk_wait_y + 24, 1, 0);
        }
        input_take(&g_held, &g_down, &g_up);
        if (b->end) break;
    }
    input_reset(0);
    g_talk_wait_at = 0;
    g_talk_waits = 0;
}

// FUNCTION 0x417500
void talk_text_log(TextBox *b)
{
    DWORD page;
    int paged, own, older, newer, held;
    int on_newer, on_older, on_own;
    int i;
    DWORD t;

    g_log_back_pic = 0;
    g_log_on_pic = 0;
    g_log_close_pic = 0;
    g_talk_waits = 0;
    g_talk_wait_at = 0;
    page = 0;
    paged = 0;
    own = 0;
    older = 0;
    newer = 0;
    held = 0;
    b->end = 0;
    timer_start(&t);
    input_reset(0);
    while (1) {
        if (g_scene_left) break;
        input_take(&g_held, &g_down, &g_up);
        if (g_fast_message) b->hurry = 1;
        else b->hurry = 0;
        on_own = 0;
        on_newer = 0;
        on_older = 0;
        if (g_talk_wait_at) {
            if (g_mouse_x >= 13 && g_mouse_x <= 47 && g_mouse_y >= 358 && g_mouse_y <= 410) on_newer = 1;
            if (g_mouse_x >= 13 && g_mouse_x <= 47 && g_mouse_y >= 415 && g_mouse_y <= 467) on_older = 1;
            if (g_mouse_x >= 593 && g_mouse_x <= 627 && g_mouse_y >= 358 && g_mouse_y <= 466) on_own = 1;
        }
        if ((g_held & 32) || (g_held & 16)) g_skip_read = 0;
        if ((g_held & 32) && g_talk_wait_at) {
            if (held == 0) {
                if (on_newer) held = 1;
                else if (on_older) held = 2;
                else held = on_own ? 3 : 4;
            }
            if (held == 1) newer = on_newer ? 1 : 2;
            else if (held == 2) older = on_older ? 1 : 2;
            else if (held == 3) own = on_own ? 1 : 2;
        } else if ((g_up & 32) || g_no_wait) {
            if (held == 1) {
                newer = on_newer ? 3 : 2;
            } else if (held == 2) {
                older = on_older ? 3 : 2;
            } else if (held == 3) {
                own = on_own ? 3 : 2;
            } else if (paged) {
                sound_play(6, 0);
                paged = 0;
                page = 0;
                talk_log(0);
                g_log_back_pic = 0;
                g_log_on_pic = 0;
                g_log_close_pic = 0;
                talk_redraw_left();
                g_talk_wait_at = 8;
                g_talk_wait_ms = g_talk_speeds[7];
                g_talk_waits = 1;
            } else if (b->key) {
                b->key = 0;
                g_talk_wait_at = 0;
                g_talk_waits = 0;
                frame_show(g_talk_wait_x, g_talk_wait_y, g_talk_wait_x + 24, g_talk_wait_y + 24, 1, 0);
            } else if (b->full == 1 && b->u54 == 0) {
                b->full = 2;
                g_talk_wait_at = 0;
                g_talk_waits = 0;
                frame_show(g_talk_wait_x, g_talk_wait_y, g_talk_wait_x + 24, g_talk_wait_y + 24, 1, 0);
            } else {
                b->hurry = 1;
            }
            held = 0;
        } else if ((g_up & 16) && g_right_button_on) {
            sound_play(1, 0);
            if (sys_menu(1)) break;
        } else if ((g_held & 8) && g_talk_wait_at) {
            newer = 1;
        } else if ((g_up & 8) && g_talk_wait_at) {
            newer = 3;
        } else if ((g_held & 2) && g_talk_wait_at) {
            older = 1;
        } else if ((g_up & 2) && g_talk_wait_at) {
            older = 3;
        } else if ((g_held & 64) && g_talk_wait_at) {
            own = 1;
        } else if ((g_up & 64) && g_talk_wait_at) {
            own = 3;
        }
        switch (newer) {
        case 3:
            if (g_talk_wait_at && g_log_n) {
                if (page < g_log_n) {
                    sound_play(5, 0);
                    paged = 1;
                    page++;
                    talk_log(page);
                    g_log_on_pic = 2;
                    g_log_back_pic = page == g_log_n ? 0 : 2;
                    talk_redraw_left();
                    g_talk_wait_at = 8;
                    g_talk_wait_ms = g_talk_speeds[7];
                    g_talk_waits = 0;
                } else {
                    sound_play(2, 0);
                    g_log_back_pic = 0;
                    talk_redraw_left();
                    g_talk_waits = 0;
                }
            } else {
                sound_play(2, 0);
                g_log_back_pic = 0;
                talk_redraw_left();
            }
            break;
        case 2:
            if (g_log_back_pic == 1) {
                g_log_back_pic = 0;
                talk_redraw_left();
            } else if (g_log_back_pic == 3) {
                g_log_back_pic = 2;
                talk_redraw_left();
            }
            break;
        case 1:
            if (g_log_back_pic == 0) {
                g_log_back_pic = 1;
                talk_redraw_left();
            } else if (g_log_back_pic == 2) {
                g_log_back_pic = 3;
                talk_redraw_left();
            }
            break;
        }
        switch (older) {
        case 3:
            if (g_talk_wait_at && g_log_n) {
                if (page > 0) {
                    sound_play(5, 0);
                    paged = 1;
                    page--;
                    talk_log(page);
                    g_log_back_pic = 2;
                    g_log_on_pic = page == 0 ? 0 : 2;
                    talk_redraw_left();
                    g_talk_wait_at = 8;
                    g_talk_wait_ms = g_talk_speeds[7];
                    g_talk_waits = 0;
                } else {
                    sound_play(2, 0);
                    g_log_on_pic = 0;
                    talk_redraw_left();
                    g_talk_waits = 0;
                }
            } else {
                sound_play(2, 0);
                g_log_on_pic = 0;
                talk_redraw_left();
            }
            break;
        case 2:
            if (g_log_on_pic == 1) {
                g_log_on_pic = 0;
                talk_redraw_left();
            } else if (g_log_on_pic == 3) {
                g_log_on_pic = 2;
                talk_redraw_left();
            }
            break;
        case 1:
            if (g_log_on_pic == 0) {
                g_log_on_pic = 1;
                talk_redraw_left();
            } else if (g_log_on_pic == 2) {
                g_log_on_pic = 3;
                talk_redraw_left();
            }
            break;
        }
        switch (own) {
        case 3:
            g_log_close_pic = 0;
            talk_redraw_right();
            wait_bare();
            break;
        case 2:
            g_log_close_pic = 0;
            talk_redraw_right();
            break;
        case 1:
            g_log_close_pic = 1;
            talk_redraw_right();
            break;
        }
        own = older = newer = 0;
        if (b->key != 1 && (b->full != 1 || b->u54)) {
            if ((((b->wait == 0 && timer_wait(b->gap, b->now)) || (b->wait && cd_before(b->now + b->wait))) && g_no_wait == 0 && b->hurry == 0) == 0) {
                if (b->full) {
                    for (i = 0; i < b->rows; i++) talk_scroll(b);
                }
                font_size(g_font_size);
                text_run_log(b);
                if (b->u58) {
                    for (i = 0; i < b->u58; i++) talk_scroll(b);
                }
                if (b->u68) talk_redraw();
            }
            frame_show(b->area.left + b->layer->x, b->area.top + b->layer->y, b->area.right + b->layer->x, b->area.bottom + b->layer->y, b->dirty, 0);
        } else {
            if (paged == 0) g_talk_waits = 1;
            g_talk_wait_x = b->now_x + b->layer->x;
            g_talk_wait_y = b->now_y + b->layer->y;
            if (timer_wait(g_talk_wait_ms, t) == 0) {
                if (g_talk_wait_at == 54) {
                    g_talk_wait_at = 1;
                    g_talk_wait_ms = g_talk_speeds[0];
                } else if (g_talk_wait_at == 0) {
                    g_talk_wait_at = 8;
                    g_talk_wait_ms = g_talk_speeds[7];
                } else {
                    g_talk_wait_at++; g_talk_wait_ms = g_talk_speeds[g_talk_wait_at - 1];
                }
                timer_start(&t);
            }
            frame_show(g_talk_wait_x, g_talk_wait_y, g_talk_wait_x + 24, g_talk_wait_y + 24, 1, 0);
        }
        if (b->end) break;
    }
    input_reset(0);
    g_talk_wait_at = 0;
    g_talk_waits = 0;
    g_log_back_pic = 0;
    g_log_on_pic = 0;
    g_log_close_pic = 0;
}

// FUNCTION 0x417D20
void talk_item(int a1, int a2)
{
    g_game.at_471440 = a2;
    g_text_seen = seen_get(g_game.at_47143c, a2);
    talk_say(data_item_after(&g_mes[a1], a2));
    if (g_scene_left == 0) seen_set(g_game.at_47143c, a2);
    g_text_seen = 0;
}

// FUNCTION 0x417D90
void talk_say(int a1)
{
    g_talk_mode = 0;
    box_set(&g_talk_box, a1, 0, 0, &g_talk_layer, g_talk_pict.data, 1);
    talk_text_log(&g_talk_box);
    layer_clear(&g_talk_layer);
}

// FUNCTION 0x417DE0
void talk_log(int a1)
{
    int n;

    g_window_was = 1;
    n = log_text(a1);
    if (n) {
        box_set(&g_talk_log_box, n, 0, 0, &g_talk_layer, g_talk_pict.data, 1);
        talk_text(&g_talk_log_box);
    }
    g_window_was = 0;
}

// FUNCTION 0x417E40
void talk_close(void)
{
    g_talk_named = 0;
    g_talk_name_kind = 0;
    if (g_window_shown) {
        g_window_shown = 0;
        talk_redraw();
        return;
    }
}

// FUNCTION 0x417E70
void talk_hide(void)
{
    int n, m, x;

    switch (g_talk_mode) {
    case 2:
        n = g_page_shown;
        g_page_shown = 0;
        g_window_was = n;
        if (n) frame_show(-1, 0, 0, 0, 1, 0);
        tint_next(g_game.at_471428);
        pal_mask_all(1);
        pal_mask_range(0, 6, 0);
        fade_next(2);
        break;
    case 1:
        m = g_line_shown;
        g_line_shown = 0;
        g_window_was = m;
        if (m) {
            frame_show(-1, 0, 0, 0, 1, 0);
            return;
        }
        break;
    case 0:
        x = g_window_shown;
        g_window_shown = 0;
        g_window_was = x;
        if (x) {
            talk_redraw();
            return;
        }
        break;
    }
}

// FUNCTION 0x417F30
void talk_unhide(void)
{
    switch (g_talk_mode) {
    case 2:
        g_page_shown = g_window_was;
        if (g_window_was) {
            g_line_shown = 1;
            frame_show(-1, 0, 0, 0, 1, 0);
        }
        tint_next(g_game.at_471428);
        pal_mask_all(1);
        pal_mask_range(0, 6, 0);
        pal_tint_next(150, 1, 1, 1, 1);
        fade_next(2);
        break;
    case 1:
        g_line_shown = g_window_was;
        if (g_window_was) {
            g_line_shown = 1;
            frame_show(-1, 0, 0, 0, 1, 0);
            return;
        }
        break;
    case 0:
        g_window_shown = g_window_was;
        if (g_window_was) {
            talk_redraw();
            return;
        }
        break;
    }
}

// FUNCTION 0x418000
void talk_name(int who, int on)
{
    if (on && who < 18) {
        if (g_talk_named == 0 || g_talk_name_who != who || g_window_was) {
            if (who < 9) {
                if (who == 8) {
                    text_draw(g_game.names[1], 0, 0, 1, 2, 24, &g_talk_name_pic, 1);
                    g_talk_named = 1;
                    g_talk_name_kind = 1;
                } else {
                    text_draw(g_talk_names[who], 0, 0, 1, 2, 24, &g_talk_name_pic, 1);
                    if (g_game.at_471394 != -1 && who == g_game.at_471394 / 100 % 10 && g_window_was == 0) {
                        g_talk_named = 1;
                        g_talk_name_kind = 2;
                    } else {
                        g_talk_named = 1;
                        g_talk_name_kind = 1;
                    }
                }
            } else {
                if (who - 9 < 8) {
                    text_draw(g_talk_other_names[who - 9], 0, 0, 1, 2, 24, &g_talk_name_pic, 1);
                    g_talk_named = 1;
                    g_talk_name_kind = 1;
                } else {
                    g_talk_named = 0;
                    g_talk_name_kind = 0;
                }
            }
            g_talk_name_who = who;
            talk_redraw();
        }
    } else {
        g_talk_named = 0;
        g_talk_name_kind = 0;
        talk_redraw();
    }
}

// FUNCTION 0x418160
void talk_draw(void)
{
    int i;

    if (g_talk_mode == 0 && g_window_shown && g_panels_on) {
        box_dither(52, 358, 589, 466, g_dither);
        if (g_talk_name_kind == 1) {
            box_dither(51, 317, 209, 346, g_dither);
        } else {
            if (g_talk_name_kind == 2) {
                for (i = 0; i < 24; i++) {
                    box_dither(g_talk_corner_x[i] + 97, g_talk_corner_y[i] + 334, g_talk_corner_x2[i] + 97, g_talk_corner_y2[i] + 334, g_dither);
                }
            }
        }
        item_draw(&g_window_data[0], 0, 8, 353, 1, 0, -1);
        item_draw(&g_window_data[0], 1, 588, 353, 1, 0, -1);
        item_draw(&g_window_data[0], 2, 214, 353, 1, 0, -1);
        item_draw(&g_window_data[0], 3, 52, 467, 1, 0, -1);
        item_draw(&g_window_data[0], g_talk_name_kind + 4, 48, 313, 1, 0, -1);
        item_draw(&g_window_data[0], g_log_back_pic + 7, 13, 358, 1, 0, -1);
        item_draw(&g_window_data[0], g_log_on_pic + 11, 13, 415, 1, 0, -1);
        item_draw(&g_window_data[0], g_log_close_pic + 15, 593, 358, 1, 0, -1);
        layer_show(&g_talk_layer);
        if (g_talk_named && g_talk_name_kind == 1) layer_show(&g_talk_name_pic);
        talk_wait_draw();
    }
}

// FUNCTION 0x418360
void talk_wait_draw(void)
{
    if (g_talk_waits && g_talk_wait_at) item_draw(&g_window_data[1], g_talk_wait_pics[g_talk_wait_at], g_talk_wait_x, g_talk_wait_y, 1, 0, -1);
}

// FUNCTION 0x4183A0
void talk_redraw(void)
{
    frame_show(0, 300, 639, 479, 1, 0);
}

// FUNCTION 0x4183C0
void talk_redraw_left(void)
{
    frame_show(13, 358, 47, 467, 1, 0);
}

// FUNCTION 0x4183E0
void talk_redraw_right(void)
{
    frame_show(593, 358, 627, 466, 1, 0);
}

// FUNCTION 0x418410
void pages_clear(void)
{
    g_line_shown = 1;
    g_page_shown = 1;
    layer_init(&g_line_layer);
    layer_init(&g_page_layer);
    line_clear();
    page_clear();
}

// FUNCTION 0x418450
void pages_free(void)
{
    layer_free(&g_line_layer);
    layer_free(&g_page_layer);
    g_line_shown = 0;
    g_page_shown = 0;
    line_free();
    page_free();
}

// FUNCTION 0x418480
void pages_draw(void)
{
    if (g_talk_mode == 1 && g_line_shown && g_panels_on) layer_show(&g_line_layer);
    if (g_talk_mode != 2 || g_page_shown == 0 || g_panels_on == 0) return;
    layer_show(&g_page_layer);
    talk_wait_draw();
}

// FUNCTION 0x4184E0
void line_hide(void)
{
    if (g_line_shown == 1) {
        g_line_shown = 0;
        frame_show(-1, 0, 0, 0, 1, 0);
    }
}

// FUNCTION 0x418510
void line_clear(void)
{
    layer_alloc(680, 80, &g_line_layer);
    g_line_layer.on = 1;
    g_line_layer.x = 0;
    g_line_layer.y = 180;
    box_reset(&g_line_box, 40, 0, 1, 2, 0, 0, 16, 1);
}

// FUNCTION 0x418560
void line_free(void)
{
    layer_free(&g_line_layer);
    line_hide();
}

// FUNCTION 0x418580
void line_item(int a1, int a2)
{
    line_say(data_item_after(&g_mes[a1], a2));
}

// FUNCTION 0x4185B0
void line_say(int a1)
{
    g_talk_mode = 1;
    box_set(&g_line_box, a1, 0, 0, &g_line_layer, 0, 1);
    talk_text(&g_line_box);
}

// FUNCTION 0x4185F0
void page_hide(void)
{
    if (g_page_shown == 1) {
        g_page_shown = 0;
        frame_show(-1, 0, 0, 0, 1, 0);
    }
}

// FUNCTION 0x418620
void page_clear(void)
{
    layer_alloc(616, 354, &g_page_layer);
    g_page_layer.on = 1;
    g_page_layer.x = 26;
    g_page_layer.y = 30;
    box_reset(&g_page_box, 24, 15, 1, 2, 6, 4, 21, 11);
}

// FUNCTION 0x418680
void page_free(void)
{
    layer_free(&g_page_layer);
    page_hide();
}

// FUNCTION 0x4186A0
void page_item(int a1, int a2)
{
    g_game.at_471440 = a2;
    page_say(data_item_after(&g_mes[a1], a2));
}

// FUNCTION 0x4186D0
void page_say(int a1)
{
    g_talk_mode = 2;
    box_set(&g_page_box, a1, 0, 0, &g_page_layer, 0, 1);
    talk_text(&g_page_box);
}
