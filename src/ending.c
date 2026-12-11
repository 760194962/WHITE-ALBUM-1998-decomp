/* Ending (EVE 0x385, exe 0x406fb0).
 *
 * A five-minute timeline counted from the start of the ending music (track 24):
 *     0 s  out to white
 *    10 s  the logo: WAOP n2op021..025 with the light n2opa000.gad (0x408a50)
 *    25 s  n2ed020 in from white
 *    27 s  the cast: n2ed000..009, each with characters sliding past and their
 *          name cards (WACAT n2cat*) fading in at the corners (0x407c70)
 *   116.5 s  the sky n2bg1400 under falling snow, moved down 960 px (0x405e50)
 *   141 s  n2ed021; 143 s n2ed016 and the staff cards (WASTF n2stf*) rising one
 *          pixel every 33 ms, the picture changing as cards pass (0x408000)
 *   300 s  white, then n2ed019 with snow until a key.
 * A game cleared before can end it with a key after 5 s (0x4755f4).
 *
 * The layers are drawn as the exe draws them on each redraw (the frame hooks
 * 0x406ed0 / 0x406f40): each sprite through the lifted blitter 0x433ef0 into
 * the 8-bit picture, a fade being a step through the tone tables at 0x444820
 * (0..8 out, 0x67..0x60 in).
 */
#include "ending.h"
#include "effects.h"
#include "game_state.h"
#include "gfx.h"
#include "scan.h"
#include "script.h"
#include "wa.h"
#include "x86_logic.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t *g;          /* GRP: w, h, pixels; NULL once freed (0x432760) */
    size_t   n;
    int on, x, y, tone, a10, key;   /* sprite +4, +8, +0xc, +0x24, +0x28, +0 */
} Spr;

static uint32_t g_t0;            /* [0x4755fc] the music started */
static int g_abort;              /* [0x4755f8] */
static int g_can_skip;           /* [0x4755f4] */
static int g_key_held;
static int g_layers;             /* [0x475600] */
static const char *g_shot_dir;   /* a picture every 2 s, for offline checks */
static uint32_t g_shot_next;

static int rd16(const uint8_t *p) { return p[0] | (p[1] << 8); }

static void spr_free(Spr *s) {
    free(s->g);
    memset(s, 0, sizeof(*s));
    s->tone = s->a10 = -1;
}

static int spr_load(Spr *s, const char *pak, const char *fmt, int id) {
    char name[32];
    snprintf(name, sizeof(name), fmt, id);
    spr_free(s);
    s->g = wa_pak_load(pak, name, &s->n);
    if (s->g && s->n < 4) { free(s->g); s->g = NULL; }
    return s->g != NULL;
}

/* 0x433ef0(src, w, h, hx, hy, x, y, key, table, a10, a11, 0, 0) into g_wa_fb */
static void blit(const uint8_t *g, size_t n, int x, int y, int key, int tone, int a10) {
    if (!g || n < 4) return;
    int w = rd16(g), h = rd16(g + 2);
    if ((size_t)w * (size_t)h + 4u > n) return;
    uint32_t tab = (tone >= 0 && tone < 0x68) ? 0x444820u + 256u * (uint32_t)tone : 0;
    wa_x86_map_blob(g, n);
    wa_x86_call(0x433ef0u, 13, (int32_t)(WA_X86_BLOB_VA + 4u), w, h, 0, 0, x, y, key,
                (int32_t)tab, a10, -1, 0, 0);
    wa_x86_map_blob(NULL, 0);
}

static void spr_draw(const Spr *s, int dx, int dy) {
    if (s->on && s->g) blit(s->g, s->n, s->x + dx, s->y + dy, s->key, s->tone, s->a10);
}

static void load_pal(const char *pak, const char *name) { wa_gfx_load_c16(pak, name, 0); }

/* ---- the logo (0x408700..0x408b50) ---- */
static struct {
    int on, k, set, st;
    uint32_t tk, ts;
    Spr op[5];
    uint8_t *gad;
    size_t gad_n;
} L;
static const int k_logo_ms[16] = {150, 120, 120, 120, 120, 120, 120, 120, 150, 120, 120, 120, 120, 120, 120, 120};
/* 0x408900: in each step the picture drawn whole, and the one drawn through tone 4 */
static const int8_t k_logo_full[16] = {0, 1, 1, 2, 2, 3, 3, 4, 4, 3, 3, 2, 2, 1, 1, 0};
static const int8_t k_logo_half[16] = {-1, 0, -1, 1, -1, 2, -1, 3, -1, 4, -1, 3, -1, 2, -1, 1};

static void logo_gad(int f, int tone, int a10) {   /* 0x425b90(gad, f, 240, 64, 0, tone, a10) */
    size_t fn = 0;
    const uint8_t *fr = wa_gad_get_frame(L.gad, L.gad_n, (uint32_t)f, &fn);
    if (fr) blit(fr, fn, 240, 64, 0, tone, a10);
}

static void logo_frame(uint32_t now) {   /* 0x408b50 */
    if (!L.on) return;
    if (now - L.tk >= (uint32_t)k_logo_ms[L.k]) { L.tk = now; L.k = (L.k + 1) & 15; }
    if (L.st == 1) { L.ts = now; L.st = 2; }
    else if (L.st == 2 && now - L.ts >= 80) { L.ts = now; if (++L.set == 4) L.st = 3; }
}

static void logo_draw(void) {   /* 0x408820 / 0x408880 */
    if (!L.on) return;
    int a = k_logo_full[L.k], b = k_logo_half[L.k];
    Spr *s = &L.op[a];
    if (s->g) blit(s->g, s->n, 0, 0, 0, -1, -1);
    logo_gad(a + 5 * L.set, -1, -1);
    if (b >= 0) {
        s = &L.op[b];
        if (s->g) blit(s->g, s->n, 0, 0, 0, 4, 0);
        logo_gad(b + 5 * L.set, 4, 0);
    }
}

static void logo_free(void) {   /* 0x408730 */
    for (int i = 0; i < 5; i++) spr_free(&L.op[i]);
    free(L.gad); L.gad = NULL; L.gad_n = 0;
    L.on = 0;
}

/* ---- the cast: characters (0x4072a0..0x407c70) and name cards (0x408400..0x4086e6) ---- */
#define N_CH  10
#define N_CAT 20
static struct {
    Spr s[N_CH];
    int id[N_CH], slide[N_CH], cur, mode, base, count;
    uint8_t *pal[N_CH];
    size_t pal_n[N_CH];
    uint32_t tc;
} A;
static struct {
    Spr s[N_CAT];
    int st[N_CAT];
    uint32_t t[N_CAT];
} C;
static int g_cat_pal, g_stf_pal;

static void cast_frame(uint32_t now) {   /* 0x407a50: one count each 17 ms */
    if (A.mode) A.count = (int)((now - A.tc) / 17u);
}

static void cast_draw(void) {   /* 0x407980: mode 1 slides right, 2 left */
    for (int i = 0; i < N_CH; i++) {
        int dx = 0;
        if (A.slide[i] && A.mode == 1) dx = A.count + A.base;
        else if (A.slide[i] && A.mode == 2) dx = A.base - A.count;
        spr_draw(&A.s[i], dx, 0);
    }
}

static void cards_frame(uint32_t now) {   /* 0x4085a0: a tone step each 60 ms */
    for (int i = 0; i < N_CAT; i++) {
        Spr *s = &C.s[i];
        switch (C.st[i]) {
        case 1: C.t[i] = now; s->tone = 8; s->a10 = 0; s->on = 1; C.st[i] = 2; break;
        case 2:
            if (now - C.t[i] < 60) break;
            C.t[i] = now;
            if (--s->tone == 0) { s->tone = s->a10 = -1; C.st[i] = 3; }
            break;
        case 4: C.t[i] = now; s->tone = 0; s->a10 = 0; C.st[i] = 5; break;
        case 5:
            if (now - C.t[i] < 60) break;
            C.t[i] = now;
            if (++s->tone == 8) { C.st[i] = 0; spr_free(s); }
            break;
        }
    }
}

static void card_toggle(int i) {   /* 0x408510: in, out, or gone at once mid-fade */
    if (g_abort || !C.s[i].g) return;
    switch (C.st[i]) {
    case 0: C.st[i] = 1; break;
    case 3: C.st[i] = 4; break;
    case 1: case 2: case 4: case 5: spr_free(&C.s[i]); break;
    }
}

static void cards_draw(void) { for (int i = 0; i < N_CAT; i++) spr_draw(&C.s[i], 0, 0); }   /* 0x408500 */

/* ---- the staff cards (0x407e40..0x4083d8) ---- */
#define N_STF 100
static struct {
    Spr s[N_STF];
    int st[N_STF], n, on, scroll;
    uint32_t t[N_STF], t0;
} S;

static void staff_frame(uint32_t now) {   /* 0x4081e0: in at y 440, out at y 40 */
    if (!S.on) return;
    S.scroll = (int)((now - S.t0) / 33u);
    int any = 0;
    for (int i = 0; i < S.n; i++) {
        Spr *s = &S.s[i];
        int y = s->y - S.scroll;
        if (S.st[i] < 6) any = 1;
        switch (S.st[i]) {
        case 0: if (y <= 440) S.st[i] = 1; break;
        case 1: S.t[i] = now; s->tone = 8; s->a10 = 0; s->on = 1; S.st[i] = 2; break;
        case 2:
            if (now - S.t[i] < 160) break;
            S.t[i] = now;
            if (--s->tone == 0) { s->tone = s->a10 = -1; S.st[i] = 3; }
            break;
        case 3: if (y <= 40) S.st[i] = 4; break;
        case 4: S.t[i] = now; s->tone = 0; s->a10 = 0; S.st[i] = 5; break;
        case 5:
            if (now - S.t[i] < 160) break;
            S.t[i] = now;
            if (++s->tone == 8) { S.st[i] = 6; spr_free(s); }
            break;
        }
    }
    if (!any) S.on = 0;
}

static void staff_draw(void) {   /* 0x408140: the last card stops at y 220 */
    if (!S.on) return;
    for (int i = 0; i < S.n; i++) {
        int y = S.s[i].y - S.scroll;
        if (i == 54 && y <= 220) y = 220;
        spr_draw(&S.s[i], 0, y - S.s[i].y);
    }
}

/* ---- frame hooks ---- */
static void layers_draw(void) {   /* 0x406ed0 then 0x406f40, on each redraw */
    if (!g_layers) return;
    uint32_t now = wa_ticks_ms();
    logo_frame(now);
    staff_frame(now);
    cards_frame(now);
    cast_frame(now);
    wa_x86_map_surface(0, g_wa_fb, WA_SCREEN_W, WA_SCREEN_H);
    wa_x86_wr(0x46b1b0u, 4, WA_X86_SURF_VA);
    wa_x86_wr(0x472ad8u, 4, WA_SCREEN_W);
    wa_x86_wr(0x472ae4u, 4, WA_SCREEN_H);
    wa_x86_wr(0x468224u, 4, 0); wa_x86_wr(0x468220u, 4, 0);
    wa_x86_wr(0x467dc0u, 4, WA_SCREEN_W - 1); wa_x86_wr(0x467db8u, 4, WA_SCREEN_H - 1);
    staff_draw();
    logo_draw();
    cards_draw();
    cast_draw();
    wa_x86_map_surface(0, NULL, 0, 0);
}

static void layers_pal(void) {   /* the card colours stay over each new picture's */
    if (g_cat_pal) load_pal("WACAT.pak", "n2cat000.c16");
    if (g_stf_pal) load_pal("WASTF.pak", "n2stf000.c16");
}

static void save_shot(void) {
    uint32_t now = wa_ticks_ms();
    if (!g_shot_dir || now < g_shot_next) return;
    g_shot_next = now + 2000;
    char p[512];
    snprintf(p, sizeof(p), "%s/end_%03u.bmp", g_shot_dir, (unsigned)((now - g_t0) / 1000u));
    wa_save_screenshot_bmp(p);
}

/* one redraw (0x424c20) and a look at the keys: a game cleared before may end
 * it with a fresh press (0x424e30, 0x407ac0) */
static void tick(void) {
    wa_script_compose();
    wa_present();
    WaInput in;
    wa_poll_input(&in);
    int k = in.key_ok || in.mouse_left_click || in.key_skip || in.key_cancel || in.mouse_right_click;
    if (in.quit) g_abort = 1;
    if (g_can_skip && k && !g_key_held) g_abort = 1;
    g_key_held = k;
    save_shot();
    wa_sleep_ms(16);
}

static void wait_ms(uint32_t ms) {   /* 0x424e30(ms, 0) */
    uint32_t t = wa_ticks_ms();
    while (!g_abort && wa_ticks_ms() - t < ms) tick();
}

static void wait_until(uint32_t ms) {   /* 0x406f70: ms after the music started */
    while (!g_abort && wa_ticks_ms() - g_t0 < ms) tick();
}

static void scene(int id, int out, int in, int col, int kind) {   /* 0x404dc0 */
    if (!g_abort) wa_script_scene(kind, id, out, in, col);
}

/* ---- cast steps ---- */
static void chars_set(const int *t) {   /* 0x4074c0 / 0x407370 */
    if (g_abort) return;
    for (int i = 0; i < t[0]; i++) {
        int id = t[1 + 2 * i];
        A.id[i] = id;
        A.slide[i] = t[2 + 2 * i];
        if (id < 0 || !spr_load(&A.s[i], "WACH.pak", "n2ch%04d.grp", id)) continue;
        A.s[i].y = WA_SCREEN_H - rd16(A.s[i].g + 2);
        /* x: the character's standing place (0x43dfb0 -> 0x43d970) */
        int c = id / 100, p = id % 100;
        uint32_t x;
        if (c < 40 && p < 40) {
            uint32_t pos = wa_x86_rd(0x43dfb0u + 4u * (uint32_t)(p + 40 * c), 4);
            x = wa_x86_rd(0x43d970u + 4u * (pos + 10u * (uint32_t)c), 4);
        } else {
            x = wa_x86_rd(0x43d970u + 4u * wa_x86_rd(0x43dfb0u, 4), 4);
        }
        A.s[i].x = (int)x;
        A.s[i].key = 1;
        char name[32];
        snprintf(name, sizeof(name), "n2ch%04d.c16", id);
        free(A.pal[i]);
        A.pal[i] = wa_pak_load("WACH.pak", name, &A.pal_n[i]);
    }
}

/* step a's tone by da (and b's by db) once each `ms` until a's reaches `end` */
static void tone_steps(Spr *a, int da, Spr *b, int db, int ms, int end) {
    uint32_t t = wa_ticks_ms();
    while (!g_abort) {
        if (wa_ticks_ms() - t >= (uint32_t)ms) {
            t = wa_ticks_ms();
            a->tone += da;
            if (b) b->tone += db;
            if (a->tone == end) break;
        }
        tick();
    }
}

static void char_show(int slot, int ms) {   /* 0x407510 */
    if (g_abort || !A.s[slot].g) return;
    int cur = A.cur;
    if (cur >= 0 && A.id[cur] / 100 == A.id[slot] / 100) {
        if (cur == slot) return;
        /* the same character: a cross-fade, tones 1..8 out and 0x67..0x60 in */
        A.s[slot].on = 1;
        A.s[cur].tone = 1; A.s[slot].tone = 0x67;
        A.s[cur].a10 = 0; A.s[slot].a10 = 0;
        tone_steps(&A.s[cur], 1, &A.s[slot], -1, ms, 8);
        if (g_abort) return;
        spr_free(&A.s[cur]);
        A.cur = slot;
        A.s[slot].tone = A.s[slot].a10 = -1;
        return;
    }
    if (cur >= 0) {
        A.s[cur].tone = 0; A.s[cur].a10 = 0;
        tone_steps(&A.s[cur], 1, NULL, 0, ms, 8);
        if (g_abort) return;
        spr_free(&A.s[cur]);
        A.cur = -1;
    }
    A.cur = slot;
    A.s[slot].on = 1;
    if (A.pal[slot]) {   /* 0x435a30: the character's colours */
        wa_c16_apply(A.pal[slot], A.pal_n[slot], g_wa_pal);
        wa_c16_apply(A.pal[slot], A.pal_n[slot], g_wa_pal_cur);
    }
    A.s[slot].tone = 8; A.s[slot].a10 = 0;
    tone_steps(&A.s[slot], -1, NULL, 0, ms, 0);
    if (g_abort) return;
    A.s[slot].tone = A.s[slot].a10 = -1;
}

static void char_hide(int ms) {   /* 0x407870 */
    if (g_abort || A.cur < 0 || !A.s[A.cur].g) return;
    Spr *s = &A.s[A.cur];
    s->tone = 0; s->a10 = 0;
    tone_steps(s, 1, NULL, 0, ms, 8);
    if (g_abort) return;
    spr_free(s);
    A.cur = -1;
}

static void cast_mode(int base, int mode) {   /* 0x407a10 */
    if (g_abort) return;
    A.mode = mode; A.base = base; A.count = 0; A.tc = wa_ticks_ms();
}

static void wait_count(int n) {   /* 0x407ac0 */
    while (!g_abort && A.count < n) tick();
}

static void cast_pair(int a, int b) {   /* 0x407b50 */
    if (g_abort) return;
    cast_mode(260, 2);
    card_toggle(a);
    char_show(0, 120);
    wait_count(180);
    char_hide(120);
    wait_count(260);
    card_toggle(b);
    char_show(1, 120);
    wait_count(440);
    char_hide(120);
    card_toggle(a);
    card_toggle(b);
}

static void cast_one(int slot, int dx, int a, int b) {   /* 0x407bf0 */
    if (g_abort) return;
    A.s[slot].x += dx;
    card_toggle(a);
    card_toggle(b);
    char_show(slot, 100);
    wait_ms(2100);
    char_hide(100);
    card_toggle(a);
    card_toggle(b);
}

/* the character lists 0x43f980..0x43fa10 (count, then id and slide) and the
 * card places 0x43fa38 */
static const int k_cast[7][9] = {
    {2, 6, 1, 0, 1}, {2, 100, 1, 114, 1}, {2, 301, 1, 300, 1}, {2, 206, 1, 203, 1},
    {2, 414, 1, 404, 1}, {2, 501, 1, 507, 1}, {4, 603, 0, 700, 0, 800, 0, 900, 0},
};
static const int16_t k_card_xy[N_CAT][2] = {
    {40, 40}, {430, 410}, {40, 40}, {480, 410}, {40, 40}, {460, 410}, {40, 40}, {516, 410},
    {40, 40}, {490, 410}, {40, 40}, {410, 410}, {40, 40}, {40, 410}, {440, 40}, {400, 410},
    {40, 40}, {40, 410}, {20, 30}, {474, 40},
};

static void run_cast(void) {   /* 0x407c70 */
    for (int i = 0; i < N_CAT; i++) {
        if (!spr_load(&C.s[i], "WACAT.pak", "n2cat%03d.grp", i)) continue;
        C.s[i].x = k_card_xy[i][0]; C.s[i].y = k_card_xy[i][1];
        C.s[i].key = 1;
        C.st[i] = 0;
    }
    for (int k = 0; k < 6; k++) {
        scene(k, 3, 3, 2, 3);
        chars_set(k_cast[k]);
        cast_pair(2 * k, 2 * k + 1);
    }
    cast_mode(0, 0);
    scene(6, 3, 3, 2, 3);
    chars_set(k_cast[6]);
    cast_one(0, 130, 12, 13);
    scene(7, 3, 3, 2, 3);
    cast_one(1, -130, 14, 15);
    scene(8, 3, 3, 2, 3);
    cast_one(2, 130, 16, 17);
    scene(9, 3, 3, 2, 3);
    cast_one(3, 0, 18, 19);
    wait_ms(1000);
}

/* ---- staff ---- */
static void staff_wait(int card, int lim) {   /* 0x407f50 */
    while (!g_abort && S.on && S.s[card].y - S.scroll >= lim) tick();
}

static void run_staff(void) {   /* 0x408000 */
    /* the card list [0x43fef4] -> count, then (slot, file, x, y) */
    uint32_t tab = wa_x86_rd(0x43fef4u, 4);
    int n = (int)wa_x86_rd(tab, 4);
    if (n > N_STF) n = N_STF;
    S.n = 0;
    for (int i = 0; i < n; i++) {
        uint32_t e = tab + 4u + 16u * (uint32_t)i;
        int slot = (int)wa_x86_rd(e, 4), file = (int)wa_x86_rd(e + 4, 4);
        if (slot < 0 || slot >= N_STF || !spr_load(&S.s[slot], "WASTF.pak", "n2stf%03d.grp", file)) continue;
        S.s[slot].x = (int)wa_x86_rd(e + 8, 4);
        S.s[slot].y = (int)wa_x86_rd(e + 12, 4);
        S.st[slot] = 0;
        if (slot + 1 > S.n) S.n = slot + 1;
    }
    S.t0 = wa_ticks_ms();
    S.scroll = 0;
    S.on = 1;
    /* the picture changes as these cards reach y 480 */
    static const int8_t k_at[8] = {8, 11, 18, 21, 31, 43, 53, 54};
    static const int8_t k_pic[8] = {14, 12, 11, 10, 15, 13, 17, 18};
    for (int i = 0; i < 8; i++) {
        staff_wait(k_at[i], 480);
        scene(k_pic[i], 41, 41, 1, 3);
    }
}

static void free_all(void) {
    logo_free();
    for (int i = 0; i < N_CH; i++) { spr_free(&A.s[i]); free(A.pal[i]); A.pal[i] = NULL; }
    for (int i = 0; i < N_CAT; i++) spr_free(&C.s[i]);
    for (int i = 0; i < N_STF; i++) spr_free(&S.s[i]);
    A.cur = -1;
    S.on = 0;
}

void wa_ending_set_shots(const char *dir) { g_shot_dir = dir; }

void wa_run_ending(int cleared_before) {
    if (g_wa_scan) return;
    memset(&L, 0, sizeof(L));
    memset(&A, 0, sizeof(A));
    memset(&C, 0, sizeof(C));
    memset(&S, 0, sizeof(S));
    free_all();
    g_abort = g_can_skip = g_key_held = 0;
    g_cat_pal = g_stf_pal = 0;
    g_layers = 1;
    wa_script_ending_hooks(layers_draw, layers_pal);
    g_wa_fade_redraw = wa_script_compose;

    wa_fx_set_weather(WA_WEATHER_NONE);
    load_pal("WASYS1.pak", "n2pal000.c16");      /* 0x4259b0 */
    wa_script_scene(3, 0, 41, 0, 1);             /* out to white */
    wa_bgm_play(24, 0);                          /* 0x42af10(.., 0x18, ..) */
    g_t0 = wa_ticks_ms();
    g_shot_next = g_t0;

    wait_until(5000);
    if (cleared_before) g_can_skip = 1;
    wait_until(10000);

    /* the logo (0x408a50): in from white over 20 * 255 ms, out to white at 21 s */
    if (!g_abort) {
        for (int i = 0; i < 5; i++) spr_load(&L.op[i], "WAOP.pak", "n2op%03d.grp", 21 + i);
        L.gad = wa_pak_load("WAOP.pak", "n2opa000.gad", &L.gad_n);
        load_pal("WAOP.pak", "n2opa000.c16");
        L.on = 1; L.k = L.set = L.st = 0; L.tk = wa_ticks_ms();
        wa_gfx_fade_solid_ms(1, 0, 20 * 255);
        wait_until(21000);
        L.st = 1;
        if (!g_abort) wa_gfx_fade_solid_ms(1, 1, 4 * 255);
    }
    logo_free();

    wait_until(25000);
    scene(20, 0, 3, 1, 3);
    wait_until(27000);
    g_cat_pal = 1;                               /* 0x4084e0 */
    if (!g_abort) { load_pal("WACAT.pak", "n2cat000.c16"); wa_gfx_pal_commit(); }
    if (!g_abort) run_cast();
    scene(1400, 3, 0, 1, 0);

    wait_until(116500);
    if (!g_abort) {
        wa_fx_set_weather(WA_WEATHER_SNOWEX);    /* 0x42a020(2, 0) */
        wa_script_bg_move(0, -960, 0);           /* 0x405e50 */
        scene(1400, 0, 41, 1, 0);
        if (!g_abort) wa_script_bg_move(0, 0, 16);
    }
    wait_until(137000);
    scene(8, 41, 0, 1, 3);
    wait_until(141000);
    scene(21, 0, 3, 1, 3);
    g_stf_pal = 1;                               /* 0x407f10 */
    if (!g_abort) { load_pal("WASTF.pak", "n2stf000.c16"); wa_gfx_pal_commit(); }
    wait_until(143000);
    scene(16, 3, 41, 1, 3);
    if (!g_abort) run_staff();
    wait_until(300000);

    /* the end (0x4071b8): white over 15 * 255 ms, n2ed019 with snow, then a key */
    g_abort = 0;
    wa_gfx_fade_solid_ms(1, 1, 15 * 255);
    g_layers = 0;
    free_all();
    g_cat_pal = g_stf_pal = 0;
    wa_bgm_fadeout(2000);                        /* 0x42b0f0 */
    wa_script_scene(3, 19, 0, 41, 1);
    wa_fx_set_weather(WA_WEATHER_SNOW);          /* 0x428e60(2, 0) */
    wait_ms(1000);
    g_abort = 0;
    g_key_held = 1;
    g_can_skip = 1;
    while (!g_abort) {
        tick();
        if (g_shot_dir && wa_ticks_ms() - g_t0 > 312000) break;
    }
    wa_fx_set_weather(WA_WEATHER_NONE);
    wa_bgm_stop();
    wa_script_ending_hooks(NULL, NULL);
    g_wa_fade_redraw = NULL;
}
