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
    int   active;
} WaParticle;

static WaWeatherType g_weather = WA_WEATHER_NONE;
static WaParticle    g_parts[WA_MAX_PARTICLES];
static uint8_t      *g_sno_gad = NULL;
static size_t        g_sno_sz  = 0;
static uint32_t      g_rng     = 0x19980501u;
static uint32_t      g_last_ms = 0;
static int           g_snow_spawn_ms = 640;
static uint32_t      g_spawn_accum_ms = 0;
/* The exe's snow interval: [0x459da0] now and [0x459db0] the target (#snow_wait),
 * default 80 ms; the port's flakes run at 8x that interval (640 for 80). */
static int           g_snow_cur = 80, g_snow_target = 80;
static uint32_t      g_snow_step_ms = 0;

static uint32_t lcg_next(void) {
    g_rng = g_rng * 1664525u + 1013904223u;
    return g_rng;
}

static float rand_f(float lo, float hi) {
    return lo + (float)(lcg_next() & 0xFFFFu) / 65535.0f * (hi - lo);
}

static void init_particle(WaParticle *p, WaWeatherType type, float y_pos) {
    p->active = 1;
    p->x = rand_f(0.0f, (float)WA_SCREEN_W);
    p->y = y_pos;
    p->phase = rand_f(0.0f, 6.28318f);
    p->frame = (int)(lcg_next() % 6u);
    if (type == WA_WEATHER_RAIN) {
        p->vx = -150.0f;
        p->vy = rand_f(660.0f, 960.0f);
    } else if (type == WA_WEATHER_SNOWEX) {
        p->vx = rand_f(-35.0f, -10.0f);
        p->vy = rand_f(75.0f, 125.0f);
    } else {
        /* Original 0x4290a0 / 0x4290cc / 0x429117 fall speeds: ~38..72 px/s */
        p->vx = rand_f(-10.0f, 10.0f);
        p->vy = rand_f(38.0f, 72.0f);
    }
}

static void reset_particles(WaWeatherType type) {
    int count = (type == WA_WEATHER_SNOWEX) ? WA_MAX_PARTICLES : 48;
    memset(g_parts, 0, sizeof(g_parts));
    g_last_ms = wa_ticks_ms();
    g_spawn_accum_ms = 0;
    g_snow_spawn_ms = (type == WA_WEATHER_SNOWEX) ? 100 : 640;

    if (type == WA_WEATHER_SNOW) {
        /* Original 0x428e60(0, 640) starts with 0 active flakes and spawns from y = -16 */
        return;
    }

    for (int i = 0; i < count; i++) {
        init_particle(&g_parts[i], type, rand_f(0.0f, (float)WA_SCREEN_H));
    }
}

void wa_fx_init(void) {
    g_weather = WA_WEATHER_NONE;
    g_last_ms = 0;
    g_snow_spawn_ms = 640;
    g_snow_cur = g_snow_target = 80;   /* 0x428d70 */
    g_spawn_accum_ms = 0;
    memset(g_parts, 0, sizeof(g_parts));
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

/* #snow_wait (0x428e20): 0 means 80, kept within 50..3000; it takes effect at
 * once unless the snow is still starting ([0x459dac]), which the port has not */
void wa_fx_set_snow_wait(int ms) {
    if (ms == 0) ms = 80;
    if (ms < 50) ms = 50;
    if (ms > 3000) ms = 3000;
    g_snow_target = g_snow_cur = ms;
    g_snow_spawn_ms = ms * 8;
}

void wa_fx_set_snow_rate(int spawn_interval_ms) {
    if (spawn_interval_ms < 16) spawn_interval_ms = 16;
    g_snow_spawn_ms = spawn_interval_ms;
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

    uint32_t now = wa_ticks_ms();
    uint32_t dt_ms = 0;
    if (g_last_ms == 0) {
        g_last_ms = now;
    } else if (now > g_last_ms) {
        dt_ms = now - g_last_ms;
        if (dt_ms > 100u) dt_ms = 100u;
        g_last_ms = now;
    }
    float dt = (float)dt_ms * 0.001f;

    if (g_weather == WA_WEATHER_SNOW) {
        /* 0x429495: once a second the interval moves a tenth of the way (>= 1) */
        g_snow_step_ms += dt_ms;
        while (g_snow_step_ms >= 1000u) {
            g_snow_step_ms -= 1000u;
            int d = g_snow_target - g_snow_cur, st = (d < 0 ? -d : d) / 10;
            if (st < 1) st = 1;
            if (d > 0) g_snow_cur = g_snow_cur + st > g_snow_target ? g_snow_target : g_snow_cur + st;
            else if (d < 0) g_snow_cur = g_snow_cur - st < g_snow_target ? g_snow_target : g_snow_cur - st;
            if (d) g_snow_spawn_ms = g_snow_cur * 8;
        }
        g_spawn_accum_ms += dt_ms;
        while (g_spawn_accum_ms >= (uint32_t)g_snow_spawn_ms) {
            g_spawn_accum_ms -= (uint32_t)g_snow_spawn_ms;
            for (int i = 0; i < count; i++) {
                if (!g_parts[i].active) {
                    init_particle(&g_parts[i], WA_WEATHER_SNOW, -16.0f);
                    break;
                }
            }
        }
    }

    for (int i = 0; i < count; i++) {
        WaParticle *p = &g_parts[i];
        if (!p->active) continue;

        p->phase += 2.2f * dt;
        if (g_weather == WA_WEATHER_RAIN) {
            p->x += p->vx * dt;
            p->y += p->vy * dt;
            int x0 = (int)p->x, y0 = (int)p->y;
            for (int k = 0; k < 10; k++) {
                int rx = x0 - k / 4;
                int ry = y0 + k;
                if (rx >= 0 && rx < WA_SCREEN_W && ry >= 0 && ry < WA_SCREEN_H) {
                    argb[ry * WA_SCREEN_W + rx] = 0xFFB8D4F0u;
                }
            }
        } else {
            float sway = (g_weather == WA_WEATHER_SNOWEX) ? 18.0f : 12.0f;
            p->x += (p->vx + sinf(p->phase) * sway) * dt;
            p->y += p->vy * dt;
            draw_snow_sprite(argb, (int)p->x, (int)p->y, p->frame);
        }

        if (p->y >= WA_SCREEN_H + 16) {
            init_particle(p, g_weather, -16.0f);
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
