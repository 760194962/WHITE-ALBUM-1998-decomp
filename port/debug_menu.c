#include "debug_menu.h"

static int g_debug_open = 0;
static int g_debug_cursor = 0;
static int g_force_skip = 0;

int  debug_menu_is_open(void) { return g_debug_open; }
void debug_menu_toggle(void)  { g_debug_open = !g_debug_open; }
void debug_set_force_skip(int held) { g_force_skip = held ? 1 : 0; }
int  debug_force_skip_enabled(void) { return g_force_skip; }

void debug_menu_input(int action) {
    if (!g_debug_open) return;
    if (action == 0) g_debug_cursor = (g_debug_cursor + 4) % 5;
    else if (action == 1) g_debug_cursor = (g_debug_cursor + 1) % 5;
    else if (action == 5) g_debug_open = 0;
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
    if (g_force_skip) {
        fill_rect(argb, w, h, w - 76, 8, 68, 16, 0xFFCC3333u);
    }
    if (!g_debug_open) return;

    /* Translucent dark panel for Phase 1 skeleton debug overlay */
    int px = 24, py = 24, pw = 320, ph = 200;
    for (int y = py; y < py + ph && y < h; y++) {
        for (int x = px; x < px + pw && x < w; x++) {
            uint32_t dst = argb[y * w + x];
            uint32_t r = ((dst >> 16) & 0xFFu) / 4u;
            uint32_t g = ((dst >> 8) & 0xFFu) / 4u;
            uint32_t b = (dst & 0xFFu) / 4u;
            argb[y * w + x] = 0xFF000000u | (r << 16) | (g << 8) | b;
        }
    }
    /* Border & cursor bar */
    fill_rect(argb, w, h, px, py, pw, 2, 0xFF88CCFFu);
    fill_rect(argb, w, h, px, py + ph - 2, pw, 2, 0xFF88CCFFu);
    fill_rect(argb, w, h, px, py, 2, ph, 0xFF88CCFFu);
    fill_rect(argb, w, h, px + pw - 2, py, 2, ph, 0xFF88CCFFu);
    fill_rect(argb, w, h, px + 8, py + 24 + g_debug_cursor * 28, pw - 16, 22, 0xFF225588u);
}
