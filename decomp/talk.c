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
// SYMBOL 0x453268 g_453268
// SYMBOL 0x453278 g_453278
// SYMBOL 0x45327C g_45327c
// SYMBOL 0x453280 g_453280
// SYMBOL 0x4532A0 g_4532a0
// SYMBOL 0x453374 g_453374
// SYMBOL 0x453378 g_453378
// SYMBOL 0x453398 g_453398
// SYMBOL 0x45346C g_45346c
// SYMBOL 0x453470 g_453470
// SYMBOL 0x453474 g_453474
// SYMBOL 0x453478 g_453478
// SYMBOL 0x453550 g_453550
// SYMBOL 0x453570 g_453570
// SYMBOL 0x453648 g_453648
// SYMBOL 0x453670 g_453670
// SYMBOL 0x4536C8 g_4536c8
// SYMBOL 0x453720 g_453720
// SYMBOL 0x453740 g_453740
// SYMBOL 0x453818 g_453818
// SYMBOL 0x4538F0 g_4538f0
// SYMBOL 0x467DB0 g_467db0
// SYMBOL 0x467DB4 g_467db4
// SYMBOL 0x467DE4 g_467de4
// SYMBOL 0x467DFC g_467dfc
// SYMBOL 0x468230 g_468230
// SYMBOL 0x468280 g_468280
// SYMBOL 0x4684EC g_4684ec
// SYMBOL 0x4684F8 g_4684f8
// SYMBOL 0x468900 g_468900
// SYMBOL 0x468904 g_468904
// SYMBOL 0x46B1A8 g_46b1a8
// SYMBOL 0x4712E0 g_4712e0
// SYMBOL 0x471338 g_471338
// SYMBOL 0x474340 g_474340
// SYMBOL 0x4747A8 g_4747a8
// SYMBOL 0x4755C0 g_4755c0

extern int g_talk_wait_pics[];
extern int g_talk_corner_x[];
extern int g_talk_corner_x2[];
extern int g_talk_corner_y[];
extern int g_talk_corner_y2[];
static Data g_453268[2];
static int g_453278;
static int g_45327c;
static Layer g_453280;
static TextBox g_4532a0;
static int g_453374;
static TextBox g_453398;
static int g_45346c;
static int g_453470;
static int g_453474;
static TextBox g_453570;
static Layer g_453648;
extern int g_467db0;
extern int g_467db4;
extern int g_467de4;
extern int g_467dfc;
extern int g_468230;
extern int g_468280;
extern int g_4684ec;
extern int g_4684f8;
extern int g_468900;
extern int g_468904;
extern int g_46b1a8;
extern int g_4712e0;
extern int g_471338;
extern Data g_474340[10];
extern int g_4747a8;
extern Pict g_4755c0;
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
extern TextBox g_453478, g_453740, g_453818, g_4538f0;
extern Layer g_453550, g_453378, g_453720, g_453670[3], g_4536c8[3];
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
// SYMBOL 0x467E0C g_467e0c
// SYMBOL 0x468908 g_mouse_y
// SYMBOL 0x46890C g_fast_message
// SYMBOL 0x468910 g_mouse_x
// SYMBOL 0x4712F8 g_log_n
// SYMBOL 0x4712FC g_4712fc
// SYMBOL 0x471344 g_font_size
// SYMBOL 0x47432C g_no_wait
extern int g_mouse_x, g_mouse_y, g_4712fc, g_467e0c;
extern DWORD g_log_n;
int sys_menu(int in_scene);
void talk_log(int a1);
void talk_redraw_left(void);
void talk_redraw_right(void);


// FUNCTION 0x416F10
void talk_clear(void)
{
    g_468904 = 0;
    g_467dfc = 0;
    g_45327c = 0;
    data_clear_n(&g_474340[0], 10);
    layer_init(&g_453280);
    layer_alloc(528, 130, &g_453280);
    g_453280.on = 1;
    g_453280.x = 60;
    g_453280.y = 362;
    layer_init(&g_453378);
    layer_alloc(312, 26, &g_453378);
    g_453378.on = 1;
    g_453378.x = 60;
    g_453378.y = 319;
    box_reset(&g_4532a0, 24, 15, 1, 2, 2, 0, 21, 4);
    box_reset(&g_453398, 24, 0, 1, 2, 2, 0, 0, 0);
    pict_clear(&g_4755c0);
    pict_load_n(&g_4755c0, "wasys1.pak", "n2moj%03d.grp", 0, 0);
    g_468900 = -1;
    data_clear_n(&g_453268[0], 2);
    data_load_n(&g_453268[1], "wasys1.pak", "n2cur%03d.gad", 0, 0);
}

// FUNCTION 0x417060
void talk_free(void)
{
    data_free_n(&g_453268[0], 2);
    g_468900 = -1;
    data_free_n(&g_474340[0], 10);
    layer_free(&g_453280);
    layer_free(&g_453378);
    pict_free(&g_4755c0);
}

// FUNCTION 0x4170B0
void mes_free(int a1)
{
    data_free(&g_474340[a1]);
    if (a1 == 0) g_game.at_47143c = -1;
}

// FUNCTION 0x4170E0
void window_load(int a1)
{
    if (a1 != g_468900) {
        g_468900 = a1;
        data_load_n(&g_453268[0], "wasys1.pak", "n2mw%03d.gad", a1, 1);
        g_46b1a8 = 0;
        g_468280 = 0;
        g_4712e0 = 0;
    }
}

// FUNCTION 0x417120
void window_free(void)
{
    data_free(&g_453268[0]);
    g_468900 = -1;
}

// FUNCTION 0x417140
void mes_load(int a1, int a2)
{
    if (a1 != -1) {
        if (a2 == -1) {
            mes_free(a1);
            return;
        }
        data_load_fmt(&g_474340[a1], "wames.pak", 0, "n2mes%03d.mes", a2);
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

    g_453374 = 0;
    g_453278 = 0;
    b->end = 0;
    input_reset(0);
    while (1) {
        if (g_4684f8) break;
        if (g_fast_message) b->hurry = 1;
        else b->hurry = 0;
        if ((g_up & 32) || g_no_wait) {
            if (b->key) {
                b->key = 0;
                g_453278 = 0;
                g_453374 = 0;
                frame_show(g_45346c, g_453470, g_45346c + 24, g_453470 + 24, 1, 0);
            } else if (b->full == 1 && b->u54 == 0) {
                b->full = 2;
                g_453278 = 0;
                g_453374 = 0;
                frame_show(g_45346c, g_453470, g_45346c + 24, g_453470 + 24, 1, 0);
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
            g_453374 = 1;
            g_45346c = b->now_x + b->layer->x;
            g_453470 = b->now_y + b->layer->y;
            if (timer_wait(g_453474, t) == 0) {
                if (g_453278 == 54) {
                    g_453278 = 1;
                    g_453474 = g_talk_speeds[0];
                } else if (g_453278 == 0) {
                    g_453278 = 8;
                    g_453474 = g_talk_speeds[7];
                } else {
                    g_453278++; g_453474 = g_talk_speeds[g_453278 - 1];
                }
                timer_start(&t);
            }
            frame_show(g_45346c, g_453470, g_45346c + 24, g_453470 + 24, 1, 0);
        }
        input_take(&g_held, &g_down, &g_up);
        if (b->end) break;
    }
    input_reset(0);
    g_453278 = 0;
    g_453374 = 0;
}

// FUNCTION 0x417500
void talk_text_log(TextBox *b)
{
    DWORD page;
    int paged, own, older, newer, held;
    int on_newer, on_older, on_own;
    int i;
    DWORD t;

    g_46b1a8 = 0;
    g_468280 = 0;
    g_4712e0 = 0;
    g_453374 = 0;
    g_453278 = 0;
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
        if (g_4684f8) break;
        input_take(&g_held, &g_down, &g_up);
        if (g_fast_message) b->hurry = 1;
        else b->hurry = 0;
        on_own = 0;
        on_newer = 0;
        on_older = 0;
        if (g_453278) {
            if (g_mouse_x >= 13 && g_mouse_x <= 47 && g_mouse_y >= 358 && g_mouse_y <= 410) on_newer = 1;
            if (g_mouse_x >= 13 && g_mouse_x <= 47 && g_mouse_y >= 415 && g_mouse_y <= 467) on_older = 1;
            if (g_mouse_x >= 593 && g_mouse_x <= 627 && g_mouse_y >= 358 && g_mouse_y <= 466) on_own = 1;
        }
        if ((g_held & 32) || (g_held & 16)) g_4712fc = 0;
        if ((g_held & 32) && g_453278) {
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
                g_46b1a8 = 0;
                g_468280 = 0;
                g_4712e0 = 0;
                talk_redraw_left();
                g_453278 = 8;
                g_453474 = g_talk_speeds[7];
                g_453374 = 1;
            } else if (b->key) {
                b->key = 0;
                g_453278 = 0;
                g_453374 = 0;
                frame_show(g_45346c, g_453470, g_45346c + 24, g_453470 + 24, 1, 0);
            } else if (b->full == 1 && b->u54 == 0) {
                b->full = 2;
                g_453278 = 0;
                g_453374 = 0;
                frame_show(g_45346c, g_453470, g_45346c + 24, g_453470 + 24, 1, 0);
            } else {
                b->hurry = 1;
            }
            held = 0;
        } else if ((g_up & 16) && g_467e0c) {
            sound_play(1, 0);
            if (sys_menu(1)) break;
        } else if ((g_held & 8) && g_453278) {
            newer = 1;
        } else if ((g_up & 8) && g_453278) {
            newer = 3;
        } else if ((g_held & 2) && g_453278) {
            older = 1;
        } else if ((g_up & 2) && g_453278) {
            older = 3;
        } else if ((g_held & 64) && g_453278) {
            own = 1;
        } else if ((g_up & 64) && g_453278) {
            own = 3;
        }
        switch (newer) {
        case 3:
            if (g_453278 && g_log_n) {
                if (page < g_log_n) {
                    sound_play(5, 0);
                    paged = 1;
                    page++;
                    talk_log(page);
                    g_468280 = 2;
                    g_46b1a8 = page == g_log_n ? 0 : 2;
                    talk_redraw_left();
                    g_453278 = 8;
                    g_453474 = g_talk_speeds[7];
                    g_453374 = 0;
                } else {
                    sound_play(2, 0);
                    g_46b1a8 = 0;
                    talk_redraw_left();
                    g_453374 = 0;
                }
            } else {
                sound_play(2, 0);
                g_46b1a8 = 0;
                talk_redraw_left();
            }
            break;
        case 2:
            if (g_46b1a8 == 1) {
                g_46b1a8 = 0;
                talk_redraw_left();
            } else if (g_46b1a8 == 3) {
                g_46b1a8 = 2;
                talk_redraw_left();
            }
            break;
        case 1:
            if (g_46b1a8 == 0) {
                g_46b1a8 = 1;
                talk_redraw_left();
            } else if (g_46b1a8 == 2) {
                g_46b1a8 = 3;
                talk_redraw_left();
            }
            break;
        }
        switch (older) {
        case 3:
            if (g_453278 && g_log_n) {
                if (page > 0) {
                    sound_play(5, 0);
                    paged = 1;
                    page--;
                    talk_log(page);
                    g_46b1a8 = 2;
                    g_468280 = page == 0 ? 0 : 2;
                    talk_redraw_left();
                    g_453278 = 8;
                    g_453474 = g_talk_speeds[7];
                    g_453374 = 0;
                } else {
                    sound_play(2, 0);
                    g_468280 = 0;
                    talk_redraw_left();
                    g_453374 = 0;
                }
            } else {
                sound_play(2, 0);
                g_468280 = 0;
                talk_redraw_left();
            }
            break;
        case 2:
            if (g_468280 == 1) {
                g_468280 = 0;
                talk_redraw_left();
            } else if (g_468280 == 3) {
                g_468280 = 2;
                talk_redraw_left();
            }
            break;
        case 1:
            if (g_468280 == 0) {
                g_468280 = 1;
                talk_redraw_left();
            } else if (g_468280 == 2) {
                g_468280 = 3;
                talk_redraw_left();
            }
            break;
        }
        switch (own) {
        case 3:
            g_4712e0 = 0;
            talk_redraw_right();
            wait_bare();
            break;
        case 2:
            g_4712e0 = 0;
            talk_redraw_right();
            break;
        case 1:
            g_4712e0 = 1;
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
            if (paged == 0) g_453374 = 1;
            g_45346c = b->now_x + b->layer->x;
            g_453470 = b->now_y + b->layer->y;
            if (timer_wait(g_453474, t) == 0) {
                if (g_453278 == 54) {
                    g_453278 = 1;
                    g_453474 = g_talk_speeds[0];
                } else if (g_453278 == 0) {
                    g_453278 = 8;
                    g_453474 = g_talk_speeds[7];
                } else {
                    g_453278++; g_453474 = g_talk_speeds[g_453278 - 1];
                }
                timer_start(&t);
            }
            frame_show(g_45346c, g_453470, g_45346c + 24, g_453470 + 24, 1, 0);
        }
        if (b->end) break;
    }
    input_reset(0);
    g_453278 = 0;
    g_453374 = 0;
    g_46b1a8 = 0;
    g_468280 = 0;
    g_4712e0 = 0;
}

// FUNCTION 0x417D20
void talk_item(int a1, int a2)
{
    g_game.at_471440 = a2;
    g_468230 = seen_get(g_game.at_47143c, a2);
    talk_say(data_item_after(&g_474340[a1], a2));
    if (g_4684f8 == 0) seen_set(g_game.at_47143c, a2);
    g_468230 = 0;
}

// FUNCTION 0x417D90
void talk_say(int a1)
{
    g_4747a8 = 0;
    box_set(&g_4532a0, a1, 0, 0, &g_453280, g_4755c0.data, 1);
    talk_text_log(&g_4532a0);
    layer_clear(&g_453280);
}

// FUNCTION 0x417DE0
void talk_log(int a1)
{
    int n;

    g_4684ec = 1;
    n = log_text(a1);
    if (n) {
        box_set(&g_453398, n, 0, 0, &g_453280, g_4755c0.data, 1);
        talk_text(&g_453398);
    }
    g_4684ec = 0;
}

// FUNCTION 0x417E40
void talk_close(void)
{
    g_467dfc = 0;
    g_45327c = 0;
    if (g_468904) {
        g_468904 = 0;
        talk_redraw();
        return;
    }
}

// FUNCTION 0x417E70
void talk_hide(void)
{
    int n, m, x;

    switch (g_4747a8) {
    case 2:
        n = g_467db0;
        g_467db0 = 0;
        g_4684ec = n;
        if (n) frame_show(-1, 0, 0, 0, 1, 0);
        tint_next(g_game.at_471428);
        pal_mask_all(1);
        pal_mask_range(0, 6, 0);
        fade_next(2);
        break;
    case 1:
        m = g_467db4;
        g_467db4 = 0;
        g_4684ec = m;
        if (m) {
            frame_show(-1, 0, 0, 0, 1, 0);
            return;
        }
        break;
    case 0:
        x = g_468904;
        g_468904 = 0;
        g_4684ec = x;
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
    switch (g_4747a8) {
    case 2:
        g_467db0 = g_4684ec;
        if (g_4684ec) {
            g_467db4 = 1;
            frame_show(-1, 0, 0, 0, 1, 0);
        }
        tint_next(g_game.at_471428);
        pal_mask_all(1);
        pal_mask_range(0, 6, 0);
        pal_tint_next(150, 1, 1, 1, 1);
        fade_next(2);
        break;
    case 1:
        g_467db4 = g_4684ec;
        if (g_4684ec) {
            g_467db4 = 1;
            frame_show(-1, 0, 0, 0, 1, 0);
            return;
        }
        break;
    case 0:
        g_468904 = g_4684ec;
        if (g_4684ec) {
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
        if (g_467dfc == 0 || g_471338 != who || g_4684ec) {
            if (who < 9) {
                if (who == 8) {
                    text_draw(g_game.names[1], 0, 0, 1, 2, 24, &g_453378, 1);
                    g_467dfc = 1;
                    g_45327c = 1;
                } else {
                    text_draw(g_talk_names[who], 0, 0, 1, 2, 24, &g_453378, 1);
                    if (g_game.at_471394 != -1 && who == g_game.at_471394 / 100 % 10 && g_4684ec == 0) {
                        g_467dfc = 1;
                        g_45327c = 2;
                    } else {
                        g_467dfc = 1;
                        g_45327c = 1;
                    }
                }
            } else {
                if (who - 9 < 8) {
                    text_draw(g_talk_other_names[who - 9], 0, 0, 1, 2, 24, &g_453378, 1);
                    g_467dfc = 1;
                    g_45327c = 1;
                } else {
                    g_467dfc = 0;
                    g_45327c = 0;
                }
            }
            g_471338 = who;
            talk_redraw();
        }
    } else {
        g_467dfc = 0;
        g_45327c = 0;
        talk_redraw();
    }
}

// FUNCTION 0x418160
void talk_draw(void)
{
    int i;

    if (g_4747a8 == 0 && g_468904 && g_467de4) {
        box_dither(52, 358, 589, 466, g_dither);
        if (g_45327c == 1) {
            box_dither(51, 317, 209, 346, g_dither);
        } else {
            if (g_45327c == 2) {
                for (i = 0; i < 24; i++) {
                    box_dither(g_talk_corner_x[i] + 97, g_talk_corner_y[i] + 334, g_talk_corner_x2[i] + 97, g_talk_corner_y2[i] + 334, g_dither);
                }
            }
        }
        item_draw(&g_453268[0], 0, 8, 353, 1, 0, -1);
        item_draw(&g_453268[0], 1, 588, 353, 1, 0, -1);
        item_draw(&g_453268[0], 2, 214, 353, 1, 0, -1);
        item_draw(&g_453268[0], 3, 52, 467, 1, 0, -1);
        item_draw(&g_453268[0], g_45327c + 4, 48, 313, 1, 0, -1);
        item_draw(&g_453268[0], g_46b1a8 + 7, 13, 358, 1, 0, -1);
        item_draw(&g_453268[0], g_468280 + 11, 13, 415, 1, 0, -1);
        item_draw(&g_453268[0], g_4712e0 + 15, 593, 358, 1, 0, -1);
        layer_show(&g_453280);
        if (g_467dfc && g_45327c == 1) layer_show(&g_453378);
        talk_wait_draw();
    }
}

// FUNCTION 0x418360
void talk_wait_draw(void)
{
    if (g_453374 && g_453278) item_draw(&g_453268[1], g_talk_wait_pics[g_453278], g_45346c, g_453470, 1, 0, -1);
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
    g_467db4 = 1;
    g_467db0 = 1;
    layer_init(&g_453550);
    layer_init(&g_453648);
    line_clear();
    page_clear();
}

// FUNCTION 0x418450
void pages_free(void)
{
    layer_free(&g_453550);
    layer_free(&g_453648);
    g_467db4 = 0;
    g_467db0 = 0;
    line_free();
    page_free();
}

// FUNCTION 0x418480
void pages_draw(void)
{
    if (g_4747a8 == 1 && g_467db4 && g_467de4) layer_show(&g_453550);
    if (g_4747a8 != 2 || g_467db0 == 0 || g_467de4 == 0) return;
    layer_show(&g_453648);
    talk_wait_draw();
}

// FUNCTION 0x4184E0
void line_hide(void)
{
    if (g_467db4 == 1) {
        g_467db4 = 0;
        frame_show(-1, 0, 0, 0, 1, 0);
    }
}

// FUNCTION 0x418510
void line_clear(void)
{
    layer_alloc(680, 80, &g_453550);
    g_453550.on = 1;
    g_453550.x = 0;
    g_453550.y = 180;
    box_reset(&g_453478, 40, 0, 1, 2, 0, 0, 16, 1);
}

// FUNCTION 0x418560
void line_free(void)
{
    layer_free(&g_453550);
    line_hide();
}

// FUNCTION 0x418580
void line_item(int a1, int a2)
{
    line_say(data_item_after(&g_474340[a1], a2));
}

// FUNCTION 0x4185B0
void line_say(int a1)
{
    g_4747a8 = 1;
    box_set(&g_453478, a1, 0, 0, &g_453550, 0, 1);
    talk_text(&g_453478);
}

// FUNCTION 0x4185F0
void page_hide(void)
{
    if (g_467db0 == 1) {
        g_467db0 = 0;
        frame_show(-1, 0, 0, 0, 1, 0);
    }
}

// FUNCTION 0x418620
void page_clear(void)
{
    layer_alloc(616, 354, &g_453648);
    g_453648.on = 1;
    g_453648.x = 26;
    g_453648.y = 30;
    box_reset(&g_453570, 24, 15, 1, 2, 6, 4, 21, 11);
}

// FUNCTION 0x418680
void page_free(void)
{
    layer_free(&g_453648);
    page_hide();
}

// FUNCTION 0x4186A0
void page_item(int a1, int a2)
{
    g_game.at_471440 = a2;
    page_say(data_item_after(&g_474340[a1], a2));
}

// FUNCTION 0x4186D0
void page_say(int a1)
{
    g_4747a8 = 2;
    box_set(&g_453570, a1, 0, 0, &g_453648, 0, 1);
    talk_text(&g_453570);
}
