/* Ending staff roll (EVE 0x385, exe 0x406fb0).
 *
 * The exe runs a five-minute timeline: ending music, background pictures,
 * the cast cards (WACAT n2cat*.grp) and the staff cards (WASTF n2stf*.grp)
 * scrolling up. This port shows the staff cards in order, scrolling up over
 * black with the ending music; it can be skipped with the skip key, or with
 * OK once the game has been cleared before (0x4755f4).
 */
#include "ending.h"
#include "game_state.h"
#include "gfx.h"
#include "scan.h"
#include "wa.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define N_STAFF   64
#define GAP       28
#define ROLL_MS   260000u   /* the exe's roll ends about 300 s after the music starts */

void wa_run_ending(int cleared_before) {
    if (g_wa_scan) return;
    uint8_t *img[N_STAFF];
    size_t sz[N_STAFF];
    int y0[N_STAFF], n = 0, total = 0;
    for (int i = 0; i < N_STAFF; i++) {
        char name[32];
        snprintf(name, sizeof(name), "n2stf%03d.grp", i);
        img[n] = wa_pak_load("WASTF.pak", name, &sz[n]);
        if (!img[n]) break;
        if (sz[n] < 4) { free(img[n]); continue; }
        int h = img[n][2] | (img[n][3] << 8);
        y0[n] = total;
        total += h + GAP;
        n++;
    }
    if (!n) return;

    wa_gfx_fade_to_black(16);
    memset(g_wa_fb, 0, sizeof(g_wa_fb));
    memset(g_wa_pal, 0, sizeof(g_wa_pal));
    wa_gfx_load_c16("WASTF.pak", "n2stf000.c16", 0);
    g_wa_pal[0].r = g_wa_pal[0].g = g_wa_pal[0].b = 0;
    wa_gfx_pal_commit();
    wa_bgm_play(24, 0);   /* 0x406fb0: 0x42af10(.., 0x18, ..) */

    /* scroll the whole column from below the screen to above it */
    int span = total + WA_SCREEN_H;
    uint32_t t0 = wa_ticks_ms();
    for (;;) {
        uint32_t t = wa_ticks_ms() - t0;
        int off = (int)((uint64_t)t * (uint64_t)span / ROLL_MS);
        if (off >= span) break;
        memset(g_wa_fb, 0, sizeof(g_wa_fb));
        for (int i = 0; i < n; i++) {
            int w = img[i][0] | (img[i][1] << 8), h = img[i][2] | (img[i][3] << 8);
            int y = WA_SCREEN_H + y0[i] - off;
            if (y + h < 0 || y >= WA_SCREEN_H) continue;
            wa_gfx_blit_grp(img[i], sz[i], (WA_SCREEN_W - w) / 2, y, 0);
        }
        wa_present();
        WaInput in;
        wa_poll_input(&in);
        if (in.quit || in.key_skip || (cleared_before && (in.key_ok || in.mouse_left_click))) break;
        wa_sleep_ms(16);
    }
    for (int i = 0; i < n; i++) free(img[i]);
    wa_bgm_fadeout(2000);
    wa_gfx_fade_to_black(30);
    memset(g_wa_fb, 0, sizeof(g_wa_fb));
    wa_present();
    wa_wait_ms_skippable(1500);
    wa_bgm_stop();
}
