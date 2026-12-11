#include "effects.h"
#include "gfx.h"
#include "wa.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint16_t rd_u16(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static int poll_skip_guarded(uint32_t t0, uint32_t guard_ms) {
    WaInput in;
    wa_poll_input(&in);
    if (in.quit) return 1;
    if (guard_ms > 0 && (wa_ticks_ms() - t0) < guard_ms) return 0;
    return (in.mouse_left_click || in.mouse_right_click ||
            in.key_ok || in.key_cancel || in.key_skip) ? 1 : 0;
}

static void logo_fade_lerp(const WaPalEntry from[16], const WaPalEntry to[16],
                           uint32_t dur_ms, uint32_t logo_t0, int *skipped) {
    if (*skipped) return;
    uint32_t start = wa_ticks_ms();
    while (!*skipped) {
        uint32_t el = wa_ticks_ms() - start;
        if (el > dur_ms) el = dur_ms;
        /* Match 0x436280 51-step (step=5) palette fade curve */
        uint32_t step = (dur_ms > 0) ? (el * 51u / dur_ms) : 51u;
        if (step > 51u) step = 51u;
        uint32_t f = step * 5u;
        uint32_t inv = 255u - f;
        for (int i = 0; i < 16; i++) {
            g_wa_pal_cur[i].r = (uint8_t)((from[i].r * inv + to[i].r * f) / 255u);
            g_wa_pal_cur[i].g = (uint8_t)((from[i].g * inv + to[i].g * f) / 255u);
            g_wa_pal_cur[i].b = (uint8_t)((from[i].b * inv + to[i].b * f) / 255u);
            g_wa_pal_cur[i].flags = 1;
        }
        wa_present();
        if (el >= dur_ms) break;
        if (poll_skip_guarded(logo_t0, 350u)) { *skipped = 1; break; }
        wa_sleep_ms(16);
    }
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

    WaPalEntry orig_pal[16], black_pal[16], white_pal[16], leaf_only_pal[16];
    memcpy(orig_pal, g_wa_pal, sizeof(orig_pal));
    memset(black_pal, 0, sizeof(black_pal));
    for (int i = 0; i < 16; i++) {
        white_pal[i].r = 255; white_pal[i].g = 255; white_pal[i].b = 255; white_pal[i].flags = 1;
    }

    int w = (int)rd_u16(grp + 0);
    int h = (int)rd_u16(grp + 2);
    int dx = (WA_SCREEN_W >= w) ? (WA_SCREEN_W - w) / 2 : -((w - WA_SCREEN_W) / 2);
    int dy = (WA_SCREEN_H >= h) ? (WA_SCREEN_H - h) / 2 : 0;

    /* 0x00401134: Start CD-DA Track 2, record t0 */
    wa_bgm_play(2, 0);
    uint32_t t0 = wa_ticks_ms();
    int skipped = 0;

    /* 0x00436340(20): Fade from black to white (51 * 20ms = 1,020ms) */
    memcpy(g_wa_pal_cur, black_pal, sizeof(black_pal));
    wa_gfx_clear(15);
    logo_fade_lerp(black_pal, white_pal, 1020u, t0, &skipped);

    /* 0x0040118b..0x00436410(20): Fade green leaf (0..4) in from white over 1,020ms, keep "Leaf" (5..14) white */
    memcpy(leaf_only_pal, white_pal, sizeof(leaf_only_pal));
    memcpy(leaf_only_pal, orig_pal, sizeof(WaPalEntry) * 5);
    wa_gfx_blit_grp(grp, grp_sz, dx, dy, -1);
    logo_fade_lerp(white_pal, leaf_only_pal, 1020u, t0, &skipped);

    while (!skipped && (wa_ticks_ms() - t0) < 2000u) {
        wa_present();
        if (poll_skip_guarded(t0, 350u)) { skipped = 1; break; }
        wa_sleep_ms(16);
    }

    /* 0x0040123e..0x004012d8 + 0x00401400: 60-frame iridescent shimmer (40ms/frame = 2,400ms)
     * 0x401400 initializes work[5..14] to white {255,255,255} when t < 0 so text emerges smoothly. */
    static const int8_t k_delta[5][3] = {
        {  0,  0, -8 },
        { -8,  0,  8 },
        {  8, -8,  0 },
        {  0,  0, -8 },
        { -8,  0,  8 }
    };
    uint8_t work[16][3];
    for (int i = 0; i < 16; i++) {
        work[i][0] = 255;
        work[i][1] = 255;
        work[i][2] = 255;
    }

    uint32_t shimmer_t0 = wa_ticks_ms();
    int done_step = -1;
    while (!skipped) {
        int target = (int)((wa_ticks_ms() - shimmer_t0) / 40u);
        if (target >= 60) target = 59;
        while (done_step < target) {
            done_step++;
            for (int idx = 5; idx < 15; idx++) {
                int t = idx + done_step - 15;
                if (t < 0) {
                    work[idx][0] = 255;
                    work[idx][1] = 255;
                    work[idx][2] = 255;
                } else {
                    int k = t / 10;
                    if (k < 5) {
                        work[idx][0] = (uint8_t)(work[idx][0] + k_delta[k][0]);
                        work[idx][1] = (uint8_t)(work[idx][1] + k_delta[k][1]);
                        work[idx][2] = (uint8_t)(work[idx][2] + k_delta[k][2]);
                    }
                }
                g_wa_pal_cur[idx].r = work[idx][0];
                g_wa_pal_cur[idx].g = work[idx][1];
                g_wa_pal_cur[idx].b = work[idx][2];
            }
        }
        wa_present();
        if ((wa_ticks_ms() - shimmer_t0) >= 2400u) break;
        if (poll_skip_guarded(t0, 350u)) { skipped = 1; break; }
        wa_sleep_ms(16);
    }

    /* 0x004363d0(20): Fade from shimmer palette to final orig_pal over 1,020ms */
    if (!skipped) {
        WaPalEntry from_shimmer[16];
        memcpy(from_shimmer, g_wa_pal_cur, sizeof(from_shimmer));
        logo_fade_lerp(from_shimmer, orig_pal, 1020u, t0, &skipped);
    }
    memcpy(g_wa_pal, orig_pal, sizeof(orig_pal));
    wa_gfx_pal_commit();
    wa_present();

    /* 0x004012de: Wait until t0 + 7500ms (0x1d4c) */
    while (!skipped && (wa_ticks_ms() - t0) < 7500u) {
        wa_present();
        if (poll_skip_guarded(t0, 350u)) { skipped = 1; break; }
        wa_sleep_ms(16);
    }

    /* 0x0040130f..0x00401383: Venetian-blind wipe top & bottom (~50ms per visible pass) */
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
                if (poll_skip_guarded(t0, 350u)) { skipped = 1; break; }
                wa_sleep_ms(10);
            }
        }
    }

    /* 0x00401385: Wait until t0 + 9500ms (0x251c) */
    while (!skipped && (wa_ticks_ms() - t0) < 9500u) {
        wa_present();
        if (poll_skip_guarded(t0, 350u)) { skipped = 1; break; }
        wa_sleep_ms(16);
    }

    /* 0x00436380(5): Final fade to black (51 * 5ms = 255ms) */
    if (!skipped) {
        WaPalEntry cur[16];
        memcpy(cur, g_wa_pal_cur, sizeof(cur));
        logo_fade_lerp(cur, black_pal, 255u, t0, &skipped);
    } else {
        wa_gfx_pal_fill(0, 0, 0);
        wa_present();
    }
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

static uint32_t op_elapsed_ms(uint32_t wall_t0) {
    int pos = wa_bgm_pos_ms();
    if (pos >= 0) return (uint32_t)pos;
    return wa_ticks_ms() - wall_t0;
}

static uint8_t op_brightest_idx(void) {
    uint8_t best = 0;
    int best_lum = -1;
    for (int i = 0; i < 256; i++) {
        int lum = (int)g_wa_pal_cur[i].r + (int)g_wa_pal_cur[i].g + (int)g_wa_pal_cur[i].b;
        if (lum > best_lum) { best_lum = lum; best = (uint8_t)i; }
    }
    return best;
}

static void op_wait_until(uint32_t wall_t0, uint32_t target_ms, int *skipped) {
    while (!*skipped) {
        if (op_elapsed_ms(wall_t0) >= target_ms) break;
        wa_present();
        if (poll_skip_guarded(wall_t0, 300u)) { *skipped = 1; break; }
        wa_sleep_ms(16);
    }
}

/* Smooth RGB cross-fade (0x41625f, mode 1) over dur_ms (480ms) */
static void op_crossfade_to(OpSlot *s, int id, int dur_ms, uint32_t *snap,
                            uint32_t wall_t0, int *skipped) {
    if (*skipped) return;
    if (snap) {
        wa_gfx_blend_stop();
        wa_gfx_render_argb(snap);
    }
    if (op_load_slot(s, id) != 0) return;
    wa_gfx_blit_grp(s->grp, s->sz, 0, 0, -1);
    wa_gfx_pal_commit();
    if (!snap || dur_ms <= 0) {
        wa_present();
        return;
    }
    uint32_t t_start = wa_ticks_ms();
    while (!*skipped) {
        uint32_t el = wa_ticks_ms() - t_start;
        if (el > (uint32_t)dur_ms) el = (uint32_t)dur_ms;
        int alpha = (int)((uint64_t)el * 255u / (uint64_t)dur_ms);
        wa_gfx_blend_start(snap, 1, alpha);
        wa_present();
        if (el >= (uint32_t)dur_ms) break;
        if (poll_skip_guarded(wall_t0, 300u)) { *skipped = 1; break; }
        wa_sleep_ms(16);
    }
    wa_gfx_blend_stop();
    wa_present();
}

/* Left-to-right 64px feathered alpha sweep (0x416b83, type 0xd) over dur_ms (1,500ms) */
static void op_sweep_lr_to(OpSlot *s, int id, int dur_ms, uint32_t *snap,
                           uint32_t wall_t0, int *skipped) {
    if (*skipped) return;
    if (snap) {
        wa_gfx_blend_stop();
        wa_gfx_render_argb(snap);
    }
    if (op_load_slot(s, id) != 0) return;
    wa_gfx_blit_grp(s->grp, s->sz, 0, 0, -1);
    wa_gfx_pal_commit();
    if (!snap || dur_ms <= 0) {
        wa_present();
        return;
    }
    uint32_t t_start = wa_ticks_ms();
    while (!*skipped) {
        uint32_t el = wa_ticks_ms() - t_start;
        if (el > (uint32_t)dur_ms) el = (uint32_t)dur_ms;
        int edge = (int)((uint64_t)(WA_SCREEN_W + 64) * (uint64_t)el / (uint64_t)dur_ms);
        wa_gfx_blend_start(snap, 2, edge);
        wa_present();
        if (el >= (uint32_t)dur_ms) break;
        if (poll_skip_guarded(wall_t0, 300u)) { *skipped = 1; break; }
        wa_sleep_ms(16);
    }
    wa_gfx_blend_stop();
    wa_present();
}

static void op_fade_to(uint8_t r, uint8_t g, uint8_t b, int dur_ms,
                       uint32_t wall_t0, int *skipped) {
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
        if (poll_skip_guarded(wall_t0, 300u)) { *skipped = 1; break; }
        wa_sleep_ms(16);
    }
}

static void op_fade_in_from(uint8_t r, uint8_t g, uint8_t b, int dur_ms,
                            uint32_t wall_t0, int *skipped) {
    if (*skipped) return;
    uint32_t s = wa_ticks_ms();
    while (!*skipped) {
        uint32_t el = wa_ticks_ms() - s;
        int inv = (dur_ms > 0) ? 255 - (int)(el * 255u / (uint32_t)dur_ms) : 0;
        if (inv < 0) inv = 0;
        wa_gfx_pal_lerp_to(g_wa_pal, r, g, b, inv);
        wa_present();
        if (el >= (uint32_t)dur_ms) break;
        if (poll_skip_guarded(wall_t0, 300u)) { *skipped = 1; break; }
        wa_sleep_ms(16);
    }
}

static void op_curtain_out(int dur_ms, uint8_t col_idx, uint32_t wall_t0, int *skipped) {
    if (*skipped) return;
    uint32_t t_start = wa_ticks_ms();
    while (!*skipped) {
        uint32_t el = wa_ticks_ms() - t_start;
        if (el > (uint32_t)dur_ms) el = (uint32_t)dur_ms;
        int half = (dur_ms > 0) ? (int)((uint64_t)(WA_SCREEN_W / 2) * el / (uint64_t)dur_ms) : (WA_SCREEN_W / 2);
        wa_gfx_curtain_x(0, half, col_idx);
        wa_gfx_curtain_x(WA_SCREEN_W - half, WA_SCREEN_W - 1, col_idx);
        wa_present();
        if (el >= (uint32_t)dur_ms) break;
        if (poll_skip_guarded(wall_t0, 300u)) { *skipped = 1; break; }
        wa_sleep_ms(16);
    }
}

static void op_curtain_in(OpSlot *slot, int id, int dur_ms, uint32_t wall_t0, int *skipped) {
    if (*skipped || op_load_slot(slot, id) != 0) return;
    wa_gfx_pal_commit();
    int w = (int)rd_u16(slot->grp + 0);
    int h = (int)rd_u16(slot->grp + 2);
    if (w < WA_SCREEN_W || h < WA_SCREEN_H) {
        wa_gfx_blit_grp(slot->grp, slot->sz, 0, 0, -1);
        wa_present();
        return;
    }
    const uint8_t *src = slot->grp + 4;
    uint32_t t_start = wa_ticks_ms();
    while (!*skipped) {
        uint32_t el = wa_ticks_ms() - t_start;
        if (el > (uint32_t)dur_ms) el = (uint32_t)dur_ms;
        int half = (dur_ms > 0) ? (int)((uint64_t)(WA_SCREEN_W / 2) * el / (uint64_t)dur_ms) : (WA_SCREEN_W / 2);
        int x0 = (WA_SCREEN_W / 2) - half;
        int x1 = (WA_SCREEN_W / 2) + half;
        if (x0 < 0) x0 = 0;
        if (x1 > WA_SCREEN_W) x1 = WA_SCREEN_W;
        for (int y = 0; y < WA_SCREEN_H; y++) {
            memcpy(g_wa_fb + y * WA_SCREEN_W + x0, src + y * w + x0, (size_t)(x1 - x0));
        }
        wa_present();
        if (el >= (uint32_t)dur_ms) break;
        if (poll_skip_guarded(wall_t0, 300u)) { *skipped = 1; break; }
        wa_sleep_ms(16);
    }
}

/* Smooth pan/scroll with simultaneous fade in/out (matches 0x41de20 & 0x41dcc0) */
static void op_scroll_fade(const uint8_t *grp, size_t sz, int is_vertical,
                           int start_pos, int end_pos, int dur_ms,
                           int fade_in_ms, int fade_out_ms,
                           uint8_t fr, uint8_t fg, uint8_t fb,
                           uint32_t wall_t0, int *skipped) {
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
        if (poll_skip_guarded(wall_t0, 300u)) { *skipped = 1; break; }
        wa_sleep_ms(16);
    }
}

/* Rapid-cut + 25-frame portrait animation (matches 0x41e550 & 0x41f0b0) */
static void op_run_portrait_anim(uint32_t wall_t0, int *skipped) {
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
    uint32_t step_t0 = wa_ticks_ms();

    while (!*skipped) {
        uint32_t el = op_elapsed_ms(wall_t0);
        if (el >= 100600u) break;

        uint32_t now = wa_ticks_ms();
        if (now - step_t0 >= k_dur[seq_idx]) {
            step_t0 = now;
            seq_idx = (seq_idx + 1) % 16;
        }
        /* Original phase advances 0..4 every 150ms starting at 100,000ms (0x186a0) */
        int phase = (el >= 100000u) ? (int)((el - 100000u) / 150u) : 0;
        if (phase > 4) phase = 4;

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
        if (poll_skip_guarded(wall_t0, 300u)) { *skipped = 1; break; }
        wa_sleep_ms(16);
    }

    for (int i = 0; i < 5; i++) free(bg_grps[i]);
    free(gad);
}

void wa_run_opening(void) {
    OpSlot cur = { NULL, 0, -1 };
    int skipped = 0;
    uint32_t *snap = (uint32_t *)malloc((size_t)(WA_SCREEN_W * WA_SCREEN_H) * sizeof(uint32_t));

    wa_gfx_blend_stop();
    wa_gfx_clear(0);
    wa_gfx_pal_fill(0, 0, 0);
    wa_present();

    /* 0x0041ef98: Start CD-DA Track 3 (WHITE ALBUM OP) */
    wa_bgm_play(3, 0);
    uint32_t wall_t0 = wa_ticks_ms();

    /* 0x0041e788: Start snow (0x428e60(0, 640): 0 active flakes, 640ms interval) & show n2op000 */
    wa_fx_start(WA_FX_SNOW, 0, 640);
    op_show_cut(&cur, 0);

    /* 0x0041e79f (2,000 ms): 0x428e20(100) ramps up snow spawn rate to 100ms */
    op_wait_until(wall_t0, 2000u, &skipped);
    wa_fx_wait(WA_FX_SNOW, 100);

    /* 0x0041e7b6 (8,700 ms): 0x416b83 (0xd) 1,500ms L->R feathered alpha sweep to n2op018 */
    op_wait_until(wall_t0, 8700u, &skipped);
    op_sweep_lr_to(&cur, 18, 1500, snap, wall_t0, &skipped);

    /* 0x0041e80a (13,300 ms): 0x41625f (1) 480ms smooth RGB cross-fade to n2op002 */
    op_wait_until(wall_t0, 13300u, &skipped);
    op_crossfade_to(&cur, 2, 480, snap, wall_t0, &skipped);

    /* 0x0041e857 (26,700 ms): Fade n2op002 to black, stop snow, fade in n2op003 */
    op_wait_until(wall_t0, 26700u, &skipped);
    op_fade_to(0, 0, 0, 600, wall_t0, &skipped);
    wa_fx_stop(WA_FX_SNOW, 0);
    if (!skipped && op_load_slot(&cur, 3) == 0) {
        wa_gfx_blit_grp(cur.grp, cur.sz, 0, 0, -1);
        op_fade_in_from(0, 0, 0, 300, wall_t0, &skipped);
    }

    /* 0x0041e892 (27,600 ms): 0x415b52 (8) 840ms out + 840ms in to/from WHITE -> n2op004, then 480ms cross-fade n2op026 */
    op_wait_until(wall_t0, 27600u, &skipped);
    op_curtain_out(840, op_brightest_idx(), wall_t0, &skipped);
    op_curtain_in(&cur, 4, 840, wall_t0, &skipped);
    op_crossfade_to(&cur, 26, 480, snap, wall_t0, &skipped);

    /* 0x0041e9a9 (36,500 ms): 0x41625f (1) 480ms smooth RGB cross-fade to n2op004 */
    op_wait_until(wall_t0, 36500u, &skipped);
    op_crossfade_to(&cur, 4, 480, snap, wall_t0, &skipped);

    /* 0x0041e9f2 (38,000 ms): Fade n2op004 to white, pan n2op005 (1280x480) 0 -> -639 over 9s */
    op_wait_until(wall_t0, 38000u, &skipped);
    op_fade_to(255, 255, 255, 1000, wall_t0, &skipped);
    if (!skipped && op_load_slot(&cur, 5) == 0) {
        op_scroll_fade(cur.grp, cur.sz, 0, 0, -639, 9000, 1500, 1500, 255, 255, 255, wall_t0, &skipped);
    }
    if (!skipped && op_load_slot(&cur, 7) == 0) {
        wa_gfx_blit_grp(cur.grp, cur.sz, 0, 0, -1);
        op_fade_in_from(255, 255, 255, 200, wall_t0, &skipped);
    }

    /* 0x0041ea6c (56,500 ms): 0x41da60 1,280ms out + 1,280ms in white curtain wipe n2op007 -> n2op006 */
    op_wait_until(wall_t0, 56500u, &skipped);
    op_curtain_out(1280, op_brightest_idx(), wall_t0, &skipped);
    op_curtain_in(&cur, 6, 1280, wall_t0, &skipped);

    /* 0x0041eac4 (65,000 ms): Cut to n2op009 */
    op_wait_until(wall_t0, 65000u, &skipped);
    if (!skipped && op_load_slot(&cur, 9) == 0) {
        wa_gfx_blit_grp(cur.grp, cur.sz, 0, 0, -1);
        op_fade_in_from(255, 255, 255, 140, wall_t0, &skipped);
    }

    /* 0x0041eb45 (65,600 ms): Rapid cuts n2op010 -> n2op011 -> n2op019 */
    op_wait_until(wall_t0, 65600u, &skipped);
    if (!skipped) op_show_cut(&cur, 10);
    if (!skipped) { uint32_t w = wa_ticks_ms(); while (!skipped && wa_ticks_ms() - w < 180u) { wa_present(); if (poll_skip_guarded(wall_t0, 300u)) skipped = 1; wa_sleep_ms(16); } }
    if (!skipped) op_show_cut(&cur, 11);
    if (!skipped) { uint32_t w = wa_ticks_ms(); while (!skipped && wa_ticks_ms() - w < 180u) { wa_present(); if (poll_skip_guarded(wall_t0, 300u)) skipped = 1; wa_sleep_ms(16); } }
    if (!skipped) op_show_cut(&cur, 19);

    /* 0x0041ebdb (66,200 ms): Cut to n2op012 */
    op_wait_until(wall_t0, 66200u, &skipped);
    if (!skipped) op_show_cut(&cur, 12);

    /* 0x0041ebfd (67,200 ms): 0x416966 (0xa) 840ms center-out wipe to n2op013 */
    op_wait_until(wall_t0, 67200u, &skipped);
    op_curtain_in(&cur, 13, 840, wall_t0, &skipped);

    /* 0x0041ec60 (71,500 ms), 0x0041ec90 (76,500 ms), 0x0041ecc0 (81,700 ms): White flash cuts 14, 15, 16 */
    op_wait_until(wall_t0, 71500u, &skipped);
    if (!skipped && op_load_slot(&cur, 14) == 0) { wa_gfx_blit_grp(cur.grp, cur.sz, 0, 0, -1); op_fade_in_from(255, 255, 255, 200, wall_t0, &skipped); }
    op_wait_until(wall_t0, 76500u, &skipped);
    if (!skipped && op_load_slot(&cur, 15) == 0) { wa_gfx_blit_grp(cur.grp, cur.sz, 0, 0, -1); op_fade_in_from(255, 255, 255, 200, wall_t0, &skipped); }
    op_wait_until(wall_t0, 81700u, &skipped);
    if (!skipped && op_load_slot(&cur, 16) == 0) { wa_gfx_blit_grp(cur.grp, cur.sz, 0, 0, -1); op_fade_in_from(255, 255, 255, 200, wall_t0, &skipped); }

    /* 0x0041ecf9 (86,500 ms): n2op017 (640x960) vertical pan y = -480 -> 0 over 7,000ms */
    op_wait_until(wall_t0, 86500u, &skipped);
    if (!skipped && op_load_slot(&cur, 17) == 0) {
        op_scroll_fade(cur.grp, cur.sz, 1, -480, 0, 7000, 1500, 0, 255, 255, 255, wall_t0, &skipped);
    }

    /* 0x0041ed91 (95,500 ms .. 100,600 ms): Rapid portrait cuts + n2opa000.gad animation */
    op_wait_until(wall_t0, 95500u, &skipped);
    if (!skipped) op_run_portrait_anim(wall_t0, &skipped);
    op_fade_to(0, 0, 0, 1500, wall_t0, &skipped);

    /* 0x0041ee3d (103,600 ms): n2op020 (640x1440) at y=-960 + blizzard snowex + fade from black */
    op_wait_until(wall_t0, 103600u, &skipped);
    wa_fx_start(WA_FX_SNOWEX, 0, 240);
    if (!skipped && op_load_slot(&cur, 20) == 0) {
        wa_gfx_blit_grp(cur.grp, cur.sz, 0, -960, -1);
        op_fade_in_from(0, 0, 0, 1500, wall_t0, &skipped);
    }
    if (!skipped) wa_fx_wait(WA_FX_SNOWEX, 60);   /* 0x41ee80 */

    /* 0x0041ee8d (105,700 ms): Vertical scroll y = -960 -> 0 over 16,500ms under blizzard */
    op_wait_until(wall_t0, 105700u, &skipped);
    if (!skipped && cur.grp) {
        op_scroll_fade(cur.grp, cur.sz, 1, -960, 0, 16500, 0, 0, 0, 0, 0, wall_t0, &skipped);
    }

    /* 0x0041eeb6 (125,000 ms): Fade to white over 2,000ms */
    op_wait_until(wall_t0, 125000u, &skipped);
    op_fade_to(255, 255, 255, 2000, wall_t0, &skipped);

    /* 0x0041eed2 (130,000 ms): End OP */
    op_wait_until(wall_t0, 130000u, &skipped);
    wa_gfx_blend_stop();
    wa_fx_stop_all(0);
    wa_gfx_fade_to_black(8);
    wa_bgm_stop();
    free(snap);
    free(cur.grp);
}
