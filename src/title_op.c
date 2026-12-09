#include "gfx.h"
#include "wa.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint16_t rd_u16(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

/* ============================================================================
 * Leaf Logo sequence (matches WhiteAlb.exe v2.01 0x00401020)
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

    /* Save original 16 palette entries from leaflogo.c16 */
    WaPalEntry orig_pal[16];
    memcpy(orig_pal, g_wa_pal, sizeof(orig_pal));

    int w = (int)rd_u16(grp + 0);
    int h = (int)rd_u16(grp + 2);
    int dx = (WA_SCREEN_W >= w) ? (WA_SCREEN_W - w) / 2 : -((w - WA_SCREEN_W) / 2);
    int dy = (WA_SCREEN_H >= h) ? (WA_SCREEN_H - h) / 2 : 0;

    /* Start Leaf Logo CD-DA Track 2 (0x00401134) */
    wa_bgm_play(2, 0);

    /* Clear screen to index 15 (white background), fade in from white */
    wa_gfx_clear(15);
    wa_gfx_blit_grp(grp, grp_sz, dx, dy, -1);
    wa_gfx_pal_fill(255, 255, 255);
    wa_present();
    wa_gfx_fade_from_white(20);

    /* Shimmering palette wave across indices 5..14 (0x0040123e..0x004012d8) */
    int skipped = 0;
    for (int frame = 0; frame < 60 && !skipped; frame++) {
        for (int idx = 5; idx < 15; idx++) {
            int d = (idx + frame) - 15;
            if (d < 0) d = -d;
            int boost = (d < 6) ? (6 - d) * 28 : 0;
            int r = (int)orig_pal[idx].r + boost;
            int g = (int)orig_pal[idx].g + boost;
            int b = (int)orig_pal[idx].b + boost;
            g_wa_pal_cur[idx].r = (uint8_t)(r > 255 ? 255 : r);
            g_wa_pal_cur[idx].g = (uint8_t)(g > 255 ? 255 : g);
            g_wa_pal_cur[idx].b = (uint8_t)(b > 255 ? 255 : b);
        }
        wa_present();
        if (wa_wait_ms_skippable(40)) {
            skipped = 1;
            break;
        }
    }

    if (!skipped) {
        wa_gfx_pal_commit();
        wa_present();
        skipped = wa_wait_ms_skippable(1200);
    }

    /* Venetian-blind horizontal line wipe top & bottom (0x0040130f..0x00401383) */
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
            if (wa_wait_ms_skippable(30)) {
                skipped = 1;
                break;
            }
        }
    }

    if (!skipped) {
        wa_wait_ms_skippable(600);
    }
    wa_gfx_fade_to_black(8);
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
 * Opening Sequence (WAOP.pak showcase, Phase 2)
 * ============================================================================ */
void wa_run_opening(void) {
    wa_bgm_play(3, 0);

    /* Showcase key WAOP.pak scenes + n2opa000.gad 25-frame animation */
    size_t anim_sz = 0;
    uint8_t *anim_gad = wa_pak_load("WAOP.pak", "n2opa000.gad", &anim_sz);
    int skipped = 0;

    for (int scene = 1; scene <= 12 && !skipped; scene++) {
        char grp_name[32], c16_name[32];
        snprintf(grp_name, sizeof(grp_name), "n2op%03d.grp", scene);
        snprintf(c16_name, sizeof(c16_name), "n2op%03d.c16", scene);
        size_t sz = 0;
        uint8_t *grp = wa_pak_load("WAOP.pak", grp_name, &sz);
        if (!grp) continue;

        wa_gfx_load_c16("WAOP.pak", c16_name, 0);
        wa_gfx_blit_grp(grp, sz, 0, 0, -1);
        wa_gfx_fade_from_black(12);
        free(grp);

        if (wa_wait_ms_skippable(1400)) {
            skipped = 1;
            break;
        }
        wa_gfx_fade_to_black(8);
    }

    if (anim_gad && !skipped) {
        uint32_t nframes = wa_gad_frame_count(anim_gad, anim_sz);
        wa_gfx_load_c16("WAOP.pak", "n2opa000.c16", 1);
        for (uint32_t f = 0; f < nframes && !skipped; f++) {
            wa_gfx_clear(0);
            wa_gfx_blit_gad(anim_gad, anim_sz, f, 200, 140, -1);
            wa_present();
            if (wa_wait_ms_skippable(66)) skipped = 1;
        }
    }

    free(anim_gad);
    wa_gfx_fade_to_black(10);
    wa_bgm_stop();
}
