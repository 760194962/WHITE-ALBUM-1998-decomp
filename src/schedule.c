/* Weekly schedule screen (WhiteAlb.exe 0x421a80).
 *
 * Shown at the end of a day whose next day has no plan yet. The week (up to 7
 * days, Monday-aligned on the game calendar) is laid out as three columns:
 * date pictures, day slots, and activity cards. The player drops a card on
 * each open slot; on "decide" every slot's card is turned into that day's
 * type (save +0x63c), which is what the day loop's event selectors test.
 *
 * The data model is the exe's own: 0x420260 builds the 77 screen items
 * (0x30 bytes each at 0x4584c0), 0x421820 switches the card page, 0x420820
 * says whether a slot can take a card and 0x420110 maps a card to a day type;
 * they run lifted (src/x86_logic.c). Only drawing and input are the port's. */
#include "schedule.h"
#include "demo_input.h"
#include "game_state.h"
#include "gfx.h"
#include "panel.h"
#include "script.h"
#include "scan.h"
#include "wa.h"
#include "x86_logic.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VA_DAY      0x47198cu
#define VA_TYPES    0x47199cu   /* day type per day */
#define VA_WEEK0    0x471b80u   /* first day of the week shown */
#define VA_PASSED   0x458054u   /* slots of the week already gone */
#define VA_NDAYS    0x458340u   /* slots in the week (<= 7) */
#define VA_CURSOR   0x4581a0u   /* slot receiving the next card */
#define VA_PAGE     0x458344u   /* card page: 0 activities, 1 more, 2 appointments */

#define N_ITEMS     0x4d
#define ITEM(i, f)  (0x4584c0u + (uint32_t)(i) * 0x30u + (uint32_t)(f))
enum { F_SHEET = 0x00, F_FRAME = 0x04, F_VIS = 0x08, F_HELP = 0x0c, F_WDAY = 0x14, F_KIND = 0x18,
       F_LAYER = 0x1c, F_X = 0x24, F_Y = 0x28, F_ACT = 0x2c };

/* item ids */
enum { IT_SLOT0 = 0x0c, IT_BTN_MORE = 0x13, IT_BTN_APPT = 0x14, IT_BTN_NEXT = 0x15,
       IT_BTN_BACK = 0x16, IT_BTN_DECIDE = 0x17, IT_CARD0 = 0x18, IT_CARD_END = 0x25 };

static int32_t rdi(uint32_t va) { return (int32_t)wa_x86_rd(va, 4); }
static void    wri(uint32_t va, int32_t v) { wa_x86_wr(va, 4, (uint32_t)v); }
static int32_t item(int i, int f) { return rdi(ITEM(i, f)); }

static int n_days(void) { return rdi(VA_NDAYS); }

static int slot_open(int s) {
    return wa_x86_call(0x420820u, 1, s) != 0 && item(s, F_VIS) != 0;
}

/* next open slot after `s` (wrapping), or -1 */
static int next_open(int s) {
    int n = n_days();
    for (int k = 0; k < n; k++) {
        s++;
        if (s >= IT_SLOT0 + n) s = IT_SLOT0;
        if (slot_open(s)) return s;
    }
    return -1;
}

/* An appointment card can be used once in the week. */
static int appt_used(int c) {
    if (c < IT_CARD_END) return 0;
    for (int i = 0; i < n_days(); i++)
        if (i + IT_SLOT0 != rdi(VA_CURSOR) && item(IT_SLOT0 + i, F_ACT) == c) return 1;
    return 0;
}

/* A card may go on the cursor slot (weekday rule of 0x4212b0). */
static int card_fits(int c) {
    if (appt_used(c)) return 0;
    int pos = rdi(VA_CURSOR) - IT_SLOT0;
    int w = item(c, F_WDAY);
    return w == pos || w == -1 || (w == -2 && pos != 6);
}

/* activity cards 0x18..0x24, appointment cards 0x25.. (act 0x25+n -> day type 9+n) */
static int is_card(int i) { return i >= IT_CARD0 && i < N_ITEMS; }

#define VA_APPT_N   0x45829cu   /* appointments offered this week */
#define VA_APPT_OFF 0x458348u   /* first appointment on the page (5 per page when more than 6) */

static void set_page(int page) {
    wa_x86_call(0x421820u, 1, page);
}

static void put_card(int c) {
    int s = rdi(VA_CURSOR);
    wri(ITEM(s, F_ACT), c);
    int nx = next_open(s);
    wri(VA_CURSOR, nx < 0 ? s : nx);
    set_page(0);
}

static void commit(void) {
    int n = n_days(), w0 = rdi(VA_WEEK0);
    for (int i = 0; i < n; i++) {
        int t = wa_x86_call(0x420110u, 1, item(IT_SLOT0 + i, F_ACT));
        wri(VA_TYPES + 4u * (uint32_t)(w0 + i + 1), t);
        if (getenv("WA_TRACE") && item(IT_SLOT0 + i, F_ACT) >= IT_CARD_END)
            fprintf(stderr, "[commit] day %d act %x type %d\n", w0 + i + 1, item(IT_SLOT0 + i, F_ACT), t);
    }
    wa_state_sync_from_raw();
}

/* ---- drawing ---------------------------------------------------------------- */

static uint8_t *g_sheet[8];
static size_t   g_sheet_sz[8];
static uint8_t *g_day[7];
static size_t   g_day_sz[7];

static void gfx_load(void) {
    char name[32];
    for (int k = 0; k < 8; k++) {
        snprintf(name, sizeof(name), "n2spn%03d.gad", k);
        g_sheet[k] = wa_pak_load("WASYS1.pak", name, &g_sheet_sz[k]);
    }
    int w0 = rdi(VA_WEEK0);
    for (int i = 0; i < n_days(); i++) {
        snprintf(name, sizeof(name), "n2swp%03d.grp", w0 + i + 1);
        g_day[i] = wa_pak_load("WASWP.pak", name, &g_day_sz[i]);
    }
}

static void gfx_free(void) {
    for (int k = 0; k < 8; k++) { free(g_sheet[k]); g_sheet[k] = NULL; }
    for (int i = 0; i < 7; i++) { free(g_day[i]); g_day[i] = NULL; }
}

/* frame size of sheet/frame, 0 if missing */
static int frame_wh(int sheet, int frame, int *w, int *h) {
    if (sheet < 0 || sheet > 7 || !g_sheet[sheet]) return 0;
    size_t fsz = 0;
    const uint8_t *g = wa_gad_get_frame(g_sheet[sheet], g_sheet_sz[sheet], (uint32_t)frame, &fsz);
    if (!g || fsz < 4) return 0;
    *w = g[0] | (g[1] << 8);
    *h = g[2] | (g[3] << 8);
    return 1;
}

static void draw_frame(int sheet, int frame, int x, int y, int dim) {
    if (sheet < 0 || sheet > 7 || !g_sheet[sheet]) return;
    size_t fsz = 0;
    const uint8_t *g = wa_gad_get_frame(g_sheet[sheet], g_sheet_sz[sheet], (uint32_t)frame, &fsz);
    if (!g || fsz < 4) return;
    int w = g[0] | (g[1] << 8), h = g[2] | (g[3] << 8);
    if ((size_t)w * (size_t)h + 4u > fsz) return;
    for (int j = 0; j < h; j++) {
        int dy = y + j;
        if (dy < 0 || dy >= WA_SCREEN_H) continue;
        for (int i = 0; i < w; i++) {
            int dx = x + i;
            if (dx < 0 || dx >= WA_SCREEN_W) continue;
            uint8_t c = g[4 + j * w + i];
            if (!c || (dim && ((dx ^ dy) & 1))) continue;
            g_wa_fb[dy * WA_SCREEN_W + dx] = c;
        }
    }
}

/* where an item draws, and its size */
static int item_rect(int i, int *x, int *y, int *w, int *h) {
    *x = item(i, F_X);
    *y = item(i, F_Y);
    if (item(i, F_KIND) == 1) {
        int k = item(i, F_FRAME);
        if (k < 0 || k > 6 || !g_day[k] || g_day_sz[k] < 4) return 0;
        *w = g_day[k][0] | (g_day[k][1] << 8);
        *h = g_day[k][2] | (g_day[k][3] << 8);
        return 1;
    }
    return frame_wh(item(i, F_SHEET), item(i, F_FRAME), w, h);
}

static void draw_screen(const uint8_t *bg, int hover, int anim) {
    memcpy(g_wa_fb, bg, sizeof(g_wa_fb));
    for (int layer = 2; layer >= 0; layer--) {
        for (int i = 0; i < N_ITEMS; i++) {
            if (item(i, F_LAYER) != layer || !item(i, F_VIS)) continue;
            int x = item(i, F_X), y = item(i, F_Y);
            switch (item(i, F_KIND)) {
            case 0:
                draw_frame(item(i, F_SHEET), item(i, F_FRAME), x, y,
                           is_card(i) && !card_fits(i));
                break;
            case 1: {
                int k = item(i, F_FRAME);
                if (k >= 0 && k < 7 && g_day[k]) wa_gfx_blit_grp(g_day[k], g_day_sz[k], x, y, 0);
                break;
            }
            case 2: {
                int a = item(i, F_ACT);
                if (a >= 0 && a < N_ITEMS) {
                    draw_frame(item(i, F_SHEET), item(i, F_FRAME), x, y, 0);
                    draw_frame(item(a, F_SHEET), item(a, F_FRAME), x, y, 0);
                } else {
                    draw_frame(item(i, F_SHEET), item(i, F_FRAME), x, y, 0);
                }
                break;
            }
            }
        }
    }
    /* highlights (0x420a8e): the cursor slot pulses through the frames listed at
     * 0x442370 (a full outline), the hovered item through 0x442390 (corners) */
    int cur = rdi(VA_CURSOR);
    if (cur >= 0 && cur < N_ITEMS)
        draw_frame(1, rdi(0x442370u + 4u * (uint32_t)(anim & 7)), item(cur, F_X) - 5, item(cur, F_Y) - 5, 0);
    if (hover >= 0)
        draw_frame(1, rdi(0x442390u + 4u * (uint32_t)(anim & 7)), item(hover, F_X) - 5, item(hover, F_Y) - 5, 0);
}

static int clickable(int i) {
    if (!item(i, F_VIS)) return 0;
    if (i >= IT_SLOT0 && i < IT_SLOT0 + n_days()) return slot_open(i);
    if (is_card(i)) return card_fits(i);
    return i == IT_BTN_MORE || i == IT_BTN_BACK || i == IT_BTN_DECIDE;
}

static int hit(int mx, int my) {
    for (int i = N_ITEMS - 1; i >= 0; i--) {
        int x, y, w, h;
        if (!item(i, F_VIS) || !item_rect(i, &x, &y, &w, &h)) continue;
        if (i >= IT_SLOT0 + n_days() && i < IT_SLOT0 + 7) continue;   /* no slot past the week */
        if (mx >= x && mx < x + w && my >= y && my < y + h) return i;
    }
    return -1;
}

/* keyboard focus order: right column top-down, then slots */
/* Arrow keys (0x4215a6): 0x421180(dir, 1) walks the exe's 2 x 7 grid at 0x457fd0
 * (slots | cards and buttons) from the item under the cursor [0x458050]:
 * 0 up, 1 down (wrapping in the column), 2 left, 3 right (to the other column). */
static int focus_move(int from, int dir) {
    wri(0x458050u, from);
    return wa_x86_call(0x421180u, 2, dir, 1);
}

/* The help line under the cursor, as 0x421650 picks it from n2mes001 (MES slot 1). */
static int help_block(int hover) {
    int page = rdi(VA_PAGE), cur = rdi(VA_CURSOR);
    int none = page == 0 ? 1 : page == 1 ? 6 : 4;   /* 行動 / アルバイト / 約束を選択 */
    if (hover < 0) return cur == -1 ? 0 : none;
    if (hover >= IT_SLOT0 && hover < IT_SLOT0 + n_days()) {
        if (cur == -1) return 0;
        int a = item(hover, F_ACT);
        return a == -1 ? none : item(a, F_HELP);
    }
    return item(hover, F_HELP);
}

/* returns 1 when decided */
static int activate(int i) {
    if (i >= IT_SLOT0 && i < IT_SLOT0 + n_days()) {
        wri(VA_CURSOR, i);
        set_page(0);
    } else if (is_card(i)) {
        put_card(i);
    } else if (i == IT_BTN_MORE) {
        set_page(1);
    } else if (i == IT_BTN_APPT) {
        wri(VA_APPT_OFF, 0);
        set_page(2);
    } else if (i == IT_BTN_NEXT) {
        if (rdi(VA_PAGE) == 2) {
            int off = rdi(VA_APPT_OFF) + 5;
            wri(VA_APPT_OFF, off < rdi(VA_APPT_N) ? off : 0);
            set_page(2);
        }
    } else if (i == IT_BTN_BACK) {
        set_page(0);
    } else if (i == IT_BTN_DECIDE) {
        return 1;
    }
    return 0;
}

/* scan: fill every open slot with a fitting card, varied over the week */
static void auto_fill(void) {
    int n = n_days(), start = rdi(VA_CURSOR);
    for (int k = 0; k < n; k++) {
        int s = rdi(VA_CURSOR);
        int cand[16], nc = 0;
        for (int page = 0; page < 2; page++) {
            set_page(page);
            for (int c = IT_CARD0; c < IT_CARD_END; c++)
                if (item(c, F_VIS) && card_fits(c) && nc < 16) cand[nc++] = c;
        }
        /* appointments: every page of them */
        int napp = rdi(VA_APPT_N);
        for (int off = 0; off < napp; off += 5) {
            wri(VA_APPT_OFF, off);
            set_page(2);
            for (int c = IT_CARD_END; c < N_ITEMS; c++)
                if (item(c, F_VIS) && card_fits(c) && nc < 16) cand[nc++] = c;
        }
        set_page(0);
        /* a player keeps the dates they made: take an appointment when one fits */
        int appt = -1;
        for (int j = 0; j < nc; j++) if (cand[j] >= IT_CARD_END) { appt = cand[j]; break; }
        /* route file: the walkthrough's activity for this day */
        int pos = s - IT_SLOT0, want = wa_scan_route_day_type(rdi(VA_WEEK0) + pos + 1, pos), routed = -1;
        if (want >= 0)
            for (int j = 0; j < nc; j++)
                if (cand[j] < IT_CARD_END && (int)wa_x86_call(0x420110u, 1, cand[j]) == want) { routed = cand[j]; break; }
        if (appt >= 0) {
            put_card(appt);
        } else if (routed >= 0) {
            put_card(routed);
        } else if (nc) {
            int pick = wa_scan_pick_choice(nc);
            if (g_wa_scan_policy >= 0) pick = (s - IT_SLOT0 + rdi(VA_WEEK0) / 7 + g_wa_scan_policy) % nc;
            put_card(cand[pick]);
        }
        if (rdi(VA_CURSOR) == start) break;
    }
}

/* The screen until "decide": the player's input, or with demo_va an input
 * script (0x421f00 reads it through 0x406c60). */
static void run_screen(uint32_t demo_va) {
    wa_panel_set(1, 0);   /* 0x421b3f: the date and gauge slide in over the room */
    gfx_load();
    WaPalEntry pal_save[256];
    memcpy(pal_save, g_wa_pal, sizeof(pal_save));
    uint8_t *bg = (uint8_t *)malloc(sizeof(g_wa_fb));
    if (!bg) { gfx_free(); return; }
    memcpy(bg, g_wa_fb, sizeof(g_wa_fb));
    wa_gfx_load_c16("WASYS1.pak", "n2pal000.c16", 0);
    wa_gfx_load_c16("WASYS1.pak", "n2spn000.c16", 1);
    wa_script_set_room_dim(1);   /* 0x421ae0: 0x435c40(150) on the room colours */

    int hover = -1, anim = 0, lmx = -1, lmy = -1, decided = 0, help = -1;
    WaDemoIn demo;
    if (demo_va) wa_demo_in_begin(&demo, demo_va);
    uint32_t t0 = wa_ticks_ms();
    while (!decided) {
        anim = (int)((wa_ticks_ms() - t0) / 100u);   /* 0x420dc0: one step per 100 ms */
        if (hover >= 0 && !item(hover, F_VIS)) hover = -1;   /* its page went away */
        int hb = help_block(hover);
        if (hb != help) { help = hb; wa_script_show_text(1, help); }
        draw_screen(bg, hover, anim);
        wa_present();
        WaInput in;
        wa_poll_input(&in);
        if (in.quit) break;
        if (demo_va) {
            int code = wa_demo_in_step(&demo);
            if (code >= WA_DEMO_UP && code <= WA_DEMO_RIGHT) {
                hover = focus_move(hover, code - WA_DEMO_UP);   /* up, down, left, right */
                wa_se_play_id(3);
            } else if (code == WA_DEMO_OK && hover >= 0 && clickable(hover)) {
                wa_se_play_id(0);
                decided = activate(hover);
            } else if (code == WA_DEMO_CANCEL) {
                set_page(0);
            } else if (code == WA_DEMO_END) {
                decided = 1;
            }
            wa_sleep_ms(16);
            continue;
        }
        if (in.mouse_x != lmx || in.mouse_y != lmy || in.mouse_left_click) {
            lmx = in.mouse_x; lmy = in.mouse_y;
            int h = hit(in.mouse_x, in.mouse_y);
            if (h != hover && h >= 0) wa_se_play_id(3);
            hover = h;
            if (in.mouse_left_click && h >= 0 && clickable(h)) {
                wa_se_play_id(0);
                decided = activate(h);
            }
        }
        int dir = in.key_up ? 0 : in.key_down ? 1 : in.key_left ? 2 : in.key_right ? 3 : -1;
        if (dir >= 0) { hover = focus_move(hover, dir); wa_se_play_id(3); }
        if (in.key_ok && hover >= 0 && clickable(hover)) {
            wa_se_play_id(0);
            decided = activate(hover);
        }
        if (in.key_cancel) set_page(0);
        wa_sleep_ms(16);
    }
    if (decided) commit();
    wa_script_clear_screen_text();
    wa_script_set_room_dim(0);

    memcpy(g_wa_fb, bg, sizeof(g_wa_fb));
    free(bg);
    memcpy(g_wa_pal, pal_save, sizeof(pal_save));
    wa_gfx_pal_commit();
    gfx_free();
}

void wa_schedule_week(void) {
    int day = rdi(VA_DAY);
    if (day == 0) return;
    wa_state_sync_to_raw();
    int passed = (day - 1) % 7, w0 = day - passed, n = 0x77 - w0;
    if (n > 7) n = 7;
    wri(VA_PASSED, passed);
    wri(VA_WEEK0, w0);
    wri(VA_NDAYS, n);
    wa_x86_call(0x420260u, 0);
    wri(0x458050u, -1);
    wri(0x45804cu, 0);
    wri(0x457fccu, 0);
    wri(0x457fc8u, 0);

    int cur = -1;
    for (int s = IT_SLOT0; s < IT_SLOT0 + n; s++) if (slot_open(s)) { cur = s; break; }
    if (cur < 0) return;   /* the whole week is already fixed */
    wri(VA_CURSOR, cur);
    set_page(0);

    if (g_wa_scan) {
        wa_scan_note("ui", "schedule");
        if (getenv("WA_CARDS")) {
            for (int page = 0; page < 2; page++) {
                set_page(page);
                for (int c = IT_CARD0; c < IT_CARD_END; c++)
                    if (item(c, F_VIS))
                        fprintf(stderr, "[card] page %d item %x frame %d wday %d type %d\n", page, c,
                                item(c, F_FRAME), item(c, F_WDAY), (int)wa_x86_call(0x420110u, 1, c));
            }
            set_page(0);
        }
        {
            char k[32];
            snprintf(k, sizeof(k), "appointments %d", rdi(VA_APPT_N));
            wa_scan_note("ui", k);
        }
        auto_fill();
        commit();
        return;
    }

    run_screen(0);
}

/* 0x422390 (EVE 0x3ea): a demo of the screen. Day 8, a fresh week of seven
 * days, worked by the input script at 0x442450 (any non-zero argument is
 * itself the script's address); "end" decides, and the week is written. */
void wa_schedule_demo(int script) {
    wa_state_sync_to_raw();
    wri(VA_DAY, 8);
    wri(VA_PASSED, 0);
    wri(VA_WEEK0, 8);
    wri(VA_NDAYS, 7);
    wa_state_sync_from_raw();   /* the day moves to 8 for the game too (calls sync it back) */
    wa_x86_call(0x420260u, 0);
    wri(0x458050u, -1);
    wri(0x45804cu, 0);
    wri(0x457fccu, 0);
    wri(0x457fc8u, 0);
    int cur = IT_SLOT0;
    for (int s = IT_SLOT0; s < IT_SLOT0 + 7; s++) if (slot_open(s)) { cur = s; break; }
    wri(VA_CURSOR, cur);
    set_page(0);
    if (g_wa_scan) { wa_scan_note("ui", "schedule demo"); return; }
    run_screen(script ? (uint32_t)script : 0x442450u);
}

int wa_schedule_dump(const char *path) {
    wa_state_sync_to_raw();
    if (rdi(VA_DAY) == 0) { wri(VA_DAY, 3); wa_state_sync_from_raw(); }
    int day = rdi(VA_DAY);
    int passed = (day - 1) % 7, w0 = day - passed, n = 0x77 - w0;
    if (n > 7) n = 7;
    wri(VA_PASSED, passed);
    wri(VA_WEEK0, w0);
    wri(VA_NDAYS, n);
    wa_x86_call(0x420260u, 0);
    int cur = -1;
    for (int s = IT_SLOT0; s < IT_SLOT0 + n; s++) if (slot_open(s)) { cur = s; break; }
    wri(VA_CURSOR, cur < 0 ? IT_SLOT0 : cur);
    set_page(0);
    if (cur >= 0) put_card(IT_CARD0);
    gfx_load();
    uint8_t *bg = (uint8_t *)calloc(1, sizeof(g_wa_fb));
    if (!bg) return -1;
    wa_gfx_load_c16("WASYS1.pak", "n2pal000.c16", 0);
    wa_gfx_load_c16("WASYS1.pak", "n2spn000.c16", 1);
    draw_screen(bg, IT_CARD0 + 1, 0);
    free(bg);
    gfx_free();
    return wa_save_screenshot_bmp(path);
}
