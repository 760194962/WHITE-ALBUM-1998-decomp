#include "effects.h"
#include "gfx.h"
#include "wa.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint16_t rd_u16(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static int poll_skip(void) {
    WaInput in;
    wa_poll_input(&in);
    return (in.quit || in.mouse_left_click || in.mouse_right_click ||
            in.key_ok || in.key_cancel || in.key_skip) ? 1 : 0;
}

/* ============================================================================
 * Leaf Logo sequence (matches WhiteAlb.exe v2.01 0x00401020..0x00401462)
 * ============================================================================ */
void wa_run_leaf_logo(void) {
    size_t grp_sz = 0;
    uint8_t *grp = wa_pak_load("LEAFLOGO.pak", "leaflogo.grp", &grp_sz);
    if (!grp || grp_sz < 4) {
        free(grp);
        return;
    }

    wa_gfx_clear(0);
    wa_gfx_load_c16("LEAFLOGO.pak", "leaflogo.c16", 0);

    WaPalEntry orig_pal[16];
    memcpy(orig_pal, g_wa_pal, sizeof(orig_pal));

    int w = (int)rd_u16(grp + 0);
    int h = (int)rd_u16(grp + 2);
    int dx = (WA_SCREEN_W >= w) ? (WA_SCREEN_W - w) / 2 : -((w - WA_SCREEN_W) / 2);
    int dy = (WA_SCREEN_H >= h) ? (WA_SCREEN_H - h) / 2 : 0;

    /* 0x00401134: Start CD-DA Track 2, record t0 */
    wa_bgm_play(2, 0);
    uint32_t t0 = wa_ticks_ms();

    /* 0x00401149..0x00401186: Fade screen from black to white (palette[0..15] = white) */
    for (int i = 0; i < 16; i++) {
        g_wa_pal[i].r = 255; g_wa_pal[i].g = 255; g_wa_pal[i].b = 255; g_wa_pal[i].flags = 1;
    }
    wa_gfx_clear(15);
    wa_gfx_fade_from_black(20);

    /* 0x0040118b..0x004011ae: Reveal ONLY green leaf (indices 0..4), keep "Leaf" text (5..14) white! */
    memcpy(g_wa_pal, orig_pal, sizeof(WaPalEntry) * 5);
    for (int i = 5; i < 16; i++) {
        g_wa_pal[i].r = 255; g_wa_pal[i].g = 255; g_wa_pal[i].b = 255; g_wa_pal[i].flags = 1;
    }
    wa_gfx_pal_commit();
    wa_gfx_blit_grp(grp, grp_sz, dx, dy, -1);
    wa_present();

    int skipped = 0;
    while (!skipped && (wa_ticks_ms() - t0) < 2000u) {
        wa_present();
        if (poll_skip()) { skipped = 1; break; }
        wa_sleep_ms(16);
    }

    /* 0x0040123e..0x004012d8 + 0x00401400: 60-frame iridescent shimmer (40ms/frame) */
    static const int8_t k_delta[5][3] = {
        {  0,  0, -8 },
        { -8,  0,  8 },
        {  8, -8,  0 },
        {  0,  0, -8 },
        { -8,  0,  8 }
    };
    uint8_t work[16][3];
    for (int i = 0; i < 16; i++) {
        work[i][0] = orig_pal[i].r;
        work[i][1] = orig_pal[i].g;
        work[i][2] = orig_pal[i].b;
    }

    for (int step = 0; step < 60 && !skipped; step++) {
        for (int idx = 5; idx < 15; idx++) {
            int t = idx + step - 15;
            if (t < 0) {
                g_wa_pal_cur[idx].r = 255;
                g_wa_pal_cur[idx].g = 255;
                g_wa_pal_cur[idx].b = 255;
            } else {
                int k = t / 10;
                if (k < 5) {
                    work[idx][0] = (uint8_t)(work[idx][0] + k_delta[k][0]);
                    work[idx][1] = (uint8_t)(work[idx][1] + k_delta[k][1]);
                    work[idx][2] = (uint8_t)(work[idx][2] + k_delta[k][2]);
                }
                g_wa_pal_cur[idx].r = work[idx][0];
                g_wa_pal_cur[idx].g = work[idx][1];
                g_wa_pal_cur[idx].b = work[idx][2];
            }
        }
        wa_present();
        uint32_t fstart = wa_ticks_ms();
        while (!skipped && (wa_ticks_ms() - fstart) < 40u) {
            if (poll_skip()) { skipped = 1; break; }
            wa_sleep_ms(10);
        }
    }

    /* Restore final target palette on skip or completion */
    memcpy(g_wa_pal, orig_pal, sizeof(orig_pal));
    wa_gfx_pal_commit();
    wa_present();

    /* 0x004012de: Wait until t0 + 7500ms (0x1d4c) */
    while (!skipped && (wa_ticks_ms() - t0) < 7500u) {
        wa_present();
        if (poll_skip()) { skipped = 1; break; }
        wa_sleep_ms(16);
    }

    /* 0x0040130f..0x00401383: Venetian-blind wipe top & bottom */
    for (int ebx = 0; ebx < 170 && !skipped; ebx += 5) {
        int y = ebx;
        for (int k = 0; k < 5; k++) {
            if (y >= 0) {
                wa_gfx_hline(0, WA_SCREEN_W - 1, y, 0);
                wa_gfx_hline(0, WA_SCREEN_W - 1, WA_SCREEN_H - 1 - y, 0);
            }
            y -= 4;
        }
        if (ebx & 1) {
            wa_present();
            uint32_t fstart = wa_ticks_ms();
            while (!skipped && (wa_ticks_ms() - fstart) < 50u) {
                if (poll_skip()) { skipped = 1; break; }
                wa_sleep_ms(10);
            }
        }
    }

    /* 0x00401385: Wait until t0 + 9500ms (0x251c) */
    while (!skipped && (wa_ticks_ms() - t0) < 9500u) {
        wa_present();
        if (poll_skip()) { skipped = 1; break; }
        wa_sleep_ms(16);
    }

    wa_gfx_fade_to_black(5);
    wa_bgm_stop();
    free(grp);
}

/* ============================================================================
 * Title Screen (matches WhiteAlb.exe v2.01 0x00428800..0x00428b80)
 * ============================================================================ */
static void draw_title_frame(const uint8_t *bg_gad, size_t bg_sz,
                             const uint8_t *btn_gad, size_t btn_sz,
                             int selected) {
    wa_gfx_blit_gad(bg_gad, bg_sz, 0, 0, 0, -1);
    /* Exact coordinates from 0x00428800: x=0xb2 (178), y=0xf0 + i*0x2a (240 + i*42) */
    for (int i = 0; i < 5; i++) {
        uint32_t frame = (uint32_t)(i * 2 + (selected == i ? 1 : 0));
        wa_gfx_blit_gad(btn_gad, btn_sz, frame, 178, 240 + i * 42, -1);
    }
    wa_present();
}

int wa_run_title(void) {
    size_t bg_sz = 0, btn_sz = 0;
    uint8_t *bg_gad  = wa_pak_load("WATIT.pak", "n2tit000.gad", &bg_sz);
    uint8_t *btn_gad = wa_pak_load("WATIT.pak", "n2tit001.gad", &btn_sz);
    if (!bg_gad || !btn_gad) {
        free(bg_gad);
        free(btn_gad);
        return -1;
    }

    wa_gfx_clear(0);
    wa_gfx_load_c16("WATIT.pak", "n2tit000.c16", 0);
    wa_gfx_load_c16("WATIT.pak", "n2tit001.c16", 0);

    int selected = 0;
    wa_gfx_blit_gad(bg_gad, bg_sz, 0, 0, 0, -1);
    for (int i = 0; i < 5; i++) {
        wa_gfx_blit_gad(btn_gad, btn_sz, (uint32_t)(i * 2 + (i == selected ? 1 : 0)),
                        178, 240 + i * 42, -1);
    }

    /* Fade in from black */
    wa_gfx_fade_from_black(12);

    int last_mx = -1, last_my = -1;
    int result = -1;

    while (1) {
        WaInput in;
        wa_poll_input(&in);
        if (in.quit) {
            result = -1;
            break;
        }

        int prev_sel = selected;

        /* Mouse hit-testing (matches 0x00428910) */
        if (in.mouse_x != last_mx || in.mouse_y != last_my) {
            last_mx = in.mouse_x;
            last_my = in.mouse_y;
            for (int i = 0; i < 5; i++) {
                int x0 = 178, x1 = 458;
                int y0 = 240 + i * 42, y1 = y0 + 38;
                if (in.mouse_x >= x0 && in.mouse_x <= x1 &&
                    in.mouse_y >= y0 && in.mouse_y <= y1) {
                    selected = i;
                    break;
                }
            }
        }

        /* Keyboard / Controller navigation */
        if (in.key_up) {
            selected = (selected + 4) % 5;
            wa_se_play_id(3);
        } else if (in.key_down) {
            selected = (selected + 1) % 5;
            wa_se_play_id(3);
        }

        if (selected != prev_sel) {
            draw_title_frame(bg_gad, bg_sz, btn_gad, btn_sz, selected);
        }

        /* Confirm click or OK */
        if (in.mouse_left_click) {
            /* Hidden logo Easter egg hitbox (0x00428948: x=310..330, y=76..94) */
            if (in.mouse_x >= 310 && in.mouse_x <= 330 &&
                in.mouse_y >= 76 && in.mouse_y <= 94) {
                wa_se_play_id(0);
                result = 5;
                break;
            }
            for (int i = 0; i < 5; i++) {
                int x0 = 178, x1 = 458;
                int y0 = 240 + i * 42, y1 = y0 + 38;
                if (in.mouse_x >= x0 && in.mouse_x <= x1 &&
                    in.mouse_y >= y0 && in.mouse_y <= y1) {
                    wa_se_play_id(0);
                    result = i;
                    break;
                }
            }
            if (result >= 0) break;
        } else if (in.key_ok) {
            wa_se_play_id(0);
            result = selected;
            break;
        }

        wa_present();
        wa_sleep_ms(16);
    }

    wa_gfx_fade_to_black(10);
    free(bg_gad);
    free(btn_gad);
    return result;
}

/* ============================================================================
 * Opening Sequence (matches WhiteAlb.exe v2.01 0x0041e720..0x0041efed)
 * ============================================================================ */
typedef struct {
    uint8_t *grp;
    size_t   sz;
    int      id;
} OpSlot;

static int op_load_slot(OpSlot *s, int id) {
    char gname[32], cname[32];
    snprintf(gname, sizeof(gname), "n2op%03d.grp", id);
    snprintf(cname, sizeof(cname), "n2op%03d.c16", id);
    free(s->grp);
    s->grp = wa_pak_load("WAOP.pak", gname, &s->sz);
    s->id = id;
    wa_gfx_load_c16("WAOP.pak", cname, 0);
    return s->grp ? 0 : -1;
}

static void op_show_cut(OpSlot *s, int id) {
    if (op_load_slot(s, id) == 0) {
        wa_gfx_blit_grp(s->grp, s->sz, 0, 0, -1);
        wa_gfx_pal_commit();
        wa_present();
    }
}

static void op_wait_until(uint32_t t0, uint32_t target_ms, int *skipped) {
    while (!*skipped) {
        uint32_t el = wa_ticks_ms() - t0;
        if (el >= target_ms) break;
        wa_present();
        if (poll_skip()) { *skipped = 1; break; }
        wa_sleep_ms(16);
    }
}

static void op_dissolve_in(OpSlot *s, int id, int total_ms, int *skipped) {
    if (*skipped || op_load_slot(s, id) != 0) return;
    wa_gfx_pal_commit();
    int step_ms = total_ms / 8;
    if (step_ms < 16) step_ms = 16;
    for (int step = 0; step < 8 && !*skipped; step++) {
        wa_gfx_blit_grp_dissolve(s->grp, s->sz, step);
        wa_present();
        uint32_t fs = wa_ticks_ms();
        while (!*skipped && (wa_ticks_ms() - fs) < (uint32_t)step_ms) {
            wa_present();
            if (poll_skip()) { *skipped = 1; break; }
            wa_sleep_ms(16);
        }
    }
    if (!*skipped) {
        wa_gfx_blit_grp(s->grp, s->sz, 0, 0, -1);
        wa_present();
    }
}

static void op_fade_to(uint8_t r, uint8_t g, uint8_t b, int dur_ms, int *skipped) {
    if (*skipped) return;
    WaPalEntry from[256];
    memcpy(from, g_wa_pal_cur, sizeof(from));
    uint32_t s = wa_ticks_ms();
    while (!*skipped) {
        uint32_t el = wa_ticks_ms() - s;
        int f = (dur_ms > 0) ? (int)(el * 255u / (uint32_t)dur_ms) : 255;
        if (f > 255) f = 255;
        wa_gfx_pal_lerp_to(from, r, g, b, f);
        wa_present();
        if (el >= (uint32_t)dur_ms) break;
        if (poll_skip()) { *skipped = 1; break; }
        wa_sleep_ms(16);
    }
}

static void op_fade_in_from(uint8_t r, uint8_t g, uint8_t b, int dur_ms, int *skipped) {
    if (*skipped) return;
    uint32_t s = wa_ticks_ms();
    while (!*skipped) {
        uint32_t el = wa_ticks_ms() - s;
        int inv = (dur_ms > 0) ? 255 - (int)(el * 255u / (uint32_t)dur_ms) : 0;
        if (inv < 0) inv = 0;
        wa_gfx_pal_lerp_to(g_wa_pal, r, g, b, inv);
        wa_present();
        if (el >= (uint32_t)dur_ms) break;
        if (poll_skip()) { *skipped = 1; break; }
        wa_sleep_ms(16);
    }
}

static void op_curtain_out(int dur_ms, uint8_t col_idx, int *skipped) {
    if (*skipped) return;
    int steps = dur_ms / 16;
    if (steps < 8) steps = 8;
    for (int s = 1; s <= steps && !*skipped; s++) {
        int half = (WA_SCREEN_W / 2) * s / steps;
        wa_gfx_curtain_x(0, half, col_idx);
        wa_gfx_curtain_x(WA_SCREEN_W - half, WA_SCREEN_W - 1, col_idx);
        wa_present();
        if (poll_skip()) { *skipped = 1; break; }
        wa_sleep_ms(16);
    }
}

static void op_curtain_in(OpSlot *slot, int id, int dur_ms, int *skipped) {
    if (*skipped || op_load_slot(slot, id) != 0) return;
    wa_gfx_pal_commit();
    int w = (int)rd_u16(slot->grp + 0);
    int h = (int)rd_u16(slot->grp + 2);
    if (w < WA_SCREEN_W || h < WA_SCREEN_H) {
        wa_gfx_blit_grp(slot->grp, slot->sz, 0, 0, -1);
        wa_present();
        return;
    }
    int steps = dur_ms / 16;
    if (steps < 8) steps = 8;
    const uint8_t *src = slot->grp + 4;
    for (int s = 1; s <= steps && !*skipped; s++) {
        int half = (WA_SCREEN_W / 2) * s / steps;
        int x0 = (WA_SCREEN_W / 2) - half;
        int x1 = (WA_SCREEN_W / 2) + half;
        if (x0 < 0) x0 = 0;
        if (x1 > WA_SCREEN_W) x1 = WA_SCREEN_W;
        for (int y = 0; y < WA_SCREEN_H; y++) {
            memcpy(g_wa_fb + y * WA_SCREEN_W + x0, src + y * w + x0, (size_t)(x1 - x0));
        }
        wa_present();
        if (poll_skip()) { *skipped = 1; break; }
        wa_sleep_ms(16);
    }
}

/* Smooth pan/scroll with simultaneous fade in/out (matches 0x41de20 & 0x41dcc0) */
static void op_scroll_fade(const uint8_t *grp, size_t sz, int is_vertical,
                           int start_pos, int end_pos, int dur_ms,
                           int fade_in_ms, int fade_out_ms,
                           uint8_t fr, uint8_t fg, uint8_t fb, int *skipped) {
    if (*skipped || !grp || sz < 4) return;
    uint32_t t_start = wa_ticks_ms();
    while (!*skipped) {
        uint32_t el = wa_ticks_ms() - t_start;
        if (el > (uint32_t)dur_ms) el = (uint32_t)dur_ms;
        int pos = start_pos + (int)((int64_t)(end_pos - start_pos) * (int64_t)el / dur_ms);
        if (is_vertical) wa_gfx_blit_grp(grp, sz, 0, pos, -1);
        else             wa_gfx_blit_grp(grp, sz, pos, 0, -1);

        int fade_factor = 0;
        if (fade_in_ms > 0 && (int)el < fade_in_ms) {
            fade_factor = 255 - (int)(el * 255u / (uint32_t)fade_in_ms);
        } else if (fade_out_ms > 0 && (int)(dur_ms - (int)el) < fade_out_ms) {
            int rem = dur_ms - (int)el;
            fade_factor = 255 - (int)((uint32_t)rem * 255u / (uint32_t)fade_out_ms);
        }
        wa_gfx_pal_lerp_to(g_wa_pal, fr, fg, fb, fade_factor);
        wa_present();
        if (el >= (uint32_t)dur_ms) break;
        if (poll_skip()) { *skipped = 1; break; }
        wa_sleep_ms(16);
    }
}

/* Rapid-cut + 25-frame portrait animation (matches 0x41e550 & 0x41f0b0) */
static void op_run_portrait_anim(uint32_t op_t0, int *skipped) {
    static const int k_seq[16] = { 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 3, 3, 2, 2, 1, 1 };
    static const uint32_t k_dur[16] = { 150, 40, 40, 40, 150, 40, 40, 40, 150, 40, 40, 40, 150, 40, 40, 40 };

    uint8_t *bg_grps[5] = { NULL };
    size_t   bg_szs[5]  = { 0 };
    uint8_t *gad = NULL;
    size_t   gad_sz = 0;

    for (int i = 0; i < 5; i++) {
        char gn[32];
        snprintf(gn, sizeof(gn), "n2op%03d.grp", 21 + i);
        bg_grps[i] = wa_pak_load("WAOP.pak", gn, &bg_szs[i]);
    }
    gad = wa_pak_load("WAOP.pak", "n2opa000.gad", &gad_sz);
    wa_gfx_load_c16("WAOP.pak", "n2op021.c16", 1);

    int seq_idx = 0;
    int phase = 0;
    uint32_t step_t0 = wa_ticks_ms();
    uint32_t phase_t0 = step_t0;

    while (!*skipped && (wa_ticks_ms() - op_t0) < 100600u) {
        uint32_t now = wa_ticks_ms();
        if (now - step_t0 >= k_dur[seq_idx]) {
            step_t0 = now;
            seq_idx = (seq_idx + 1) % 16;
        }
        if ((now - op_t0) >= 98000u && phase < 4 && (now - phase_t0) >= 150u) {
            phase_t0 = now;
            phase++;
        }

        int slot_idx = k_seq[seq_idx];
        if (bg_grps[slot_idx]) {
            wa_gfx_blit_grp(bg_grps[slot_idx], bg_szs[slot_idx], 0, 0, -1);
        }
        if (gad) {
            /* Exact frame formula from 0x41f119: slot_idx + 5 * phase (0..24) at (240, 64) */
            uint32_t frame = (uint32_t)(slot_idx + phase * 5);
            wa_gfx_blit_gad(gad, gad_sz, frame, 240, 64, -1);
        }
        wa_present();
        if (poll_skip()) { *skipped = 1; break; }
        wa_sleep_ms(16);
    }

    for (int i = 0; i < 5; i++) free(bg_grps[i]);
    free(gad);
}

void wa_run_opening(void) {
    OpSlot cur = { NULL, 0, -1 };
    int skipped = 0;

    wa_gfx_clear(0);
    wa_gfx_pal_fill(0, 0, 0);
    wa_present();

    /* 0x0041ef98: Start CD-DA Track 3 (WHITE ALBUM OP) */
    wa_bgm_play(3, 0);
    uint32_t t0 = wa_ticks_ms();

    /* 0x0041e788: Start snow & show n2op000 */
    wa_fx_set_weather(WA_WEATHER_SNOW);
    op_show_cut(&cur, 0);

    /* 0x0041e79f (2,000 ms) */
    op_wait_until(t0, 2000u, &skipped);

    /* 0x0041e7b6 (8,700 ms): Reveal n2op018 */
    op_wait_until(t0, 8700u, &skipped);
    op_dissolve_in(&cur, 18, 1200, &skipped);

    /* 0x0041e80a (13,300 ms): Dissolve n2op002 */
    op_wait_until(t0, 13300u, &skipped);
    op_dissolve_in(&cur, 2, 480, &skipped);

    /* 0x0041e857 (26,700 ms): Fade n2op002 to black, stop snow, fade in n2op003 */
    op_wait_until(t0, 26700u, &skipped);
    op_fade_to(0, 0, 0, 600, &skipped);
    wa_fx_set_weather(WA_WEATHER_NONE);
    if (!skipped && op_load_slot(&cur, 3) == 0) {
        wa_gfx_blit_grp(cur.grp, cur.sz, 0, 0, -1);
        op_fade_in_from(0, 0, 0, 300, &skipped);
    }

    /* 0x0041e892 (27,600 ms): Wipe out to white, wipe in n2op004, dissolve n2op026 */
    op_wait_until(t0, 27600u, &skipped);
    op_curtain_out(420, 6, &skipped);
    op_curtain_in(&cur, 4, 420, &skipped);
    op_dissolve_in(&cur, 26, 480, &skipped);

    /* 0x0041e9a9 (36,500 ms): Dissolve n2op004 */
    op_wait_until(t0, 36500u, &skipped);
    op_dissolve_in(&cur, 4, 480, &skipped);

    /* 0x0041e9f2 (38,000 ms): Fade n2op004 to white, pan n2op005 (1280x480) 0 -> -639 over 9s */
    op_wait_until(t0, 38000u, &skipped);
    op_fade_to(255, 255, 255, 1000, &skipped);
    if (!skipped && op_load_slot(&cur, 5) == 0) {
        op_scroll_fade(cur.grp, cur.sz, 0, 0, -639, 9000, 1500, 1500, 255, 255, 255, &skipped);
    }
    if (!skipped && op_load_slot(&cur, 7) == 0) {
        wa_gfx_blit_grp(cur.grp, cur.sz, 0, 0, -1);
        op_fade_in_from(255, 255, 255, 200, &skipped);
    }

    /* 0x0041ea6c (56,500 ms): Horizontal curtain wipe n2op007 -> n2op006 */
    op_wait_until(t0, 56500u, &skipped);
    op_curtain_out(420, 6, &skipped);
    op_curtain_in(&cur, 6, 420, &skipped);

    /* 0x0041eac4 (65,000 ms): Cut to n2op009 */
    op_wait_until(t0, 65000u, &skipped);
    if (!skipped && op_load_slot(&cur, 9) == 0) {
        wa_gfx_blit_grp(cur.grp, cur.sz, 0, 0, -1);
        op_fade_in_from(255, 255, 255, 140, &skipped);
    }

    /* 0x0041eb45 (65,600 ms): Rapid cuts n2op010 -> n2op011 -> n2op019 */
    op_wait_until(t0, 65600u, &skipped);
    if (!skipped) op_show_cut(&cur, 10);
    if (!skipped) { uint32_t w = wa_ticks_ms(); while (!skipped && wa_ticks_ms() - w < 180u) { if (poll_skip()) skipped = 1; wa_sleep_ms(16); } }
    if (!skipped) op_show_cut(&cur, 11);
    if (!skipped) { uint32_t w = wa_ticks_ms(); while (!skipped && wa_ticks_ms() - w < 180u) { if (poll_skip()) skipped = 1; wa_sleep_ms(16); } }
    if (!skipped) op_show_cut(&cur, 19);

    /* 0x0041ebdb (66,200 ms): Cut to n2op012 */
    op_wait_until(t0, 66200u, &skipped);
    if (!skipped) op_show_cut(&cur, 12);

    /* 0x0041ebfd (67,200 ms): Dissolve n2op013 */
    op_wait_until(t0, 67200u, &skipped);
    op_dissolve_in(&cur, 13, 480, &skipped);

    /* 0x0041ec60 (71,500 ms), 0x0041ec90 (76,500 ms), 0x0041ecc0 (81,700 ms): White flash cuts 14, 15, 16 */
    op_wait_until(t0, 71500u, &skipped);
    if (!skipped && op_load_slot(&cur, 14) == 0) { wa_gfx_blit_grp(cur.grp, cur.sz, 0, 0, -1); op_fade_in_from(255, 255, 255, 200, &skipped); }
    op_wait_until(t0, 76500u, &skipped);
    if (!skipped && op_load_slot(&cur, 15) == 0) { wa_gfx_blit_grp(cur.grp, cur.sz, 0, 0, -1); op_fade_in_from(255, 255, 255, 200, &skipped); }
    op_wait_until(t0, 81700u, &skipped);
    if (!skipped && op_load_slot(&cur, 16) == 0) { wa_gfx_blit_grp(cur.grp, cur.sz, 0, 0, -1); op_fade_in_from(255, 255, 255, 200, &skipped); }

    /* 0x0041ecf9 (86,500 ms): n2op017 (640x960) vertical pan y = -480 -> 0 over 7,000ms */
    op_wait_until(t0, 86500u, &skipped);
    if (!skipped && op_load_slot(&cur, 17) == 0) {
        op_scroll_fade(cur.grp, cur.sz, 1, -480, 0, 7000, 1500, 0, 255, 255, 255, &skipped);
    }

    /* 0x0041ed91 (95,500 ms .. 100,600 ms): Rapid portrait cuts + n2opa000.gad animation */
    op_wait_until(t0, 95500u, &skipped);
    if (!skipped) op_run_portrait_anim(t0, &skipped);
    op_fade_to(0, 0, 0, 1500, &skipped);

    /* 0x0041ee3d (103,600 ms): n2op020 (640x1440) at y=-960 + blizzard snowex + fade from black */
    op_wait_until(t0, 103600u, &skipped);
    wa_fx_set_weather(WA_WEATHER_SNOWEX);
    if (!skipped && op_load_slot(&cur, 20) == 0) {
        wa_gfx_blit_grp(cur.grp, cur.sz, 0, -960, -1);
        op_fade_in_from(0, 0, 0, 1500, &skipped);
    }

    /* 0x0041ee8d (105,700 ms): Vertical scroll y = -960 -> 0 over 16,500ms under blizzard */
    op_wait_until(t0, 105700u, &skipped);
    if (!skipped && cur.grp) {
        op_scroll_fade(cur.grp, cur.sz, 1, -960, 0, 16500, 0, 0, 0, 0, 0, &skipped);
    }

    /* 0x0041eeb6 (125,000 ms): Fade to white over 2,000ms */
    op_wait_until(t0, 125000u, &skipped);
    op_fade_to(255, 255, 255, 2000, &skipped);

    /* 0x0041eed2 (130,000 ms): End OP */
    op_wait_until(t0, 130000u, &skipped);
    wa_fx_set_weather(WA_WEATHER_NONE);
    wa_gfx_fade_to_black(8);
    wa_bgm_stop();
    free(cur.grp);
}
