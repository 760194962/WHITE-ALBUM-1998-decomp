#include "script.h"
#include "scan.h"
#include "sysui.h"
#include "effects.h"
#include "eve.h"
#include "font.h"
#include "game_state.h"
#include "gfx.h"
#include "wa.h"
#include "x86_logic.h"
#include "panel.h"
#include "exe_data.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WA_MAX_CHARS       3
#define WA_MAX_LINES       14
#define WA_BOTTOM_LINES    3
#define WA_WRAP_HELP       50 /* schedule help window: text 24..623 */
#define WA_NOVEL_LINES     14
#define WA_WRAP_NOVEL      42 /* novel mode: 21 full-width chars per line */
#define WA_WRAP_WINDOW     42 /* message window: 21 full-width chars per line (measured) */
#define WA_LINE_BYTES      256

typedef struct {
    uint8_t *grp;
    size_t   grp_sz;
    int      id;
    int      pos;   /* 0=center, 1=left, 2=right */
    int      lvl;   /* +0x24: tone table while fading (0x444820 + 256 * lvl), -1 none */
} WaCharSlot;

static uint8_t   *g_bg_grp = NULL;
static int        g_bg_id = -1;      /* WABG id on screen [0x471380]; -2 for an event picture */
static int        g_bg_ox = 0, g_bg_oy = 0;   /* background scroll [0x47133c], [0x471334] */
static int        g_bg_keep_off = 0;          /* next load keeps the scroll (no out-transition) */
static size_t     g_bg_sz  = 0;
static WaCharSlot g_chars[WA_MAX_CHARS];

static uint8_t   *g_mw_gad = NULL;
static size_t     g_mw_sz  = 0;
static WaPalEntry g_mw_pal[256];
static int        g_mw_pal_ready = 0;

static int        g_msg_visible = 0;
static int        g_window_mode = 0; /* 0=bottom box, 1=mini, 2=full-screen novel */
static int        g_ui_hidden   = 0; /* B button / right-click pure background toggle */
static int        g_waiting_click = 0;
static char       g_speaker_sjis[64];
static int        g_mw_tail = 0;      /* [0x45327c] == 2: the speaker is the one on screen */
static int        g_shown_char = -1;  /* [0x471394]: the last character put up */
static char       g_lines[WA_MAX_LINES][WA_LINE_BYTES];
static int        g_line_cols[WA_MAX_LINES];
static int        g_cur_line = 0;
static int        g_visible_chars = -1; /* -1 = all */
static int        g_last_choice = 0;
static int        g_pending_kg_id  = -1;
static int        g_pending_kg_pos = 0;
static int        g_setp        = 0;  /* #setp colour preset (0..17) */
static int        g_cur_mus     = -1; /* music track started by #bgx */
static int        g_skip_read   = 0;  /* 見た文章を速く */
static int        g_pending_load = -1;
static uint8_t   *g_cur_gad = NULL;   /* n2cur000.gad key-wait cursor */
static size_t     g_cur_sz  = 0;

/* Text Backlog / History (X button / PageUp / B key) */
#define WA_BACKLOG_MAX 64
typedef struct {
    char speaker[64];
    char text[WA_LINE_BYTES];
} WaBacklogEntry;
static WaBacklogEntry g_backlog[WA_BACKLOG_MAX];
static int            g_backlog_count  = 0;
static int            g_backlog_open   = 0;
static int            g_backlog_scroll = 0;

/* In-game Menu (Y button / M / Tab) */
static int            g_menu_open   = 0;
static int            g_menu_cursor = 0;

/* Interactive #selmess / #selmessex choice state */
#define WA_MAX_CHOICES 6
static int        g_choice_active = 0;
static int        g_choice_count  = 0;
static int        g_choice_sel    = 0;
static char       g_choice_prompt[128];
static char       g_choice_text[WA_MAX_CHOICES][128];

/* #name N (exe 0x418050): 0..7 from the pointer table at 0x44bcf0 (由綺, 理奈, ...),
 * 8 the protagonist, 9..16 from 0x441370[N-9] (男, 女, ...). The strings are read
 * from the user's WhiteAlb.exe. */
static void speaker_name(int nid, char *out, size_t n) {
    out[0] = '\0';
    if (nid == 8) { snprintf(out, n, "%s", g_wa_state.protag_name); return; }
    if (g_wa_exe_version != WA_VER_201 || nid < 0 || nid > 16) return;
    uint32_t ptr = wa_x86_rd(nid < 8 ? 0x44bcf0u + 4u * (uint32_t)nid : 0x441370u + 4u * (uint32_t)(nid - 9), 4);
    size_t i = 0;
    for (; i + 1 < n; i++) {
        char c = (char)wa_x86_rd(ptr + (uint32_t)i, 1);
        if (!c) break;
        out[i] = c;
    }
    out[i] = '\0';
}

static uint32_t rd_u32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint16_t rd_u16(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static void clear_chars(void) {
    for (int i = 0; i < WA_MAX_CHARS; i++) {
        free(g_chars[i].grp);
        g_chars[i].grp = NULL;
        g_chars[i].grp_sz = 0;
        g_chars[i].id = -1;
        g_chars[i].pos = 0;
        g_chars[i].lvl = -1;
    }
    g_shown_char = -1;   /* 0x40635f */
}

static void clear_text(void) {
    memset(g_lines, 0, sizeof(g_lines));
    memset(g_line_cols, 0, sizeof(g_line_cols));
    g_cur_line = 0;
    g_visible_chars = -1;
}

static void close_window(void);
static void move_bg(int x, int y, int t);

static int g_scr_cleared;      /* 0x4713c4 == 0xc: an exit effect left the screen one colour */
static int g_scr_colour = 2;   /* 0x4713c8: the palette index it was filled with, 1 white, 2 black */

static void (*g_scene_hook)(void);   /* the ending's layers, drawn over the picture */
static void (*g_pal_hook)(void);     /* palettes the ending keeps over a new picture's */

/* 0x406594: a character's x comes from the exe's tables, by person (id / 100)
 * and pose (id % 100): [0x43d970 + 4 * (person * 10 + [0x43dfb0 + 4 * (person * 40 + pose)])],
 * entry 0 when either is 40 or more; y is the screen height less the picture's. */
static int char_x(int id, int w, int pos) {
    int person = id / 100, pose = id % 100;
    uint32_t k = (person < 40 && pose < 40) ? wa_x86_rd(0x43dfb0u + 4u * (uint32_t)(person * 40 + pose), 4)
                                            : wa_x86_rd(0x43dfb0u, 4);
    uint32_t va = (person < 40 && pose < 40) ? 0x43d970u + 4u * (uint32_t)(person * 10 + (int)k)
                                             : 0x43d970u + 4u * k;
    if (k < 400u && va < 0x43dfb0u) return (int)wa_x86_rd(va, 4);
    int cx = WA_SCREEN_W / 2;   /* no exe data */
    if (pos == 1) cx = WA_SCREEN_W / 4 + 20;
    else if (pos == 2) cx = (WA_SCREEN_W * 3) / 4 - 20;
    return cx - w / 2;
}

static void compose_scene(void) {
    wa_gfx_clear(g_scr_cleared ? (uint8_t)g_scr_colour : 0);
    if (g_bg_grp) {
        wa_gfx_blit_grp(g_bg_grp, g_bg_sz, g_bg_ox, g_bg_oy, -1);
    }
    wa_fx_mark_under(g_wa_fb);   /* the back flakes fall behind what follows */
    for (int i = 0; i < WA_MAX_CHARS; i++) {
        if (!g_chars[i].grp || g_chars[i].grp_sz < 4) continue;
        int w = (int)rd_u16(g_chars[i].grp + 0);
        int h = (int)rd_u16(g_chars[i].grp + 2);
        int dx = char_x(g_chars[i].id, w, g_chars[i].pos);
        int dy = WA_SCREEN_H - h;
        if (g_chars[i].lvl >= 0 && g_chars[i].lvl < 0x68) {
            /* 0x4327b0 -> 0x433ef0 with the level (+0x24) and +0x28 = 0 (0x406978): drawn through the level's dither */
            wa_x86_map_surface(0, g_wa_fb, WA_SCREEN_W, WA_SCREEN_H);
            wa_x86_wr(0x46b1b0u, 4, WA_X86_SURF_VA);
            wa_x86_wr(0x472ad8u, 4, WA_SCREEN_W);
            wa_x86_wr(0x472ae4u, 4, WA_SCREEN_H);
            wa_x86_wr(0x468224u, 4, 0); wa_x86_wr(0x468220u, 4, 0);
            wa_x86_wr(0x467dc0u, 4, WA_SCREEN_W - 1); wa_x86_wr(0x467db8u, 4, WA_SCREEN_H - 1);
            wa_x86_map_blob(g_chars[i].grp, g_chars[i].grp_sz);
            wa_x86_call(0x433ef0u, 13, (int32_t)(WA_X86_BLOB_VA + 4u), w, h, 0, 0, dx, dy, 1,
                        (int32_t)(0x444820u + 256u * (uint32_t)g_chars[i].lvl), 0, -1, 0, 0);   /* +0x28 = 0 while fading: the dither steps */
            wa_x86_map_blob(NULL, 0);
            wa_x86_map_surface(0, NULL, 0, 0);
        } else {
            wa_gfx_blit_grp(g_chars[i].grp, g_chars[i].grp_sz, dx, dy, 0);
        }
    }
    if (g_scene_hook) g_scene_hook();
    wa_fx_mark_after(g_wa_fb);
}

static void load_c16_into_pal(const char *pak, const char *name, WaPalEntry pal[256]) {
    size_t sz = 0;
    uint8_t *buf = wa_pak_load(pak, name, &sz);
    if (buf) {
        wa_c16_apply(buf, sz, pal);
        free(buf);
    }
}

void wa_script_init(void) {
    memset(g_chars, 0, sizeof(g_chars));
    for (int i = 0; i < WA_MAX_CHARS; i++) { g_chars[i].id = -1; g_chars[i].lvl = -1; }
    clear_text();
    g_speaker_sjis[0] = '\0';
    g_msg_visible = 0;
    g_window_mode = 0;
    g_waiting_click = 0;
    g_last_choice = 0;
    g_pending_kg_id = -1;
    g_pending_kg_pos = 0;

    /* Load dedicated message window palette (n2pal000 + n2mw000) & GAD frames */
    memset(g_mw_pal, 0, sizeof(g_mw_pal));
    load_c16_into_pal("WASYS1.pak", "n2pal000.c16", g_mw_pal);
    load_c16_into_pal("WASYS1.pak", "n2mw000.c16",  g_mw_pal);
    {
        /* text colours for 'cN': the system palette n2pal000 (1 white, 3 pink, 4 yellow, 5 blue) */
        WaPalEntry sys[256];
        uint32_t tp[256];
        memset(sys, 0, sizeof(sys));
        load_c16_into_pal("WASYS1.pak", "n2pal000.c16", sys);
        for (int i = 0; i < 256; i++)
            tp[i] = 0xFF000000u | ((uint32_t)sys[i].r << 16) | ((uint32_t)sys[i].g << 8) | sys[i].b;
        wa_text_set_palette(tp);
    }
    g_mw_pal_ready = 1;

    wa_gfx_load_c16("WASYS1.pak", "n2pal000.c16", 0);
    wa_gfx_load_c16("WASYS1.pak", "n2mw000.c16", 0);
    if (!g_mw_gad) {
        g_mw_gad = wa_pak_load("WASYS1.pak", "n2mw000.gad", &g_mw_sz);
    }
    if (!g_cur_gad) {
        g_cur_gad = wa_pak_load("WASYS1.pak", "n2cur000.gad", &g_cur_sz);
    }
}

void wa_script_shutdown(void) {
    free(g_bg_grp); g_bg_grp = NULL; g_bg_sz = 0;
    clear_chars();
    free(g_mw_gad); g_mw_gad = NULL; g_mw_sz = 0;
    free(g_cur_gad); g_cur_gad = NULL; g_cur_sz = 0;
    g_msg_visible = 0;
}

static void load_bg_asset(const char *pak, const char *fmt_grp, const char *fmt_c16, int id, int fade) {
    char grp_name[32], c16_name[32];
    snprintf(grp_name, sizeof(grp_name), fmt_grp, id);
    snprintf(c16_name, sizeof(c16_name), fmt_c16, id);
    size_t sz = 0;
    uint8_t *buf = wa_pak_load(pak, grp_name, &sz);
    if (!buf) {
        /* Try fallback mod 1000 for time-of-day prefixed IDs (e.g. 2021 -> 0021 if absent) */
        snprintf(grp_name, sizeof(grp_name), fmt_grp, id % 1000);
        snprintf(c16_name, sizeof(c16_name), fmt_c16, id % 1000);
        buf = wa_pak_load(pak, grp_name, &sz);
    }
    if (!buf) {
        char k[40];
        snprintf(k, sizeof(k), "%s:%s", pak, grp_name);
        wa_scan_note("asset-missing", k);
        return;
    }

    free(g_bg_grp);
    g_bg_grp = buf;
    g_bg_id = strcmp(pak, "WABG.pak") == 0 ? id : -2;
    /* 0x4052a1: the scroll is reset only when the old picture transitions out */
    if (!g_bg_keep_off) g_bg_ox = g_bg_oy = 0;
    g_bg_keep_off = 0;
    g_bg_sz  = sz;

    wa_gfx_load_c16("WASYS1.pak", "n2pal000.c16", 0);
    wa_gfx_load_c16("WASYS1.pak", "n2mw000.c16", 0);
    wa_gfx_load_c16(pak, c16_name, 0);
    if (g_pal_hook) g_pal_hook();

    if (g_pending_kg_id >= 0) {
        int kid = g_pending_kg_id;
        int kpos = g_pending_kg_pos;
        g_pending_kg_id = -1;
        char cgrp[32], cc16[32];
        snprintf(cgrp, sizeof(cgrp), "n2ch%04d.grp", kid);
        snprintf(cc16, sizeof(cc16), "n2ch%04d.c16", kid);
        size_t csz = 0;
        uint8_t *cbuf = wa_pak_load("WACH.pak", cgrp, &csz);
        if (cbuf) {
            int slot = (kpos >= 0 && kpos < WA_MAX_CHARS) ? kpos : 0;
            free(g_chars[slot].grp);
            g_chars[slot].grp = cbuf;
            g_chars[slot].grp_sz = csz;
            g_chars[slot].id = kid;
            g_chars[slot].pos = kpos;
            g_chars[slot].lvl = -1;
            g_shown_char = kid;   /* 0x406602 */
            wa_gfx_load_c16("WACH.pak", cc16, 0);
        }
    }

    g_scr_cleared = 0;
    compose_scene();
    if (fade < 0) return;   /* scene_change() shows it */
    if (fade > 0) wa_gfx_fade_from_black(10);
    else { wa_gfx_pal_commit(); wa_present(); }
}

/* ---- 0x404dc0 scene change: exit effect, new picture, entry effect ----
 * out 0 keeps the picture, 1 clears at once, 2/3 fade the palette to black/white
 * over 255*3 ms (0x40baa0 -> 0x4251a0), 40/41 the same over 255*8 ms. The screen is
 * then left filled with palette index 1 (white) or 2 (black) (0x404cc0) and the
 * next exit effect is skipped. in 0 loads nothing, 1 cuts, 2/3 fade in from the
 * colour on screen. The wipes (4..39) are drawn as the nearest fade for now. */
static int fx_ms(int e) { return (e == 40 || e == 41) ? 255 * 8 : 255 * 3; }

/* Screen effects 19..21, 38, 39: 0x4252f0 moves a value z from z0 to z1, each
 * pass adding (time since the start)/ms + 1 (a pass ends with the flip, taken as
 * 16 ms), while
 * 0x42a8c0(mode, z, cx, cy) redraws the frame from the one before it (lifted: it
 * swaps the surfaces 0x46b1b0/0x471340 and draws from the copy); once z passes
 * z_pal the palette moves between the picture and the colour over 255 * pal ms. */
typedef struct { int8_t e, mode; int16_t cx, cy; int8_t pal; int16_t z0, z1; int8_t ms; int16_t zp; } WaScrFx;
static const WaScrFx k_scr_out[] = {   /* 0x40c0d0, 0x40c160, 0x40c1e0, 0x40c4b0, 0x40c260 */
    {19, 1, 0, 0, 3, 150, 250, 15, 200}, {20, 2, 320, 240, 3, 0, 200, 7, 100},
    {21, 5, 320, 240, 3, 0, 200, 7, 100}, {38, 7, 0, 0, 4, 0, 640, 2, 0},
    {39, 2, 320, 240, 2, 0, 200, 4, 100}, {0, 0, 0, 0, 0, 0, 0, 0, 0}
};
static const WaScrFx k_scr_in[] = {
    {19, 1, 0, 0, 3, 250, 150, 15, 250}, {20, 2, 320, 240, 3, 200, 0, 7, 200},
    {21, 5, 320, 240, 3, 200, 0, 7, 200}, {38, 7, 0, 0, 4, 640, 0, 2, 640},
    {39, 2, 320, 240, 2, 200, 0, 4, 200}, {0, 0, 0, 0, 0, 0, 0, 0, 0}
};

static const WaScrFx *scr_find(const WaScrFx *t, int e) {
    for (; t->e; t++) if (t->e == e) return t;
    return NULL;
}

/* to_colour: the palette goes from the picture to the solid colour (out), else
 * from the colour to the picture (in) */
static void scr_fx_run(const WaScrFx *f, int white, int to_colour) {
    static uint8_t src[WA_SCREEN_W * WA_SCREEN_H];
    WaPalEntry solid[256], from[256];
    for (int i = 0; i < 256; i++) { solid[i].r = solid[i].g = solid[i].b = white ? 255 : 0; solid[i].flags = 1; }
    memcpy(from, g_wa_pal_cur, sizeof(from));
    uint32_t t0 = wa_ticks_ms(), tp = 0, passes = 0;
    int pal_on = 0, up = f->z1 > f->z0, z = f->z0;
    for (;;) {
        WaInput in;
        wa_poll_input(&in);
        if (in.quit) return;
        uint32_t now = wa_ticks_ms() - t0;
        for (; passes * 16u < now; passes++) {
            int dz = (int)(passes * 16u / (uint32_t)f->ms) + 1;
            z = up ? z + dz : z - dz;
            if (up ? z >= f->z1 : z <= f->z1) { z = f->z1; break; }
        }
        if (in.key_skip) z = f->z1;
        if (!pal_on && (up ? z >= f->zp : z <= f->zp)) { pal_on = 1; tp = now; }
        int t = !f->pal ? 255 : pal_on ? (int)((now - tp) * 255u / (255u * (uint32_t)f->pal)) : 0;
        if (in.key_skip || t > 255) t = 255;
        const WaPalEntry *a = to_colour ? from : solid, *b = to_colour ? solid : g_wa_pal;
        for (int i = 0; f->pal && i < 256; i++) {
            g_wa_pal_cur[i].r = (uint8_t)((a[i].r * (255 - t) + b[i].r * t) / 255);
            g_wa_pal_cur[i].g = (uint8_t)((a[i].g * (255 - t) + b[i].g * t) / 255);
            g_wa_pal_cur[i].b = (uint8_t)((a[i].b * (255 - t) + b[i].b * t) / 255);
            g_wa_pal_cur[i].flags = 1;
        }
        compose_scene();
        memcpy(src, g_wa_fb, sizeof(src));
        wa_x86_map_surface(0, g_wa_fb, WA_SCREEN_W, WA_SCREEN_H);
        wa_x86_map_surface(1, src, WA_SCREEN_W, WA_SCREEN_H);
        wa_x86_wr(0x46b1b0u, 4, WA_X86_SURF_VA + 0x00100000u);   /* swapped by 0x42a8c0 */
        wa_x86_wr(0x471340u, 4, WA_X86_SURF_VA);
        wa_x86_wr(0x472ad8u, 4, WA_SCREEN_W);
        wa_x86_wr(0x472ae4u, 4, WA_SCREEN_H);
        wa_x86_wr(0x468224u, 4, 0); wa_x86_wr(0x468220u, 4, 0);
        wa_x86_wr(0x467dc0u, 4, WA_SCREEN_W - 1); wa_x86_wr(0x467db8u, 4, WA_SCREEN_H - 1);
        wa_x86_call(0x42a8c0u, 6, f->mode, z, f->cx, f->cy, 0, 0);
        wa_x86_map_surface(0, NULL, 0, 0);
        wa_x86_map_surface(1, NULL, 0, 0);
        wa_present();
        if (z == f->z1 && t >= 255) return;
        wa_sleep_ms(10);
    }
}

/* #q n (0x40b8f0): the frame is painted shifted by the next (x, y) of level n's
 * lists every 30 ms ([0x4712e8], [0x4712ec]; the count at 0x4400c8, the lists
 * through 0x4400e0 / 0x4400f8, an axis whose list is in .bss stays 0). What the
 * shifted frame leaves uncovered keeps what was painted there before. */
static void quake(int n) {
    if (n < 0) n = 0;
    if (n > 4) n = 4;
    int cnt = (int)wa_x86_rd(0x4400c8u + 4u * (uint32_t)n, 4);
    uint32_t px = wa_x86_rd(0x4400e0u + 4u * (uint32_t)n, 4), py = wa_x86_rd(0x4400f8u + 4u * (uint32_t)n, 4);
    static uint8_t src[WA_SCREEN_W * WA_SCREEN_H];
    for (int k = 0; k < cnt; k++) {
        int dx = (int32_t)wa_x86_rd(px + 4u * (uint32_t)k, 4), dy = (int32_t)wa_x86_rd(py + 4u * (uint32_t)k, 4);
        compose_scene();
        memcpy(src, g_wa_fb, sizeof(src));
        for (int y = 0; y < WA_SCREEN_H; y++) {
            int sy = y - dy;
            if (sy < 0 || sy >= WA_SCREEN_H) continue;
            for (int x = 0; x < WA_SCREEN_W; x++) {
                int sx = x - dx;
                if (sx >= 0 && sx < WA_SCREEN_W) g_wa_fb[y * WA_SCREEN_W + x] = src[sy * WA_SCREEN_W + sx];
            }
        }
        wa_present();
        if (wa_wait_ms_skippable(30)) break;
    }
    compose_scene();
    wa_present();
}

static void scr_fx_run(const WaScrFx *f, int white, int to_colour);
/* #m n (0x40c520): renderer mode 7 swings to each of level n's amplitudes and back
 * (0x4252f0 with no palette move, 30 ms; counts at 0x440138, lists through 0x440150) */
static void sway(int n) {
    if (n < 0) n = 0;
    if (n > 4) n = 4;
    int cnt = (int)wa_x86_rd(0x440138u + 4u * (uint32_t)n, 4);
    uint32_t pa = wa_x86_rd(0x440150u + 4u * (uint32_t)n, 4);
    for (int k = 0; k < cnt; k++) {
        int a = (int32_t)wa_x86_rd(pa + 4u * (uint32_t)k, 4);
        WaScrFx go = {0, 7, 0, 0, 0, 0, (int16_t)a, 30, -1}, back = {0, 7, 0, 0, 0, (int16_t)a, 0, 30, -1};
        scr_fx_run(&go, 0, 0);
        scr_fx_run(&back, 0, 0);
    }
    compose_scene();
    wa_present();
}

/* The wipes 4..14 and 22..36: 0x404d00 steps the parameter [0x4713cc] from a start
 * to a target every 30 ms while the frame is drawn with 0x4156a0(colour, mode,
 * param, dir, ...) covering it (lifted; it draws into g_wa_fb mapped as the exe's
 * surface). Rows: effect, mode, start, dir (-1 keeps it), target, step. */
typedef struct { int8_t e, mode; int16_t start; int8_t dir; int16_t target; int8_t step; } WaWipe;
static const WaWipe k_wipe_out[] = {   /* 0x404ec3.. */
    {4, 1, 0, -1, 8, 1},     {5, 1, 0x34, -1, 0x25, 2}, {6, 1, 0x25, -1, 0x17, 1},
    {7, 2, 0, 0, 0x32, 2},   {8, 2, 0x32, 1, 0, 2},     {9, 4, 0, 0, 0x28, 2},
    {10, 4, 0x28, 1, 0, 2},  {11, 3, 0, 0, 0x32, 2},    {12, 3, 0x32, 1, 0, 2},
    {13, 5, 0, 0, 0x28, 2},  {14, 5, 0x28, 1, 0, 2},
    {22, 6, 0, -1, 0x18, 1}, {23, 7, 0, -1, 0x13, 1},   {24, 8, 0, -1, 0x1c, 1},
    {25, 9, 0, -1, 0x17, 1}, {26, 10, 0, -1, 0x1c, 1},  {27, 11, 0, -1, 0x17, 1},
    {28, 13, 0, 0, 0x5a, 1}, {29, 13, 0x5a, 1, 0, 1},   {30, 14, 0, 0, 0x46, 1},
    {31, 14, 0x46, 1, 0, 1}, {33, 15, 0, 0, 0x5a, 1},   {34, 15, 0x5a, 1, 0, 1},
    {35, 16, 0, 0, 0x46, 1}, {36, 16, 0x46, 1, 0, 1},   {0, 0, 0, 0, 0, 0}
};
static const WaWipe k_wipe_in[] = {    /* 0x405396.. */
    {4, 1, 7, -1, 0, 1},     {5, 1, 8, -1, 0x18, 2},    {6, 1, 0x35, -1, 0x43, 1},
    {7, 2, 0, 1, 0x32, 2},   {8, 2, 0x32, 0, 0, 2},     {9, 4, 0, 1, 0x28, 2},
    {10, 4, 0x28, 0, 0, 2},  {11, 3, 0, 1, 0x32, 2},    {12, 3, 0x32, 0, 0, 2},
    {13, 5, 0, 1, 0x28, 2},  {14, 5, 0x28, 0, 0, 2},
    {22, 6, 0x18, -1, -1, 1}, {23, 7, 0x13, -1, -1, 1}, {24, 8, 0x1c, -1, -1, 1},
    {25, 9, 0x17, -1, -1, 1}, {26, 10, 0x1c, -1, -1, 1}, {27, 11, 0x17, -1, -1, 1},
    {28, 13, 0, 1, 0x5a, 1}, {29, 13, 0x5a, 0, 0, 1},   {30, 14, 0, 1, 0x46, 1},
    {31, 14, 0x46, 0, 0, 1}, {33, 15, 0, 1, 0x5a, 1},   {34, 15, 0x5a, 0, 0, 1},
    {35, 16, 0, 1, 0x46, 1}, {36, 16, 0x46, 0, 0, 1},   {0, 0, 0, 0, 0, 0}
};
static int g_wipe_dir;   /* 0x4713d0 */
static int g_se_last = -1;          /* the PCM now on the one waveOut voice */
static uint32_t g_twait_t0;         /* [0x464bb0] */

static const WaWipe *wipe_find(const WaWipe *t, int e) {
    for (; t->e; t++) if (t->e == e) return t;
    return NULL;
}

static void wipe_cover(int mode, int param, int colour) {
    wa_x86_map_surface(0, g_wa_fb, WA_SCREEN_W, WA_SCREEN_H);
    wa_x86_wr(0x46b1b0u, 4, WA_X86_SURF_VA);
    wa_x86_wr(0x472ad8u, 4, WA_SCREEN_W);
    wa_x86_wr(0x472ae4u, 4, WA_SCREEN_H);
    wa_x86_wr(0x468224u, 4, 0); wa_x86_wr(0x468220u, 4, 0);   /* clip (0x433d90) */
    wa_x86_wr(0x467dc0u, 4, WA_SCREEN_W - 1); wa_x86_wr(0x467db8u, 4, WA_SCREEN_H - 1);
    wa_x86_call(0x4156a0u, 7, colour, mode, param, g_wipe_dir, 0, 0, 0);
    wa_x86_map_surface(0, NULL, 0, 0);
}

/* 0x404d00: draw, wait 30 ms, step; it ends once the parameter reaches the target */
static void wipe_run(const WaWipe *w, int colour) {
    if (w->dir >= 0) g_wipe_dir = w->dir;
    int p = w->start, up = w->start < w->target;
    if (w->start == w->target) return;
    for (;;) {
        compose_scene();
        wipe_cover(w->mode, p, colour);
        wa_gfx_pal_commit();
        wa_present();
        WaInput in;
        wa_poll_input(&in);
        if (in.quit || in.key_skip) break;
        wa_wait_ms_skippable(30);
        p += up ? w->step : -w->step;
        if (up ? p >= w->target : p <= w->target) break;
    }
}

static void scene_out(int out, int col) {
    if (g_scr_cleared || out == 0) return;   /* 0x404dee */
    if (g_bg_id == 1) { out = 1; col = 1; }  /* 0x404e1f: from the white picture it is a cut to white */
    else if (g_bg_id == 0 && out == 2) out = 1;   /* 0x404e41: already black */
    int c = (out == 2 || (out >= 15 && out <= 21) || out == 37 || out == 38 || out == 40) ? 2
          : (out == 3 || out == 39 || out == 41) ? 1 : (col == 1 ? 1 : 2);
    if (g_wa_scan && out != 1 && out != 2 && out != 3 && out != 40 && out != 41 && !wipe_find(k_wipe_out, out)
        && !scr_find(k_scr_out, out)) {
        char k[16]; snprintf(k, sizeof(k), "out%d", out); wa_scan_note("fx-approx", k);
    }
    const WaWipe *w = wipe_find(k_wipe_out, out);
    const WaScrFx *sf = scr_find(k_scr_out, out);
    if (!g_wa_scan && w) wipe_run(w, c);
    else if (!g_wa_scan && sf) scr_fx_run(sf, c == 1, 1);
    else if (!g_wa_scan && out != 1) wa_gfx_fade_solid_ms(c == 1, 1, fx_ms(out));
    free(g_bg_grp); g_bg_grp = NULL; g_bg_sz = 0;   /* 0x404cc0 */
    g_bg_id = -1;
    clear_chars();
    g_scr_cleared = 1;
    g_scr_colour = c;
    compose_scene();
    if (!g_wa_scan) { wa_gfx_pal_commit(); wa_present(); }
}

static void scene_in(const char *pak, const char *fmt_grp, const char *fmt_c16, int id, int in) {
    if (in == 0 || id < 0) return;            /* 0x4052b7: nothing is loaded */
    int white = -1;                           /* the colour it rises from (0x405854) */
    if (in == 2 || (in >= 15 && in <= 21) || in == 37 || in == 38 || in == 40) white = g_scr_colour == 1;
    else if (in == 3 || in == 39 || in == 41) white = g_scr_colour != 2;
    int was_cleared = g_scr_cleared;
    load_bg_asset(pak, fmt_grp, fmt_c16, id, -1);
    if (g_wa_scan) {
        if (in != 1 && white < 0 && !wipe_find(k_wipe_in, in) && !scr_find(k_scr_in, in)) { char k[24]; snprintf(k, sizeof(k), "in%d", in); wa_scan_note("fx-approx", k); }
        wa_gfx_pal_commit();
        return;
    }
    if (in == 1) { wa_gfx_pal_commit(); wa_present(); return; }
    const WaWipe *w = wipe_find(k_wipe_in, in);
    const WaScrFx *sf = scr_find(k_scr_in, in);
    if (sf) { scr_fx_run(sf, white > 0, 0); compose_scene(); wa_gfx_pal_commit(); wa_present(); return; }
    if (w) { wipe_run(w, was_cleared ? g_scr_colour : 2); compose_scene(); wa_gfx_pal_commit(); wa_present(); return; }
    if (white < 0) white = was_cleared && g_scr_colour == 1;   /* a wipe: nearest fade */
    wa_gfx_fade_solid_ms(white, 0, fx_ms(in));
}

static void scene_change(const char *pak, const char *fmt_grp, const char *fmt_c16,
                         int id, int out, int in, int col) {
    scene_out(out, col);
    if (in != 0) clear_chars();
    scene_in(pak, fmt_grp, fmt_c16, id, in);
}

/* ---- for the ending (src/ending.c, exe 0x406fb0) ---- */
void wa_script_ending_hooks(void (*draw)(void), void (*pal)(void)) {
    g_scene_hook = draw;
    g_pal_hook = pal;
}

/* 0x404dc0(id, out, in, col, kind): kind 0 WABG, 1 WAEG, 2 WAHG, 3 WAED (0x404a80) */
void wa_script_scene(int kind, int id, int out, int in, int col) {
    static const char *const pak[4] = {"WABG.pak", "WAEG.pak", "WAHG.pak", "WAED.pak"};
    static const char *const grp[4] = {"n2bg%04d.grp", "n2eg%03d.grp", "n2hg%03d.grp", "n2ed%03d.grp"};
    static const char *const c16[4] = {"n2bg%04d.c16", "n2eg%03d.c16", "n2hg%03d.c16", "n2ed%03d.c16"};
    if (kind < 0 || kind > 3) return;
    if (out != 0) wa_fx_stop_all(0);   /* 0x405287: the weather goes with the old picture */
    g_bg_keep_off = (out == 0);                         /* 0x4052a1: the scroll stays without an exit */
    scene_change(pak[kind], grp[kind], c16[kind], id, out, in, col);
    g_bg_keep_off = 0;
}

static void move_bg(int x, int y, int t);
void wa_script_bg_move(int x, int y, int ms_per_px) { move_bg(x, y, ms_per_px); }
void wa_script_compose(void) { compose_scene(); }

static void load_char_asset(int id, int pos);
static int g_kg_load_lvl = -1;   /* the level a character is put up at */

/* Fade steps of 0x406720: one level every `step` ms, the scene redrawn. */
static void kg_steps(int from, int to, int step) {
    int d = to > from ? 1 : -1;
    for (int l = from; l != to; l += d) {
        g_chars[0].lvl = l;
        compose_scene();
        wa_present();
        wa_wait_ms_skippable((uint32_t)step);
    }
}

/* 0x406926: a different person comes up: the one there fades out (levels
 * 0..7) and goes, the new one fades in (8..1) in slot 0. The same person in
 * another pose changes at once here (the exe crossfades, 0x406794). */
static void kg_fade(int id, int step) {
    int anim = !g_wa_scan && !g_skip_read;
    int same = g_chars[0].grp && g_chars[0].id >= 0 && g_chars[0].id / 100 == id / 100;
    if (same && g_chars[0].id == id) return;
    if (!same && g_chars[0].grp && anim) kg_steps(0, 8, step);
    if (!same) clear_chars();
    g_kg_load_lvl = (!same && anim) ? 8 : -1;
    load_char_asset(id, 0);
    g_kg_load_lvl = -1;
    if (!same && anim && g_chars[0].grp) kg_steps(8, 0, step);
    g_chars[0].lvl = -1;
    compose_scene();
    wa_present();
}

static void load_char_asset(int id, int pos) {
    char grp_name[32], c16_name[32];
    snprintf(grp_name, sizeof(grp_name), "n2ch%04d.grp", id);
    snprintf(c16_name, sizeof(c16_name), "n2ch%04d.c16", id);
    size_t sz = 0;
    uint8_t *buf = wa_pak_load("WACH.pak", grp_name, &sz);
    if (!buf) {
        char k[40];
        snprintf(k, sizeof(k), "WACH.pak:%s", grp_name);
        wa_scan_note("asset-missing", k);
        return;
    }

    int slot = (pos >= 0 && pos < WA_MAX_CHARS) ? pos : 0;
    free(g_chars[slot].grp);
    g_chars[slot].grp = buf;
    g_chars[slot].grp_sz = sz;
    g_chars[slot].id = id;
    g_chars[slot].pos = pos;
    g_chars[slot].lvl = g_kg_load_lvl;
    g_shown_char = id;   /* 0x406602 */

    wa_gfx_load_c16("WACH.pak", c16_name, 1);
    compose_scene();
    wa_present();
}

static int g_cur_color = 1;   /* text colour index from 'cN' (1 = default) */

static void append_one(const char *s, size_t len) {
    int max_lines = (g_window_mode == 2) ? WA_NOVEL_LINES : WA_BOTTOM_LINES;
    int cols = (len >= 2) ? 2 : 1;

    int wrap = (g_window_mode == 2) ? WA_WRAP_NOVEL : (g_window_mode == 3) ? WA_WRAP_HELP : WA_WRAP_WINDOW;
    if (g_cur_line < max_lines && g_line_cols[g_cur_line] + cols > wrap) {
        if (g_cur_line + 1 < max_lines) {
            g_cur_line++;
        } else if (g_window_mode != 2) {
            /* Bottom box full (3 lines): keep inside last line if needed or scroll */
            return;
        }
    }

    char *dst = g_lines[g_cur_line];
    size_t cur = strlen(dst);
    if (cur == 0 && g_cur_color > 1) {   /* colour carries over to a new line */
        dst[0] = WA_TEXT_COLOR_ESC;
        dst[1] = (char)g_cur_color;
        dst[2] = '\0';
        cur = 2;
    }
    if (cur + len >= WA_LINE_BYTES - 1) return;
    memcpy(dst + cur, s, len);
    dst[cur + len] = '\0';
    g_line_cols[g_cur_line] += cols;
}

/* Append Shift-JIS text (one or more characters, or a colour escape). */
static void append_sjis_bytes(const char *s, size_t len) {
    size_t i = 0;
    while (i < len && s[i]) {
        uint8_t c = (uint8_t)s[i];
        if (c == (uint8_t)WA_TEXT_COLOR_ESC && i + 1 < len) {
            g_cur_color = (uint8_t)s[i + 1];
            char *dst = g_lines[g_cur_line];
            size_t cur = strlen(dst);
            if (cur + 2 < WA_LINE_BYTES - 1) { dst[cur] = s[i]; dst[cur + 1] = s[i + 1]; dst[cur + 2] = '\0'; }
            i += 2;
            continue;
        }
        size_t n = (c >= 0x81 && c != 0xA0 && (c < 0xA1 || c > 0xDF) && i + 1 < len) ? 2 : 1;
        append_one(s + i, n);
        i += n;
    }
}

static int parse_int_arg(const char **pp) {
    const char *p = *pp;
    while (*p == ' ' || *p == '\t') p++;
    int neg = 0, val = 0, any = 0;
    if (*p == '-') { neg = 1; p++; }
    while (*p >= '0' && *p <= '9') { val = val * 10 + (*p - '0'); p++; any = 1; }
    *pp = p;
    return any ? (neg ? -val : val) : -1;
}

/* Ordered longest-first so prefix matching mirrors WhiteAlb.exe's parser
 * (handles glue forms like #pcmfko, #monw50, #name8, #ev_krm_add1 cleanly!). */
static const char *k_known_cmds[] = {
    "ev_love_add_type", "ev_love_sub_type", "ev_day_add_set",
    "snowex_start", "snowex_stop", "snowex_wait",
    "ev_love_add", "ev_love_sub", "ev_exp_add", "ev_krm_add", "ev_krm_sub",
    "ev_krm_set", "ev_krm_lie", "ev_lie_add", "ev_lie_sub",
    "ev_day_add", "ev_day_set", "ev_hp_half", "ev_hp_add", "ev_hp_sub", "ev_hp_set",
    "rain_start", "rain_stop", "rain_wait", "snow_start", "snow_stop", "snow_wait",
    "selmessex", "selmess", "bgplace", "settime", "movebg", "moveeg", "movehg",
    "snowex", "posbg", "poseg", "poshg", "mbgex", "megex", "mhgex",
    "pmuss", "setkg", "kwait", "pwait", "twait", "event",
    "bgex", "egex", "hgex", "mkgc", "moff", "toff", "poff", "muss", "pmus",
    "pcml", "pcmf", "pcms", "wait", "doki", "snow", "rain", "name", "setp", "damy", "STOP",
    "mbg", "meg", "mhg", "mkg", "kgc", "mon", "ton", "pon", "mus", "pcm", "bgy", "bgx",
    "bg", "eg", "hg", "kg",
    "p", "q", "f", "m", "d",
    NULL
};

static int match_cmd_prefix(const char **pp, char *out_cmd, size_t out_sz) {
    const char *p = *pp;
    for (int i = 0; k_known_cmds[i]; i++) {
        size_t len = strlen(k_known_cmds[i]);
        if (strncmp(p, k_known_cmds[i], len) == 0) {
            if (len < out_sz) {
                memcpy(out_cmd, k_known_cmds[i], len);
                out_cmd[len] = '\0';
            }
            *pp = p + len;
            return 1;
        }
    }
    /* Fallback: read alphanumeric identifier */
    size_t ci = 0;
    while (*p && ci + 1 < out_sz && (isalnum((unsigned char)*p) || *p == '_')) {
        out_cmd[ci++] = *p++;
    }
    out_cmd[ci] = '\0';
    *pp = p;
    return 0;
}

/* MES ev_* parameter commands, as the exe's MES parser (0x430e00) runs them:
 * the same argument counts and the same logic functions, so the values land in
 * the save block where the lifted event conditions read them. */
static int ev_exe(const char *cmd, const char **pp) {
    static const struct { const char *name; int nargs; uint32_t fn; } k[] = {
        { "ev_love_add_type", 4, 0x40c860u }, { "ev_love_sub_type", 4, 0x40c8d0u },
        { "ev_love_add", 2, 0x40c7f0u }, { "ev_love_sub", 2, 0x40c830u },
        { "ev_exp_add", 1, 0x40c740u },
        { "ev_krm_add", 1, 0x4239d0u }, { "ev_krm_sub", 1, 0x423a00u }, { "ev_krm_set", 1, 0x423a30u },
        { "ev_lie_add", 1, 0x40c7b0u }, { "ev_lie_sub", 1, 0x40c7d0u },
        { "ev_day_add", 1, 0x40c650u }, { "ev_day_set", 1, 0x40c6a0u },
        { "ev_day_add_set", 1, 0 }, { "ev_krm_lie", 0, 0 },
        { "ev_hp_add", 1, 0 }, { "ev_hp_sub", 1, 0 }, { "ev_hp_set", 1, 0 }, { "ev_hp_half", 0, 0 },
    };
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); i++) {
        if (strcmp(cmd, k[i].name) != 0) continue;
        int32_t a[4] = {0, 0, 0, 0};
        for (int j = 0; j < k[i].nargs; j++) a[j] = parse_int_arg(pp);
        const uint32_t HP = WA_X86_SAVE_VA + 0x3ecu, LIE = 0x471754u, DAY = 0x47198cu;
        if (k[i].fn) {
            wa_x86_call(k[i].fn, k[i].nargs, a[0], a[1], a[2], a[3]);
            if (getenv("WA_TRACE") && k[i].fn == 0x40c740u)
                fprintf(stderr, "[ev_exp] %d -> %d tiers %d\n", a[0], (int)wa_x86_rd(0x47178cu + 4u * (uint32_t)a[0], 4),
                        (int)wa_x86_rd(0x47176cu + 4u * (uint32_t)a[0], 4));
        } else if (!strcmp(cmd, "ev_day_add_set")) {
            wa_state_sync_to_raw();
            wa_x86_call(0x40c6a0u, 1, a[0] + (int32_t)wa_x86_rd(DAY, 4));
        } else if (!strcmp(cmd, "ev_krm_lie")) {
            wa_state_sync_to_raw();
            int32_t l = (int32_t)wa_x86_rd(LIE, 4);
            wa_x86_call(0x4239d0u, 1, l * (l + 3));
        } else {
            /* 0x4237e0 / 0x4238e0 animate the HP gauge up / down by the amount */
            wa_state_sync_to_raw();
            int32_t hp = (int32_t)wa_x86_rd(HP, 4);
            if (!strcmp(cmd, "ev_hp_add")) { if (hp <= 99) hp += a[0]; }
            else if (!strcmp(cmd, "ev_hp_sub")) { if (hp >= 0) hp -= a[0]; }
            else if (!strcmp(cmd, "ev_hp_set")) hp = a[0] > 99 ? 99 : a[0];
            else hp -= hp / 2;
            if (hp > 99) hp = 99;
            if (hp < 0) hp = 0;
            wa_x86_wr(HP, 4, (uint32_t)hp);
            wa_state_sync_from_raw();
        }
        return 1;
    }
    return 0;
}

static void handle_command(const char **pp, int *quit_flag) {
    const char *p = *pp;
    char cmd[32];
    if (!match_cmd_prefix(&p, cmd, sizeof(cmd))) wa_scan_note("mes-unknown", cmd[0] ? cmd : "(empty)");

    /* Arguments, as the exe's parser 0x431ef0 reads them: decimal numbers separated by
     * spaces or commas, up to the first other character. Handlers parse from argbuf. */
    static const char *const no_args[] = {
        "damy", "moff", "ton", "toff", "pwait", "snowex", "snow", "rain", "ev_hp_half", "ev_krm_lie",
        "STOP", NULL };
    const char *p_after = p;
    char argbuf[128];
    int takes_args = 1;
    for (int i = 0; no_args[i]; i++) if (strcmp(cmd, no_args[i]) == 0) takes_args = 0;
    if (takes_args) {
        size_t n = 0;
        while ((*p_after == ' ' || *p_after == ',' || (*p_after >= '0' && *p_after <= '9')) && n + 1 < sizeof(argbuf)) {
            argbuf[n++] = (*p_after == ',') ? ' ' : *p_after;
            p_after++;
        }
        argbuf[n] = '\0';
        p = argbuf;
    }
    if (g_wa_scan) {
        static const char *const approx[] = {
            "kwait", "pon", "poff",
            "mbg", "meg", "mhg", "mkg", "mkgc", "kgc", "bgex", "egex", "hgex", NULL };
        for (int i = 0; approx[i]; i++)
            if (strcmp(cmd, approx[i]) == 0) { wa_scan_note("mes-approx", cmd); break; }
    }

    if (strcmp(cmd, "bg") == 0 || strcmp(cmd, "bgex") == 0 || strcmp(cmd, "mbg") == 0) {
        if (cmd[0] != 'm') close_window();   /* the m* forms keep the window (no 0x417e40) */
        int id = parse_int_arg(&p);
        int t1 = parse_int_arg(&p);
        int t2 = parse_int_arg(&p);
        int col = parse_int_arg(&p);
        if (t2 < 0) t2 = t1;              /* #bgex id effect: the same both ways */
        if (t1 < 0) t1 = 0;
        if (t2 < 0) t2 = 0;
        g_bg_keep_off = (t1 == 0);
        /* the characters go with the old scene (0x404dc0); #setkg brings one back */
        scene_change("WABG.pak", "n2bg%04d.grp", "n2bg%04d.c16", id, t1, t2, col);
    } else if (strcmp(cmd, "eg") == 0 || strcmp(cmd, "egex") == 0 || strcmp(cmd, "meg") == 0) {
        if (cmd[0] != 'm') close_window();   /* the m* forms keep the window (no 0x417e40) */
        int id = parse_int_arg(&p);
        int t1 = parse_int_arg(&p);
        int t2 = parse_int_arg(&p);
        int col = parse_int_arg(&p);
        if (t2 < 0) t2 = t1;              /* #egex id effect: the same both ways */
        if (t1 < 0) t1 = 0;
        if (t2 < 0) t2 = 0;
        g_bg_keep_off = (t1 == 0);
        /* the characters go with the old scene (0x404dc0); #setkg brings one back */
        scene_change("WAEG.pak", "n2eg%03d.grp", "n2eg%03d.c16", id, t1, t2, col);
    } else if (strcmp(cmd, "hg") == 0 || strcmp(cmd, "hgex") == 0 || strcmp(cmd, "mhg") == 0) {
        if (cmd[0] != 'm') close_window();   /* the m* forms keep the window (no 0x417e40) */
        int id = parse_int_arg(&p);
        int t1 = parse_int_arg(&p);
        int t2 = parse_int_arg(&p);
        int col = parse_int_arg(&p);
        if (t2 < 0) t2 = t1;              /* #hgex id effect: the same both ways */
        if (t1 < 0) t1 = 0;
        if (t2 < 0) t2 = 0;
        g_bg_keep_off = (t1 == 0);
        /* the characters go with the old scene (0x404dc0); #setkg brings one back */
        scene_change("WAHG.pak", "n2hg%03d.grp", "n2hg%03d.c16", id, t1, t2, col);
    } else if (strcmp(cmd, "setkg") == 0) {
        int id = parse_int_arg(&p);
        int pos = parse_int_arg(&p);
        if (pos < 0) pos = 0;
        g_pending_kg_id = id;
        g_pending_kg_pos = pos;
    } else if (strcmp(cmd, "kg") == 0 || strcmp(cmd, "mkg") == 0) {
        /* 0x42fae5 / 0x42f98e: #kg id [speed] -> 0x406720(id, 40 / 120 / 80 ms a
         * step, kg closes the window first), then 300 ms (0x424e30) */
        int id = parse_int_arg(&p);
        int sp = parse_int_arg(&p);
        int step = sp == 0 ? 40 : sp == 1 ? 120 : 80;
        if (id >= 0) {
            if (cmd[0] == 'k') { g_msg_visible = 0; clear_text(); g_speaker_sjis[0] = '\0'; }
            kg_fade(id, step);
            if (!g_wa_scan && !g_skip_read) wa_wait_ms_skippable(300);
        }
    } else if (strcmp(cmd, "kgc") == 0 || strcmp(cmd, "mkgc") == 0) {
        int pos = parse_int_arg(&p);
        (void)pos;
        clear_chars();
        compose_scene();
        wa_present();
    } else if (strcmp(cmd, "mon") == 0) {
        g_msg_visible = 1;
        wa_present();
    } else if (strcmp(cmd, "moff") == 0) {
        g_msg_visible = 0;
        clear_text();
        g_speaker_sjis[0] = '\0';
        wa_present();
    } else if (strcmp(cmd, "name") == 0) {
        const char *q = p;
        while (*q == ' ') q++;
        if (*q >= '0' && *q <= '9') {
            int nid = parse_int_arg(&p);
            speaker_name(nid, g_speaker_sjis, sizeof(g_speaker_sjis));
            /* 0x4180ca: one of the eight who is the character on screen speaks
             * from a balloon (window mode 2), not under a name plate */
            g_mw_tail = nid >= 0 && nid < 8 && g_shown_char >= 0 && (g_shown_char / 100) % 10 == nid;
        } else {
            g_speaker_sjis[0] = '\0';
        }
    } else if (strcmp(cmd, "mus") == 0) {
        int trk = parse_int_arg(&p);
        int lp  = parse_int_arg(&p);
        if (trk > 0) wa_bgm_play(trk, lp != 0 ? 1 : 0);
    } else if (strcmp(cmd, "muss") == 0) {
        /* 0x42b0f0(hwnd, f): with f the music playing fades out (0x42b310,
         * about 2.7 s, the script waiting) unless read text is being skipped;
         * then it stops */
        int f = parse_int_arg(&p);
        if (wa_bgm_pos_ms() >= 0) {
            if (f && !g_wa_scan && !g_skip_read) { wa_bgm_fadeout(2700); wa_wait_ms_skippable(2700); }
            wa_bgm_stop();
        }
    } else if (strcmp(cmd, "pcm") == 0) {           /* 0x430f64: 0x425980(n, 0), once */
        int id = parse_int_arg(&p);
        if (id >= 0) { wa_se_play_id(id); g_se_last = id; }
    } else if (strcmp(cmd, "pmus") == 0) {          /* 0x430dd3: looping, unless already on */
        int id = parse_int_arg(&p);
        if (id >= 0 && (int32_t)wa_x86_rd(0x471424u, 4) != id) {
            wa_se_loop_id(id); g_se_last = id;
            wa_x86_wr(0x471424u, 4, (uint32_t)id);
        }
    } else if (strcmp(cmd, "pcml") == 0) {          /* 0x430f16: only loads the buffer */
        (void)parse_int_arg(&p);
    } else if (strcmp(cmd, "pcmf") == 0) {          /* 0x430ebb: 0x425820 frees one buffer, or all */
        int id = parse_int_arg(&p);
        if (id < 0 || id == g_se_last) wa_se_stop();
    } else if (strcmp(cmd, "pcms") == 0 || strcmp(cmd, "pmuss") == 0) {
        /* 0x430e48 / 0x430d23: the looping one is freed and forgotten */
        (void)parse_int_arg(&p);
        if ((int32_t)wa_x86_rd(0x471424u, 4) != -1) {
            if (g_se_last == (int32_t)wa_x86_rd(0x471424u, 4)) wa_se_stop();
            wa_x86_wr(0x471424u, 4, 0xffffffffu);
        }
    } else if (strcmp(cmd, "pwait") == 0) {         /* 0x4250a0: until the voice is done */
        if (!g_wa_scan) {
            for (;;) {
                int rem = wa_se_remaining_ms();
                if (rem == 0 || rem < 0) break;    /* an endless loop is not waited on */
                WaInput in;
                wa_poll_input(&in);
                if (in.quit || in.key_skip || g_skip_read) break;
                compose_scene(); wa_present();
                wa_sleep_ms(16);
            }
        }
    } else if (strcmp(cmd, "twait") == 0) {
        /* 0x430a6d: bare, it marks the time; with n it waits until n ms after the mark */
        const char *q = p;
        while (*q == ' ') q++;
        if (*q >= '0' && *q <= '9') {
            int ms = parse_int_arg(&p);
            uint32_t el = wa_ticks_ms() - g_twait_t0;
            if (!g_wa_scan && el < (uint32_t)ms) wa_wait_ms_skippable((uint32_t)ms - el);
        } else {
            g_twait_t0 = wa_ticks_ms();
        }
    } else if (strcmp(cmd, "selmess") == 0 || strcmp(cmd, "selmessex") == 0) {
        int is_ex = (strcmp(cmd, "selmessex") == 0);
        int idx = parse_int_arg(&p);
        p = p_after;                       /* the choice text follows in the script */
        while (*p == ' ') p++;
        if (*p == '{') {
            p++;
            char tmp[128];
            int ti = 0;
            while (*p && *p != '}' && ti < 126) {
                uint8_t ch = (uint8_t)*p;
                if (ch >= 0x81 && p[1]) {   /* a trail byte may be '}' (図 = 90 7d) */
                    tmp[ti++] = *p++;
                    tmp[ti++] = *p++;
                } else {
                    if (ch != 's' && ch != 'e' && ch != 'v' && ch != 'r' && ch != '\r' && ch != '\n') {
                        tmp[ti++] = *p;
                    }
                    p++;
                }
            }
            tmp[ti] = '\0';
            if (*p == '}') p++;
            if (!is_ex) {
                if (idx == 0) {
                    snprintf(g_choice_prompt, sizeof(g_choice_prompt), "%s", tmp);
                } else if (idx >= 1 && idx <= WA_MAX_CHOICES) {
                    snprintf(g_choice_text[idx - 1], sizeof(g_choice_text[0]), "%s", tmp);
                    if (idx > g_choice_count) g_choice_count = idx;
                }
            } else {
                if (idx >= 0 && idx < WA_MAX_CHOICES) {
                    snprintf(g_choice_text[idx], sizeof(g_choice_text[0]), "%s", tmp);
                    if (idx + 1 > g_choice_count) g_choice_count = idx + 1;
                }
            }
        }
    } else if (strcmp(cmd, "setp") == 0) {
        int v = parse_int_arg(&p);
        g_setp = (v >= 0 && v < 18) ? v : 0;
    } else if (strcmp(cmd, "p") == 0) {
        /* p tone fade: 0x40baa0(tone, frames) - colour tone preset (night, dusk, sepia ...) */
        int v = parse_int_arg(&p);
        int frames = parse_int_arg(&p);
        g_setp = (v >= 0 && v < 18) ? v : 0;
        if (frames > 0 && !g_wa_scan) { wa_present(); wa_wait_ms_skippable((uint32_t)frames * 16u); }
    } else if (strcmp(cmd, "f") == 0) {
        /* f flash: 0x40ba00 - 0: brighten 0xe6 at once, 100 ms, back; 1: brighten 0xc8, fade back */
        int v = parse_int_arg(&p);
        if (!g_wa_scan) {
            wa_gfx_set_flash(v == 1 ? 0xc8 : 0xe6);
            wa_present();
            wa_wait_ms_skippable(v == 1 ? 48u : 100u);
            for (int k = 2; k >= 0; k--) {
                wa_gfx_set_flash((v == 1 ? 0xc8 : 0xe6) * k / 3);
                wa_present();
                wa_wait_ms_skippable(16u);
            }
        }
        wa_gfx_set_flash(0);
    } else if (strcmp(cmd, "q") == 0) {
        int v = parse_int_arg(&p);
        if (!g_wa_scan) quake(v);
    } else if (strcmp(cmd, "d") == 0) {
        /* 0x40c5c0 (its argument unused): renderer mode 2 about the centre out
         * to [0x440164] (1 ms) and back (2 ms), no palette move */
        (void)parse_int_arg(&p);
        if (!g_wa_scan) {
            int a = (int32_t)wa_x86_rd(0x440164u, 4);
            WaScrFx go = {0, 2, 320, 240, 0, 0, (int16_t)a, 1, -1}, back = {0, 2, 320, 240, 0, (int16_t)a, 0, 2, -1};
            scr_fx_run(&go, 0, 0);
            scr_fx_run(&back, 0, 0);
            compose_scene();
            wa_present();
        }
    } else if (strcmp(cmd, "event") == 0) {
        (void)parse_int_arg(&p);           /* 0x438be0 is an empty function */
    } else if (strcmp(cmd, "snow_wait") == 0 || strcmp(cmd, "rain_wait") == 0 ||
               strcmp(cmd, "snowex_wait") == 0) {
        /* 0x428e20 / 0x429700 / 0x429fe0: the wait is kept with the save [0x471390] */
        int v = parse_int_arg(&p);
        wa_fx_wait(cmd[1] == 'a' ? WA_FX_RAIN : cmd[4] == 'e' ? WA_FX_SNOWEX : WA_FX_SNOW, v < 0 ? 0 : v);
    } else if (strcmp(cmd, "m") == 0) {
        int v = parse_int_arg(&p);
        if (!g_wa_scan) sway(v);
    } else if (strcmp(cmd, "bgx") == 0 || strcmp(cmd, "bgy") == 0) {
        if (cmd[0] != 'm') close_window();   /* the m* forms keep the window (no 0x417e40) */
        /* bgx id [music]: 0x40ccd0 - change music if it differs, then the background */
        int id = parse_int_arg(&p);
        int mus = parse_int_arg(&p);
        if (mus >= 0 && mus != g_cur_mus) { wa_bgm_play(mus, 1); g_cur_mus = mus; }
        if (id >= 0 && id != g_bg_id) {   /* 0x40ccd0 changes the scene only when it differs */
            scene_out(g_bg_id > 0 ? 2 : 0, 2);
            scene_change("WABG.pak", "n2bg%04d.grp", "n2bg%04d.c16", id, 1, 2, 2);
        }
    } else if (strcmp(cmd, "posbg") == 0 || strcmp(cmd, "movebg") == 0) {
        /* posbg x y / movebg x y ms: the script gives the view position, the exe
         * stores the negated offset */
        int x = parse_int_arg(&p), y = parse_int_arg(&p);
        int t = cmd[0] == 'm' ? parse_int_arg(&p) : 0;
        move_bg(-x, -y, t > 0 ? t : 0);
        if (!g_wa_scan) { compose_scene(); wa_present(); }
    } else if (strcmp(cmd, "bgplace") == 0) {
        if (cmd[0] != 'm') close_window();   /* the m* forms keep the window (no 0x417e40) */
        /* bgplace a b c: bg 1000*a + place table[0x47175c] (0x444010) */
        int a = parse_int_arg(&p);
        int t1 = parse_int_arg(&p);
        int t2 = parse_int_arg(&p);
        g_bg_keep_off = (t1 == 0);
        if (a >= 0 && g_wa_exe_version == WA_VER_201) {
            wa_state_sync_to_raw();
            int32_t kind = (int32_t)wa_x86_rd(0x47175cu, 4);
            int32_t base = (int32_t)wa_x86_rd(0x444010u + 4u * (uint32_t)kind, 4);
            scene_change("WABG.pak", "n2bg%04d.grp", "n2bg%04d.c16", 1000 * a + base,
                         t1 < 0 ? 0 : t1, t2 < 0 ? 0 : t2, 2);
        }
    } else if (strcmp(cmd, "ton") == 0 || strcmp(cmd, "toff") == 0) {
        wa_tpanel_set(cmd[2] == 'n');   /* 0x41f840 */
    } else if (strcmp(cmd, "pon") == 0 || strcmp(cmd, "poff") == 0) {
        int v = parse_int_arg(&p);
        wa_panel_set(cmd[1] == 'o' && cmd[2] == 'n', v > 0);
    } else if (strcmp(cmd, "wait") == 0 || strcmp(cmd, "kwait") == 0) {
        int t = parse_int_arg(&p);
        if (t > 0) wa_wait_ms_skippable((uint32_t)t * 16u);
    } else if (strcmp(cmd, "snow_start") == 0 || strcmp(cmd, "rain_start") == 0 ||
               strcmp(cmd, "snowex_start") == 0) {
        /* 0x430fb5..: start mode wait */
        int kind = cmd[1] == 'a' ? WA_FX_RAIN : cmd[4] == 'e' ? WA_FX_SNOWEX : WA_FX_SNOW;
        int mode = parse_int_arg(&p), wait = parse_int_arg(&p);
        wa_fx_start(kind, mode < 0 ? 0 : mode, wait < 0 ? 0 : wait);
    } else if (strcmp(cmd, "snow") == 0 || strcmp(cmd, "rain") == 0 || strcmp(cmd, "snowex") == 0) {
        /* 0x43126d..: the bare forms start full, 0x42a020(1, 0) etc. */
        wa_fx_start(cmd[0] == 'r' ? WA_FX_RAIN : cmd[4] == 'e' ? WA_FX_SNOWEX : WA_FX_SNOW, 1, 0);
    } else if (strcmp(cmd, "snow_stop") == 0 || strcmp(cmd, "rain_stop") == 0 ||
               strcmp(cmd, "snowex_stop") == 0) {
        int mode = parse_int_arg(&p);
        wa_fx_stop(cmd[1] == 'a' ? WA_FX_RAIN : cmd[4] == 'e' ? WA_FX_SNOWEX : WA_FX_SNOW, mode < 0 ? 0 : mode);
    } else if (strcmp(cmd, "doki") == 0) {
        /* 0x4237b0: [0x471448] = n (0 when bare), so the panel face follows the
         * karma as well as the HP (0x423030); no shake */
        const char *q = p;
        while (*q == ' ') q++;
        int v = (*q >= '0' && *q <= '9') ? parse_int_arg(&p) : 0;
        wa_x86_wr(0x471448u, 4, (uint32_t)v);
        compose_scene();
        wa_present();
    } else if (strncmp(cmd, "ev_", 3) == 0 && g_wa_exe_version == WA_VER_201 && ev_exe(cmd, &p)) {
        /* handled by the original WhiteAlb.exe logic (see ev_exe) */
    } else if (strcmp(cmd, "ev_day_add") == 0 || strcmp(cmd, "ev_day_add_set") == 0) {
        int d = parse_int_arg(&p);
        if (d > 0) g_wa_state.game_day += d;
    } else if (strcmp(cmd, "ev_day_set") == 0) {
        int m = parse_int_arg(&p);
        int d = parse_int_arg(&p);
        if (m > 0) g_wa_state.game_month = m;
        if (d > 0) g_wa_state.game_day = d;
    } else if (strcmp(cmd, "settime") == 0) {
        int t = parse_int_arg(&p);
        if (t >= 0) g_wa_state.time_slot = t & 3;
    } else if (strcmp(cmd, "ev_hp_add") == 0) {
        int v = parse_int_arg(&p);
        if (v > 0) { g_wa_state.hp += v; if (g_wa_state.hp > 100) g_wa_state.hp = 100; }
    } else if (strcmp(cmd, "ev_hp_sub") == 0) {
        int v = parse_int_arg(&p);
        if (v > 0) { g_wa_state.hp -= v; if (g_wa_state.hp < 0) g_wa_state.hp = 0; }
    } else if (strcmp(cmd, "ev_hp_set") == 0) {
        int v = parse_int_arg(&p);
        if (v >= 0) g_wa_state.hp = v;
    } else if (strcmp(cmd, "ev_hp_half") == 0) {
        g_wa_state.hp /= 2;
    } else if (strcmp(cmd, "ev_krm_add") == 0) {
        int v = parse_int_arg(&p);
        g_wa_state.karma += (v >= 0 ? v : 1);
    } else if (strcmp(cmd, "ev_krm_sub") == 0) {
        int v = parse_int_arg(&p);
        g_wa_state.karma -= (v >= 0 ? v : 1);
    } else if (strcmp(cmd, "ev_krm_set") == 0) {
        int v = parse_int_arg(&p);
        if (v >= 0) g_wa_state.karma = v;
    } else if (strcmp(cmd, "ev_lie_add") == 0 || strcmp(cmd, "ev_krm_lie") == 0) {
        int v = parse_int_arg(&p);
        g_wa_state.lie_count += (v >= 0 ? v : 1);
    } else if (strcmp(cmd, "ev_lie_sub") == 0) {
        int v = parse_int_arg(&p);
        g_wa_state.lie_count -= (v >= 0 ? v : 1);
        if (g_wa_state.lie_count < 0) g_wa_state.lie_count = 0;
    } else if (strcmp(cmd, "ev_love_add") == 0 || strcmp(cmd, "ev_love_add_type") == 0) {
        int id = parse_int_arg(&p);
        int v  = parse_int_arg(&p);
        if (id >= 0 && id < 8) g_wa_state.love[id] += (v >= 0 ? v : 1);
        while (*p == ' ' || *p == '-' || (*p >= '0' && *p <= '9')) p++;
    } else if (strcmp(cmd, "ev_love_sub") == 0 || strcmp(cmd, "ev_love_sub_type") == 0) {
        int id = parse_int_arg(&p);
        int v  = parse_int_arg(&p);
        if (id >= 0 && id < 8) g_wa_state.love[id] -= (v >= 0 ? v : 1);
        while (*p == ' ' || *p == '-' || (*p >= '0' && *p <= '9')) p++;
    } else if (strcmp(cmd, "ev_exp_add") == 0) {
        int id = parse_int_arg(&p);
        int v  = parse_int_arg(&p);
        if (id >= 0 && id < 8) g_wa_state.exp[id] += (v >= 0 ? v : 1);
        while (*p == ' ' || *p == '-' || (*p >= '0' && *p <= '9')) p++;
    } else {
        wa_scan_note("mes-ignored", cmd);
        /* Consume numeric args for remaining SLG/effect commands */
        while (*p == ' ' || *p == '-' || (*p >= '0' && *p <= '9')) p++;
    }

    (void)quit_flag;
    /* p still inside argbuf: resume after the arguments; else the handler read on in the script */
    *pp = (p >= argbuf && p <= argbuf + sizeof(argbuf)) ? p_after : p;
}

static void push_backlog(void) {
    char combined[WA_LINE_BYTES];
    combined[0] = '\0';
    for (int i = 0; i < WA_MAX_LINES; i++) {
        if (g_lines[i][0] == '\0') continue;
        if (combined[0] != '\0') strncat(combined, " ", sizeof(combined) - strlen(combined) - 1);
        strncat(combined, g_lines[i], sizeof(combined) - strlen(combined) - 1);
    }
    if (combined[0] == '\0') return;
    if (g_backlog_count >= WA_BACKLOG_MAX) {
        memmove(&g_backlog[0], &g_backlog[1], sizeof(WaBacklogEntry) * (WA_BACKLOG_MAX - 1));
        g_backlog_count = WA_BACKLOG_MAX - 1;
    }
    snprintf(g_backlog[g_backlog_count].speaker, sizeof(g_backlog[0].speaker), "%s", g_speaker_sjis);
    snprintf(g_backlog[g_backlog_count].text, sizeof(g_backlog[0].text), "%s", combined);
    g_backlog_count++;
}

/* In-game menu (Esc / right click, WhiteAlb.exe strings 0x441610..0x441658). */
static const char *const k_menu_items[6] = {
    "\x89\xe6\x96\xca\x8f\xe3\x82\xcc\x82\xe0\x82\xcc\x82\xf0\x8f\xc1\x82\xb7" /* 画面上のものを消す */, "\x8c\xa9\x82\xbd\x95\xb6\x8f\xcd\x82\xf0\x91\xac\x82\xad" /* 見た文章を速く */, "\x83Z\x81[\x83u\x82\xb7\x82\xe9" /* セーブする */,
    "\x83\x8d\x81[\x83h\x82\xb7\x82\xe9" /* ロードする */, "\x83""A\x83\x8b\x83o\x83\x80\x92\xc7\x89\xc1" /* アルバム追加 */, "\x83^\x83""C\x83g\x83\x8b\x82\xc9\x96\xdf\x82\xe9" /* タイトルに戻る */,
};
#define WA_MENU_ITEMS 6
#define WA_MENU_Y0    128
#define WA_MENU_DY    48

static int menu_hit(int mx, int my) {
    for (int i = 0; i < WA_MENU_ITEMS; i++) {
        int len = wa_text_len(k_menu_items[i]);
        int x = (WA_SCREEN_W - len * 24) / 2, y = WA_MENU_Y0 + i * WA_MENU_DY;
        if (mx >= x && mx < x + len * 24 && my >= y && my < y + 26) return i;
    }
    return -1;
}

/* Runs the in-game menu. Returns 0 = resume, -2 = back to title / pending load, -1 = quit. */
static int run_game_menu(void) {
    g_menu_open = 1;
    g_menu_cursor = -1;
    int lmx = -1, lmy = -1;
    for (;;) {
        wa_present();
        WaInput in;
        wa_poll_input(&in);
        if (in.quit) { g_menu_open = 0; return -1; }
        if (in.key_cancel || in.mouse_right_click || in.key_menu) {
            g_menu_open = 0;
            wa_se_play_id(1);
            return 0;
        }
        if (in.key_up || in.key_down) {
            int d = in.key_up ? -1 : 1;
            g_menu_cursor = (g_menu_cursor < 0) ? (d > 0 ? 0 : WA_MENU_ITEMS - 1)
                                                : (g_menu_cursor + d + WA_MENU_ITEMS) % WA_MENU_ITEMS;
            wa_se_play_id(3);
        }
        int ok = in.key_ok && g_menu_cursor >= 0;
        if (in.mouse_x != lmx || in.mouse_y != lmy || in.mouse_left_click) {
            lmx = in.mouse_x; lmy = in.mouse_y;
            int h = menu_hit(in.mouse_x, in.mouse_y);
            if (h >= 0) {
                if (h != g_menu_cursor) wa_se_play_id(3);
                g_menu_cursor = h;
                if (in.mouse_left_click) ok = 1;
            }
        }
        if (!ok) { wa_sleep_ms(16); continue; }
        wa_se_play_id(0);
        g_menu_open = 0;
        switch (g_menu_cursor) {
        case 0: g_ui_hidden = 1; return 0;
        case 1: g_skip_read = 1; return 0;
        case 2: if (wa_sysui_save() == -2) return -1; return 0;
        case 3: {
            int slot = wa_sysui_pick_load();
            if (slot == -2) return -1;
            if (slot >= 0) { g_pending_load = slot; return -2; }
            return 0;
        }
        case 4: return 0; /* アルバム追加: album registration not implemented yet */
        default: return -2;
        }
    }
}

static int wait_for_click(void) {
    if (g_wa_scan) return 0;
    while (1) {
        WaInput in;
        wa_poll_input(&in);
        if (in.quit) return -1;

        /* Backlog mode */
        if (g_backlog_open) {
            if (in.key_backlog || in.key_cancel || in.mouse_right_click) {
                g_backlog_open = 0;
            } else if (in.key_up && g_backlog_scroll < g_backlog_count - 1) {
                g_backlog_scroll++;
            } else if (in.key_down && g_backlog_scroll > 0) {
                g_backlog_scroll--;
            }
            wa_present();
            wa_sleep_ms(16);
            continue;
        }

        /* 画面上のものを消す: any input brings the window back */
        if (g_ui_hidden) {
            if (in.key_ok || in.mouse_left_click || in.key_cancel || in.mouse_right_click) {
                g_ui_hidden = 0;
            }
            wa_present();
            wa_sleep_ms(16);
            continue;
        }

        if (in.key_cancel || in.mouse_right_click || in.key_menu) {
            g_skip_read = 0;
            int r = run_game_menu();
            if (r != 0) return r;
            continue;
        }

        if (in.key_backlog) {
            g_backlog_open = 1;
            g_backlog_scroll = 0;
            wa_present();
            wa_sleep_ms(16);
            continue;
        }

        if (g_skip_read) {
            if (in.mouse_left_click || in.key_ok) { g_skip_read = 0; continue; }
            wa_present();
            wa_sleep_ms(30);
            return 0;
        }

        if (in.key_skip || in.mouse_left_click || in.key_ok) return 0;
        wa_present();
        wa_sleep_ms(16);
    }
}

/* 0x418960: the prompt (choice 0) stays on the first line at (0x3c, 0x16a);
 * the choices go under it at (0x54, 0x184 + 0x1a * i). */
#define CHOICE_X 84
#define CHOICE_Y 388
static int choice_hit(int mx, int my) {
    for (int i = 0; i < g_choice_count; i++) {
        int len = wa_text_len(g_choice_text[i]);
        int y = CHOICE_Y + i * 26;
        if (mx >= CHOICE_X && mx < CHOICE_X + len * 24 && my >= y && my < y + 26) return i;
    }
    return -1;
}

static int run_choice_menu(void) {
    if (g_choice_count <= 0) return -1;
    if (g_wa_scan) {
        const char *texts[WA_MAX_CHOICES];
        for (int i = 0; i < g_choice_count; i++) texts[i] = g_choice_text[i];
        g_last_choice = wa_scan_pick_choice_text(g_choice_count, texts);
        if (getenv("WA_TRACE")) {
            fprintf(stderr, "[choice] day %d mes %d blk %d ->", g_wa_state.day_idx, g_wa_state.cur_mes, g_wa_state.cur_block);
            for (int i = 0; i < g_choice_count; i++)
                fprintf(stderr, " %s%s", i == g_last_choice ? "*" : "", g_choice_text[i]);
            fprintf(stderr, "\n");
        }
        g_choice_count = 0;
        return g_last_choice;
    }
    g_choice_active = 1;
    g_choice_sel = -1;
    g_skip_read = 0;
    int chosen_result = 0;
    int lmx = -1, lmy = -1;
    while (1) {
        wa_present();
        WaInput in;
        wa_poll_input(&in);
        if (in.quit) {
            g_choice_active = 0;
            g_choice_count = 0;
            return -2;
        }
        if (in.key_up || in.key_down) {
            int d = in.key_up ? -1 : 1;
            g_choice_sel = (g_choice_sel < 0) ? (d > 0 ? 0 : g_choice_count - 1)
                                              : (g_choice_sel + d + g_choice_count) % g_choice_count;
            wa_se_play_id(3);
        }
        int ok = in.key_ok && g_choice_sel >= 0;
        if (in.mouse_x != lmx || in.mouse_y != lmy || in.mouse_left_click) {
            lmx = in.mouse_x; lmy = in.mouse_y;
            int h = choice_hit(in.mouse_x, in.mouse_y);
            if (h >= 0) {
                if (h != g_choice_sel) wa_se_play_id(3);
                g_choice_sel = h;
                if (in.mouse_left_click) ok = 1;
            }
        }
        if (ok) {
            wa_se_play_id(0);
            chosen_result = g_choice_sel;
            break;
        }
        wa_sleep_ms(16);
    }
    g_choice_active = 0;
    g_choice_count = 0;
    g_last_choice = chosen_result;
    return chosen_result;
}

int wa_script_last_choice(void) {
    return g_last_choice;
}

/* 0x418870: set choice line `idx` (0 = prompt, 1.. = choices) from a "{s...e}" string. */
void wa_script_set_choice(int idx, const char *text) {
    char tmp[128];
    int ti = 0;
    for (const char *p = text; *p && ti < 126; ) {
        uint8_t ch = (uint8_t)*p;
        if (ch >= 0x81 && p[1]) { tmp[ti++] = *p++; tmp[ti++] = *p++; continue; }
        if (ch != '{' && ch != '}' && ch != 's' && ch != 'e' && ch != 'v' && ch != 'r' &&
            ch != '\r' && ch != '\n') tmp[ti++] = *p;
        p++;
    }
    tmp[ti] = '\0';
    if (idx == 0) {
        snprintf(g_choice_prompt, sizeof(g_choice_prompt), "%s", tmp);
    } else if (idx >= 1 && idx <= WA_MAX_CHOICES) {
        snprintf(g_choice_text[idx - 1], sizeof(g_choice_text[0]), "%s", tmp);
        if (idx > g_choice_count) g_choice_count = idx;
    }
}

int wa_script_run_pending_choice(void) {
    if (g_choice_count <= 0) return -1;
    return run_choice_menu();
}

void wa_script_clear_screen(void) {
    clear_text();
    clear_chars();
    g_speaker_sjis[0] = '\0';
    g_msg_visible = 0;
    g_waiting_click = 0;
    compose_scene();
    wa_present();
}

/* Date eyecatch between days (exe 0x406200): the screen goes black, WACA
 * n2ca<day>.grp is shown at (60,55) with its palette for a second, then black again. */
/* 0x405e50(x, y, ms_per_px): move the background offset to (x, y); with a time,
 * step along the line one pixel every `ms_per_px` ms (0x4337f0), redrawing as it goes. */
static void move_bg(int x, int y, int t) {
    int fx = g_bg_ox, fy = g_bg_oy;
    if (t > 0 && !g_wa_scan && !g_skip_read) {
        int dx = x - fx, dy = y - fy;
        int n = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
        uint32_t t0 = wa_ticks_ms();
        for (;;) {
            int k = (int)((wa_ticks_ms() - t0) / (uint32_t)t);
            if (k >= n) break;
            g_bg_ox = fx + (n ? dx * k / n : 0);
            g_bg_oy = fy + (n ? dy * k / n : 0);
            compose_scene();
            wa_present();
            WaInput in;
            wa_poll_input(&in);
            if (in.quit || in.key_skip) break;
            wa_sleep_ms(10);
        }
    }
    g_bg_ox = x;
    g_bg_oy = y;
    if (g_wa_exe_version == WA_VER_201) {
        wa_x86_wr(0x47133cu, 4, (uint32_t)x);
        wa_x86_wr(0x471334u, 4, (uint32_t)y);
    }
}

/* 0x417e40: close the message window if it is open (before a background change). */
static void close_window(void) {
    if (g_window_mode != 2 && g_msg_visible) {
        g_msg_visible = 0;
        if (!g_wa_scan) { compose_scene(); wa_present(); }
    }
}

void wa_script_close_window(void) { close_window(); }

void wa_script_show_text(int mes, int blk) {
    wa_script_run_mes_ex(mes, blk, 1, 3);   /* no 'k' in these blocks: runs to the end */
    g_msg_visible = 1;
}

void wa_script_clear_screen_text(void) {
    clear_text();
    g_msg_visible = 0;
    g_window_mode = 0;
}

/* 0x40ccd0(id, ...) without music: the day loop puts the room (2003) behind the schedule */
void wa_script_scene_bg(int id) {
    if (id == g_bg_id) return;
    close_window();
    /* 0x40ccd0(id, 2, 2, music): out to black if a picture is up, in from black */
    scene_out(g_bg_id > 0 ? 2 : 0, 2);
    scene_change("WABG.pak", "n2bg%04d.grp", "n2bg%04d.c16", id, 1, 2, 2);
}

/* 0x40cd70(2003, 2, mus): before the day-end gauge the scene goes out to the
 * black picture unless the room (2003) or black is up (0x404dc0(0, 2, 1, 2)),
 * and music other than `mus` fades down and stops (0x42b0f0(.., 1)). */
void wa_script_day_end_out(int mus) {
    if (g_bg_id != 2003 && g_bg_id != 0) {
        close_window();
        scene_change("WABG.pak", "n2bg%04d.grp", "n2bg%04d.c16", 0, 2, 1, 2);
    }
    if (g_cur_mus != -1 && g_cur_mus != mus) {
        if (wa_bgm_pos_ms() >= 0) {
            if (!g_wa_scan && !g_skip_read) {
                wa_bgm_fadeout(2700);
                wa_wait_ms_skippable(2700);
            }
            wa_bgm_stop();
        }
        g_cur_mus = -1;
    }
}

/* Day loop state 21 (0x4248c7): the window and the panel go, the scene goes out
 * to the black picture (0x404dc0(0, 2, 1, 2)), and the music is faded down and
 * stopped (0x42b0f0(.., 1): 0x42b310 lowers the volume about 2.7 s, waiting;
 * no fade while read text is skipped). */
void wa_script_night_out(void) {
    close_window();
    wa_panel_set(0, 0);
    if (g_bg_id != 0) scene_change("WABG.pak", "n2bg%04d.grp", "n2bg%04d.c16", 0, 2, 1, 2);
    if (wa_bgm_pos_ms() >= 0) {
        if (!g_wa_scan && !g_skip_read) {
            wa_bgm_fadeout(2700);
            wa_wait_ms_skippable(2700);
        }
        wa_bgm_stop();
    }
    g_cur_mus = -1;
}


/* 0x4259b0(wasys1.pak, n2pal%03d.c16, 0 / 1, 0): the system colours (0 black,
 * 1 white, ...) and 228..235; loaded when the title starts or loads a game
 * (0x423ead) and after each date card (0x4062dc). */
void wa_script_sys_palette(void) {
    wa_gfx_load_c16("WASYS1.pak", "n2pal000.c16", 0);
    wa_gfx_load_c16("WASYS1.pak", "n2pal001.c16", 0);
}

/* 0x406200: the date card between days. */
void wa_script_date_eyecatch(int day) {
    clear_text();
    clear_chars();
    g_speaker_sjis[0] = '\0';
    g_msg_visible = 0;
    g_waiting_click = 0;
    g_setp = 0;
    if (g_wa_scan) {
        free(g_bg_grp); g_bg_grp = NULL; g_bg_sz = 0;
        g_bg_id = -1;
        return;
    }
    wa_script_sync_tone();
    scene_out(3, 1);                          /* 0x404dc0(9999, 3, 0, 1, 0): out to white */
    char grp[32], c16[32];
    snprintf(grp, sizeof(grp), "n2ca%03d.grp", day);
    snprintf(c16, sizeof(c16), "n2ca%03d.c16", day);
    size_t sz = 0;
    uint8_t *img = wa_pak_load("WACA.pak", grp, &sz);
    if (img) {
        wa_gfx_load_c16("WACA.pak", c16, 0);
        /* the card is a sprite at (0x3c, 0x37) over the white screen (0x406235) */
        free(g_bg_grp);
        g_bg_grp = img; g_bg_sz = sz; g_bg_ox = 60; g_bg_oy = 55;
        g_scr_cleared = 1; g_scr_colour = 1;
        scr_fx_run(scr_find(k_scr_in, 39), 1, 0);    /* in 0x27: shrinks in from white */
        if (!g_skip_read) wa_wait_ms_skippable(1000);   /* 0x424e30, not while [0x4712fc] skips read text */
        scr_fx_run(scr_find(k_scr_out, 39), 1, 1);   /* out 0x27: grows out into white */
        free(g_bg_grp); g_bg_grp = NULL; g_bg_sz = 0; g_bg_ox = g_bg_oy = 0;
        memset(g_wa_fb, 1, sizeof(g_wa_fb));
        g_scr_cleared = 1;
        g_scr_colour = 1;
    }
    wa_script_sys_palette();
    wa_gfx_load_c16("WASYS1.pak", "n2mw000.c16", 0);
    /* 0x404dc0(1, 0, 1, 1, 0): the white picture n2bg0001, cut */
    scene_change("WABG.pak", "n2bg%04d.grp", "n2bg%04d.c16", 1, 0, 1, 1);
}

#define WA_CHAR_MS_DEFAULT 18
static int g_char_ms = WA_CHAR_MS_DEFAULT;   /* per-character delay, set by w[N] */
static int g_instant = 0;                    /* s ... e: draw without per-character delay */

/* Decimal digits after a control character (0x42ee10). Returns 1 if any were read. */
static int parse_digits(const char **pp, const char *end, int *out) {
    const char *p = *pp;
    int v = 0, n = 0;
    while (p < end && *p >= '0' && *p <= '9') { v = v * 10 + (*p - '0'); p++; n++; }
    *pp = p;
    *out = v;
    return n > 0;
}

/* Run the exe's escape expander 0x431ad0(src, out, &has_out) on the text after '%'.
 * Returns the bytes consumed; out is empty when the escape prints nothing. */
#define ESC_SRC_VA 0x00600000u
#define ESC_OUT_VA 0x00600100u
#define ESC_FLG_VA 0x00600200u
static int expand_escape(const char *src, const char *end, char *out, size_t cap) {
    out[0] = '\0';
    size_t n = (size_t)(end - src);
    if (n > 32) n = 32;
    for (size_t i = 0; i < 40; i++) wa_x86_wr(ESC_SRC_VA + (uint32_t)i, 1, i < n ? (uint8_t)src[i] : 0);
    for (uint32_t i = 0; i < 64; i++) wa_x86_wr(ESC_OUT_VA + i, 1, 0);
    wa_x86_wr(ESC_FLG_VA, 4, 0);
    int32_t used = wa_x86_call(0x431ad0u, 3, (int32_t)ESC_SRC_VA, (int32_t)ESC_OUT_VA, (int32_t)ESC_FLG_VA);
    if (wa_x86_rd(ESC_FLG_VA, 4)) {
        size_t k = 0;
        while (k + 1 < cap && k < 63) {
            char ch = (char)wa_x86_rd(ESC_OUT_VA + (uint32_t)k, 1);
            if (!ch) break;
            out[k++] = ch;
        }
        out[k] = '\0';
    }
    if (g_wa_scan) {
        char key[12];
        size_t m = (size_t)(used > 0 && used < 10 ? used : 1);
        if (m > n) m = n;
        key[0] = '%';
        memcpy(key + 1, src, m);
        key[m + 1] = '\0';
        wa_scan_note(out[0] ? "mes-escape-ok" : "mes-escape-empty", key);
    }
    return (used > 0 && (size_t)used <= n) ? (int)used : 0;
}

int wa_script_run_mes_ex(int mes_id, int block_id, int stop_after_waits, int window_mode) {
    char mes_name[32];
    snprintf(mes_name, sizeof(mes_name), "n2mes%03d.mes", mes_id);
    size_t sz = 0;
    uint8_t *mes = wa_pak_load("WAMES.pak", mes_name, &sz);
    if (!mes || sz < 8) {
        wa_scan_note("asset-missing", mes_name);
        free(mes);
        return -1;
    }

    uint32_t count = rd_u32(mes + 0);
    if ((uint32_t)block_id >= count || 4u + (size_t)count * 4u > sz) {
        free(mes);
        return -1;
    }

    uint32_t base = 4u + count * 4u;
    uint32_t off0 = rd_u32(mes + 4u + (uint32_t)block_id * 4u);
    uint32_t off1 = ((uint32_t)block_id + 1u < count)
                        ? rd_u32(mes + 4u + ((uint32_t)block_id + 1u) * 4u)
                        : (uint32_t)(sz - base);
    if (base + off0 >= sz) { free(mes); return -1; }
    if (base + off1 > sz) off1 = (uint32_t)(sz - base);

    const char *p = (const char *)(mes + base + off0);
    const char *end = (const char *)(mes + base + off1);

    clear_text();
    g_speaker_sjis[0] = '\0';
    g_window_mode = window_mode;
    if (window_mode == 2) g_msg_visible = 1;
    g_waiting_click = 0;
    g_choice_active = 0;
    g_choice_count  = 0;
    g_choice_sel    = 0;
    g_choice_prompt[0] = '\0';
    int waits_hit = 0;
    int quit_flag = 0;
    int ret_title = 0;
    g_instant = 0;
    g_cur_color = 1;

    while (p < end && *p && !quit_flag && !ret_title) {
        uint8_t c = (uint8_t)*p;
        if (c == '{') {
            if (p + 1 < end && p[1] == 'a') {
                g_window_mode = 2;
                g_msg_visible = 1;
                clear_text();
                p += 2;
            } else {
                p++;
            }
        } else if (c == '}') {
            break;
        } else if (c == '#') {
            p++;
            handle_command(&p, &quit_flag);
        } else if (c == '%' && g_wa_exe_version == WA_VER_201) {
            /* %N / %F / %DAY / %PRODAY / %MDW / %PMDW: the exe's own expander (0x431ad0) */
            char out[64];
            int used = expand_escape(p + 1, end, out, sizeof(out));
            if (out[0]) append_sjis_bytes(out, strlen(out));
            p += 1 + used;
        } else if (c == '$') {
            append_sjis_bytes(g_wa_state.protag_name, strlen(g_wa_state.protag_name));
            p++;
        } else if (c == 'k') {
            p++;
            g_waiting_click = 1;
            wa_present();
            waits_hit++;
            if (stop_after_waits > 0) {
                if (waits_hit >= stop_after_waits) {
                    g_waiting_click = 0;
                    break;
                }
            } else {
                int wr = wait_for_click();
                g_waiting_click = 0;
                if (wr == -2) { ret_title = 1; break; }
                if (wr < 0)   { quit_flag = 1; break; }
            }
            g_waiting_click = 0;
        } else if (c == 'o') {
            p++;
            push_backlog();
            clear_text();
        } else if (c == 'r') {
            p++;
            int max_lines = (g_window_mode == 2) ? WA_NOVEL_LINES : WA_BOTTOM_LINES;
            if (g_cur_line + 1 < max_lines) g_cur_line++;
        } else if (c == 'w') {
            /* w[N]: character speed (N, or the window default) */
            p++;
            int n = 0;
            g_char_ms = parse_digits(&p, end, &n) ? n : WA_CHAR_MS_DEFAULT;
            /* the exe yields here and comes back one character-time later: "w1000w50" pauses 1 s */
            if (n > 0 && stop_after_waits <= 0 && !g_instant && !g_skip_read) {
                wa_present();
                wa_wait_ms_skippable((uint32_t)n);
            }
        } else if (c == 't') {
            /* tN: wait N ms */
            p++;
            int n = 0;
            if (parse_digits(&p, end, &n) && n > 0 && stop_after_waits <= 0 && !g_instant) {
                wa_present();
                wa_wait_ms_skippable((uint32_t)n);
            }
        } else if (c == 'c' || c == 'b' || c == 'f' || c == 'x' || c == 'y' || c == 'z' || c == 'j') {
            /* cN text colour, bN shadow colour, fN font size, x/y position, zN glyph, jN indent */
            p++;
            int n = 0, has = parse_digits(&p, end, &n);
            if (c == 'c') {
                char esc[3] = { WA_TEXT_COLOR_ESC, (char)((has && n > 0 && n < 256) ? n : 1), 0 };
                append_sjis_bytes(esc, 2);
            } else if (c == 'j') {
                for (int k = 0; k < (has ? n : 1) && k < 40; k++) append_sjis_bytes("\x81\x40", 2);
            }
        } else if (c == 's') {           /* s ... e: show instantly */
            p++;
            g_instant = 1;
        } else if (c == 'e') {
            p++;
            g_instant = 0;
        } else if (c == 'i') {           /* i: flush now */
            p++;
            if (stop_after_waits <= 0) wa_present();
        } else if (c == 'h' || c == 'd' || c == 'u' || c == 'q' || c == 'a') {
            /* clear the window (a/h/d/u: new page; q: back to the top-left) */
            p++;
            push_backlog();
            clear_text();
        } else if (c == 'g' || c == 'n' || c == 'v' || c == ' ' || c == '\r' || c == '\n') {
            p++;
        } else if (c >= 0x81 && p + 1 < end) {
            /* 2-byte Shift-JIS character */
            append_sjis_bytes(p, 2);
            p += 2;
            if (stop_after_waits <= 0) {
                WaInput in;
                wa_poll_input(&in);
                if (in.quit) { quit_flag = 1; break; }
                if (!in.key_skip && !g_skip_read && !g_instant && g_char_ms > 0) {
                    wa_present();
                    wa_sleep_ms((uint32_t)g_char_ms);
                }
            }
        } else {
            /* Single-byte ASCII or half-width katakana */
            if (g_wa_scan && c > 0x20 && c < 0x7f) {
                char k[12];
                if (c == '%') {
                    int n = 1;
                    while (n < 7 && p + n < end && isalnum((unsigned char)p[n])) n++;
                    if (p[1] == 'F' && n > 2) n = 2;
                    memcpy(k, p, (size_t)n); k[n] = '\0';
                    wa_scan_note("mes-escape", k);
                } else {
                    k[0] = (char)c; k[1] = '\0';
                    wa_scan_note("mes-ascii-printed", k);
                }
            }
            if (c >= 0x20) append_sjis_bytes(p, 1);
            p++;
        }
    }

    /* If the block ended with #selmess/#selmessex choices, run interactive selection */
    if (!quit_flag && !ret_title && g_choice_count > 0 && stop_after_waits <= 0) {
        int rc = run_choice_menu();
        if (rc == -2) quit_flag = 1;
    }

    if (stop_after_waits <= 0) {
        wa_present();
    }
    free(mes);
    if (quit_flag) return -1;
    if (ret_title) return 1;
    return 0;
}

int wa_script_run_mes(int mes_id, int block_id, int stop_after_waits) {
    return wa_script_run_mes_ex(mes_id, block_id, stop_after_waits, 0);
}

static void blend_rect(uint32_t *argb, int x0, int y0, int w, int h,
                       uint8_t r, uint8_t g, uint8_t b, uint8_t alpha) {
    uint32_t inv = 255u - alpha;
    for (int y = y0; y < y0 + h; y++) {
        if (y < 0 || y >= WA_SCREEN_H) continue;
        for (int x = x0; x < x0 + w; x++) {
            if (x < 0 || x >= WA_SCREEN_W) continue;
            uint32_t dst = argb[y * WA_SCREEN_W + x];
            uint32_t dr = ((dst >> 16) & 0xFFu);
            uint32_t dg = ((dst >> 8)  & 0xFFu);
            uint32_t db = (dst & 0xFFu);
            uint32_t nr = (r * alpha + dr * inv) / 255u;
            uint32_t ng = (g * alpha + dg * inv) / 255u;
            uint32_t nb = (b * alpha + db * inv) / 255u;
            argb[y * WA_SCREEN_W + x] = 0xFF000000u | (nr << 16) | (ng << 8) | nb;
        }
    }
}

/* Generic GAD frame blit through the system/window palette (g_mw_pal). */
static void blit_gad_pal(uint32_t *argb, const uint8_t *gad, size_t gad_sz, uint32_t frame,
                         int dst_x, int dst_y) {
    if (!gad || !g_mw_pal_ready) return;
    size_t fsz = 0;
    const uint8_t *f = wa_gad_get_frame(gad, gad_sz, frame, &fsz);
    if (!f || fsz < 4) return;
    int w = (int)rd_u16(f + 0);
    int h = (int)rd_u16(f + 2);
    if (w <= 0 || h <= 0 || fsz < 4u + (size_t)w * (size_t)h) return;
    const uint8_t *pix = f + 4;
    for (int y = 0; y < h; y++) {
        int dy = dst_y + y;
        if (dy < 0 || dy >= WA_SCREEN_H) continue;
        uint32_t *row = argb + dy * WA_SCREEN_W;
        for (int x = 0; x < w; x++) {
            int dx = dst_x + x;
            if (dx < 0 || dx >= WA_SCREEN_W) continue;
            uint8_t idx = pix[y * w + x];
            if (idx == 0) continue;
            WaPalEntry c = g_mw_pal[idx];
            row[dx] = 0xFF000000u | ((uint32_t)c.r << 16) | ((uint32_t)c.g << 8) | (uint32_t)c.b;
        }
    }
}

/* Message window body: 0x4337b0 rows of 0x433550 through the table 0x4689a0
 * built by 0x437c00(table, 0xe4, 8). Each colour's luminance L = 30R+59G+11B
 * (0x437990) gives s = L / (25500 / 29); s >= 29 is the top step, otherwise
 * step s >> 2 with the next step on (s & 3) of the 2x2 cells (y&1, x&1). */
static void mw_dither_body(uint32_t *argb, int x0, int y0, int x1, int y1) {
    static const uint8_t k_up[4][4] = {   /* [s & 3][(y&1)*2 + (x&1)] */
        { 0, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 1, 1, 0 }, { 1, 1, 1, 0 },
    };
    uint32_t ramp[8];   /* the 8 window colours 0xe4..0xeb: (16,16,139) .. (82,82,242) */
    for (int k = 0; k < 8; k++) {
        uint32_t rg = 16u + (uint32_t)(k * 66 / 7);
        uint32_t b  = 139u + (uint32_t)(k * 103 / 7);
        ramp[k] = 0xFF000000u | (rg << 16) | (rg << 8) | b;
    }
    const int div = 25500 / 29;
    for (int y = y0; y <= y1; y++) {
        if (y < 0 || y >= WA_SCREEN_H) continue;
        uint32_t *row = argb + y * WA_SCREEN_W;
        for (int x = x0; x <= x1; x++) {
            if (x < 0 || x >= WA_SCREEN_W) continue;
            uint32_t c = row[x];
            int lum = (int)(((c >> 16) & 0xFFu) * 30u + ((c >> 8) & 0xFFu) * 59u + (c & 0xFFu) * 11u);
            int st = lum / div, lev;
            if (st >= 29) lev = 7;
            else lev = (st >> 2) + k_up[st & 3][(y & 1) * 2 + (x & 1)];
            row[x] = ramp[lev];
        }
    }
}

static void blit_mw_gad_frame(uint32_t *argb, uint32_t frame, int dst_x, int dst_y) {
    blit_gad_pal(argb, g_mw_gad, g_mw_sz, frame, dst_x, dst_y);
}

/* Key-wait cursor: WASYS1.pak:n2cur000.gad, 30 frames of 24x24, ~66 ms per frame,
 * drawn in the next character cell. */
static void draw_wait_cursor(uint32_t *argb, int x, int y) {
    if (!g_cur_gad) return;
    uint32_t n = wa_gad_frame_count(g_cur_gad, g_cur_sz);
    if (n == 0) return;
    uint32_t frame = (wa_ticks_ms() / 66u) % n;
    blit_gad_pal(argb, g_cur_gad, g_cur_sz, frame, x, y);
}

static int g_room_dim;   /* schedule: the room's colours 0x24..0xb3 at tone 150 (0x421ae0) */
void wa_script_set_room_dim(int on) { g_room_dim = on; }

void wa_script_sync_tone(void) {
    if (g_room_dim) {
        wa_gfx_set_setp(0, 36);
        wa_gfx_set_darken_range(0x96, 0x24, 0x24 + 0x90 - 1);
        return;
    }
    if (wa_sysui_active()) {
        wa_gfx_set_setp(0, 36);
        wa_gfx_set_darken(0, 6);
        return;
    }
    wa_gfx_set_setp(g_setp, 36);
    int dark = g_menu_open || (g_window_mode == 2 && g_msg_visible && !g_ui_hidden);
    wa_gfx_set_darken(dark ? 150 : 0, 6);
}

void wa_script_reset_view(void) {
    g_setp = 0;
    g_msg_visible = 0;
    g_window_mode = 0;
    g_menu_open = 0;
    g_ui_hidden = 0;
    g_skip_read = 0;
    g_choice_active = 0;
    g_choice_count = 0;
    g_waiting_click = 0;
    clear_text();
    g_speaker_sjis[0] = '\0';
    wa_script_sync_tone();
}

int wa_script_take_pending_load(void) {
    int s = g_pending_load;
    g_pending_load = -1;
    return s;
}

static void draw_text_line(uint32_t *argb, int x, int y, int pitch, const char *s, uint32_t col) {
    wa_text_draw(argb, WA_SCREEN_W, WA_SCREEN_H, x, y, s, -1, 24, pitch, col, 0xFF000000u);
}

void wa_script_draw_overlay(uint32_t *argb) {
    if (!argb) return;

    if (wa_sysui_draw(argb)) return;

    /* 画面上のものを消す: background only */
    if (g_ui_hidden && !g_backlog_open && !g_menu_open) {
        wa_eve_draw_overlay(argb);
        return;
    }

    /* Backlog overlay */
    if (g_backlog_open) {
        blend_rect(argb, 0, 0, WA_SCREEN_W, WA_SCREEN_H, 0, 0, 0, 150);
        int shown = 0;
        int start = g_backlog_count - 1 - g_backlog_scroll;
        for (int i = start; i >= 0 && shown < 7; i--, shown++) {
            int ry = 400 - shown * 60;
            if (g_backlog[i].speaker[0])
                draw_text_line(argb, 26, ry, 24, g_backlog[i].speaker, 0xFFFFFF71u);
            wa_text_draw(argb, WA_SCREEN_W, WA_SCREEN_H, 26, ry + 28, g_backlog[i].text, 25,
                         24, 24, 0xFFFFFFFFu, 0xFF000000u);
        }
        return;
    }

    /* In-game menu: window hidden, background darkened (tone 150), items centred */
    if (g_menu_open) {
        for (int i = 0; i < WA_MENU_ITEMS; i++) {
            const char *s = k_menu_items[i];
            int x = (WA_SCREEN_W - wa_text_len(s) * 24) / 2;
            draw_text_line(argb, x, WA_MENU_Y0 + i * WA_MENU_DY, 24, s,
                           i == g_menu_cursor ? 0xFFFF7D7Du : 0xFFFFFFFFu);
        }
        return;
    }

    /* Heroine panel (#ton) */
    wa_tpanel_draw(argb);

    /* Date + HP panel (#pon) */
    wa_panel_draw(argb);

    int show_choices = g_choice_active && g_choice_count > 0;

    if (g_msg_visible || show_choices) {
        int cur_x = -1, cur_y = -1;
        if (g_window_mode == 2) {
            /* Full-screen novel mode ({a): text at (26,30), 28px pitch, 30px lines */
            for (int i = 0; i < WA_NOVEL_LINES; i++) {
                int ly = 30 + i * 30;
                if (g_lines[i][0] != '\0')
                    draw_text_line(argb, 26, ly, 28, g_lines[i], 0xFFFFFFFFu);
                if (i == g_cur_line) { cur_x = 26 + g_line_cols[i] * 14; cur_y = ly; }
            }
        } else if (g_window_mode == 3) {
            /* Schedule help window (0x4207c0): a framed box across the screen, no buttons.
             * Frame lines light / white / light from (13,365) to (626,466), the body
             * dithered like the message window, text at (24,376) with 24 px lines. */
            static const uint32_t k_edge[3] = { 0xFF8D94F2u, 0xFFFFFFFFu, 0xFF8D94F2u };
            mw_dither_body(argb, 16, 368, 624, 464);
            for (int k = 0; k < 3; k++) {
                int x0 = 13 + k, x1 = 626 - k, y0 = 365 + k, y1 = 466 - k;
                for (int x = x0; x <= x1; x++) {
                    argb[y0 * WA_SCREEN_W + x] = k_edge[k];
                    argb[y1 * WA_SCREEN_W + x] = k_edge[k];
                }
                for (int y = y0; y <= y1; y++) {
                    argb[y * WA_SCREEN_W + x0] = k_edge[k];
                    argb[y * WA_SCREEN_W + x1] = k_edge[k];
                }
            }
            for (int i = 0; i < WA_BOTTOM_LINES; i++)
                if (g_lines[i][0] != '\0')
                    draw_text_line(argb, 24, 376 + i * 24, 24, g_lines[i], 0xFFFFFFFFu);
        } else {
            /* Bottom message window (n2mw000.gad), text at (60,362) 24px pitch, 26px lines */
            if (g_mw_gad && g_mw_pal_ready) {
                mw_dither_body(argb, 52, 358, 589, 466);
                int mode = g_speaker_sjis[0] == '\0' ? 0 : g_mw_tail ? 2 : 1;
                if (mode == 1) mw_dither_body(argb, 51, 317, 209, 346);
                else if (mode == 2)   /* 0x4181d5: the balloon's 24 strips */
                    for (uint32_t k = 0; k < 24; k++)
                        mw_dither_body(argb, 0x61 + (int)wa_x86_rd(0x441398u + 4u * k, 4),
                                       0x14e + (int)wa_x86_rd(0x441458u + 4u * k, 4),
                                       0x61 + (int)wa_x86_rd(0x4413f8u + 4u * k, 4),
                                       0x14e + (int)wa_x86_rd(0x4414b8u + 4u * k, 4));
                blit_mw_gad_frame(argb, 0u, 8,   353);
                blit_mw_gad_frame(argb, 1u, 588, 353);
                blit_mw_gad_frame(argb, 2u, 214, 353);
                blit_mw_gad_frame(argb, 3u, 52,  467);
                blit_mw_gad_frame(argb, 4u + (uint32_t)mode, 48, 313);   /* 0x4182a6 */
                blit_mw_gad_frame(argb, 7u,  13,  358);
                blit_mw_gad_frame(argb, 11u, 13,  415);
                blit_mw_gad_frame(argb, 15u, 593, 358);
            }
            if (g_speaker_sjis[0] != '\0' && !g_mw_tail)
                draw_text_line(argb, 60, 319, 24, g_speaker_sjis, 0xFFFFFFFFu);
            if (!show_choices) {
                for (int i = 0; i < WA_BOTTOM_LINES; i++) {
                    int ly = 362 + i * 26;
                    if (g_lines[i][0] != '\0')
                        draw_text_line(argb, 60, ly, 24, g_lines[i], 0xFFFFFFFFu);
                    if (i == g_cur_line) { cur_x = 60 + g_line_cols[i] * 12; cur_y = ly; }
                }
            }
        }

        if (show_choices) {
            if (g_choice_prompt[0]) draw_text_line(argb, 60, 362, 24, g_choice_prompt, 0xFFFFFFFFu);
            for (int i = 0; i < g_choice_count; i++)
                draw_text_line(argb, CHOICE_X, CHOICE_Y + i * 26, 24, g_choice_text[i],
                               i == g_choice_sel ? 0xFFFF7D7Du : 0xFFFFFFFFu);
        } else if (g_waiting_click && cur_y >= 0) {
            draw_wait_cursor(argb, cur_x, cur_y);
        }
    }

    wa_eve_draw_overlay(argb);
}
