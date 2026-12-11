#include "gfx.h"
#include "effects.h"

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

/* 0x4251a0: the palette moves from where it is to the target, progress
 * t = elapsed / speed out of 255 (255 * speed ms in all); a skip ends it at once. */
void (*g_wa_fade_redraw)(void);

static void fade_palette_ms(const WaPalEntry from[256], const WaPalEntry to[256], int ms) {
    uint32_t t0 = wa_ticks_ms();
    for (;;) {
        WaInput in;
        wa_poll_input(&in);
        if (in.quit) return;
        int t = ms > 0 ? (int)((wa_ticks_ms() - t0) * 255u / (uint32_t)ms) : 255;
        if (in.key_skip) t = 255;   /* also set while scanning */
        if (t > 255) t = 255;
        for (int i = 0; i < 256; i++) {
            g_wa_pal_cur[i].r = (uint8_t)((from[i].r * (255 - t) + to[i].r * t) / 255);
            g_wa_pal_cur[i].g = (uint8_t)((from[i].g * (255 - t) + to[i].g * t) / 255);
            g_wa_pal_cur[i].b = (uint8_t)((from[i].b * (255 - t) + to[i].b * t) / 255);
            g_wa_pal_cur[i].flags = 1;
        }
        if (g_wa_fade_redraw) g_wa_fade_redraw();
        wa_present();
        if (t >= 255) return;
        wa_sleep_ms(10);
    }
}

void wa_gfx_fade_solid_ms(int white, int to_solid, int ms) {
    WaPalEntry solid[256], from[256];
    uint8_t v = white ? 255 : 0;
    for (int i = 0; i < 256; i++) { solid[i].r = solid[i].g = solid[i].b = v; solid[i].flags = 1; }
    if (to_solid) { memcpy(from, g_wa_pal_cur, sizeof(from)); fade_palette_ms(from, solid, ms); }
    else fade_palette_ms(solid, g_wa_pal, ms);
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

/* ---- Palette tone effects (WhiteAlb.exe 0x435c40 / #setp presets 0x40baa0) ---- */
typedef struct { uint8_t amt, fr, fg, fb, mode; } WaToneOp;
static const WaToneOp k_setp_ops[18][4] = {
    /*  0 */ {{0}},
    /*  1 */ {{255,1,1,1,1}},
    /*  2 */ {{255,1,1,1,0}},
    /*  3 */ {{120,1,1,1,0}},
    /*  4 */ {{130,1,0,0,0},{60,1,1,1,0}},
    /*  5 */ {{120,1,1,0,0}},
    /*  6 */ {{120,0,0,1,0},{70,1,1,1,0}},
    /*  7 */ {{120,0,1,0,0},{30,1,1,1,0}},
    /*  8 */ {{50,1,1,1,1}},
    /*  9 */ {{60,0,1,1,1}},
    /* 10 */ {{70,0,0,1,1},{50,1,1,1,1}},
    /* 11 */ {{50,1,1,0,1}},
    /* 12 */ {{50,1,0,1,1},{30,1,1,1,1}},
    /* 13 */ {{255,1,1,1,2}},
    /* 14 */ {{255,1,1,1,2},{40,1,1,0,0},{60,1,0,0,0},{80,0,0,1,1}},
    /* 15 */ {{255,1,1,1,2},{255,1,1,1,3},{30,1,1,0,1},{30,0,0,1,0}},
    /* 16 */ {{255,1,1,1,2},{0,1,1,0,0},{20,0,1,0,0},{120,0,0,1,1}},
    /* 17 */ {{120,1,1,0,1},{120,1,1,1,1}},
};

static int g_setp_preset = 0;
static int g_setp_first  = 36;
static int g_dark_amt    = 0;
static int g_dark_first  = 6;
static int g_dark_last   = 255;

void wa_gfx_set_setp(int preset, int first_idx) {
    g_setp_preset = (preset >= 0 && preset < 18) ? preset : 0;
    g_setp_first = first_idx;
}
int  wa_gfx_get_setp(void) { return g_setp_preset; }
static int g_flash_amt = 0;
void wa_gfx_set_flash(int amt) { g_flash_amt = amt < 0 ? 0 : (amt > 255 ? 255 : amt); }

void wa_gfx_set_darken(int amt, int first_idx) {
    wa_gfx_set_darken_range(amt, first_idx, 255);
}

void wa_gfx_set_darken_range(int amt, int first_idx, int last_idx) {
    g_dark_amt = amt;
    g_dark_first = first_idx;
    g_dark_last = last_idx;
}

static void tone_apply(uint8_t c[3], const WaToneOp *op) {
    int gray = (c[0] * 30 + c[1] * 59 + c[2] * 11) / 100;
    const uint8_t f[3] = { op->fr, op->fg, op->fb };
    for (int k = 0; k < 3; k++) {
        if (!f[k]) continue;
        int v = c[k], a = op->amt;
        switch (op->mode) {
        case 0: v += (255 - v) * a / 255; break;
        case 1: v -= v * a / 255; break;
        case 2: v += (gray - v) * a / 255; break;
        case 3: v += ((255 - v) - v) * a / 255; break;
        }
        c[k] = (uint8_t)(v & 0xFF);
    }
}

void wa_gfx_render_argb(uint32_t *argb) {
    uint32_t lut[256];
    for (int i = 0; i < 256; i++) {
        uint8_t c[3] = { g_wa_pal_cur[i].r, g_wa_pal_cur[i].g, g_wa_pal_cur[i].b };
        if (g_setp_preset > 0 && i >= g_setp_first) {
            for (int k = 0; k < 4; k++) {
                const WaToneOp *op = &k_setp_ops[g_setp_preset][k];
                if (!op->fr && !op->fg && !op->fb) break;
                tone_apply(c, op);
            }
        }
        if (g_flash_amt > 0 && i >= g_setp_first) {   /* 'f' flash: 0x435c40 mode 0, all channels */
            WaToneOp w = { (uint8_t)g_flash_amt, 1, 1, 1, 0 };
            tone_apply(c, &w);
        }
        if (g_dark_amt > 0 && i >= g_dark_first && i <= g_dark_last) {
            WaToneOp d = { (uint8_t)g_dark_amt, 1, 1, 1, 1 };
            tone_apply(c, &d);
        }
        lut[i] = 0xFF000000u | ((uint32_t)c[0] << 16) | ((uint32_t)c[1] << 8) | (uint32_t)c[2];
    }
    const uint8_t *src = wa_fx_frame(g_wa_fb);   /* with the weather drawn in */
    for (int i = 0; i < WA_SCREEN_W * WA_SCREEN_H; i++) {
        argb[i] = lut[src[i]];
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
