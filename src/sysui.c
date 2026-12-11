/* sysui.c - WhiteAlb.exe system screens:
 *   『しおり』 select (new game / save / load), confirm dialog, しおりの初期化,
 *   profile entry (苗字 / 名前 / readings / 星座 / 血液型 / final confirm).
 *
 * GENERATED from src/sysui.c.in by tools/jgen.py (J-wrapped literals -> Shift-JIS escapes).
 * Edit the .in file and regenerate:  py -3 tools/jgen.py src/sysui.c.in src/sysui.c
 *
 * All coordinates were measured pixel-exact against WhiteAlb.exe Ver.2.01 running
 * at 640x480 with the registry default font (ＭＳ ゴシック, 24px, shadow +2,+2):
 *   - every screen draws over WASYS2.pak:n2s2g000 (unmodified palette)
 *   - nothing is highlighted until the first key press / mouse hover
 *   - highlight = n2pal000 index 3 (255,125,125), active kana mode = index 5,
 *     name-entry cursor underline = index 4 (255,255,113)
 * Strings come from .data 0x4403e0.. / 0x440780.. / 0x441020.. / 0x441e50.. */
#include "sysui.h"

#include "font.h"
#include "game_state.h"
#include "gfx.h"
#include "wa.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define C_WHITE  0xFFFFFFFFu
#define C_PINK   0xFFFF7D7Du
#define C_YELLOW 0xFFFFFF71u
#define C_BLUE   0xFF9C9CFFu
#define C_BLACK  0xFF000000u

#define SLOT_COUNT 5
static const int k_slot_y[SLOT_COUNT] = { 72, 146, 220, 294, 368 }; /* .data 0x4403b0 */

enum { SCR_NONE, SCR_SLOT, SCR_CONFIRM, SCR_INIT, SCR_NAME, SCR_ZODIAC, SCR_BLOOD, SCR_PROFILE };

typedef struct {
    int  valid, yr, mo, dy, hr, mn;
    char name[32];
} SlotInfo;

typedef struct {
    char ch[6][2];
    int  len;
} NameBuf;

static struct {
    int      screen;
    int      mode;     /* 0 = new game, 1 = save, 2 = load */
    int      sel;      /* -1 = nothing highlighted yet */
    int      slot;
    SlotInfo info[SLOT_COUNT];
    /* name entry */
    int      field;    /* 0 苗字, 1 名前, 2 苗字の読み, 3 名前の読み */
    NameBuf  name[4];
    int      cur;
    int      fresh;
    int      kmode;    /* 0 かな, 1 カナ, 2 英数字 */
    int      area;     /* -1 none, 0 top row, 1 grid, 2 bottom row */
    int      item;
    int      row, col;
    /* profile */
    int      zodiac;   /* 0..11 */
    int      blood;    /* 0..3 = A, B, O, AB */
    int      have_profile;
} S;

static int g_last_mx = -1, g_last_my = -1;

/* ------------------------------------------------------------------------- */
/* Drawing helpers                                                           */
/* ------------------------------------------------------------------------- */

/* Labels and titles: clipped to their line like the exe's (a shadow loses its
 * bottom row); the name grid's characters are not. */
static void txt_clip(uint32_t *a, int x, int y, const char *s, uint32_t col, int size, int clip) {
    wa_text_set_line_clip(clip);
    wa_text_draw(a, WA_SCREEN_W, WA_SCREEN_H, x, y, s, -1, size, size, col, C_BLACK);
    wa_text_set_line_clip(0);
}

static void txt(uint32_t *a, int x, int y, const char *s, uint32_t col) {
    txt_clip(a, x, y, s, col, 24, 1);
}

static void txt16(uint32_t *a, int x, int y, const char *s, uint32_t col) {
    txt_clip(a, x, y, s, col, 16, 1);
}

static int center_x(const char *s) {
    return (WA_SCREEN_W - wa_text_len(s) * 24) / 2;
}

static void fill(uint32_t *a, int x0, int y0, int x1, int y1, uint32_t col) {
    for (int y = y0; y <= y1; y++) {
        if (y < 0 || y >= WA_SCREEN_H) continue;
        for (int x = x0; x <= x1; x++)
            if (x >= 0 && x < WA_SCREEN_W) a[y * WA_SCREEN_W + x] = col;
    }
}

/* Solid bar with the same black (+2,+2) shadow the text renderer uses. */
static void fill_shadow(uint32_t *a, int x0, int y0, int x1, int y1, uint32_t col) {
    fill(a, x0 + 2, y0 + 2, x1 + 2, y1 + 2, C_BLACK);
    fill(a, x0, y0, x1, y1, col);
}

static void rect3(uint32_t *a, int x0, int y0, int x1, int y1, uint32_t col) {
    fill(a, x0, y0, x1, y0 + 2, col);
    fill(a, x0, y1 - 2, x1, y1, col);
    fill(a, x0, y0, x0 + 2, y1, col);
    fill(a, x1 - 2, y0, x1, y1, col);
}

/* "%!d" / "%!02d" of WhiteAlb's formatter: full-width digits. */
static void fw_append(char *out, size_t n, int v, int pad2) {
    char tmp[16];
    snprintf(tmp, sizeof(tmp), pad2 ? "%02d" : "%d", v);
    size_t o = strlen(out);
    for (const char *p = tmp; *p && o + 2 < n; p++) {
        out[o++] = (char)0x82;
        out[o++] = (char)(0x4f + (*p - '0'));
    }
    out[o] = '\0';
}

static void cat(char *out, size_t n, const char *s) {
    strncat(out, s, n - strlen(out) - 1);
}

/* ------------------------------------------------------------------------- */
/* Background (n2s2g000) save / restore                                      */
/* ------------------------------------------------------------------------- */

static uint8_t    g_fb_save[WA_SCREEN_W * WA_SCREEN_H];
static WaPalEntry g_pal_save[256], g_cur_save[256];
static int        g_bg_depth = 0;

static void bg_enter(void) {
    if (g_bg_depth++ == 0) {
        memcpy(g_fb_save, g_wa_fb, sizeof(g_fb_save));
        memcpy(g_pal_save, g_wa_pal, sizeof(g_pal_save));
        memcpy(g_cur_save, g_wa_pal_cur, sizeof(g_cur_save));
    }
    size_t sz = 0;
    uint8_t *grp = wa_pak_load("WASYS2.pak", "n2s2g000.grp", &sz);
    wa_gfx_clear(0);
    wa_gfx_load_c16("WASYS1.pak", "n2pal000.c16", 0);
    wa_gfx_load_c16("WASYS2.pak", "n2s2g000.c16", 0);
    if (grp) {
        wa_gfx_blit_grp(grp, sz, 0, 0, -1);
        free(grp);
    }
    wa_gfx_pal_commit();
}

static void bg_leave(void) {
    if (g_bg_depth <= 0) return;
    if (--g_bg_depth == 0) {
        memcpy(g_wa_fb, g_fb_save, sizeof(g_fb_save));
        memcpy(g_wa_pal, g_pal_save, sizeof(g_pal_save));
        memcpy(g_wa_pal_cur, g_cur_save, sizeof(g_cur_save));
        S.screen = SCR_NONE;
    }
}

/* ------------------------------------------------------------------------- */
/* Slot info                                                                 */
/* ------------------------------------------------------------------------- */

static int32_t rd32(const uint8_t *p) {
    return (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24));
}

static void slot_path(char *out, size_t n, int slot) {
    if (g_wa_game_dir && g_wa_game_dir[0])
        snprintf(out, n, "%s/WAsav%02d.sav", g_wa_game_dir, slot);
    else
        snprintf(out, n, "WAsav%02d.sav", slot);
}

static void scan_slots(void) {
    memset(S.info, 0, sizeof(S.info));
    for (int i = 0; i < SLOT_COUNT; i++) {
        char path[512];
        slot_path(path, sizeof(path), i);
        FILE *fp = fopen(path, "rb");
        if (!fp) continue;
        uint8_t buf[WA_SAV_SLOT_SIZE];
        size_t n = fread(buf, 1, sizeof(buf), fp);
        fclose(fp);
        if (n != sizeof(buf) || rd32(buf + WA_OFF_VALID) == 0) continue;
        SlotInfo *si = &S.info[i];
        si->valid = 1;
        si->yr = rd32(buf + WA_OFF_YEAR);
        si->mo = rd32(buf + WA_OFF_MONTH);
        si->dy = rd32(buf + WA_OFF_DAY);
        si->hr = rd32(buf + WA_OFF_HOUR);
        si->mn = rd32(buf + WA_OFF_MINUTE);
        char sur[WA_PROTAG_NAME_MAX + 1] = { 0 }, giv[WA_PROTAG_NAME_MAX + 1] = { 0 };
        memcpy(sur, buf + WA_OFF_SURNAME, WA_PROTAG_NAME_MAX);
        memcpy(giv, buf + WA_OFF_GIVEN_NAME, WA_PROTAG_NAME_MAX);
        snprintf(si->name, sizeof(si->name), "%s%s", sur, giv); /* "%s%s" 0x4404a0 */
    }
}

/* ------------------------------------------------------------------------- */
/* Shared input helpers                                                      */
/* ------------------------------------------------------------------------- */

static int frame(WaInput *in) {
    wa_present();
    wa_poll_input(in);
    if (in->quit) return -1;
    wa_sleep_ms(16);
    return 0;
}

static int mouse_moved(const WaInput *in) {
    int moved = (in->mouse_x != g_last_mx || in->mouse_y != g_last_my);
    g_last_mx = in->mouse_x;
    g_last_my = in->mouse_y;
    return moved || in->mouse_left_click;
}

static int nav(int sel, int n, int d) {
    if (sel < 0) return d > 0 ? 0 : n - 1;
    return (sel + d + n) % n;
}

static int hit(int mx, int my, int x, int y, int chars, int size) {
    return mx >= x && mx < x + chars * size && my >= y && my < y + size + 2;
}

/* ------------------------------------------------------------------------- */
/* 『しおり』 select                                                         */
/* ------------------------------------------------------------------------- */

static const char *slot_prompt(int mode) {
    if (mode == 1) return "\x83Z\x81[\x83u\x82\xb7\x82\xe9\x81w\x82\xb5\x82\xa8\x82\xe8\x81x\x82\xf0\x91I\x91\xf0\x82\xb5\x82\xc4\x82\xad\x82\xbe\x82\xb3\x82\xa2\x81""B" /* セーブする『しおり』を選択してください。 */;
    if (mode == 2) return "\x83\x8d\x81[\x83h\x82\xb7\x82\xe9\x81w\x82\xb5\x82\xa8\x82\xe8\x81x\x82\xf0\x91I\x91\xf0\x82\xb5\x82\xc4\x82\xad\x82\xbe\x82\xb3\x82\xa2\x81""B" /* ロードする『しおり』を選択してください。 */;
    return "\x8d\xc5\x8f\x89\x82\xa9\x82\xe7\x8en\x82\xdf\x82\xe9\x81w\x82\xb5\x82\xa8\x82\xe8\x81x\x82\xf0\x91I\x91\xf0\x82\xb5\x82\xc4\x82\xad\x82\xbe\x82\xb3\x82\xa2\x81""B" /* 最初から始める『しおり』を選択してください。 */;
}

static void draw_slot_box(uint32_t *a, int y, int i, uint32_t col) {
    rect3(a, 44, y, 595, y + 65, col);
    char lbl[32] = "\x82\xb5\x82\xa8\x82\xe8" /* しおり */;
    fw_append(lbl, sizeof(lbl), i + 1, 0);
    txt(a, 52, y + 7, lbl, col);
    const SlotInfo *si = &S.info[i];
    if (si->valid) {
        char date[96] = "";
        fw_append(date, sizeof(date), si->yr, 0); cat(date, sizeof(date), "\x94N" /* 年 */);
        fw_append(date, sizeof(date), si->mo, 1); cat(date, sizeof(date), "\x8c\x8e" /* 月 */);
        fw_append(date, sizeof(date), si->dy, 1); cat(date, sizeof(date), "\x93\xfa" /* 日 */);
        fw_append(date, sizeof(date), si->hr, 1); cat(date, sizeof(date), "\x8e\x9e" /* 時 */);
        fw_append(date, sizeof(date), si->mn, 1); cat(date, sizeof(date), "\x95\xaa" /* 分 */);
        txt(a, 172, y + 7, si->name, col);
        txt(a, 172, y + 35, date, col);
    } else {
        txt(a, 172, y + 35, "\x83""f\x81[\x83^\x82\xaa\x82\xa0\x82\xe8\x82\xdc\x82\xb9\x82\xf1" /* データがありません */, col);
    }
}

static void draw_slot(uint32_t *a) {
    const char *p = slot_prompt(S.mode);
    txt(a, center_x(p), 32, p, C_WHITE);
    for (int i = 0; i < SLOT_COUNT; i++)
        draw_slot_box(a, k_slot_y[i], i, i == S.sel ? C_PINK : C_WHITE);
}

static int run_slot(int mode) {
    S.screen = SCR_SLOT;
    S.mode = mode;
    S.sel = -1;
    scan_slots();
    WaInput in;
    for (;;) {
        if (frame(&in) < 0) return -2;
        if (in.key_cancel || in.mouse_right_click) { wa_se_play_id(1); return -1; }
        if (in.key_up)   { S.sel = nav(S.sel, SLOT_COUNT, -1); wa_se_play_id(3); }
        if (in.key_down) { S.sel = nav(S.sel, SLOT_COUNT, +1); wa_se_play_id(3); }
        int ok = in.key_ok && S.sel >= 0;
        if (mouse_moved(&in)) {
            int h = -1;
            for (int i = 0; i < SLOT_COUNT; i++)
                if (in.mouse_x >= 44 && in.mouse_x <= 595 &&
                    in.mouse_y >= k_slot_y[i] && in.mouse_y <= k_slot_y[i] + 65) h = i;
            if (h >= 0) {
                if (h != S.sel) wa_se_play_id(3);
                S.sel = h;
                if (in.mouse_left_click) ok = 1;
            }
        }
        if (ok) {
            if (mode == 2 && !S.info[S.sel].valid) continue;
            wa_se_play_id(0);
            return S.sel;
        }
    }
}

/* ------------------------------------------------------------------------- */
/* Confirm dialog (最初から始めます / セーブします / ロードします)            */
/* ------------------------------------------------------------------------- */

static void draw_yes_no(uint32_t *a, int x0, int y0, int x1, int y1, int sel_yes, int sel_no) {
    txt(a, x0, y0, "\x82\xcd\x81@\x82\xa2" /* は　い */, sel_yes ? C_PINK : C_WHITE);
    txt(a, x1, y1, "\x82\xa2\x82\xa2\x82\xa6" /* いいえ */, sel_no ? C_PINK : C_WHITE);
}

static void draw_confirm(uint32_t *a) {
    const char *t = S.mode == 1 ? "\x83Z\x81[\x83u\x82\xb5\x82\xdc\x82\xb7" /* セーブします */ : S.mode == 2 ? "\x83\x8d\x81[\x83h\x82\xb5\x82\xdc\x82\xb7" /* ロードします */ : "\x8d\xc5\x8f\x89\x82\xa9\x82\xe7\x8en\x82\xdf\x82\xdc\x82\xb7" /* 最初から始めます */;
    txt(a, center_x(t), 100, t, C_WHITE);
    draw_slot_box(a, 160, S.slot, C_WHITE);
    const char *q = "\x82\xe6\x82\xeb\x82\xb5\x82\xa2\x82\xc5\x82\xb7\x82\xa9\x81H" /* よろしいですか？ */;
    txt(a, center_x(q), 285, q, C_WHITE);
    draw_yes_no(a, 284, 345, 284, 385, S.sel == 0, S.sel == 1);
}

/* しおりの初期化: the .data message 0x44053c, shown with the same はい/いいえ. */
static const char *const k_init_lines[] = {
    "\x81w\x82\xb5\x82\xa8\x82\xe8\x81x\x82\xf0\x8f\x89\x8a\xfa\x89\xbb\x82\xb5\x82\xdc\x82\xb7\x81""B" /* 『しおり』を初期化します。 */,
    "",
    "\x81""E\x82\xb7\x82\xd7\x82\xc4\x82\xcc\x83Z\x81[\x83u\x83""f\x81[\x83^\x82\xaa\x8e\xb8\x82\xed\x82\xea\x82\xdc\x82\xb7\x81""B" /* ・すべてのセーブデータが失われます。 */,
    "\x81""E\x81w\x8ev\x82\xa2\x8fo\x82\xcc\x83""A\x83\x8b\x83o\x83\x80\x81x\x82\xe0\x8f\x89\x8a\xfa\x89\xbb\x82\xb3\x82\xea\x82\xdc\x82\xb7\x81""B" /* ・『思い出のアルバム』も初期化されます。 */,
    "\x81""E\x88\xea\x93x\x8c\xa9\x82\xbd\x83\x81\x83""b\x83Z\x81[\x83W\x82\xe0\x8c\xa9\x82\xc4\x82\xa2\x82\xc8\x82\xa2\x8e\x96\x82\xc9\x82\xc8" /* ・一度見たメッセージも見ていない事にな */,
    "\x81@\x82\xe8\x82\xdc\x82\xb7\x81""B" /* 　ります。 */,
};

static void draw_init(uint32_t *a) {
    for (int i = 0; i < 6; i++)
        txt(a, 80, 64 + i * 30, k_init_lines[i], C_WHITE);
    const char *q = "\x82\xe6\x82\xeb\x82\xb5\x82\xa2\x82\xc5\x82\xb7\x82\xa9\x81H" /* よろしいですか？ */;
    txt(a, center_x(q), 285, q, C_WHITE);
    draw_yes_no(a, 284, 345, 284, 385, S.sel == 0, S.sel == 1);
}

/* returns 1 = はい, 0 = いいえ / cancel, -2 = quit */
static int run_yes_no(int screen) {
    S.screen = screen;
    S.sel = -1;
    WaInput in;
    for (;;) {
        if (frame(&in) < 0) return -2;
        if (in.key_cancel || in.mouse_right_click) { wa_se_play_id(1); return 0; }
        if (in.key_up || in.key_left)    { S.sel = nav(S.sel, 2, -1); wa_se_play_id(3); }
        if (in.key_down || in.key_right) { S.sel = nav(S.sel, 2, +1); wa_se_play_id(3); }
        int ok = in.key_ok && S.sel >= 0;
        if (mouse_moved(&in)) {
            int h = hit(in.mouse_x, in.mouse_y, 284, 345, 3, 24) ? 0 :
                    hit(in.mouse_x, in.mouse_y, 284, 385, 3, 24) ? 1 : -1;
            if (h >= 0) {
                if (h != S.sel) wa_se_play_id(3);
                S.sel = h;
                if (in.mouse_left_click) ok = 1;
            }
        }
        if (ok) {
            wa_se_play_id(S.sel == 0 ? 0 : 1);
            return S.sel == 0;
        }
    }
}

/* ------------------------------------------------------------------------- */
/* Name entry                                                                */
/* ------------------------------------------------------------------------- */

static const char *const k_field_label[4] = {
    "\x81@\x95""c\x81@\x8e\x9a\x81@\x81""F" /* 　苗　字　： */, "\x81@\x96\xbc\x81@\x91O\x81@\x81""F" /* 　名　前　： */, "\x95""c\x8e\x9a\x82\xcc\x93\xc7\x82\xdd\x81""F" /* 苗字の読み： */, "\x96\xbc\x91O\x82\xcc\x93\xc7\x82\xdd\x81""F" /* 名前の読み： */,
};

static const char *const k_field_default[4] = {
    "\x93\xa1\x88\xe4" /* 藤井 */, "\x93~\x96\xed" /* 冬弥 */, "\x82\xd3\x82\xb6\x82\xa2" /* ふじい */, "\x82\xc6\x82\xa4\x82\xe2" /* とうや */,
};

/* 5 rows x 24 cells (26px pitch from x=24, y=82); "　" = empty cell. */
static const char *const k_grid[3][5] = {
    {
        "\x82\xa0\x82\xa2\x82\xa4\x82\xa6\x82\xa8\x81@\x82\xa9\x82\xab\x82\xad\x82\xaf\x82\xb1\x81@\x82\xb3\x82\xb5\x82\xb7\x82\xb9\x82\xbb\x81@\x82\xbd\x82\xbf\x82\xc2\x82\xc4\x82\xc6\x81@" /* あいうえお　かきくけこ　さしすせそ　たちつてと　 */,
        "\x82\xc8\x82\xc9\x82\xca\x82\xcb\x82\xcc\x81@\x82\xcd\x82\xd0\x82\xd3\x82\xd6\x82\xd9\x81@\x82\xdc\x82\xdd\x82\xde\x82\xdf\x82\xe0\x81@\x82\xe2\x81@\x82\xe4\x81@\x82\xe6\x81@" /* なにぬねの　はひふへほ　まみむめも　や　ゆ　よ　 */,
        "\x82\xe7\x82\xe8\x82\xe9\x82\xea\x82\xeb\x81@\x82\xed\x81@\x82\xf0\x81@\x82\xf1\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@" /* らりるれろ　わ　を　ん　　　　　　　　　　　　　 */,
        "\x82\xaa\x82\xac\x82\xae\x82\xb0\x82\xb2\x81@\x82\xb4\x82\xb6\x82\xb8\x82\xba\x82\xbc\x81@\x82\xbe\x82\xc0\x82\xc3\x82\xc5\x82\xc7\x81@\x82\xce\x82\xd1\x82\xd4\x82\xd7\x82\xda\x81@" /* がぎぐげご　ざじずぜぞ　だぢづでど　ばびぶべぼ　 */,
        "\x82\xcf\x82\xd2\x82\xd5\x82\xd8\x82\xdb\x81@\x82\x9f\x82\xa1\x82\xa3\x82\xa5\x82\xa7\x81@\x82\xc1\x82\xe1\x82\xe3\x82\xe5\x82\xec\x81@\x81[\x81@\x81@\x81@\x81@\x81@" /* ぱぴぷぺぽ　ぁぃぅぇぉ　っゃゅょゎ　ー　　　　　 */,
    },
    {
        "\x83""A\x83""C\x83""E\x83G\x83I\x81@\x83J\x83L\x83N\x83P\x83R\x81@\x83T\x83V\x83X\x83Z\x83\x5c\x81@\x83^\x83`\x83""c\x83""e\x83g\x81@" /* アイウエオ　カキクケコ　サシスセソ　タチツテト　 */,
        "\x83i\x83j\x83k\x83l\x83m\x81@\x83n\x83q\x83t\x83w\x83z\x81@\x83}\x83~\x83\x80\x83\x81\x83\x82\x81@\x83\x84\x81@\x83\x86\x81@\x83\x88\x81@" /* ナニヌネノ　ハヒフヘホ　マミムメモ　ヤ　ユ　ヨ　 */,
        "\x83\x89\x83\x8a\x83\x8b\x83\x8c\x83\x8d\x81@\x83\x8f\x81@\x83\x92\x81@\x83\x93\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@" /* ラリルレロ　ワ　ヲ　ン　　　　　　　　　　　　　 */,
        "\x83K\x83M\x83O\x83Q\x83S\x81@\x83U\x83W\x83Y\x83[\x83]\x81@\x83_\x83""a\x83""d\x83""f\x83h\x81@\x83o\x83r\x83u\x83x\x83{\x81@" /* ガギグゲゴ　ザジズゼゾ　ダヂヅデド　バビブベボ　 */,
        "\x83p\x83s\x83v\x83y\x83|\x81@\x83@\x83""B\x83""D\x83""F\x83H\x81@\x83""b\x83\x83\x83\x85\x83\x87\x83\x8e\x81@\x81[\x81@\x81@\x81@\x81@\x81@" /* パピプペポ　ァィゥェォ　ッャュョヮ　ー　　　　　 */,
    },
    {
        "\x82`\x82""a\x82""b\x82""c\x82""d\x81@\x82""e\x82""f\x82g\x82h\x82i\x81@\x82j\x82k\x82l\x82m\x82n\x81@\x82o\x82p\x82q\x82r\x82s\x81@" /* ＡＢＣＤＥ　ＦＧＨＩＪ　ＫＬＭＮＯ　ＰＱＲＳＴ　 */,
        "\x82t\x82u\x82v\x82w\x82x\x81@\x82y\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@" /* ＵＶＷＸＹ　Ｚ　　　　　　　　　　　　　　　　　 */,
        "\x82\x81\x82\x82\x82\x83\x82\x84\x82\x85\x81@\x82\x86\x82\x87\x82\x88\x82\x89\x82\x8a\x81@\x82\x8b\x82\x8c\x82\x8d\x82\x8e\x82\x8f\x81@\x82\x90\x82\x91\x82\x92\x82\x93\x82\x94\x81@" /* ａｂｃｄｅ　ｆｇｈｉｊ　ｋｌｍｎｏ　ｐｑｒｓｔ　 */,
        "\x82\x95\x82\x96\x82\x97\x82\x98\x82\x99\x81@\x82\x9a\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@" /* ｕｖｗｘｙ　ｚ　　　　　　　　　　　　　　　　　 */,
        "\x82O\x82P\x82Q\x82R\x82S\x81@\x82T\x82U\x82V\x82W\x82X\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@\x81@" /* ０１２３４　５６７８９　　　　　　　　　　　　　 */,
    },
};

#define GRID_ROWS 5
#define GRID_COLS 24

static const char *cell(int r, int c) {
    return k_grid[S.kmode][r] + c * 2;
}

static int cell_blank(int r, int c) {
    const char *p = cell(r, c);
    return (uint8_t)p[0] == 0x81 && (uint8_t)p[1] == 0x40;
}

static int nearest_col(int r, int c) {
    for (int d = 0; d < GRID_COLS; d++) {
        if (c - d >= 0 && !cell_blank(r, c - d)) return c - d;
        if (c + d < GRID_COLS && !cell_blank(r, c + d)) return c + d;
    }
    return 0;
}

/* Bottom row items. Reading fields only offer かな / カナ. */
typedef struct { const char *s; int x; int kind; } BottomItem; /* kind: 0..2 kmode, 3 漢字, 4 決定, 5 もどる */
static const BottomItem k_bottom_full[6] = {
    { "\x82\xa9\x82\xc8" /* かな */, 40, 0 }, { "\x83J\x83i" /* カナ */, 120, 1 }, { "\x89p\x90\x94\x8e\x9a" /* 英数字 */, 200, 2 },
    { "\x8a\xbf\x8e\x9a" /* 漢字 */, 304, 3 }, { "\x8c\x88\x92\xe8" /* 決定 */, 440, 4 }, { "\x82\xe0\x82\xc7\x82\xe9" /* もどる */, 520, 5 },
};
static const BottomItem k_bottom_read[4] = {
    { "\x82\xa9\x82\xc8" /* かな */, 40, 0 }, { "\x83J\x83i" /* カナ */, 120, 1 }, { "\x8c\x88\x92\xe8" /* 決定 */, 440, 4 }, { "\x82\xe0\x82\xc7\x82\xe9" /* もどる */, 520, 5 },
};

static const BottomItem *bottom_items(int *n) {
    if (S.field >= 2) { *n = 4; return k_bottom_read; }
    *n = 6;
    return k_bottom_full;
}

static void name_set(NameBuf *nb, const char *s) {
    memset(nb, 0, sizeof(*nb));
    const uint8_t *p = (const uint8_t *)s;
    while (p[0] && p[1] && nb->len < 6) {
        nb->ch[nb->len][0] = (char)p[0];
        nb->ch[nb->len][1] = (char)p[1];
        nb->len++;
        p += 2;
    }
}

static void name_str(const NameBuf *nb, char *out, size_t n) {
    size_t o = 0;
    for (int i = 0; i < nb->len && o + 2 < n; i++) {
        out[o++] = nb->ch[i][0];
        out[o++] = nb->ch[i][1];
    }
    out[o] = '\0';
}

static void draw_name(uint32_t *a) {
    NameBuf *nb = &S.name[S.field];
    txt(a, 40, 25, k_field_label[S.field], C_WHITE);
    for (int i = 0; i < 6; i++) {
        char c[3] = { 0 };
        if (i < nb->len) { c[0] = nb->ch[i][0]; c[1] = nb->ch[i][1]; }
        else memcpy(c, "\x81\xa0" /* □ */, 2);
        int sel = (S.area == 0 && S.item == 0 && i == S.cur);
        txt(a, 184 + i * 28, 25, c, sel ? C_PINK : C_WHITE);
    }
    int uc = S.cur > 5 ? 5 : S.cur;
    fill_shadow(a, 182 + uc * 28, 52, 210 + uc * 28, 54, C_YELLOW);
    txt(a, 440, 25, "\x8d\xed\x8f\x9c" /* 削除 */, (S.area == 0 && S.item == 1) ? C_PINK : C_WHITE);
    txt(a, 520, 25, "\x95W\x8f\x80" /* 標準 */, (S.area == 0 && S.item == 2) ? C_PINK : C_WHITE);

    fill_shadow(a, 20, 64, 620, 66, C_WHITE);
    fill_shadow(a, 20, 412, 620, 414, C_WHITE);

    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            if (cell_blank(r, c)) continue;
            char ch[3] = { cell(r, c)[0], cell(r, c)[1], 0 };
            int sel = (S.area == 1 && S.row == r && S.col == c);
            txt_clip(a, 24 + c * 26, 82 + r * 26, ch, sel ? C_PINK : C_WHITE, 24, 0);
        }
    }

    int n = 0;
    const BottomItem *bi = bottom_items(&n);
    for (int i = 0; i < n; i++) {
        uint32_t col = C_WHITE;
        if (bi[i].kind == S.kmode) col = C_BLUE;
        if (S.area == 2 && S.item == i) col = C_PINK;
        txt(a, bi[i].x, 430, bi[i].s, col);
    }
}

static void name_put(const char *ch) {
    NameBuf *nb = &S.name[S.field];
    if (S.fresh) { memset(nb, 0, sizeof(*nb)); S.cur = 0; S.fresh = 0; }
    if (S.cur >= 6) return;
    nb->ch[S.cur][0] = ch[0];
    nb->ch[S.cur][1] = ch[1];
    if (S.cur >= nb->len) nb->len = S.cur + 1;
    S.cur++;
    if (S.cur > 5 && nb->len >= 6) S.cur = 5;
}

static void name_delete(void) {
    NameBuf *nb = &S.name[S.field];
    S.fresh = 0;
    if (nb->len <= 0) return;
    int at = S.cur > 0 ? S.cur - 1 : 0;
    if (S.cur >= nb->len) at = nb->len - 1;
    for (int i = at; i + 1 < nb->len; i++) memcpy(nb->ch[i], nb->ch[i + 1], 2);
    nb->len--;
    S.cur = at;
}

/* returns +1 = 決定, -1 = もどる, -2 = quit */
static int run_name(int field) {
    S.screen = SCR_NAME;
    S.field = field;
    S.area = -1;
    S.item = 0;
    S.row = S.col = 0;
    S.cur = 0;
    S.fresh = 1;
    if (field >= 2 && S.kmode > 1) S.kmode = 0;
    WaInput in;
    for (;;) {
        if (frame(&in) < 0) return -2;
        if (in.key_cancel || in.mouse_right_click) { wa_se_play_id(1); return -1; }
        int n = 0;
        const BottomItem *bi = bottom_items(&n);
        int moved = in.key_up || in.key_down || in.key_left || in.key_right;
        if (S.area < 0 && moved) {
            if (in.key_up) { S.area = 2; S.item = n - 2; }
            else if (in.key_down) { S.area = 1; S.row = 0; S.col = 0; }
            else { S.area = 0; S.item = 0; }
        } else if (S.area == 0) {
            if (in.key_left)  S.item = (S.item + 2) % 3;
            if (in.key_right) S.item = (S.item + 1) % 3;
            if (in.key_down)  { S.area = 1; S.row = 0; S.col = nearest_col(0, S.item == 0 ? 6 : S.item == 1 ? 16 : 19); }
            if (in.key_up)    { S.area = 2; S.item = n - 2; }
        } else if (S.area == 1) {
            if (in.key_left)  { do S.col = (S.col + GRID_COLS - 1) % GRID_COLS; while (cell_blank(S.row, S.col)); }
            if (in.key_right) { do S.col = (S.col + 1) % GRID_COLS; while (cell_blank(S.row, S.col)); }
            if (in.key_up) {
                if (S.row == 0) { S.area = 0; S.item = 0; }
                else { S.row--; S.col = nearest_col(S.row, S.col); }
            } else if (in.key_down) {
                if (S.row == GRID_ROWS - 1) {
                    S.area = 2;
                    int best = 0;
                    for (int i = 0; i < n; i++)
                        if (abs(bi[i].x - (24 + S.col * 26)) < abs(bi[best].x - (24 + S.col * 26))) best = i;
                    S.item = best;
                } else { S.row++; S.col = nearest_col(S.row, S.col); }
            }
        } else if (S.area == 2) {
            if (in.key_left)  S.item = (S.item + n - 1) % n;
            if (in.key_right) S.item = (S.item + 1) % n;
            if (in.key_up)    { S.area = 1; S.row = GRID_ROWS - 1; S.col = nearest_col(S.row, (bi[S.item].x - 24) / 26); }
            if (in.key_down)  { S.area = 0; S.item = 0; }
        }
        if (moved) wa_se_play_id(3);

        int ok = in.key_ok && S.area >= 0;
        if (mouse_moved(&in)) {
            int mx = in.mouse_x, my = in.mouse_y, h_area = -1, h_item = 0, h_r = 0, h_c = 0;
            if (my >= 25 && my < 52) {
                if (mx >= 184 && mx < 184 + 6 * 28) { h_area = 0; h_item = 0; }
                else if (hit(mx, my, 440, 25, 2, 24)) { h_area = 0; h_item = 1; }
                else if (hit(mx, my, 520, 25, 2, 24)) { h_area = 0; h_item = 2; }
            } else if (my >= 82 && my < 82 + GRID_ROWS * 26 && mx >= 24 && mx < 24 + GRID_COLS * 26) {
                h_r = (my - 82) / 26;
                h_c = (mx - 24) / 26;
                if (!cell_blank(h_r, h_c)) h_area = 1;
            } else if (my >= 430 && my < 456) {
                for (int i = 0; i < n; i++)
                    if (hit(mx, my, bi[i].x, 430, wa_text_len(bi[i].s), 24)) { h_area = 2; h_item = i; }
            }
            if (h_area >= 0) {
                if (h_area == 0 && h_item == 0 && mx >= 184) {
                    int ci = (mx - 184) / 28;
                    if (in.mouse_left_click) {
                        S.cur = ci > S.name[S.field].len ? S.name[S.field].len : ci;
                        if (S.cur > 5) S.cur = 5;
                        S.fresh = 0;
                    }
                }
                S.area = h_area; S.item = h_item;
                if (h_area == 1) { S.row = h_r; S.col = h_c; }
                if (in.mouse_left_click) ok = 1;
            }
        }
        if (!ok) continue;

        if (S.area == 0) {
            if (S.item == 1) { name_delete(); wa_se_play_id(0); }
            else if (S.item == 2) {
                name_set(&S.name[S.field], k_field_default[S.field]);
                S.cur = 0; S.fresh = 1;
                wa_se_play_id(0);
            }
        } else if (S.area == 1) {
            name_put(cell(S.row, S.col));
            wa_se_play_id(0);
        } else if (S.area == 2) {
            int kind = bi[S.item].kind;
            if (kind <= 2) { S.kmode = kind; wa_se_play_id(0); }
            else if (kind == 4) {
                if (S.name[S.field].len > 0) { wa_se_play_id(0); return 1; }
            } else if (kind == 5) { wa_se_play_id(1); return -1; }
        }
    }
}

/* ------------------------------------------------------------------------- */
/* 星座 / 血液型                                                              */
/* ------------------------------------------------------------------------- */

static const char *const k_zodiac[12] = {
    "\x89\xb2\x97r\x8d\xc0" /* 牡羊座 */, "\x89\xb2\x8b\x8d\x8d\xc0" /* 牡牛座 */, "\x91o\x8eq\x8d\xc0" /* 双子座 */, "\x8aI\x81@\x8d\xc0" /* 蟹　座 */, "\x8e\x82\x8eq\x8d\xc0" /* 獅子座 */, "\x89\xb3\x8f\x97\x8d\xc0" /* 乙女座 */,
    "\x93V\x94\x89\x8d\xc0" /* 天秤座 */, "\xe5\xb6\x81@\x8d\xc0" /* 蠍　座 */, "\x8e\xcb\x8e\xe8\x8d\xc0" /* 射手座 */, "\x8eR\x97r\x8d\xc0" /* 山羊座 */, "\x90\x85\x95r\x8d\xc0" /* 水瓶座 */, "\x8b\x9b\x81@\x8d\xc0" /* 魚　座 */,
};
static const char *const k_zodiac_date[12] = {
    "\x81@\x82R\x81^\x82Q\x82P\x81`\x81@\x82S\x81^\x82P\x82X" /* 　３／２１～　４／１９ */, "\x81@\x82S\x81^\x82Q\x82O\x81`\x81@\x82T\x81^\x82Q\x82O" /* 　４／２０～　５／２０ */, "\x81@\x82T\x81^\x82Q\x82P\x81`\x81@\x82U\x81^\x82Q\x82P" /* 　５／２１～　６／２１ */,
    "\x81@\x82U\x81^\x82Q\x82Q\x81`\x81@\x82V\x81^\x82Q\x82Q" /* 　６／２２～　７／２２ */, "\x81@\x82V\x81^\x82Q\x82R\x81`\x81@\x82W\x81^\x82Q\x82Q" /* 　７／２３～　８／２２ */, "\x81@\x82W\x81^\x82Q\x82R\x81`\x81@\x82X\x81^\x82Q\x82Q" /* 　８／２３～　９／２２ */,
    "\x81@\x82X\x81^\x82Q\x82R\x81`\x82P\x82O\x81^\x82Q\x82R" /* 　９／２３～１０／２３ */, "\x82P\x82O\x81^\x82Q\x82S\x81`\x82P\x82P\x81^\x82Q\x82Q" /* １０／２４～１１／２２ */, "\x82P\x82P\x81^\x82Q\x82R\x81`\x82P\x82Q\x81^\x82Q\x82P" /* １１／２３～１２／２１ */,
    "\x82P\x82Q\x81^\x82Q\x82Q\x81`\x81@\x82P\x81^\x82P\x82X" /* １２／２２～　１／１９ */, "\x81@\x82P\x81^\x82Q\x82O\x81`\x81@\x82Q\x81^\x82P\x82W" /* 　１／２０～　２／１８ */, "\x81@\x82Q\x81^\x82P\x82X\x81`\x81@\x82R\x81^\x82Q\x82O" /* 　２／１９～　３／２０ */,
};
static const int k_zodiac_md[12][2] = {
    { 3, 21 }, { 4, 20 }, { 5, 21 }, { 6, 22 }, { 7, 23 }, { 8, 23 },
    { 9, 23 }, { 10, 24 }, { 11, 23 }, { 12, 22 }, { 1, 20 }, { 2, 19 },
};
static const char *const k_blood[4] = { "\x81@\x82`\x8c^" /* 　Ａ型 */, "\x81@\x82""a\x8c^" /* 　Ｂ型 */, "\x81@\x82n\x8c^" /* 　Ｏ型 */, "\x82`\x82""a\x8c^" /* ＡＢ型 */ };
static const char *const k_blood_letter[4] = { "\x82`" /* Ａ */, "\x82""a" /* Ｂ */, "\x82n" /* Ｏ */, "\x82`\x82""a" /* ＡＢ */ };

static void draw_bottom_std(uint32_t *a, int sel_std, int sel_back) {
    txt(a, 440, 430, "\x95W\x8f\x80" /* 標準 */, sel_std ? C_PINK : C_WHITE);
    txt(a, 520, 430, "\x82\xe0\x82\xc7\x82\xe9" /* もどる */, sel_back ? C_PINK : C_WHITE);
}

static void draw_zodiac(uint32_t *a) {
    const char *p = "\x90\xaf\x8d\xc0\x82\xf0\x91I\x91\xf0\x82\xb5\x82\xc4\x82\xad\x82\xbe\x82\xb3\x82\xa2\x81""B" /* 星座を選択してください。 */;
    txt(a, center_x(p), 100, p, C_WHITE);
    for (int i = 0; i < 12; i++) {
        int x = i < 6 ? 40 : 340, y = 170 + (i % 6) * 40;
        uint32_t col = (S.sel == i) ? C_PINK : C_WHITE;
        txt(a, x, y, k_zodiac[i], col);
        txt16(a, x + 80, y + 4, k_zodiac_date[i], col);
    }
    draw_bottom_std(a, S.sel == 12, S.sel == 13);
}

static void draw_blood(uint32_t *a) {
    const char *p = "\x8c\x8c\x89t\x8c^\x82\xf0\x91I\x91\xf0\x82\xb5\x82\xc4\x82\xad\x82\xbe\x82\xb3\x82\xa2\x81""B" /* 血液型を選択してください。 */;
    txt(a, center_x(p), 100, p, C_WHITE);
    for (int i = 0; i < 4; i++)
        txt(a, 130 + i * 90, 170, k_blood[i], S.sel == i ? C_PINK : C_WHITE);
    draw_bottom_std(a, S.sel == 4, S.sel == 5);
}

/* Generic list runner for the zodiac (14 items) and blood (6 items) screens.
 * returns chosen index, -1 = もどる, -2 = quit */
static int run_pick(int screen, int nitems, int std_idx) {
    S.screen = screen;
    S.sel = -1;
    int std_item = nitems, back_item = nitems + 1;
    WaInput in;
    for (;;) {
        if (frame(&in) < 0) return -2;
        if (in.key_cancel || in.mouse_right_click) { wa_se_play_id(1); return -1; }
        int moved = in.key_up || in.key_down || in.key_left || in.key_right;
        if (moved) {
            if (S.sel < 0) S.sel = in.key_up ? std_item : 0;
            else if (screen == SCR_ZODIAC) {
                if (S.sel < 12) {
                    int c = S.sel / 6, r = S.sel % 6;
                    if (in.key_left || in.key_right) c ^= 1;
                    if (in.key_up) { if (r == 0) { S.sel = std_item; goto done; } r--; }
                    if (in.key_down) { if (r == 5) { S.sel = c ? back_item : std_item; goto done; } r++; }
                    S.sel = c * 6 + r;
                } else {
                    if (in.key_left || in.key_right) S.sel = (S.sel == std_item) ? back_item : std_item;
                    if (in.key_up) S.sel = (S.sel == std_item) ? 5 : 11;
                    if (in.key_down) S.sel = (S.sel == std_item) ? 0 : 6;
                }
            } else {
                if (S.sel < 4) {
                    if (in.key_left)  S.sel = (S.sel + 3) % 4;
                    if (in.key_right) S.sel = (S.sel + 1) % 4;
                    if (in.key_up || in.key_down) S.sel = std_item;
                } else {
                    if (in.key_left || in.key_right) S.sel = (S.sel == std_item) ? back_item : std_item;
                    if (in.key_up || in.key_down) S.sel = 0;
                }
            }
        done:
            wa_se_play_id(3);
        }
        int ok = in.key_ok && S.sel >= 0;
        if (mouse_moved(&in)) {
            int mx = in.mouse_x, my = in.mouse_y, h = -1;
            if (hit(mx, my, 440, 430, 2, 24)) h = std_item;
            else if (hit(mx, my, 520, 430, 3, 24)) h = back_item;
            else if (screen == SCR_ZODIAC) {
                for (int i = 0; i < 12; i++) {
                    int x = i < 6 ? 40 : 340, y = 170 + (i % 6) * 40;
                    if (mx >= x && mx < x + 256 && my >= y && my < y + 26) h = i;
                }
            } else {
                for (int i = 0; i < 4; i++)
                    if (hit(mx, my, 130 + i * 90, 170, 3, 24)) h = i;
            }
            if (h >= 0) {
                if (h != S.sel) wa_se_play_id(3);
                S.sel = h;
                if (in.mouse_left_click) ok = 1;
            }
        }
        if (!ok) continue;
        if (S.sel == std_item) { S.sel = std_idx; wa_se_play_id(0); continue; }
        if (S.sel == back_item) { wa_se_play_id(1); return -1; }
        wa_se_play_id(0);
        return S.sel;
    }
}

/* ------------------------------------------------------------------------- */
/* Profile confirm (変更したい項目を選択してください)                         */
/* ------------------------------------------------------------------------- */

static const char *const k_profile_label[6] = {
    "\x81@\x95""c\x81@\x8e\x9a\x81@\x81""F" /* 　苗　字　： */, "\x81@\x96\xbc\x81@\x91O\x81@\x81""F" /* 　名　前　： */, "\x95""c\x8e\x9a\x82\xcc\x93\xc7\x82\xdd\x81""F" /* 苗字の読み： */,
    "\x96\xbc\x91O\x82\xcc\x93\xc7\x82\xdd\x81""F" /* 名前の読み： */, "\x81@\x90\xaf\x81@\x8d\xc0\x81@\x81""F" /* 　星　座　： */, "\x8c\x8c\x81@\x89t\x81@\x8c^\x81""F" /* 血　液　型： */,
};

static void draw_profile(uint32_t *a) {
    const char *p = "\x95\xcf\x8dX\x82\xb5\x82\xbd\x82\xa2\x8d\x80\x96\xda\x82\xf0\x91I\x91\xf0\x82\xb5\x82\xc4\x82\xad\x82\xbe\x82\xb3\x82\xa2" /* 変更したい項目を選択してください */;
    txt(a, center_x(p), 50, p, C_WHITE);
    for (int i = 0; i < 6; i++) {
        char v[64] = "";
        if (i < 4) name_str(&S.name[i], v, sizeof(v));
        else if (i == 4) snprintf(v, sizeof(v), "%s", k_zodiac[S.zodiac]);
        else snprintf(v, sizeof(v), "%s%s", k_blood_letter[S.blood], "\x8c^" /* 型 */); /* "%s%s型" */
        uint32_t col = S.sel == i ? C_PINK : C_WHITE;
        txt(a, 176, 100 + i * 38, k_profile_label[i], col);
        txt_clip(a, 320, 100 + i * 38, v, col, 24, 2);   /* values: not clipped in x */
    }
    const char *q = "\x88\xc8\x8f\xe3\x82\xcc\x90\xdd\x92\xe8\x82\xc5\x81""A\x82\xe6\x82\xeb\x82\xb5\x82\xa2\x82\xc5\x82\xb7\x82\xa9\x81H" /* 以上の設定で、よろしいですか？ */;
    txt(a, center_x(q), 360, q, C_WHITE);
    draw_yes_no(a, 200, 412, 360, 412, S.sel == 6, S.sel == 7);
}

/* returns 0..5 = edit item, 6 = はい, 7 = いいえ, -1 = back, -2 = quit */
static int run_profile(void) {
    S.screen = SCR_PROFILE;
    S.sel = -1;
    WaInput in;
    for (;;) {
        if (frame(&in) < 0) return -2;
        if (in.key_cancel || in.mouse_right_click) { wa_se_play_id(1); return -1; }
        if (in.key_up || in.key_down) {
            if (S.sel < 0) S.sel = in.key_up ? 6 : 0;
            else if (in.key_up) S.sel = S.sel >= 6 ? 5 : (S.sel == 0 ? 6 : S.sel - 1);
            else S.sel = S.sel >= 6 ? 0 : S.sel + 1;
            wa_se_play_id(3);
        }
        if (in.key_left || in.key_right) {
            S.sel = (S.sel == 6) ? 7 : 6;
            wa_se_play_id(3);
        }
        int ok = in.key_ok && S.sel >= 0;
        if (mouse_moved(&in)) {
            int mx = in.mouse_x, my = in.mouse_y, h = -1;
            for (int i = 0; i < 6; i++)
                if (mx >= 176 && mx < 176 + 12 * 24 && my >= 100 + i * 38 && my < 126 + i * 38) h = i;
            if (hit(mx, my, 200, 412, 3, 24)) h = 6;
            if (hit(mx, my, 360, 412, 3, 24)) h = 7;
            if (h >= 0) {
                if (h != S.sel) wa_se_play_id(3);
                S.sel = h;
                if (in.mouse_left_click) ok = 1;
            }
        }
        if (ok) { wa_se_play_id(S.sel == 7 ? 1 : 0); return S.sel; }
    }
}

/* ------------------------------------------------------------------------- */
/* Public flows                                                              */
/* ------------------------------------------------------------------------- */

int wa_sysui_draw(uint32_t *argb) {
    switch (S.screen) {
    case SCR_SLOT:    draw_slot(argb); return 1;
    case SCR_CONFIRM: draw_confirm(argb); return 1;
    case SCR_INIT:    draw_init(argb); return 1;
    case SCR_NAME:    draw_name(argb); return 1;
    case SCR_ZODIAC:  draw_zodiac(argb); return 1;
    case SCR_BLOOD:   draw_blood(argb); return 1;
    case SCR_PROFILE: draw_profile(argb); return 1;
    default:          return 0;
    }
}

int wa_sysui_active(void) {
    return S.screen != SCR_NONE;
}

static void profile_defaults(void) {
    for (int i = 0; i < 4; i++) name_set(&S.name[i], k_field_default[i]);
    S.zodiac = 0;
    S.blood = 0;
    S.kmode = 0;
}

/* Name / 星座 / 血液型 chain. returns 1 = accepted, -1 = backed out, -2 = quit */
static int profile_chain(void) {
    int st = 0;
    for (;;) {
        int r;
        if (st <= 3) {
            r = run_name(st);
            if (r == -2) return -2;
            if (r < 0) { if (st == 0) return -1; st--; continue; }
            st++;
        } else if (st == 4) {
            r = run_pick(SCR_ZODIAC, 12, 0);
            if (r == -2) return -2;
            if (r < 0) { st = 3; continue; }
            S.zodiac = r;
            st = 5;
        } else if (st == 5) {
            r = run_pick(SCR_BLOOD, 4, 0);
            if (r == -2) return -2;
            if (r < 0) { st = 4; continue; }
            S.blood = r;
            st = 6;
        } else {
            r = run_profile();
            if (r == -2) return -2;
            if (r == 6) return 1;
            if (r == 7) { st = 0; continue; }
            if (r < 0) { st = 5; continue; }
            /* edit one item, then come back here */
            if (r <= 3) { if (run_name(r) == -2) return -2; }
            else if (r == 4) { int z = run_pick(SCR_ZODIAC, 12, 0); if (z == -2) return -2; if (z >= 0) S.zodiac = z; }
            else { int b = run_pick(SCR_BLOOD, 4, 0); if (b == -2) return -2; if (b >= 0) S.blood = b; }
        }
    }
}

int wa_sysui_new_game(void) {
    bg_enter();
    profile_defaults();
    S.have_profile = 0;
    int result = -1;
    for (;;) {
        int slot = run_slot(0);
        if (slot < 0) { result = slot == -2 ? -2 : -1; break; }
        S.slot = slot;
        S.screen = SCR_CONFIRM;
        int yes = run_yes_no(SCR_CONFIRM);
        if (yes == -2) { result = -2; break; }
        if (!yes) continue;
        int r = profile_chain();
        if (r == -2) { result = -2; break; }
        if (r < 0) continue;
        S.have_profile = 1;
        result = slot;
        break;
    }
    bg_leave();
    return result;
}

int wa_sysui_pick_load(void) {
    bg_enter();
    int result;
    for (;;) {
        result = run_slot(2);
        if (result < 0) break;
        S.slot = result;
        int yes = run_yes_no(SCR_CONFIRM);
        if (yes == -2) { result = -2; break; }
        if (yes) break;
    }
    bg_leave();
    return result;
}

int wa_sysui_save(void) {
    bg_enter();
    int result;
    for (;;) {
        result = run_slot(1);
        if (result < 0) break;
        S.slot = result;
        int yes = run_yes_no(SCR_CONFIRM);
        if (yes == -2) { result = -2; break; }
        if (yes) break;
    }
    bg_leave();
    if (result >= 0) wa_save_slot(g_wa_game_dir, result);
    return result;
}

int wa_sysui_init_saves(void) {
    bg_enter();
    int yes = run_yes_no(SCR_INIT);
    bg_leave();
    if (yes != 1) return yes == -2 ? -2 : 0;
    for (int i = 0; i < SLOT_COUNT; i++) {
        char path[512];
        slot_path(path, sizeof(path), i);
        FILE *fp = fopen(path, "r+b");
        if (!fp) continue;
        static const uint8_t zero[4] = { 0, 0, 0, 0 };
        fwrite(zero, 1, 4, fp); /* clear the +0x000 "valid" flag */
        fclose(fp);
    }
    return 1;
}

void wa_sysui_apply_profile(void) {
    if (!S.have_profile) return;
    char buf[32];
    name_str(&S.name[0], buf, sizeof(buf));
    snprintf(g_wa_state.protag_surname, sizeof(g_wa_state.protag_surname), "%s", buf);
    name_str(&S.name[1], buf, sizeof(buf));
    snprintf(g_wa_state.protag_name, sizeof(g_wa_state.protag_name), "%s", buf);
    for (int f = 2; f < 4; f++) {
        int off = f == 2 ? WA_OFF_SURNAME_YOMI : WA_OFF_GIVEN_YOMI;
        name_str(&S.name[f], buf, sizeof(buf));
        memset(g_wa_state.raw + off, 0, WA_PROTAG_NAME_MAX);
        memcpy(g_wa_state.raw + off, buf, strlen(buf));
    }
    /* Birth month/day (+0x3dc/+0x3e0) and blood type (+0x3e4, 1 = A). WAsav00 written by
     * the original with the 標準 profile holds 4/1 and 1; other signs store their first day. */
    if (S.zodiac == 0) { wa_sav_wr32(WA_OFF_BIRTH_MONTH, 4); wa_sav_wr32(WA_OFF_BIRTH_DAY, 1); }
    else {
        wa_sav_wr32(WA_OFF_BIRTH_MONTH, k_zodiac_md[S.zodiac][0]);
        wa_sav_wr32(WA_OFF_BIRTH_DAY, k_zodiac_md[S.zodiac][1]);
    }
    wa_sav_wr32(WA_OFF_BLOOD, S.blood + 1);
    S.have_profile = 0;
}

/* Headless reference dumps (--dump-sysui <screen> <file.bmp>). */
int wa_sysui_dump(const char *what, const char *path) {
    bg_enter();
    profile_defaults();
    scan_slots();
    S.sel = -1;
    S.mode = 0;
    S.slot = 0;
    S.field = 0; S.area = -1; S.cur = 0;
    if (!strcmp(what, "slot_new"))       { S.screen = SCR_SLOT; }
    else if (!strcmp(what, "slot_sel")) { S.screen = SCR_SLOT; S.sel = 1; }
    else if (!strcmp(what, "slot_load")) { S.screen = SCR_SLOT; S.mode = 2; }
    else if (!strcmp(what, "confirm"))   { S.screen = SCR_CONFIRM; }
    else if (!strcmp(what, "confirm_sel")) { S.screen = SCR_CONFIRM; S.sel = 0; }
    else if (!strcmp(what, "init"))      { S.screen = SCR_INIT; }
    else if (!strcmp(what, "name_sur"))  { S.screen = SCR_NAME; }
    else if (!strcmp(what, "name_d1"))   { S.screen = SCR_NAME; S.area = 1; S.row = 0; S.col = 0; }
    else if (!strcmp(what, "name_given")) { S.screen = SCR_NAME; S.field = 1; S.area = 2; S.item = 4; }
    else if (!strcmp(what, "yomi_sur"))  { S.screen = SCR_NAME; S.field = 2; }
    else if (!strcmp(what, "zodiac"))    { S.screen = SCR_ZODIAC; }
    else if (!strcmp(what, "zodiac_std")) { S.screen = SCR_ZODIAC; S.sel = 0; }
    else if (!strcmp(what, "blood"))     { S.screen = SCR_BLOOD; }
    else if (!strcmp(what, "blood_std")) { S.screen = SCR_BLOOD; S.sel = 0; }
    else if (!strcmp(what, "profile"))   { S.screen = SCR_PROFILE; }
    else if (!strcmp(what, "profile_yes")) { S.screen = SCR_PROFILE; S.sel = 6; }
    else { bg_leave(); return -1; }
    int rc = wa_save_screenshot_bmp(path);
    bg_leave();
    return rc;
}
