#include "debug_menu.h"
#include "effects.h"
#include "font.h"

#include <stdio.h>

#define DBG_ITEMS 8

static int        g_debug_open    = 0;
static int        g_debug_cursor  = 0;
static int        g_force_skip    = 0;
static int        g_sticky_skip   = 0;
static int        g_jump_mes      = 10;
static int        g_jump_block    = 1;
static WaDebugCmd g_pending_cmd   = WA_DBG_CMD_NONE;

int  debug_menu_is_open(void)      { return g_debug_open; }
void debug_menu_toggle(void)       { g_debug_open = !g_debug_open; }
void debug_set_force_skip(int h)   { g_force_skip = h ? 1 : 0; }
int  debug_force_skip_enabled(void){ return g_force_skip || g_sticky_skip; }

WaDebugCmd debug_menu_take_cmd(int *out_mes_id, int *out_block_id) {
    WaDebugCmd cmd = g_pending_cmd;
    g_pending_cmd = WA_DBG_CMD_NONE;
    if (out_mes_id) *out_mes_id = g_jump_mes;
    if (out_block_id) *out_block_id = g_jump_block;
    return cmd;
}

void debug_menu_input(int action) {
    if (!g_debug_open) return;
    if (action == 0) {
        g_debug_cursor = (g_debug_cursor + DBG_ITEMS - 1) % DBG_ITEMS;
    } else if (action == 1) {
        g_debug_cursor = (g_debug_cursor + 1) % DBG_ITEMS;
    } else if (action == 2 || action == 3) {
        int delta = (action == 3) ? 1 : -1;
        if (g_debug_cursor == 0) {
            g_jump_mes = (g_jump_mes + delta + 108) % 108;
        } else if (g_debug_cursor == 1) {
            int w = ((int)wa_fx_get_weather() + delta + 4) % 4;
            wa_fx_set_weather((WaWeatherType)w);
        } else if (g_debug_cursor == 6) {
            g_sticky_skip = !g_sticky_skip;
        }
    } else if (action == 6 || action == 7) {
        int delta = (action == 7) ? 1 : -1;
        if (g_debug_cursor == 0) {
            g_jump_block = (g_jump_block + delta + 100) % 100;
        }
    } else if (action == 4) {
        switch (g_debug_cursor) {
            case 0: g_pending_cmd = WA_DBG_CMD_JUMP_SCRIPT; g_debug_open = 0; break;
            case 1: {
                int w = ((int)wa_fx_get_weather() + 1) % 4;
                wa_fx_set_weather((WaWeatherType)w);
                break;
            }
            case 2: g_pending_cmd = WA_DBG_CMD_OPENING;    g_debug_open = 0; break;
            case 3: g_pending_cmd = WA_DBG_CMD_ALBUM;      g_debug_open = 0; break;
            case 4: g_pending_cmd = WA_DBG_CMD_SOUND_MODE; g_debug_open = 0; break;
            case 5: g_pending_cmd = WA_DBG_CMD_STAFF_ROLL; g_debug_open = 0; break;
            case 6: g_sticky_skip = !g_sticky_skip; break;
            case 7: g_pending_cmd = WA_DBG_CMD_TITLE;      g_debug_open = 0; break;
        }
    } else if (action == 5) {
        g_debug_open = 0;
    }
}

static void fill_rect(uint32_t *fb, int w, int h, int x, int y, int rw, int rh, uint32_t col) {
    for (int j = y; j < y + rh; j++) {
        if (j < 0 || j >= h) continue;
        for (int i = x; i < x + rw; i++) {
            if (i < 0 || i >= w) continue;
            fb[j * w + i] = col;
        }
    }
}

void debug_menu_draw(uint32_t *argb, int w, int h) {
    if (debug_force_skip_enabled()) {
        fill_rect(argb, w, h, w - 88, 8, 80, 20, 0xFFCC2222u);
        wa_font_draw_sjis(argb, w, h, w - 82, 10, 14, 0xFFFFFFFFu, 0xFF000000u, "SKIP >>", -1);
    }
    if (!g_debug_open) return;

    int px = 28, py = 24, pw = 390, ph = 276;
    for (int y = py; y < py + ph && y < h; y++) {
        for (int x = px; x < px + pw && x < w; x++) {
            uint32_t dst = argb[y * w + x];
            uint32_t r = ((dst >> 16) & 0xFFu) / 5u;
            uint32_t g = ((dst >> 8)  & 0xFFu) / 5u;
            uint32_t b = (dst & 0xFFu) / 5u;
            argb[y * w + x] = 0xFF000000u | (r << 16) | (g << 8) | b;
        }
    }
    fill_rect(argb, w, h, px, py, pw, 2, 0xFF88CCFFu);
    fill_rect(argb, w, h, px, py + ph - 2, pw, 2, 0xFF88CCFFu);
    fill_rect(argb, w, h, px, py, 2, ph, 0xFF88CCFFu);
    fill_rect(argb, w, h, px + pw - 2, py, 2, ph, 0xFF88CCFFu);

    wa_font_draw_sjis(argb, w, h, px + 14, py + 8, 16, 0xFFFFE088u, 0xFF000000u,
                      "WHITE ALBUM DEBUG (F9 / ZL+ZR)", -1);

    static const char *w_names[4] = { "OFF", "SNOW", "RAIN", "SNOWEX" };
    char labels[DBG_ITEMS][64];
    snprintf(labels[0], sizeof(labels[0]), "Jump Script: n2mes%03d / blk %02d  (<-/->, Pg)",
             g_jump_mes, g_jump_block);
    snprintf(labels[1], sizeof(labels[1]), "Weather FX:  %s  (<-/->)",
             w_names[(int)wa_fx_get_weather() & 3]);
    snprintf(labels[2], sizeof(labels[2]), "Run Opening (WAOP.pak)");
    snprintf(labels[3], sizeof(labels[3]), "Run CG Album (WAEG/WAHG/WAED/WABG)");
    snprintf(labels[4], sizeof(labels[4]), "Run Sound Mode (CD-DA Track 2..25)");
    snprintf(labels[5], sizeof(labels[5]), "Run Staff Roll (WASTF.pak)");
    snprintf(labels[6], sizeof(labels[6]), "Auto Force-Skip: %s", g_sticky_skip ? "ON" : "OFF");
    snprintf(labels[7], sizeof(labels[7]), "Return to Title Screen");

    for (int i = 0; i < DBG_ITEMS; i++) {
        int ry = py + 36 + i * 28;
        if (i == g_debug_cursor) {
            fill_rect(argb, w, h, px + 8, ry - 2, pw - 16, 24, 0xFF225588u);
        }
        wa_font_draw_sjis(argb, w, h, px + 16, ry + 2, 15,
                          i == g_debug_cursor ? 0xFFFFFFFFu : 0xFFCCDDEEu,
                          0xFF000000u, labels[i], -1);
    }
}
