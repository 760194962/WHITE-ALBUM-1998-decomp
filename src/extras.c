#include "extras.h"
#include "ending.h"
#include "effects.h"
#include "font.h"
#include "gfx.h"
#include "wa.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *label;
    const char *pak;
    const char *grp_fmt;
    const char *c16_fmt;
    int         count;
} WaAlbumCat;

static const WaAlbumCat k_album_cats[4] = {
    { "EVENT CG (WAEG)",  "WAEG.pak", "n2eg%03d.grp", "n2eg%03d.c16", 50 },
    { "H-SCENE (WAHG)",   "WAHG.pak", "n2hg%03d.grp", "n2hg%03d.c16", 21 },
    { "ENDING (WAED)",    "WAED.pak", "n2ed%03d.grp", "n2ed%03d.c16", 22 },
    { "BACKGROUNDS",      "WABG.pak", "n2bg%04d.grp", "n2bg%04d.c16", 62 },
};

static int load_album_image(int cat, int idx) {
    char grp_name[32], c16_name[32];
    snprintf(grp_name, sizeof(grp_name), k_album_cats[cat].grp_fmt, idx);
    snprintf(c16_name, sizeof(c16_name), k_album_cats[cat].c16_fmt, idx);
    size_t sz = 0;
    uint8_t *grp = wa_pak_load(k_album_cats[cat].pak, grp_name, &sz);
    if (!grp) return -1;
    wa_gfx_clear(0);
    wa_gfx_load_c16(k_album_cats[cat].pak, c16_name, 1);
    wa_gfx_blit_grp(grp, sz, 0, 0, -1);
    free(grp);
    return 0;
}

void wa_run_album(void) {
    int cat = 0, idx = 0;
    /* Find first loadable image */
    for (int i = 0; i < k_album_cats[cat].count; i++) {
        if (load_album_image(cat, i) == 0) { idx = i; break; }
    }
    wa_present();

    while (1) {
        WaInput in;
        wa_poll_input(&in);
        if (in.quit || in.key_cancel || in.mouse_right_click) break;

        int changed = 0;
        if (in.key_right || in.mouse_left_click) {
            for (int step = 1; step <= k_album_cats[cat].count; step++) {
                int next = (idx + step) % k_album_cats[cat].count;
                if (load_album_image(cat, next) == 0) { idx = next; changed = 1; break; }
            }
        } else if (in.key_left) {
            for (int step = 1; step <= k_album_cats[cat].count; step++) {
                int prev = (idx - step + k_album_cats[cat].count) % k_album_cats[cat].count;
                if (load_album_image(cat, prev) == 0) { idx = prev; changed = 1; break; }
            }
        } else if (in.key_up || in.key_down) {
            cat = (cat + (in.key_down ? 1 : 3)) % 4;
            for (int i = 0; i < k_album_cats[cat].count; i++) {
                if (load_album_image(cat, i) == 0) { idx = i; changed = 1; break; }
            }
        }

        if (changed) {
            wa_se_play_id(3);
            wa_present();
        }
        wa_sleep_ms(16);
    }
    wa_gfx_fade_to_black(8);
}

void wa_run_sound_mode(void) {
    size_t bg_sz = 0;
    uint8_t *bg = wa_pak_load("WASYS2.pak", "n2s2g001.grp", &bg_sz);
    if (bg) {
        wa_gfx_clear(0);
        wa_gfx_load_c16("WASYS2.pak", "n2s2g001.c16", 1);
        wa_gfx_blit_grp(bg, bg_sz, 0, 0, -1);
        free(bg);
    } else {
        wa_gfx_clear(0);
    }

    int track = 2; /* CD-DA Track 2..25 */
    wa_bgm_play(track, 1);

    while (1) {
        WaInput in;
        wa_poll_input(&in);
        if (in.quit || in.key_cancel || in.mouse_right_click) break;

        if (in.key_up || in.key_left) {
            track = (track <= 2) ? 25 : track - 1;
            wa_bgm_play(track, 1);
        } else if (in.key_down || in.key_right) {
            track = (track >= 25) ? 2 : track + 1;
            wa_bgm_play(track, 1);
        } else if (in.key_ok || in.mouse_left_click) {
            wa_bgm_play(track, 1);
        }

        wa_present();
        wa_sleep_ms(16);
    }
    wa_bgm_stop();
    wa_gfx_fade_to_black(8);
}

void wa_run_staff_roll(void) {
    wa_fx_set_weather(WA_WEATHER_SNOW);
    wa_run_ending(1);
    wa_fx_set_weather(WA_WEATHER_NONE);
}
