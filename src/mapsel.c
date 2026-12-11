/* Outing map (WhiteAlb.exe 0x41fbe0).
 *
 * A panel on the right of the screen with eight places (2 columns x 4 rows).
 * A place is lit when the heroine being met (save +0x3f8) has an event there
 * whose condition passes; 0x41f430 works that out (lifted) into eight 0x24-byte
 * entries at 0x457e78. Picking a place marks that event seen, makes it the next
 * event, and applies 0x40c760 (affection for the meeting), like the original.
 * Sprites: WASYS1.pak n2tpn000..004.gad; layout tables come from the exe. */
#include "mapsel.h"
#include "demo_input.h"
#include "game_state.h"
#include "gfx.h"
#include "scan.h"
#include "wa.h"
#include "x86_logic.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VA_HEROINE  0x471758u   /* who the outing is with */
#define VA_PLACES   0x457e78u   /* 8 x 0x24: +0 closed, +4 frame, +0xc eve, +0x10 blk, +0x14 sub, +0x18 idx */
#define PLACE(k, f) (VA_PLACES + 0x24u * (uint32_t)(k) + (uint32_t)(f))

#define T_X       0x4421a8u     /* place x */
#define T_Y       0x4421c8u     /* place y */
#define T_CLOSED  0x442128u     /* frame when closed */
#define T_PRESSED 0x442148u     /* frame while pressed */
#define T_ANIM_N  0x442168u     /* idle animation length */
#define T_ANIM    0x442188u     /* -> idle animation frames */
#define T_CURSOR  0x4421e8u     /* cursor animation frames */

static int32_t rdi(uint32_t va) { return (int32_t)wa_x86_rd(va, 4); }
static void    wri(uint32_t va, int32_t v) { wa_x86_wr(va, 4, (uint32_t)v); }
static int     open_at(int k) { return k >= 0 && k < 8 && rdi(PLACE(k, 0)) == 0; }

static uint8_t *g_spr[5];
static size_t   g_spr_sz[5];

/* 0x425b90(gad, frame, x, y, key, tone, a10): the exe's own blitter, the tone
 * being one of the 256-byte tables at 0x444820 (0 plain, 1..7 towards white). */
static void draw(int sheet, int frame, int x, int y, int key, int tone, int a10) {
    if (sheet < 0 || sheet > 4 || !g_spr[sheet] || frame < 0) return;
    size_t fsz = 0;
    const uint8_t *g = wa_gad_get_frame(g_spr[sheet], g_spr_sz[sheet], (uint32_t)frame, &fsz);
    if (!g || fsz < 4) return;
    int w = g[0] | (g[1] << 8), h = g[2] | (g[3] << 8);
    if ((size_t)w * (size_t)h + 4u > fsz) return;
    uint32_t tab = (tone >= 0 && tone < 0x68) ? 0x444820u + 256u * (uint32_t)tone : 0;
    wa_x86_map_blob(g, fsz);
    wa_x86_call(0x433ef0u, 13, (int32_t)(WA_X86_BLOB_VA + 4u), w, h, 0, 0, x, y, key,
                (int32_t)tab, a10, -1, 0, 0);
    wa_x86_map_blob(NULL, 0);
}

/* The open / close state of 0x41f5e0 / 0x41f720: the frame of the panel
 * ([0x457fa4]), the fade of the name ([0x457fb8]), per place the fade of the
 * icon (+0x1c) and the frame of its plate (+0x20), the cursor ([0x457fbc]).
 * `full` stands for the panel and plates the exe leaves drawn once it is open. */
static struct { int panel, name, cursor, full, icon[8], plate[8]; } A;

/* 0x41f2a0 */
static void draw_map(const uint8_t *bg, int hover, int pressed, int cur) {
    memcpy(g_wa_fb, bg, sizeof(g_wa_fb));
    /* the blitter draws on the exe's screen surface, clipped to the screen */
    wa_x86_map_surface(0, g_wa_fb, WA_SCREEN_W, WA_SCREEN_H);
    wa_x86_wr(0x46b1b0u, 4, WA_X86_SURF_VA);
    wa_x86_wr(0x472ad8u, 4, WA_SCREEN_W);
    wa_x86_wr(0x472ae4u, 4, WA_SCREEN_H);
    wa_x86_wr(0x468224u, 4, 0); wa_x86_wr(0x468220u, 4, 0);
    wa_x86_wr(0x467dc0u, 4, WA_SCREEN_W - 1); wa_x86_wr(0x467db8u, 4, WA_SCREEN_H - 1);
    if (A.full || A.panel >= 7) draw(4, 6, 0x1ee, 0x14, 1, 0, -1);
    else if (A.panel >= 0) draw(4, A.panel, 0x1ee, 0x14, 1, 0, -1);
    if (A.name <= 0) draw(0, hover + 1, 0x1ee, 0x14, 1, 0, -1);
    else if (A.name < 8) draw(0, hover + 1, 0x1ee, 0x14, 1, A.name, 0);
    for (int k = 0; k < 8; k++) {
        int x = rdi(T_X + 4u * (uint32_t)k), y = rdi(T_Y + 4u * (uint32_t)k);
        int pl = A.full ? 5 : A.plate[k];
        if (pl >= 5) draw(3, 4, x, y, 1, 0, -1);
        else if (pl >= 0) draw(3, pl, x, y, 1, 0, -1);
        int f;
        if (!open_at(k)) f = rdi(T_CLOSED + 4u * (uint32_t)k);
        else if (k == pressed) f = rdi(T_PRESSED + 4u * (uint32_t)k);
        else f = rdi(PLACE(k, 0x04));
        if (A.icon[k] <= 0) draw(1, f, x, y, 0, 0, -1);
        else if (A.icon[k] < 8) draw(1, f, x, y, 0, A.icon[k], 0);
    }
    if (A.cursor && hover >= 0)
        draw(2, rdi(T_CURSOR + 4u * (uint32_t)(cur & 7)), rdi(T_X + 4u * (uint32_t)hover),
             rdi(T_Y + 4u * (uint32_t)hover), 1, 0, -1);
    wa_x86_map_surface(0, NULL, 0, 0);
}

/* 0x41f540, every 100 ms: the place under the cursor steps through its
 * animation, the others rest on their first frame; the cursor turns. */
static void anim_tick(int hover, int *cur) {
    for (int k = 0; k < 8; k++) {
        uint32_t tbl = (uint32_t)rdi(T_ANIM + 4u * (uint32_t)k);
        int i = 0;
        if (k == hover) {
            i = rdi(PLACE(k, 0x08)) + 1;
            if (i == rdi(T_ANIM_N + 4u * (uint32_t)k)) i = 0;
        }
        wri(PLACE(k, 0x08), i);
        wri(PLACE(k, 0x04), rdi(tbl + 4u * (uint32_t)i));
    }
    if (++*cur == 8) *cur = 0;
}

/* 0x41f5e0 (open, until place 7's icon is clear) and 0x41f720 (close, 30
 * steps): one step every 30 ms. */
static void open_close(const uint8_t *bg, int open, int hover, int pressed) {
    memset(&A, 0, sizeof(A));
    if (open) {
        A.name = 15; A.panel = -1;
        for (int k = 0; k < 8; k++) { A.icon[k] = 0x11 + 2 * k; A.plate[k] = -5 - 2 * k; }
    } else {
        A.name = -15; A.panel = 30;
        for (int k = 0; k < 8; k++) { A.icon[7 - k] = -2 * k; A.plate[7 - k] = 13 + 2 * k; }
    }
    uint32_t t = wa_ticks_ms();
    for (;;) {
        if (wa_ticks_ms() - t >= 30) {
            t = wa_ticks_ms();
            A.name += open ? -1 : 1;
            A.panel += open ? 1 : -1;
            for (int k = 0; k < 8; k++) { A.icon[k] += open ? -1 : 1; A.plate[k] += open ? 1 : -1; }
            if (open ? A.icon[7] == 0 : A.panel == 0) break;
        }
        draw_map(bg, hover, pressed, 0);
        wa_present();
        WaInput in;
        wa_poll_input(&in);
        if (in.quit) break;
        wa_sleep_ms(8);
    }
    memset(&A, 0, sizeof(A));
    if (open) { A.full = 1; A.cursor = 1; A.name = A.panel = -1; for (int k = 0; k < 8; k++) A.icon[k] = A.plate[k] = -1; }
    else { A.panel = A.name = 8; for (int k = 0; k < 8; k++) { A.icon[k] = 8; A.plate[k] = -1; } }
}

static int hit(int mx, int my) {
    for (int k = 0; k < 8; k++) {
        int x = rdi(T_X + 4u * (uint32_t)k), y = rdi(T_Y + 4u * (uint32_t)k);
        if (mx >= x && mx <= x + 0x40 && my >= y && my <= y + 0x38) return k;
    }
    return -1;
}

/* 0x41f970: keys move by row (+-2, wrapping) or across the two columns */
static int nav(int cur, int dir) {
    if (cur < 0) return 0;
    switch (dir) {
    case 0: cur -= 2; if (cur < 0) cur = (cur & 1) + 6; break;   /* up */
    case 2: cur += 2; if (cur > 7) cur &= 1; break;              /* down */
    default: cur ^= 1; break;                                     /* left / right */
    }
    return cur;
}

/* demo_va: 0 for the player, else an input script (0x41fcb0 with 0x406c60) */
static int pick_interactive(uint32_t demo_va) {
    char name[32];
    for (int k = 0; k < 5; k++) {
        snprintf(name, sizeof(name), "n2tpn%03d.gad", k);
        g_spr[k] = wa_pak_load("WASYS1.pak", name, &g_spr_sz[k]);
    }
    uint8_t *bg = (uint8_t *)malloc(sizeof(g_wa_fb));
    if (!bg) return -1;
    memcpy(bg, g_wa_fb, sizeof(g_wa_fb));

    int hover = -1, pressed = -1, choice = -1, lmx = -1, lmy = -1, cur = 0;
    WaDemoIn demo;
    open_close(bg, 1, hover, -1);
    if (demo_va) wa_demo_in_begin(&demo, demo_va);
    uint32_t t0 = wa_ticks_ms();
    while (choice < 0) {
        if (wa_ticks_ms() - t0 >= 100) { t0 = wa_ticks_ms(); anim_tick(hover, &cur); }
        draw_map(bg, hover, demo_va && demo.held ? hover : pressed, cur);
        wa_present();
        WaInput in;
        wa_poll_input(&in);
        if (in.quit) break;
        if (demo_va) {
            /* 0x41fd38: keys move the cursor; a press held until "decide" picks */
            int was_held = demo.held, code = wa_demo_in_step(&demo);
            int d = code == WA_DEMO_UP ? 0 : code == WA_DEMO_DOWN ? 2 :
                    code == WA_DEMO_LEFT || code == WA_DEMO_RIGHT ? 1 : -1;
            if (d >= 0) { hover = nav(hover, d); wa_se_play_id(3); }
            if (code == WA_DEMO_OK && was_held && open_at(hover)) choice = hover;
            if (code == WA_DEMO_END) break;
            wa_sleep_ms(16);
            continue;
        }
        if (in.mouse_x != lmx || in.mouse_y != lmy || in.mouse_left_click) {
            lmx = in.mouse_x; lmy = in.mouse_y;
            int h = hit(in.mouse_x, in.mouse_y);
            if (h != hover && h >= 0) wa_se_play_id(3);
            hover = h;
            if (in.mouse_left_click && open_at(h)) choice = h;
        }
        int d = in.key_up ? 0 : in.key_down ? 2 : in.key_left ? 1 : in.key_right ? 3 : -1;
        if (d >= 0) { hover = nav(hover, d); wa_se_play_id(3); }
        if (in.key_ok && open_at(hover)) choice = hover;
        wa_sleep_ms(16);
    }
    if (choice >= 0) {
        wa_se_play_id(0);
        pressed = choice;
    }
    open_close(bg, 0, hover, pressed);
    memcpy(g_wa_fb, bg, sizeof(g_wa_fb));
    free(bg);
    for (int k = 0; k < 5; k++) { free(g_spr[k]); g_spr[k] = NULL; }
    return choice;
}

int wa_map_select(void) {
    wa_state_sync_to_raw();
    wri(0x457e70u, -1);
    wri(0x457e74u, -1);
    wri(0x457fa8u, -1);
    wa_x86_call(0x41f430u, 0);

    int c = -1;
    if (g_wa_scan) {
        int cand[8], n = 0;
        for (int k = 0; k < 8; k++) if (open_at(k)) cand[n++] = k;
        wa_scan_note("ui", "map");
        if (getenv("WA_TRACE")) {
            fprintf(stderr, "[map] day %d heroine %d kind %d open", rdi(0x47198cu), rdi(VA_HEROINE), rdi(0x47175cu));
            for (int k = 0; k < 8; k++)
                if (open_at(k)) fprintf(stderr, " %d:eve%d/blk%d", k, rdi(PLACE(k, 0xc)), rdi(PLACE(k, 0x10)));
            fprintf(stderr, "\n");
        }
        unsigned mask = 0;
        for (int k = 0; k < n; k++) mask |= 1u << cand[k];
        c = wa_scan_route_topic(rdi(VA_HEROINE), mask);
        if (c < 0 && n) c = cand[wa_scan_pick_choice(n)];
    } else {
        c = pick_interactive(0);
    }
    if (c < 0) return -1;

    /* 0x41fc32: mark the event seen, make it next, apply the meeting */
    int h = rdi(VA_HEROINE);
    int sub = rdi(PLACE(c, 0x14)), idx = rdi(PLACE(c, 0x18));
    int cell = ((sub + c * 3) + h * 56) * 5 + idx;
    wa_x86_wr(0x472238u + (uint32_t)cell, 1, 1);
    int eve = rdi(PLACE(c, 0x0c)), blk = rdi(PLACE(c, 0x10));
    wri(0x471760u, c);
    wri(0x471768u, blk);
    wri(0x471434u, blk);
    wri(0x471764u, eve);
    wri(0x47142cu, eve);
    wa_state_sync_from_raw();          /* before the call: it syncs the struct back over raw */
    wa_x86_call(0x40c760u, 2, h, c);
    return c;
}

/* 0x41fe80 (EVE 0x3e9 n): the map with every place open, worked by the input
 * script n (0x442208 for 0 and >5, else 0x442228 / 258 / 298 / 2d8 / 300);
 * the place is left in [0x471760] and nothing else changes. */
int wa_map_demo(int n) {
    static const uint32_t k_script[6] = { 0x442208u, 0x442228u, 0x442258u, 0x442298u, 0x4422d8u, 0x442300u };
    uint32_t va = n >= 0 && n <= 5 ? k_script[n] : k_script[0];
    wri(0x457e74u, -1);
    wri(0x457fa8u, -1);
    wri(0x457e70u, -1);
    wri(0x457e60u, 0);
    for (int k = 0; k < 8; k++) {
        uint32_t tbl = (uint32_t)rdi(T_ANIM + 4u * (uint32_t)k);
        wri(PLACE(k, 0x04), rdi(tbl));
        wri(PLACE(k, 0x08), 0);
        wri(PLACE(k, 0x00), 0);
        wri(PLACE(k, 0x1c), -1);
        wri(PLACE(k, 0x20), -1);
    }
    int c = -1;
    if (g_wa_scan) wa_scan_note("ui", "map demo");
    else c = pick_interactive(va);
    wri(0x471760u, c);
    return c;
}

int wa_map_dump(const char *path) {
    wa_state_sync_to_raw();
    if (rdi(VA_HEROINE) < 0) wri(VA_HEROINE, 0);
    if (rdi(0x47175cu) < 0) wri(0x47175cu, 3);
    wa_x86_call(0x41f430u, 0);
    char name[32];
    for (int k = 0; k < 5; k++) {
        snprintf(name, sizeof(name), "n2tpn%03d.gad", k);
        g_spr[k] = wa_pak_load("WASYS1.pak", name, &g_spr_sz[k]);
    }
    uint8_t *bg = (uint8_t *)calloc(1, sizeof(g_wa_fb));
    if (!bg) return -1;
    wa_gfx_load_c16("WASYS1.pak", "n2pal000.c16", 0);
    wa_gfx_load_c16("WASYS1.pak", "n2mw000.c16", 1);
    int open_n = 0;
    for (int k = 0; k < 8; k++) open_n += open_at(k);
    fprintf(stderr, "[map] heroine %d kind %d open %d\n", rdi(VA_HEROINE), rdi(0x47175cu), open_n);
    memset(&A, 0, sizeof(A));
    A.full = A.cursor = 1;
    draw_map(bg, 2, -1, 0);
    free(bg);
    for (int k = 0; k < 5; k++) { free(g_spr[k]); g_spr[k] = NULL; }
    return wa_save_screenshot_bmp(path);
}
