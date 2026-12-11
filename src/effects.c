/* Weather: snow, rain and the heavy snow "snowex", as the exe runs them.
 *
 * The exe's own code is used (lifted into src/x86_logic.c):
 *   init 0x428d70 / 0x4296e0 / 0x429f30, frames from WASYS1 n2sno000.gad (0x428dd0, 0x429f90)
 *   snow   start 0x428e60(mode, wait)  stop 0x428f90(mode)  wait 0x428e20(ms)
 *   rain   start 0x429740(mode, wait)  stop 0x429840(mode)  wait 0x429700(ms)
 *   snowex start 0x42a020(mode, wait)  stop 0x42a150(mode)  wait 0x429fe0(ms)
 *   each redraw (0x424c20): update 0x429340 / 0x429af0 / 0x42a530, then draw
 *   0x429560 / 0x429d20 / 0x42a750 with layer 0 (behind the characters) and 1;
 *   a flake lights the colour under it through tables from the palette (0x425a00).
 * Start mode 0 begins with none falling, 1 with the screen already full; stop
 * mode 0 ends at once, 1 lets the flakes fall out. [0x47138c] holds the kind
 * and [0x471390] the wait with the save; a loaded game starts it again in mode 1.
 */
#include "effects.h"
#include "exe_data.h"
#include "gfx.h"
#include "scan.h"
#include "wa.h"
#include "x86_logic.h"

#include <stdlib.h>
#include <string.h>

#define N_PIX (WA_SCREEN_W * WA_SCREEN_H)
#define SNO_VA (WA_X86_BLOB_VA + WA_X86_BLOB_SLOT)   /* blob slot 1 */

static uint8_t *g_sno;
static size_t   g_sno_n;
static int      g_ready;        /* init done (Ver.2.01 exe and the gad found) */
static int      g_live;         /* a start since init: run the frame functions */
static uint8_t  g_under[N_PIX]; /* the picture before the characters (compose_scene) */
static uint8_t  g_after[N_PIX]; /* the picture compose_scene left */
static int      g_marked;
static uint8_t  g_out[N_PIX];
static WaPalEntry g_pal_seen[256];
static int      g_pal_ok;

static const uint32_t k_start[3] = {0x428e60u, 0x429740u, 0x42a020u};
static const uint32_t k_stop[3]  = {0x428f90u, 0x429840u, 0x42a150u};
static const uint32_t k_wait[3]  = {0x428e20u, 0x429700u, 0x429fe0u};

/* 0x428dd0 / 0x429f90: the 9 frame pointers of the flakes, gad at SNO_VA */
static void set_frames(uint32_t gad_struct, uint32_t first, uint32_t end) {
    wa_x86_wr(gad_struct + 4u, 4, SNO_VA);
    uint32_t count = g_sno_n >= 4 ? (uint32_t)(g_sno[0] | g_sno[1] << 8 | g_sno[2] << 16 | (uint32_t)g_sno[3] << 24) : 0;
    uint32_t i = 0;
    for (uint32_t a = first; a < end; a += 0x34u, i++) {
        uint32_t off = 0;
        if (i < count && 8u + 4u * i <= g_sno_n)
            off = (uint32_t)(g_sno[4 + 4 * i] | g_sno[5 + 4 * i] << 8 | g_sno[6 + 4 * i] << 16 | (uint32_t)g_sno[7 + 4 * i] << 24);
        wa_x86_wr(a, 4, off ? SNO_VA + off : 0);
    }
}

void wa_fx_init(void) {
    g_ready = g_live = g_marked = g_pal_ok = 0;
    if (g_wa_exe_version != WA_VER_201) return;
    if (!g_sno) g_sno = wa_pak_load("WASYS1.pak", "n2sno000.gad", &g_sno_n);
    if (!g_sno) return;
    wa_x86_map_blob_at(1, g_sno, g_sno_n);
    wa_x86_call(0x428d70u, 0);
    wa_x86_call(0x4296e0u, 0);
    wa_x86_call(0x429f30u, 0);
    set_frames(0x459d98u, 0x459dd4u, 0x459fa8u);
    set_frames(0x45f418u, 0x45f454u, 0x45f628u);
    g_ready = 1;
}

void wa_fx_shutdown(void) {
    wa_x86_map_blob_at(1, NULL, 0);
    free(g_sno);
    g_sno = NULL;
    g_sno_n = 0;
    g_ready = g_live = 0;
}

void wa_fx_start(int kind, int mode, int wait) {
    if (!g_ready || kind < 0 || kind > 2) return;
    wa_x86_call(k_start[kind], 2, mode, wait);
    /* 0x4259b0("wasys1.pak", "n2pal%03d.c16", 2, 1): the flake colours 220..227 */
    wa_gfx_load_c16("WASYS1.pak", "n2pal002.c16", 0);
    memcpy(&g_wa_pal_cur[220], &g_wa_pal[220], 8 * sizeof(WaPalEntry));
    g_live = 1;
}

void wa_fx_stop(int kind, int mode) {
    if (!g_ready || kind < 0 || kind > 2) return;
    wa_x86_call(k_stop[kind], 1, mode);
}

void wa_fx_stop_all(int mode) {
    for (int k = 0; k < 3; k++) wa_fx_stop(k, mode);
}

void wa_fx_wait(int kind, int ms) {
    if (!g_ready || kind < 0 || kind > 2) return;
    wa_x86_call(k_wait[kind], 1, ms);
}

void wa_fx_restore(void) {   /* 0x401860: a loaded game's weather, filled at once */
    if (!g_ready) return;
    int kind = (int)wa_x86_rd(0x47138cu, 4), wait = (int)wa_x86_rd(0x471390u, 4);
    wa_fx_stop_all(0);
    if (kind >= 1 && kind <= 3) wa_fx_start(kind - 1, 1, wait);
}

WaWeatherType wa_fx_get_weather(void) {
    if (!g_ready) return WA_WEATHER_NONE;
    uint32_t k = wa_x86_rd(0x47138cu, 4);
    return k <= 3 ? (WaWeatherType)k : WA_WEATHER_NONE;
}

void wa_fx_set_weather(WaWeatherType type) {   /* the debug menu: as #snow / #rain / #snowex */
    wa_fx_stop_all(0);
    if (type != WA_WEATHER_NONE) wa_fx_start((int)type - 1, 1, 0);
}

void wa_fx_mark_under(const uint8_t *fb) { memcpy(g_under, fb, sizeof(g_under)); }
void wa_fx_mark_after(const uint8_t *fb) { memcpy(g_after, fb, sizeof(g_after)); g_marked = 1; }

/* 0x425a00 (after each palette load, 0x425b10): the flakes light what is under
 * them through tables made from the palette [0x4743a0] (0x437990, 0x437b50) */
static void sync_tables(void) {
    if (g_pal_ok && memcmp(g_pal_seen, g_wa_pal, sizeof(g_pal_seen)) == 0) return;
    memcpy(g_pal_seen, g_wa_pal, sizeof(g_pal_seen));
    g_pal_ok = 1;
    for (uint32_t i = 0; i < 256; i++) {
        uint32_t v = g_wa_pal[i].r | (uint32_t)g_wa_pal[i].g << 8 | (uint32_t)g_wa_pal[i].b << 16;
        wa_x86_wr(0x4743a0u + 4u * i, 4, v);
    }
    wa_x86_call(0x425a00u, 0);
}

static void draw_layer(int layer) {
    wa_x86_call(0x429560u, 1, layer);
    wa_x86_call(0x429d20u, 1, layer);
    wa_x86_call(0x42a750u, 1, layer);
}

const uint8_t *wa_fx_frame(const uint8_t *fb) {
    if (!g_ready || !g_live || g_wa_scan) return fb;
    wa_x86_call(0x429340u, 0);
    wa_x86_call(0x429af0u, 0);
    wa_x86_call(0x42a530u, 0);
    sync_tables();
    /* the characters over layer 0 where the picture is still the composed one;
     * otherwise (a wipe or a dump drew into it) both layers on top */
    int split = g_marked && memcmp(fb, g_after, sizeof(g_after)) == 0;
    memcpy(g_out, split ? g_under : fb, sizeof(g_out));
    wa_x86_map_surface(0, g_out, WA_SCREEN_W, WA_SCREEN_H);
    wa_x86_wr(0x46b1b0u, 4, WA_X86_SURF_VA);
    wa_x86_wr(0x472ad8u, 4, WA_SCREEN_W);
    wa_x86_wr(0x472ae4u, 4, WA_SCREEN_H);
    wa_x86_wr(0x468224u, 4, 0); wa_x86_wr(0x468220u, 4, 0);
    wa_x86_wr(0x467dc0u, 4, WA_SCREEN_W - 1); wa_x86_wr(0x467db8u, 4, WA_SCREEN_H - 1);
    draw_layer(0);
    if (split)
        for (int i = 0; i < N_PIX; i++)
            if (g_after[i] != g_under[i]) g_out[i] = g_after[i];
    draw_layer(1);
    wa_x86_map_surface(0, NULL, 0, 0);
    return g_out;
}
