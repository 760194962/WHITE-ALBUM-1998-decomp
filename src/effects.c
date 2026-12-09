#include "effects.h"
#include "gfx.h"
#include "wa.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define WA_MAX_PARTICLES 96

typedef struct {
    float x, y;
    float vx, vy;
    int   frame;
    float phase;
} WaParticle;

static WaWeatherType g_weather = WA_WEATHER_NONE;
static WaParticle    g_parts[WA_MAX_PARTICLES];
static uint8_t      *g_sno_gad = NULL;
static size_t        g_sno_sz  = 0;
static uint32_t      g_rng     = 0x19980501u;

static uint32_t lcg_next(void) {
    g_rng = g_rng * 1664525u + 1013904223u;
    return g_rng;
}

static float rand_f(float lo, float hi) {
    return lo + (float)(lcg_next() & 0xFFFFu) / 65535.0f * (hi - lo);
}

static void reset_particles(WaWeatherType type) {
    int count = (type == WA_WEATHER_SNOWEX) ? WA_MAX_PARTICLES : 48;
    for (int i = 0; i < WA_MAX_PARTICLES; i++) {
        g_parts[i].x = rand_f(0.0f, (float)WA_SCREEN_W);
        g_parts[i].y = rand_f(0.0f, (float)WA_SCREEN_H);
        g_parts[i].phase = rand_f(0.0f, 6.28318f);
        g_parts[i].frame = (int)(lcg_next() % 6u);
        if (type == WA_WEATHER_RAIN) {
            g_parts[i].vx = -2.5f;
            g_parts[i].vy = rand_f(11.0f, 16.0f);
        } else if (type == WA_WEATHER_SNOWEX) {
            g_parts[i].vx = rand_f(-1.8f, -0.4f);
            g_parts[i].vy = rand_f(2.0f, 4.5f);
        } else {
            g_parts[i].vx = rand_f(-0.4f, 0.4f);
            g_parts[i].vy = rand_f(1.0f, 2.4f);
        }
        if (i >= count) g_parts[i].y = -9999.0f;
    }
}

void wa_fx_init(void) {
    g_weather = WA_WEATHER_NONE;
    if (!g_sno_gad) {
        g_sno_gad = wa_pak_load("WASYS1.pak", "n2sno000.gad", &g_sno_sz);
    }
}

void wa_fx_shutdown(void) {
    free(g_sno_gad);
    g_sno_gad = NULL;
    g_sno_sz = 0;
    g_weather = WA_WEATHER_NONE;
}

void wa_fx_set_weather(WaWeatherType type) {
    g_weather = type;
    if (type != WA_WEATHER_NONE) {
        reset_particles(type);
    }
}

WaWeatherType wa_fx_get_weather(void) {
    return g_weather;
}

static void draw_snow_sprite(uint32_t *argb, int cx, int cy, int frame) {
    if (g_sno_gad) {
        size_t fsz = 0;
        uint32_t n = wa_gad_frame_count(g_sno_gad, g_sno_sz);
        if (n > 0) {
            const uint8_t *grp = wa_gad_get_frame(g_sno_gad, g_sno_sz, (uint32_t)frame % n, &fsz);
            if (grp && fsz >= 4) {
                int w = (int)grp[0] | ((int)grp[1] << 8);
                int h = (int)grp[2] | ((int)grp[3] << 8);
                if (w > 0 && h > 0 && (size_t)w * (size_t)h + 4u <= fsz) {
                    const uint8_t *px = grp + 4;
                    int x0 = cx - w / 2, y0 = cy - h / 2;
                    for (int j = 0; j < h; j++) {
                        int dy = y0 + j;
                        if (dy < 0 || dy >= WA_SCREEN_H) continue;
                        for (int i = 0; i < w; i++) {
                            int dx = x0 + i;
                            if (dx < 0 || dx >= WA_SCREEN_W) continue;
                            if (px[j * w + i] != 0) {
                                argb[dy * WA_SCREEN_W + dx] = 0xFFF4F8FFu;
                            }
                        }
                    }
                    return;
                }
            }
        }
    }
    /* Fallback 3x3 snowflake */
    for (int j = -1; j <= 1; j++) {
        int dy = cy + j;
        if (dy < 0 || dy >= WA_SCREEN_H) continue;
        for (int i = -1; i <= 1; i++) {
            int dx = cx + i;
            if (dx >= 0 && dx < WA_SCREEN_W) argb[dy * WA_SCREEN_W + dx] = 0xFFFFFFFFu;
        }
    }
}

void wa_fx_draw_weather(uint32_t *argb) {
    if (g_weather == WA_WEATHER_NONE || !argb) return;
    int count = (g_weather == WA_WEATHER_SNOWEX) ? WA_MAX_PARTICLES : 48;

    for (int i = 0; i < count; i++) {
        WaParticle *p = &g_parts[i];
        p->phase += 0.06f;
        if (g_weather == WA_WEATHER_RAIN) {
            p->x += p->vx;
            p->y += p->vy;
            int x0 = (int)p->x, y0 = (int)p->y;
            for (int k = 0; k < 10; k++) {
                int rx = x0 - k / 4;
                int ry = y0 + k;
                if (rx >= 0 && rx < WA_SCREEN_W && ry >= 0 && ry < WA_SCREEN_H) {
                    argb[ry * WA_SCREEN_W + rx] = 0xFFB8D4F0u;
                }
            }
        } else {
            p->x += p->vx + sinf(p->phase) * 0.6f;
            p->y += p->vy;
            draw_snow_sprite(argb, (int)p->x, (int)p->y, p->frame);
        }

        if (p->y >= WA_SCREEN_H + 8) {
            p->y = -8.0f;
            p->x = rand_f(0.0f, (float)WA_SCREEN_W);
        }
        if (p->x < -8) p->x += WA_SCREEN_W + 16;
        if (p->x >= WA_SCREEN_W + 8) p->x -= WA_SCREEN_W + 16;
    }
}

void wa_fx_shake(int intensity, int duration_ms) {
    if (intensity <= 0) intensity = 6;
    uint32_t start = wa_ticks_ms();
    int dir = 1;
    while (wa_ticks_ms() - start < (uint32_t)duration_ms) {
        WaInput in;
        wa_poll_input(&in);
        if (in.quit || in.key_skip) break;
        /* Shift framebuffer vertically by +/- intensity */
        int dy = dir * intensity;
        dir = -dir;
        if (dy > 0) {
            memmove(g_wa_fb + dy * WA_SCREEN_W, g_wa_fb,
                    (size_t)(WA_SCREEN_H - dy) * WA_SCREEN_W);
        } else {
            int ady = -dy;
            memmove(g_wa_fb, g_wa_fb + ady * WA_SCREEN_W,
                    (size_t)(WA_SCREEN_H - ady) * WA_SCREEN_W);
        }
        wa_present();
        wa_sleep_ms(32);
    }
}

void wa_fx_blind_wipe(int steps) {
    if (steps <= 0) steps = 16;
    for (int s = 0; s < steps; s++) {
        for (int y = s; y < WA_SCREEN_H; y += steps) {
            wa_gfx_hline(0, WA_SCREEN_W - 1, y, 0);
        }
        wa_present();
        if (wa_wait_ms_skippable(20)) break;
    }
}
