/* Parameter panel shown by MES #pon / #poff (exe 0x423600 slide, 0x4231a0 draw,
 * 0x422ea0 load, 0x423030 face state, 0x423360 animation, 0x423130 HP colour).
 *
 * Top-left: today's date picture (WADAT n2dat<day>.grp); below it the HP gauge
 * (WAPAR n2par000 frames 0/1), a bar of up to 96 lines whose colour comes from
 * n2pal003.c16 by HP, the protagonist's face (n2par<id>, chosen by HP and karma)
 * and a heart (n2par001). Layout and animation tables are read from the user's
 * WhiteAlb.exe .data at run time.
 */
#include "panel.h"
#include "game_state.h"
#include "gfx.h"
#include "scan.h"
#include "exe_data.h"
#include "wa.h"
#include "x86_logic.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VA_PANEL_ON 0x471444u   /* save +0xe4: panel shown */
#define VA_PANEL_KRM 0x471448u  /* save +0xe8: face also reflects karma */
#define VA_HP       0x47174cu
#define VA_KARMA    0x471750u
#define VA_DAY      0x47198cu

static uint8_t *g_par0, *g_par1, *g_face, *g_date;
static size_t   g_par0_sz, g_par1_sz, g_face_sz, g_date_sz;
static int      g_face_id = -1, g_date_day = -1;
static uint8_t  g_hp_pal[256][3];
static int      g_hp_pal_ok = 0;
static int      g_slide_date = 0, g_slide_hp = 0;   /* 0 = in place, -200 = off screen */
static int      g_anim_a = 0, g_anim_b = 0;
static uint32_t g_anim_t = 0;

static int32_t rdi(uint32_t va) { return (int32_t)wa_x86_rd(va, 4); }

static int panel_on(void) { return rdi(VA_PANEL_ON) != 0; }

static void load_assets(void) {
    if (!g_par0) g_par0 = wa_pak_load("WAPAR.pak", "n2par000.gad", &g_par0_sz);
    if (!g_par1) g_par1 = wa_pak_load("WAPAR.pak", "n2par001.gad", &g_par1_sz);
    if (!g_hp_pal_ok) {
        size_t sz = 0;
        uint8_t *c = wa_pak_load("WASYS1.pak", "n2pal003.c16", &sz);
        if (c && sz >= 2) {
            /* 0x423130 indexes the raw entries: entry k is { idx, b, g, r } at 2 + 4k */
            int n = c[0] | (c[1] << 8);
            for (int k = 0; k < n && k < 256 && 2u + 4u * (size_t)k + 3u < sz; k++) {
                g_hp_pal[k][0] = c[2 + 4 * k + 3];
                g_hp_pal[k][1] = c[2 + 4 * k + 2];
                g_hp_pal[k][2] = c[2 + 4 * k + 1];
            }
            g_hp_pal_ok = 1;
        }
        free(c);
    }
    int day = rdi(VA_DAY);
    if (day != g_date_day) {
        char name[32];
        free(g_date);
        snprintf(name, sizeof(name), "n2dat%03d.grp", day);
        g_date = wa_pak_load("WADAT.pak", name, &g_date_sz);
        g_date_day = day;
    }
}

/* 0x423030: face / heart animation set from HP (and karma when 0x471448 is set). */
static int face_state(void) {
    int hp = rdi(VA_HP), s = 0;
    if (rdi(VA_PANEL_KRM)) {
        int k = rdi(VA_KARMA);
        s = k < 0x32 ? 1 : (k < 0x46 ? 2 : 3);
    }
    int q = 3 - hp / 25;
    if (q < 0) q = 0;
    return s + q * 4;
}

static void blit(uint32_t *argb, const uint8_t *img, size_t sz, int gad, int frame, int x, int y) {
    if (!img) return;
    const uint8_t *g = img;
    size_t fsz = sz;
    if (gad) {
        g = wa_gad_get_frame(img, sz, (uint32_t)frame, &fsz);
        if (!g) return;
    }
    if (fsz < 4) return;
    int w = g[0] | (g[1] << 8), h = g[2] | (g[3] << 8);
    if ((size_t)w * (size_t)h + 4u > fsz) return;
    for (int j = 0; j < h; j++) {
        int dy = y + j;
        if (dy < 0 || dy >= WA_SCREEN_H) continue;
        for (int i = 0; i < w; i++) {
            int dx = x + i;
            if (dx < 0 || dx >= WA_SCREEN_W) continue;
            uint8_t c = g[4 + j * w + i];
            if (!c) continue;
            const WaPalEntry *p = &g_wa_pal_cur[c];
            argb[dy * WA_SCREEN_W + dx] = 0xFF000000u | ((uint32_t)p->r << 16) | ((uint32_t)p->g << 8) | p->b;
        }
    }
}

static void animate(void) {
    uint32_t now = wa_ticks_ms();
    if (now - g_anim_t < 0x46) return;   /* 0x423360: every 70 ms */
    g_anim_t = now;
    int s = face_state();
    int len_face = rdi(0x442ad0u + 4u * (uint32_t)s), len_heart = rdi(0x442df0u + 4u * (uint32_t)s);
    if (len_face > 0 && ++g_anim_a >= len_face) g_anim_a = 0;
    if (len_heart > 0 && ++g_anim_b >= len_heart) g_anim_b = 0;
}

void wa_panel_draw(uint32_t *argb) {
    if (g_wa_exe_version != WA_VER_201 || !panel_on()) return;
    load_assets();
    animate();

    int s = face_state();
    int face_id = rdi(0x443170u + 4u * (uint32_t)s);
    if (face_id != g_face_id) {
        char name[32];
        free(g_face);
        snprintf(name, sizeof(name), "n2par%03d.gad", face_id);
        g_face = wa_pak_load("WAPAR.pak", name, &g_face_sz);
        g_face_id = face_id;
    }

    blit(argb, g_date, g_date_sz, 0, 0, 10 + g_slide_date, 20);

    int sx = g_slide_hp, sy = 0;
    blit(argb, g_par0, g_par0_sz, 1, 1, 0x22 + sx, 0xa8 + sy);

    /* HP bar: HP*96/99 lines, line i spans table 0x442e70[i]..0x442ff0[i] at y 0x107-i */
    int hp = rdi(VA_HP);
    if (hp < 0) hp = 0;
    if (hp > 99) hp = 99;
    int n = hp * 96 / 99;
    int k = (99 - hp) / 5;
    uint32_t col = 0xFF000000u | ((uint32_t)g_hp_pal[k][0] << 16) | ((uint32_t)g_hp_pal[k][1] << 8) | g_hp_pal[k][2];
    for (int i = 0; i < n; i++) {
        int y = 0x107 - i + sy;
        int x0 = rdi(0x442e70u + 4u * (uint32_t)i) + sx + 0x22;
        int x1 = rdi(0x442ff0u + 4u * (uint32_t)i) + sx + 0x22;
        if (y < 0 || y >= WA_SCREEN_H) continue;
        for (int x = x0; x <= x1; x++)
            if (x >= 0 && x < WA_SCREEN_W) argb[y * WA_SCREEN_W + x] = col;
    }

    blit(argb, g_par0, g_par0_sz, 1, 0, 0x10 + sx, 0x96 + sy);

    uint32_t face_list = (uint32_t)rdi(0x442b10u + 4u * (uint32_t)s);
    uint32_t heart_list = (uint32_t)rdi(0x442e30u + 4u * (uint32_t)s);
    int ff = face_list ? rdi(face_list + 4u * (uint32_t)g_anim_a) : 0;
    int hf = heart_list ? rdi(heart_list + 4u * (uint32_t)g_anim_b) : 0;
    blit(argb, g_face, g_face_sz, 1, ff,
         sx + rdi(0x4425c0u + 4u * (uint32_t)face_id), sy + rdi(0x442600u + 4u * (uint32_t)face_id));
    blit(argb, g_par1, g_par1_sz, 1, hf, sx + 0x5b, sy + 0x87);
}

/* #pon / #poff: 0x423600 slides the date in, then the gauge (each 200 px at 2 px/ms
 * with the gauge 150 ms behind); off reverses it. `instant` skips the slide. */
void wa_panel_set(int on, int instant) {
    on = on ? 1 : 0;
    if (g_wa_exe_version != WA_VER_201) return;
    int was = panel_on();
    wa_x86_wr(VA_PANEL_ON, 4, (uint32_t)on);
    wa_state_sync_from_raw();
    g_slide_date = g_slide_hp = 0;
    if (was == on || instant || g_wa_scan) return;
    uint32_t t0 = wa_ticks_ms();
    if (!on) wa_x86_wr(VA_PANEL_ON, 4, 1);   /* keep drawing while it slides out */
    for (;;) {
        int t = (int)((wa_ticks_ms() - t0) / 2u);
        if (on) {
            g_slide_date = t - 200 < 0 ? t - 200 : 0;
            g_slide_hp = t - 350 < 0 ? t - 350 : 0;
            if (g_slide_date < -200) g_slide_date = -200;
            if (g_slide_hp < -200) g_slide_hp = -200;
            if (t >= 350) break;
        } else {
            g_slide_hp = -t > -200 ? -t : -200;
            g_slide_date = 150 - t < 0 ? (150 - t > -200 ? 150 - t : -200) : 0;
            if (t >= 350) break;
        }
        wa_present();
        WaInput in;
        wa_poll_input(&in);
        if (in.quit || in.key_skip) break;
        wa_sleep_ms(10);
    }
    g_slide_date = g_slide_hp = 0;
    wa_x86_wr(VA_PANEL_ON, 4, (uint32_t)on);
    wa_state_sync_from_raw();
}

/* ---- #ton / #toff: the heroine panel at the top right (exe 0x41f840, drawn by
 * 0x41f2a0). n2tpn000 is the frame (at 0x1ee,0x14, frame [0x457e70]+1); each of the
 * eight heroines gets an n2tpn001 portrait at the exe's (0x4421a8[i], 0x4421c8[i]),
 * frame list 0x442188[i] (only the first frame while #ton shows it: 0x457e74 = -1). */
#define VA_TPN_ON  0x457fa0u
#define VA_TPN_SEL 0x457e70u

static uint8_t *g_tpn0, *g_tpn1;
static size_t   g_tpn0_sz, g_tpn1_sz;

void wa_tpanel_set(int on) {
    if (g_wa_exe_version != WA_VER_201) return;
    if (on) {
        /* 0x41f840: entries reset to their first frame, no highlight */
        for (uint32_t i = 0; i < 8; i++) {
            uint32_t e = 0x457e78u + 0x24u * i;
            uint32_t lst = (uint32_t)rdi(0x442188u + 4u * i);
            wa_x86_wr(e + 0x04, 4, (uint32_t)rdi(lst));
            wa_x86_wr(e + 0x08, 4, 0);
            wa_x86_wr(e + 0x00, 4, 0);
            wa_x86_wr(e + 0x1c, 4, 0xffffffffu);
            wa_x86_wr(e + 0x20, 4, 0xffffffffu);
        }
        wa_x86_wr(0x457fbcu, 4, 0);
        wa_x86_wr(0x457e74u, 4, 0xffffffffu);
        wa_x86_wr(0x457fa8u, 4, 0xffffffffu);
    }
    wa_x86_wr(VA_TPN_ON, 4, on ? 1u : 0u);
}

void wa_tpanel_draw(uint32_t *argb) {
    if (g_wa_exe_version != WA_VER_201 || !rdi(VA_TPN_ON)) return;
    if (!g_tpn0) g_tpn0 = wa_pak_load("WASYS1.pak", "n2tpn000.gad", &g_tpn0_sz);
    if (!g_tpn1) g_tpn1 = wa_pak_load("WASYS1.pak", "n2tpn001.gad", &g_tpn1_sz);
    blit(argb, g_tpn0, g_tpn0_sz, 1, rdi(VA_TPN_SEL) + 1, 0x1ee, 0x14);
    for (uint32_t i = 0; i < 8; i++) {
        uint32_t e = 0x457e78u + 0x24u * i;
        int f = rdi(e) ? rdi(0x442128u + 4u * i)
              : ((int)i == rdi(0x457fa8u) ? rdi(0x442148u + 4u * i) : rdi(e + 4));
        blit(argb, g_tpn1, g_tpn1_sz, 1, f, rdi(0x4421a8u + 4u * i), rdi(0x4421c8u + 4u * i));
    }
}
