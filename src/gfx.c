#include "gfx.h"

#include <stdlib.h>
#include <string.h>

uint8_t    g_wa_fb[WA_SCREEN_W * WA_SCREEN_H];
WaPalEntry g_wa_pal[256];
WaPalEntry g_wa_pal_cur[256];

static const uint32_t *g_blend_from  = NULL;
static int             g_blend_mode  = 0;
static int             g_blend_param = 0;

static uint16_t rd_u16(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

void wa_gfx_init(void) {
    memset(g_wa_fb, 0, sizeof(g_wa_fb));
    memset(g_wa_pal, 0, sizeof(g_wa_pal));
    memset(g_wa_pal_cur, 0, sizeof(g_wa_pal_cur));
    g_blend_from = NULL;
    g_blend_mode = 0;
    g_blend_param = 0;
}

void wa_gfx_clear(uint8_t color_idx) {
    memset(g_wa_fb, color_idx, sizeof(g_wa_fb));
}

void wa_gfx_hline(int x0, int x1, int y, uint8_t color_idx) {
    if (y < 0 || y >= WA_SCREEN_H) return;
    if (x0 < 0) x0 = 0;
    if (x1 >= WA_SCREEN_W) x1 = WA_SCREEN_W - 1;
    if (x0 > x1) return;
    memset(g_wa_fb + y * WA_SCREEN_W + x0, color_idx, (size_t)(x1 - x0 + 1));
}

int wa_gfx_load_c16(const char *pak_name, const char *c16_name, int apply_now) {
    size_t sz = 0;
    uint8_t *buf = wa_pak_load(pak_name, c16_name, &sz);
    if (!buf) return -1;
    int n = wa_c16_apply(buf, sz, g_wa_pal);
    free(buf);
    if (n > 0 && apply_now) {
        wa_gfx_pal_commit();
    }
    return n;
}

void wa_gfx_pal_commit(void) {
    memcpy(g_wa_pal_cur, g_wa_pal, sizeof(g_wa_pal_cur));
}

void wa_gfx_pal_fill(uint8_t r, uint8_t g, uint8_t b) {
    for (int i = 0; i < 256; i++) {
        g_wa_pal_cur[i].r = r;
        g_wa_pal_cur[i].g = g;
        g_wa_pal_cur[i].b = b;
        g_wa_pal_cur[i].flags = 1;
    }
}

void wa_gfx_pal_lerp_to(const WaPalEntry target[256], uint8_t tr, uint8_t tg, uint8_t tb, int factor_0_255) {
    if (factor_0_255 < 0) factor_0_255 = 0;
    if (factor_0_255 > 255) factor_0_255 = 255;
    int inv = 255 - factor_0_255;
    for (int i = 0; i < 256; i++) {
        g_wa_pal_cur[i].r = (uint8_t)((target[i].r * inv + (int)tr * factor_0_255) / 255);
        g_wa_pal_cur[i].g = (uint8_t)((target[i].g * inv + (int)tg * factor_0_255) / 255);
        g_wa_pal_cur[i].b = (uint8_t)((target[i].b * inv + (int)tb * factor_0_255) / 255);
        g_wa_pal_cur[i].flags = 1;
    }
}

static void fade_palette_lerp(const WaPalEntry from[256], const WaPalEntry to[256], int steps) {
    if (steps <= 0) {
        memcpy(g_wa_pal_cur, to, sizeof(g_wa_pal_cur));
        wa_present();
        return;
    }
    for (int s = 1; s <= steps; s++) {
        WaInput in;
        wa_poll_input(&in);
        if (in.quit) return;
        int cur_s = in.key_skip ? steps : s;
        for (int i = 0; i < 256; i++) {
            g_wa_pal_cur[i].r = (uint8_t)((from[i].r * (steps - cur_s) + to[i].r * cur_s) / steps);
            g_wa_pal_cur[i].g = (uint8_t)((from[i].g * (steps - cur_s) + to[i].g * cur_s) / steps);
            g_wa_pal_cur[i].b = (uint8_t)((from[i].b * (steps - cur_s) + to[i].b * cur_s) / steps);
            g_wa_pal_cur[i].flags = 1;
        }
        wa_present();
        if (in.key_skip) break;
        wa_sleep_ms(16);
    }
}

void wa_gfx_fade_from_black(int steps) {
    WaPalEntry black[256];
    memset(black, 0, sizeof(black));
    fade_palette_lerp(black, g_wa_pal, steps);
}

void wa_gfx_fade_to_black(int steps) {
    WaPalEntry from[256], black[256];
    memcpy(from, g_wa_pal_cur, sizeof(from));
    memset(black, 0, sizeof(black));
    fade_palette_lerp(from, black, steps);
}

void wa_gfx_fade_from_white(int steps) {
    WaPalEntry white[256];
    for (int i = 0; i < 256; i++) {
        white[i].r = 255; white[i].g = 255; white[i].b = 255; white[i].flags = 1;
    }
    fade_palette_lerp(white, g_wa_pal, steps);
}

void wa_gfx_fade_to_white(int steps) {
    WaPalEntry from[256], white[256];
    memcpy(from, g_wa_pal_cur, sizeof(from));
    for (int i = 0; i < 256; i++) {
        white[i].r = 255; white[i].g = 255; white[i].b = 255; white[i].flags = 1;
    }
    fade_palette_lerp(from, white, steps);
}

void wa_gfx_blit_grp(const uint8_t *grp, size_t grp_size,
                     int dst_x, int dst_y, int trans_idx) {
    if (!grp || grp_size < 4) return;
    int w = (int)rd_u16(grp + 0);
    int h = (int)rd_u16(grp + 2);
    if (w <= 0 || h <= 0 || (size_t)w * (size_t)h + 4u > grp_size) return;

    const uint8_t *src = grp + 4;
    for (int y = 0; y < h; y++) {
        int dy = dst_y + y;
        if (dy < 0 || dy >= WA_SCREEN_H) continue;
        const uint8_t *srow = src + y * w;
        uint8_t *drow = g_wa_fb + dy * WA_SCREEN_W;
        if (trans_idx < 0) {
            int sx0 = 0, dx0 = dst_x, cw = w;
            if (dx0 < 0) { sx0 = -dx0; cw += dx0; dx0 = 0; }
            if (dx0 + cw > WA_SCREEN_W) cw = WA_SCREEN_W - dx0;
            if (cw > 0) memcpy(drow + dx0, srow + sx0, (size_t)cw);
        } else {
            for (int x = 0; x < w; x++) {
                int dx = dst_x + x;
                if (dx < 0 || dx >= WA_SCREEN_W) continue;
                uint8_t px = srow[x];
                if ((int)px != trans_idx) drow[dx] = px;
            }
        }
    }
}

void wa_gfx_blit_gad(const uint8_t *gad, size_t gad_size, uint32_t frame,
                     int dst_x, int dst_y, int trans_idx) {
    size_t fsz = 0;
    const uint8_t *grp = wa_gad_get_frame(gad, gad_size, frame, &fsz);
    if (grp) wa_gfx_blit_grp(grp, fsz, dst_x, dst_y, trans_idx);
}

void wa_gfx_blit_grp_dissolve(const uint8_t *grp, size_t grp_size, int step_0_7) {
    static const int k_y_order[8] = { 0, 4, 2, 6, 1, 5, 3, 7 };
    if (!grp || grp_size < 4) return;
    int w = (int)rd_u16(grp + 0);
    int h = (int)rd_u16(grp + 2);
    if (w <= 0 || h <= 0 || (size_t)w * (size_t)h + 4u > grp_size) return;
    int cw = (w < WA_SCREEN_W) ? w : WA_SCREEN_W;
    int ch = (h < WA_SCREEN_H) ? h : WA_SCREEN_H;
    int y_start = k_y_order[step_0_7 & 7];
    const uint8_t *src = grp + 4;
    for (int y = y_start; y < ch; y += 8) {
        memcpy(g_wa_fb + y * WA_SCREEN_W, src + y * w, (size_t)cw);
    }
}

void wa_gfx_curtain_x(int x0, int x1, uint8_t col_idx) {
    if (x0 < 0) x0 = 0;
    if (x1 >= WA_SCREEN_W) x1 = WA_SCREEN_W - 1;
    if (x0 > x1) return;
    size_t len = (size_t)(x1 - x0 + 1);
    for (int y = 0; y < WA_SCREEN_H; y++) {
        memset(g_wa_fb + y * WA_SCREEN_W + x0, col_idx, len);
    }
}

void wa_gfx_blend_start(const uint32_t *from_argb, int mode, int param) {
    if (!from_argb || mode == 0) {
        g_blend_from = NULL;
        g_blend_mode = 0;
        g_blend_param = 0;
        return;
    }
    g_blend_from = from_argb;
    g_blend_mode = mode;
    g_blend_param = param;
}

void wa_gfx_blend_stop(void) {
    g_blend_from = NULL;
    g_blend_mode = 0;
    g_blend_param = 0;
}

void wa_gfx_render_argb(uint32_t *argb) {
    uint32_t lut[256];
    for (int i = 0; i < 256; i++) {
        lut[i] = 0xFF000000u |
                 ((uint32_t)g_wa_pal_cur[i].r << 16) |
                 ((uint32_t)g_wa_pal_cur[i].g << 8) |
                 ((uint32_t)g_wa_pal_cur[i].b);
    }
    for (int i = 0; i < WA_SCREEN_W * WA_SCREEN_H; i++) {
        argb[i] = lut[g_wa_fb[i]];
    }
    if (g_blend_mode == 1 && g_blend_from) {
        int a = g_blend_param;
        if (a < 0) a = 0;
        if (a > 255) a = 255;
        if (a == 0) {
            memcpy(argb, g_blend_from, (size_t)(WA_SCREEN_W * WA_SCREEN_H) * sizeof(uint32_t));
        } else if (a < 255) {
            uint32_t ua = (uint32_t)a;
            uint32_t inv = 255u - ua;
            for (int i = 0; i < WA_SCREEN_W * WA_SCREEN_H; i++) {
                uint32_t s0 = g_blend_from[i];
                uint32_t s1 = argb[i];
                uint32_t r = (((s0 >> 16) & 0xFFu) * inv + ((s1 >> 16) & 0xFFu) * ua) / 255u;
                uint32_t g = (((s0 >> 8)  & 0xFFu) * inv + ((s1 >> 8)  & 0xFFu) * ua) / 255u;
                uint32_t b = ((s0         & 0xFFu) * inv + (s1         & 0xFFu) * ua) / 255u;
                argb[i] = 0xFF000000u | (r << 16) | (g << 8) | b;
            }
        }
    } else if (g_blend_mode == 2 && g_blend_from) {
        int edge = g_blend_param;
        int col_alpha[WA_SCREEN_W];
        for (int x = 0; x < WA_SCREEN_W; x++) {
            int d = edge - x;
            if (d <= 0) col_alpha[x] = 0;
            else if (d >= 64) col_alpha[x] = 255;
            else col_alpha[x] = (d * 255) / 64;
        }
        for (int y = 0; y < WA_SCREEN_H; y++) {
            int row = y * WA_SCREEN_W;
            for (int x = 0; x < WA_SCREEN_W; x++) {
                int a = col_alpha[x];
                if (a == 0) {
                    argb[row + x] = g_blend_from[row + x];
                } else if (a < 255) {
                    uint32_t ua = (uint32_t)a;
                    uint32_t inv = 255u - ua;
                    uint32_t s0 = g_blend_from[row + x];
                    uint32_t s1 = argb[row + x];
                    uint32_t r = (((s0 >> 16) & 0xFFu) * inv + ((s1 >> 16) & 0xFFu) * ua) / 255u;
                    uint32_t g = (((s0 >> 8)  & 0xFFu) * inv + ((s1 >> 8)  & 0xFFu) * ua) / 255u;
                    uint32_t b = ((s0         & 0xFFu) * inv + (s1         & 0xFFu) * ua) / 255u;
                    argb[row + x] = 0xFF000000u | (r << 16) | (g << 8) | b;
                }
            }
        }
    }
}
