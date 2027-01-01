/* The port's menus over the game (see overlay.h).
 *
 * Nothing here draws into the game or changes how it runs, except what the
 * menus are for: skipping switches on the game's own skipping of read text,
 * auto-read presses Enter for the player while the game waits in its message
 * loop, and the debug menu (debug.c) writes the game's own
 * variables or calls its own functions at a safe point, the keyboard poll of
 * the game.
 */
#include "overlay.h"
#include "port.h"
#include "audio.h"
#include "font.h"
#include "debug.h"
#include "../../decomp/wa.h"
#include "../../decomp/game.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- the game's own state (decomp/) ---- */
extern int g_talk_wait_at;                  /* not 0 while a message waits for the click */
extern int g_text_seen;                     /* the message on the screen was read before */
extern int g_skip_read;                     /* the game's own skipping of read text, from its right-click menu */
extern int g_no_weather, g_fast_palette, g_fast_back, g_fast_chara, g_fast_message, g_frame_dirty;
extern int g_menu_at, g_order_at, g_album_at, g_ask_at, g_slots_at, g_sure_at, g_yesno_at, g_blood_at, g_sum_at, g_birth_at, g_tunes_at,
           g_more_at, g_kana_at, g_choice_at, g_pick_at, g_sys_at, g_really_at, g_topic_at, g_week_at, g_answer_at, g_title_at;
extern int g_right_button_on;               /* the right-click menu may open */
/* the loops that ask for input; only their addresses count here */
extern void talk_text_log(), talk_item(), end_run(), logo(), cd_vol_fade_out(), volume_fade_out();
extern void menu_wait(), order_wait(), album_wait(), ask_wait(), slots_wait(), more_wait(), sure_wait(), yesno_wait(), blood_wait(), sum_wait(), birth_wait(), tunes_wait(),
           kana_wait(), choice_wait_log(), pick_wait(), sys_wait(), really_wait(), topic_wait(), week_wait(), answer_wait(), title_choose(), wait_bare();

static int running(void *fn) {              /* the function is on the way to here */
    for (int i = rc_depth < RC_DEPTH ? rc_depth : RC_DEPTH; i-- > 0; ) if (rc_stack[i] == fn) return 1;
    return 0;
}

/* ---- actions and their bindings ---- */
enum { ACT_OK, ACT_CANCEL, ACT_RCLICK, ACT_SKIP, ACT_AUTO, ACT_HIDE, ACT_LOG, ACT_SKIPTOG, ACT_COUNT };
static const char *const k_act_names[2][ACT_COUNT] = {   /* by s_lang */
    { "決定", "キャンセル", "ゲームメニュー", "押している間早送り", "自動送り", "キャンセル／文字を消す", "履歴／しおり管理", "スキップ切り替え" },
    { "OK", "CANCEL", "GAME MENU", "HOLD SKIP", "AUTO-READ", "CANCEL / HIDE TEXT", "LOG / SAVE MANAGEMENT", "SKIP MODE" },
};
static const int k_key_default[ACT_COUNT] = { SDL_SCANCODE_RETURN, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_BACKSPACE, SDL_SCANCODE_LCTRL, SDL_SCANCODE_A,
                                              SDL_SCANCODE_H, SDL_SCANCODE_B, SDL_SCANCODE_TAB };
#define PAD_ZR 64   /* the triggers, as button codes of their own */
#define PAD_ZL 65
static const int k_pad_default[ACT_COUNT] = { SDL_CONTROLLER_BUTTON_A, -1, SDL_CONTROLLER_BUTTON_Y,
                                              PAD_ZR, SDL_CONTROLLER_BUTTON_LEFTSHOULDER,
                                              SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER };
#define CFG_VER 5   /* bindings saved before 3 are dropped; 3 had another action in the message log's place, 4 had the log as number 8 */

/* ---- settings (saved in <save>/port.cfg) ---- */
static int s_bgm, s_se;                  /* percent */
#define AUTO_MS_MAX 5000                   /* the wait of auto-read: half a second to five (as lvns3) */
static int s_auto, s_auto_ms;            /* s_auto is not saved: each start is by hand */
static int s_scale, s_full;
static int s_key[ACT_COUNT], s_pad[ACT_COUNT];
static char s_cfg[1100];
static int s_lang;                       /* of the settings: 0 Japanese, 1 English */
#define T(en, jp) (s_lang ? (en) : (jp))

/* The game's own five options (its menu bar, which the port does not show). They are kept as the
 * game keeps them: its menu commands write each to the registry (window_command in decomp/win.c),
 * and settings_load reads them at the start. The port's registry is a file among the saves. */
#define N_ORIG 5
#define ORIG_KEY "SoftWare\\Leaf\\WhiteAlbum"   /* REG_KEY of decomp/win.c */
extern int reg_set_int(char *key, char *name, DWORD value);
static const struct { const char *reg, *label, *jp; int *on, *dirty; } k_orig[N_ORIG] = {   /* jp: as the game's menu bar has them */
    { "weather", "NO RAIN OR SNOW", "雨と雪の効果なし", &g_no_weather, &g_frame_dirty },
    { "palette", "FAST PALETTE", "パレットの変更を速く", &g_fast_palette, 0 },
    { "bg",      "FAST BACKGROUND", "背景の表示を速く", &g_fast_back, 0 },
    { "chara",   "FAST CHARACTER", "キャラクタの表示を速く", &g_fast_chara, 0 },
    { "message", "FAST MESSAGE", "メッセージの表示を速く", &g_fast_message, 0 },
};
static int s_skip_all, s_seen_fast;

/* The values of the first page as they are with no file, and after its line that puts them back.
 * Not the language, the bindings or the game's own options. */
static void set_defaults(void) {
    s_bgm = s_se = 100;
    s_auto_ms = 2000;
    s_skip_all = s_seen_fast = 0;
    s_scale = 0;
#ifdef __SWITCH__
    s_full = 1;
#else
    s_full = 0;
#endif
}

static void orig_set(int i, int v) {         /* what the game's menu command does, less the tick in the menu */
    reg_set_int((char *)ORIG_KEY, (char *)k_orig[i].reg, (DWORD)v);
    *k_orig[i].on = v;
    if (v && k_orig[i].dirty) *k_orig[i].dirty = 1;
}

/* ---- menu state ---- */
enum { V_CLOSED, V_SETTINGS, V_CONTROLS, V_ORIG, V_DEBUG };
static int s_view = V_CLOSED, s_cur, s_capture;
static char s_status[64];
static int s_skip_held, s_skip_mode;   /* s_skip_mode: R toggles it, skipping on its own */
static SDL_GameController *s_ctl;

int ov_is_open(void) { return s_view != V_CLOSED; }
int ov_scale_mode(void) { return s_scale; }
int ov_fullscreen(void) { return s_full; }
int ov_bgm_pct(void) { return s_bgm; }
int ov_se_pct(void) { return s_se; }

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static void cfg_save(void) {
    FILE *f = rc_save_open(s_cfg, "w");
    if (!f) return;
    fprintf(f, "bgm=%d\nse=%d\nauto_ms=%d\nscale=%d\nfullscreen=%d\n", s_bgm, s_se, s_auto_ms, s_scale, s_full);
    fprintf(f, "skip_all=%d\nseen_fast=%d\nlang=%d\nver=%d\n", s_skip_all, s_seen_fast, s_lang, CFG_VER);
    for (int i = 0; i < ACT_COUNT; i++) fprintf(f, "key%d=%d\npad%d=%d\n", i, s_key[i], i, s_pad[i]);
    rc_save_close(f, s_cfg);
}

static void binds_reset(void) {
    memcpy(s_key, k_key_default, sizeof s_key);
    memcpy(s_pad, k_pad_default, sizeof s_pad);
}

void ov_init(const char *save_dir) {
    set_defaults();
    binds_reset();
    for (int i = 0; i < SDL_NumJoysticks() && !s_ctl; i++)   /* a pad already plugged in (the Switch's) */
        if (SDL_IsGameController(i)) s_ctl = SDL_GameControllerOpen(i);
    snprintf(s_cfg, sizeof s_cfg, "%s/port.cfg", save_dir);
    FILE *f = fopen(s_cfg, "r");
    if (!f) {                               /* the name it had before: read once, and left where it is */
        char old[1100];
        snprintf(old, sizeof old, "%s/recomp.cfg", save_dir);
        f = fopen(old, "r");
    }
    if (f) {
        char line[128];
        int ver = 0, kk[ACT_COUNT], pp[ACT_COUNT];
        memcpy(kk, s_key, sizeof kk); memcpy(pp, s_pad, sizeof pp);
        while (fgets(line, sizeof line, f)) {
            char k[32]; int v, i;
            if (sscanf(line, "%3[a-z]8=%d", k, &v) == 2) {   /* version 4: after number 6, so it stays */
                if (!strcmp(k, "key")) s_key[ACT_LOG] = v; else if (!strcmp(k, "pad")) s_pad[ACT_LOG] = v;
                continue;
            }
            if (sscanf(line, "%31[^=]=%d", k, &v) != 2) continue;
            if (!strcmp(k, "ver")) { ver = v; continue; }
            if (!strcmp(k, "bgm")) s_bgm = clampi(v, 0, 100);
            else if (!strcmp(k, "se")) s_se = clampi(v, 0, 100);
            else if (!strcmp(k, "auto_ms")) s_auto_ms = clampi(v, 500, AUTO_MS_MAX);
            else if (!strcmp(k, "scale")) s_scale = clampi(v, 0, 2);
            else if (!strcmp(k, "fullscreen")) s_full = v != 0;
            else if (!strcmp(k, "skip_all")) s_skip_all = v != 0;
            else if (!strcmp(k, "seen_fast")) s_seen_fast = v != 0;
            else if (!strcmp(k, "lang")) s_lang = v != 0;
            else if (sscanf(k, "key%d", &i) == 1 && i >= 0 && i < ACT_COUNT) s_key[i] = v;
            else if (sscanf(k, "pad%d", &i) == 1 && i >= 0 && i < ACT_COUNT) s_pad[i] = v;
        }
        fclose(f);
        s_key[ACT_CANCEL] = k_key_default[ACT_CANCEL]; s_pad[ACT_CANCEL] = k_pad_default[ACT_CANCEL];   /* has no line to change it */
        if (ver < 3) { memcpy(s_key, kk, sizeof kk); memcpy(s_pad, pp, sizeof pp); }   /* the old layout: defaults again */
        else if (ver == 3 && s_key[ACT_LOG] < 0) {   /* had no key; what the player put on this one stays there */
            s_key[ACT_LOG] = kk[ACT_LOG];
            for (int i = 0; i < ACT_COUNT; i++) if (i != ACT_LOG && s_key[i] == kk[ACT_LOG]) s_key[ACT_LOG] = -1;
        }
    }
    rc_apply_video();
    rc_apply_volume();
}

/* ---- names ---- */
static const char *pad_name(int b) {
    switch (b) {
    case SDL_CONTROLLER_BUTTON_A: return "A";       case SDL_CONTROLLER_BUTTON_B: return "B";
    case SDL_CONTROLLER_BUTTON_X: return "X";       case SDL_CONTROLLER_BUTTON_Y: return "Y";
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return "L";   case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return "R";
    case SDL_CONTROLLER_BUTTON_LEFTSTICK: return "LS";     case SDL_CONTROLLER_BUTTON_RIGHTSTICK: return "RS";
    case SDL_CONTROLLER_BUTTON_BACK: return "MINUS";
    case PAD_ZR: return "ZR"; case PAD_ZL: return "ZL";
    case -1: return "-";
    default: return "?";
    }
}
static const char *key_name(int sc) {
    static char buf[16];
    if (sc < 0) return "-";
    const char *n = SDL_GetScancodeName((SDL_Scancode)sc);
    if (!n || !*n) return "?";
    snprintf(buf, sizeof buf, "%.10s", n);
    return buf;
}

/* ---- opening and closing ---- */
static uint8_t s_eaten[ACT_COUNT + 1];   /* a press that only stopped the skip mode, until its release; the last: the left button */
enum {                                   /* the lines of the settings; the Switch has no window to choose */
    SET_BGM, SET_SE, SET_AUTO, SET_AUTO_MS, SET_SKIP, SET_SEEN, SET_SCALE,
#ifndef __SWITCH__
    SET_FULL,
#endif
    SET_LANG,                            /* so far the lines that left and right change */
    SET_ORIG, SET_CTL,                   /* pages of their own */
    SET_RESET, SET_BACK, N_SET
};
static int s_set_cur;                    /* where the settings were left, for the next time (until the program ends) */
static void leave_view(void) {
    if (s_view == V_SETTINGS) s_set_cur = s_cur == SET_BACK ? 0 : s_cur;
    else if (s_view == V_CONTROLS) s_set_cur = SET_CTL;
    else if (s_view == V_ORIG) s_set_cur = SET_ORIG;
}
static void open_view(int v) {
    leave_view();
    if (s_view == v || (v == V_SETTINGS && (s_view == V_CONTROLS || s_view == V_ORIG))) { s_view = V_CLOSED; s_capture = 0; return; }
    s_view = v; s_cur = v == V_SETTINGS ? s_set_cur : 0; s_capture = 0; s_status[0] = 0;
    if (v == V_DEBUG) dbg_open();
    s_skip_held = 0;
    memset(s_eaten, 0, sizeof s_eaten);
    rc_release_keys();
}

/* ---- menu input: 0 up 1 down 2 left 3 right 4 ok 5 cancel 6 page- 7 page+ ---- */
/* The lines of the controls. Cancel has none: it is Escape, as in the game, and on the pad the
 * button that hides the text is the cancel of every menu (as lvns3). */
static const int k_ctl[] = { ACT_OK, ACT_HIDE, ACT_RCLICK, ACT_LOG, ACT_AUTO, ACT_SKIP, ACT_SKIPTOG };
#define N_ROW ((int)(sizeof k_ctl / sizeof k_ctl[0]))
#define N_CTL (N_ROW + 2)
static int item_count(void) { return s_view == V_SETTINGS ? N_SET : s_view == V_CONTROLS ? N_CTL : N_ORIG + 2; }
static const char *const k_scale_names[2][3] = { { "なめらか", "くっきり", "整数倍" }, { "SMOOTH", "SHARP", "INTEGER" } };

static void adjust(int step) {   /* left/right on the current item */
    if (s_view == V_SETTINGS) {
        switch (s_cur) {
        case SET_BGM: s_bgm = clampi(s_bgm + step * 5, 0, 100); rc_apply_volume(); break;
        case SET_SE: s_se = clampi(s_se + step * 5, 0, 100); rc_apply_volume(); break;
        case SET_AUTO: s_auto = !s_auto; break;
        case SET_AUTO_MS: s_auto_ms = clampi(s_auto_ms + (step > 0 ? 500 : -500), 500, AUTO_MS_MAX); break;
        case SET_SKIP: s_skip_all = !s_skip_all; break;
        case SET_SEEN: s_seen_fast = !s_seen_fast; break;
        case SET_SCALE: s_scale = (s_scale + (step > 0 ? 1 : 2)) % 3; rc_apply_video(); break;
        case SET_LANG: s_lang = !s_lang; break;
#ifndef __SWITCH__
        case SET_FULL: s_full = !s_full; rc_apply_video(); break;
#endif
        default: return;
        }
        cfg_save();
    } else if (s_view == V_ORIG) {
        if (s_cur >= N_ORIG) return;
        orig_set(s_cur, !*k_orig[s_cur].on);
    }
}

static void activate(void) {
    if (s_view == V_SETTINGS) {
        if (s_cur == SET_CTL) { s_view = V_CONTROLS; s_cur = 0; s_status[0] = 0; }
        else if (s_cur == SET_ORIG) { s_view = V_ORIG; s_cur = 0; s_status[0] = 0; }
        else if (s_cur == SET_RESET) {
            set_defaults(); rc_apply_volume(); rc_apply_video(); cfg_save();
            snprintf(s_status, sizeof s_status, "%s", T("SETTINGS RESET", "初期設定に戻しました"));
        }
        else if (s_cur == SET_BACK) { leave_view(); s_view = V_CLOSED; }
        /* the game's menus know only OK: it steps up, and from the top comes round to the bottom */
        else if (s_cur == SET_BGM && s_bgm >= 100) adjust(-20);
        else if (s_cur == SET_SE && s_se >= 100) adjust(-20);
        else if (s_cur == SET_AUTO_MS && s_auto_ms >= AUTO_MS_MAX) { s_auto_ms = 500; cfg_save(); }
        else adjust(1);
    } else if (s_view == V_ORIG) {
        if (s_cur == N_ORIG) {              /* all off, as the game starts with nothing in the registry */
            for (int i = 0; i < N_ORIG; i++) orig_set(i, 0);
            snprintf(s_status, sizeof s_status, "%s", T("OPTIONS RESET", "初期設定に戻しました"));
        }
        else if (s_cur == N_ORIG + 1) { s_view = V_SETTINGS; s_cur = SET_ORIG; s_status[0] = 0; }
        else adjust(1);
    } else if (s_view == V_CONTROLS) {
        if (s_cur < N_ROW) { s_capture = 1; s_status[0] = 0; }
        else if (s_cur == N_ROW) { binds_reset(); cfg_save(); snprintf(s_status, sizeof s_status, "%s", T("CONTROLS RESET", "初期設定に戻しました")); }
        else { s_view = V_SETTINGS; s_cur = SET_CTL; s_status[0] = 0; }
    }
}

static void debug_input(int a) { if (!dbg_input(a)) s_view = V_CLOSED; }

static void menu_input(int a) {
    if (s_view == V_DEBUG) {
        static const int as[8] = { DBG_UP, DBG_DOWN, DBG_LEFT, DBG_RIGHT, DBG_OK, DBG_BACK, DBG_PREV, DBG_NEXT };
        debug_input(as[a]);
        return;
    }
    int n = item_count();
    switch (a) {
    case 0: s_cur = (s_cur + n - 1) % n; break;
    case 1: s_cur = (s_cur + 1) % n; break;
    case 2: adjust(-1); break;
    case 3: adjust(1); break;
    case 6: adjust(-10); break;
    case 7: adjust(10); break;
    case 4: activate(); break;
    case 5:
        if (s_view == V_CONTROLS) { s_view = V_SETTINGS; s_cur = SET_CTL; s_status[0] = 0; }
        else if (s_view == V_ORIG) { s_view = V_SETTINGS; s_cur = SET_ORIG; s_status[0] = 0; }
        else { leave_view(); s_view = V_CLOSED; }
        break;
    }
}

static int capture(int is_pad, int code) {   /* a new binding for the action under the cursor */
    s_capture = 0;
    if ((!is_pad && (code == SDL_SCANCODE_ESCAPE || code == SDL_SCANCODE_F1 || code == SDL_SCANCODE_F9 ||
                     (code >= SDL_SCANCODE_RIGHT && code <= SDL_SCANCODE_UP))) ||
        (is_pad && (code == SDL_CONTROLLER_BUTTON_START ||
                    (code >= SDL_CONTROLLER_BUTTON_DPAD_UP && code <= SDL_CONTROLLER_BUTTON_DPAD_RIGHT)))) {
        snprintf(s_status, sizeof s_status, "%s", T("NOT CHANGED", "変更できません"));
        return 1;
    }
    int *b = is_pad ? s_pad : s_key;        /* what another action had goes to that one in exchange (as lvns3) */
    int act = k_ctl[s_cur];
    for (int i = 0; i < ACT_COUNT; i++) if (i != act && i != ACT_CANCEL && b[i] == code) b[i] = b[act];
    b[act] = code;
    cfg_save();
    snprintf(s_status, sizeof s_status, "%s: %s", k_act_names[s_lang][act], is_pad ? pad_name(code) : key_name(code));
    return 1;
}

/* ---- the game's side of the bindings ---- */
static int s_stick[2][2];                /* the left and the right stick: x, y */
static int s_stick_dir[2] = { -1, -1 };  /* the arrow each one gives: 0 up, 1 down, 2 left, 3 right, -1 none */
static int s_zr, s_zl;                   /* the triggers, held past half-way */
static int s_mouse_used;                 /* the mouse came last, not a key or button */

/* ---- which of the game's loops is asking for input ----
 * Every menu has a loop of its own, so the innermost of them that is running names the menu.  sel is
 * its lit item, -1 for none: the game opens them with nothing lit, waiting for the mouse or a first
 * arrow key.  exe: where the loop lies in WhiteAlb.exe, for the traces. */
enum { M_LIST, M_YESNO, M_NONE };   /* M_NONE: left as the game opens it */
static const struct { void *loop; uint32_t exe; int *sel; int kind, hides; } k_menus[] = {
    { menu_wait, 0x402b60, &g_menu_at, M_LIST, 0 },   /* the album's lists */
    { order_wait, 0x4036d0, &g_order_at, M_LIST, 0 },
    { album_wait, 0x4045e0, &g_album_at, M_LIST, 0 },
    { ask_wait, 0x4031c0, &g_ask_at, M_YESNO, 0 },
    { slots_wait, 0x4122f0, &g_slots_at, M_LIST, 0 },   /* save and load */
    { more_wait, 2, &g_more_at, M_LIST, 0 },   /* its copy and delete, not in the exe */
    { sure_wait, 0x412dd0, &g_sure_at, M_YESNO, 0 },
    { yesno_wait, 0x413590, &g_yesno_at, M_YESNO, 0 },
    { blood_wait, 0x414240, &g_blood_at, M_LIST, 0 },   /* adding to the album */
    { sum_wait, 0x414b20, &g_sum_at, M_LIST, 0 },
    { birth_wait, 0x415570, &g_birth_at, M_LIST, 0 },
    { tunes_wait, 0x41b150, &g_tunes_at, M_LIST, 0 },
    { kana_wait, 0x41ceb0, &g_kana_at, M_LIST, 0 },
    { choice_wait_log, 0x418b40, &g_choice_at, M_NONE, 1 },   /* the story's choices: never lit, so that an OK meant for the text picks nothing */
    { pick_wait, 0x419750, &g_pick_at, M_NONE, 1 },
    { sys_wait, 0x419bd0, &g_sys_at, M_LIST, 0 },   /* the right-click menu */
    { really_wait, 0x41a550, &g_really_at, M_YESNO, 0 },
    { hist_run, 1, &g_hist_at, M_NONE, 0 },   /* history.c, not in the exe */
    { topic_wait, 0x41fa00, &g_topic_at, M_LIST, 1 },   /* the conversation panel */
    { week_wait, 0x4212b0, &g_week_at, M_LIST, 1 },   /* the week's plan and its sub-menu */
    { answer_wait, 0x422c20, &g_answer_at, M_NONE, 1 },   /* a choice asked over the plan (break a promise?): never lit, as above */
    { title_choose, 0x428a00, &g_title_at, M_LIST, 0 },   /* the title */
    { wait_bare, 0x424fa0, 0, M_NONE, 1 },   /* the text box hidden (Space) */
};
static int s_menu = -1;                  /* the k_menus index of the loop that polled last, -1: none */

static int s_fading;                     /* music or a sound is fading out, and the game waits for it: no menu, and no text to click on */

static void find_menu(void) {
    s_menu = -1; s_fading = 0;
    for (int k = rc_depth < RC_DEPTH ? rc_depth : RC_DEPTH; k-- > 0; ) {
        if (rc_stack[k] == (void *)cd_vol_fade_out || rc_stack[k] == (void *)volume_fade_out) { s_fading = 1; return; }
        if (rc_stack[k] == (void *)talk_text_log) return;
        for (int i = 0; i < (int)(sizeof k_menus / sizeof k_menus[0]); i++)
            if (rc_stack[k] == k_menus[i].loop) { s_menu = i; return; }
    }
}

/* Auto-read and the skip mode end when the player takes over in the story (as lvns3); menus and
 * choices leave auto-read on. */
static int s_story;                      /* the story's text has come up since the title */
static void auto_off(void) { if (s_story && s_menu < 0) s_auto = 0; }
static int skip_stop(void) {             /* 1: text was running by in the skip mode, and the press does nothing but stop it */
    if (!s_story || s_menu >= 0 || !s_skip_mode || !(s_skip_all || g_text_seen)) return 0;
    s_skip_mode = s_auto = 0;
    return 1;
}

/* The button for the message log: a right click that opens it in place of the game's menu
 * (sys_menu), where that menu darkens the picture, so not over the week's plan.  Set at the button's
 * release, which is what the game acts on, and taken back by the next press of anything, should no
 * menu have come. */
int g_sys_log;
int g_slots_more;                        /* the same button in the lists of saves: copy or delete (slots_wait in save.c) */
static int log_ok(void) {
    if (!g_right_button_on || s_fading || !hist_any()) return 0;
    if (s_menu < 0) return running(talk_text_log);
    void *l = k_menus[s_menu].loop;
    return l == (void *)choice_wait_log || l == (void *)pick_wait || l == (void *)topic_wait;
}

static void action(int act, int down) {
    if (act == ACT_OK || act == ACT_CANCEL || act == ACT_HIDE) {
        if (s_eaten[act]) { s_eaten[act] = (uint8_t)down; return; }
        if (down && skip_stop()) { s_eaten[act] = 1; return; }
    }
    if (down && act != ACT_SKIP && act != ACT_AUTO) auto_off();   /* the skip mode's button too */
    switch (act) {
    case ACT_OK: rc_vk(0x0d, down); break;
    case ACT_CANCEL: rc_vk(0x1b, down); break;
    case ACT_RCLICK: rc_rclick(down); break;
    case ACT_LOG: {
        static int on;                   /* 1 opens it, 2 closes it, 3: in the list of saves */
        void *l = s_menu >= 0 ? k_menus[s_menu].loop : 0;
        if (down) on = l == (void *)hist_run ? 2 : l == (void *)slots_wait ? 3 : log_ok();
        if (on == 2) rc_vk(0x1b, down);
        else if (on == 3) g_slots_more = !down;
        else if (on) { rc_rclick(down); g_sys_log = !down; }
        break;
    }
    case ACT_HIDE: {   /* Space is the game's own key for it; where there is no text to uncover, back out */
        static int vk;
        if (down) vk = (s_menu >= 0 && !k_menus[s_menu].hides) ? 0x1b : 0x20;
        if (vk) rc_vk(vk, down);
        break;
    }
    case ACT_SKIP: s_skip_held = down; break;
    case ACT_SKIPTOG: if (down) { s_skip_mode = !s_skip_mode; snprintf(s_status, sizeof s_status, "SKIP MODE %s", s_skip_mode ? "ON" : "OFF"); } break;
    case ACT_AUTO: if (down) { s_auto = !s_auto; snprintf(s_status, sizeof s_status, "AUTO-READ %s", s_auto ? "ON" : "OFF"); } break;
    }
}

/* Both sticks are the d-pad: one arrow at a time, from half-way out until it comes back to a third,
 * or until the stick lies clearly more in another direction. */
static void stick(int which, int axis, int value) {
    s_stick[which][axis] = value;
    int x = s_stick[which][0], y = s_stick[which][1], ax = abs(x), ay = abs(y), was = s_stick_dir[which], dir = was;
    int along = was < 0 ? 0 : was < 2 ? (was == 0 ? -y : y) : (was == 2 ? -x : x), across = was < 2 ? ax : ay;
    if (was < 0 || along < 11000 || (across > 16000 && across > along + along / 2))
        dir = (ax > ay ? ax : ay) <= 16000 ? -1 : ax > ay ? (x < 0 ? 2 : 3) : (y < 0 ? 0 : 1);
    if (dir == was) return;
    s_stick_dir[which] = dir;
    if (s_capture) return;               /* a button is being chosen, and the arrows cannot be */
    for (int down = 0; down < 2; down++) {
        int d = down ? dir : was;
        if (d < 0) continue;
        SDL_Event be; memset(&be, 0, sizeof be);
        be.type = down ? SDL_CONTROLLERBUTTONDOWN : SDL_CONTROLLERBUTTONUP;
        be.cbutton.button = (Uint8)(SDL_CONTROLLER_BUTTON_DPAD_UP + d);
        ov_event(&be);
    }
}

int ov_event(const SDL_Event *e) {
    if (e->type == SDL_KEYDOWN || e->type == SDL_CONTROLLERBUTTONDOWN || e->type == SDL_MOUSEBUTTONDOWN) g_sys_log = g_slots_more = 0;
    switch (e->type) {
    case SDL_CONTROLLERDEVICEADDED:
        if (!s_ctl) s_ctl = SDL_GameControllerOpen(e->cdevice.which);
        return 1;
    case SDL_CONTROLLERDEVICEREMOVED:
        if (s_ctl && SDL_GameControllerFromInstanceID(e->cdevice.which) == s_ctl) { SDL_GameControllerClose(s_ctl); s_ctl = NULL; }
        return 1;
    case SDL_KEYDOWN: case SDL_KEYUP: {
        int down = e->type == SDL_KEYDOWN, sc = e->key.keysym.scancode;
        if (down) s_mouse_used = 0;
        if (down && !e->key.repeat && sc == SDL_SCANCODE_F1) { open_view(V_SETTINGS); return 1; }
        if (down && !e->key.repeat && sc == SDL_SCANCODE_F9) { open_view(V_DEBUG); return 1; }
        if (ov_is_open()) {
            if (!down) return 1;
            if (s_capture) return e->key.repeat ? 1 : capture(0, sc);
            switch (sc) {
            case SDL_SCANCODE_UP: menu_input(0); break;      case SDL_SCANCODE_DOWN: menu_input(1); break;
            case SDL_SCANCODE_LEFT: menu_input(2); break;    case SDL_SCANCODE_RIGHT: menu_input(3); break;
            case SDL_SCANCODE_PAGEUP: menu_input(6); break;  case SDL_SCANCODE_PAGEDOWN: menu_input(7); break;
            case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: case SDL_SCANCODE_SPACE: case SDL_SCANCODE_Z:
                if (!e->key.repeat) menu_input(4);
                break;
            case SDL_SCANCODE_ESCAPE: case SDL_SCANCODE_X: if (!e->key.repeat) menu_input(5); break;
            case SDL_SCANCODE_MINUS: if (s_view == V_DEBUG) debug_input(DBG_LESS); break;
            case SDL_SCANCODE_EQUALS: if (s_view == V_DEBUG) debug_input(DBG_MORE); break;
            default: break;
            }
            return 1;
        }
        for (int a = 0; a < ACT_COUNT; a++)
            if (s_key[a] == sc) { if (!e->key.repeat || a <= ACT_CANCEL) action(a, down); return 1; }
        if (down && sc == SDL_SCANCODE_LEFT) auto_off();
        return 0;
    }
    case SDL_CONTROLLERBUTTONDOWN: case SDL_CONTROLLERBUTTONUP: {
        int down = e->type == SDL_CONTROLLERBUTTONDOWN, b = e->cbutton.button;
        if (down) s_mouse_used = 0;
#ifdef __SWITCH__
        /* SDL names buttons by Xbox position; the Switch's labels are the other way round (as in lvns3):
           swap them so the physical A / B / X / Y act as A / B / X / Y everywhere (menus, bindings, names) */
        if (b == SDL_CONTROLLER_BUTTON_A) b = SDL_CONTROLLER_BUTTON_B;
        else if (b == SDL_CONTROLLER_BUTTON_B) b = SDL_CONTROLLER_BUTTON_A;
        else if (b == SDL_CONTROLLER_BUTTON_X) b = SDL_CONTROLLER_BUTTON_Y;
        else if (b == SDL_CONTROLLER_BUTTON_Y) b = SDL_CONTROLLER_BUTTON_X;
#endif
        if (down && b == SDL_CONTROLLER_BUTTON_START) { open_view(s_zl && s_zr ? V_DEBUG : V_SETTINGS); return 1; }
        if (ov_is_open()) {
            if (!down) return 1;
            if (s_capture) return capture(1, b);
            switch (b) {
            case SDL_CONTROLLER_BUTTON_DPAD_UP: menu_input(0); break;     case SDL_CONTROLLER_BUTTON_DPAD_DOWN: menu_input(1); break;
            case SDL_CONTROLLER_BUTTON_DPAD_LEFT: menu_input(2); break;   case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: menu_input(3); break;
            case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: menu_input(6); break; case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: menu_input(7); break;
            case SDL_CONTROLLER_BUTTON_A: menu_input(4); break;           case SDL_CONTROLLER_BUTTON_B: menu_input(5); break;
            case SDL_CONTROLLER_BUTTON_X: if (s_view == V_DEBUG) debug_input(DBG_LESS); break;
            case SDL_CONTROLLER_BUTTON_Y: if (s_view == V_DEBUG) debug_input(DBG_MORE); break;
            default: break;
            }
            return 1;
        }
        switch (b) {
        case SDL_CONTROLLER_BUTTON_DPAD_UP: rc_vk(0x26, down); return 1;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN: rc_vk(0x28, down); return 1;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT: if (down) auto_off(); rc_vk(0x25, down); return 1;   /* the previous text */
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: rc_vk(0x27, down); return 1;
        default: break;
        }
        for (int a = 0; a < ACT_COUNT; a++)
            if (s_pad[a] == b) { action(a, down); return 1; }
        return 1;
    }
    case SDL_CONTROLLERAXISMOTION: {
        if (e->caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT || e->caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT) {
            /* a trigger past half-way is a button */
            int *st = e->caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT ? &s_zr : &s_zl;
            int on = *st ? e->caxis.value > 8000 : e->caxis.value > 16000;
            if (on != *st) {
                *st = on;
                if (s_zl && s_zr && !ov_is_open()) { s_skip_held = 0; return 1; }   /* on the way to the debug menu: no skipping */
                SDL_Event be; memset(&be, 0, sizeof be);
                be.type = on ? SDL_CONTROLLERBUTTONDOWN : SDL_CONTROLLERBUTTONUP;
                be.cbutton.button = (Uint8)(st == &s_zr ? PAD_ZR : PAD_ZL);
                ov_event(&be);
            }
            return 1;
        }
        switch (e->caxis.axis) {
        case SDL_CONTROLLER_AXIS_LEFTX: stick(0, 0, e->caxis.value); break;
        case SDL_CONTROLLER_AXIS_LEFTY: stick(0, 1, e->caxis.value); break;
        case SDL_CONTROLLER_AXIS_RIGHTX: stick(1, 0, e->caxis.value); break;
        case SDL_CONTROLLER_AXIS_RIGHTY: stick(1, 1, e->caxis.value); break;
        }
        return 1;
    }
    case SDL_MOUSEMOTION: case SDL_MOUSEBUTTONDOWN: case SDL_MOUSEBUTTONUP: case SDL_MOUSEWHEEL:
        s_mouse_used = 1;
        if (!ov_is_open() && (e->type == SDL_MOUSEBUTTONDOWN || e->type == SDL_MOUSEBUTTONUP)) {
            int left = e->button.button == SDL_BUTTON_LEFT, down = e->type == SDL_MOUSEBUTTONDOWN;
            if (left && s_eaten[ACT_COUNT] && !down) { s_eaten[ACT_COUNT] = 0; return 1; }
            if (left && down && skip_stop()) { s_eaten[ACT_COUNT] = 1; return 1; }
            if (down) auto_off();
        }
        return ov_is_open();
    default:
        return 0;
    }
}

/* ---- a menu opens with an item lit ----
 * At each look of the game at its keys (input_take). In a menu that has nothing lit, unless
 * something is pointing (as lvns3), the game is told of a Down: its own code then lights the first
 * item that can be chosen, before the menu is drawn for the first time, and sound_play leaves out
 * the sound. In yes / no it is the No, so that OK twice confirms nothing, but the Yes for loading. */
int g_menu_quiet, g_sure_loads, g_skip_unread;
void menu_light_first(uint8_t *up) {
    static int menu = -1, tried;
    static uint32_t t;
    g_menu_quiet = 0;
    find_menu();
    if (s_menu != menu) { menu = s_menu; tried = 0; }
    if (s_menu < 0 || k_menus[s_menu].kind == M_NONE || s_mouse_used || *k_menus[s_menu].sel != -1 || *up) return;
    if (k_menus[s_menu].kind == M_YESNO) {
        *k_menus[s_menu].sel = !(k_menus[s_menu].loop == (void *)sure_wait && g_sure_loads);
        return;
    }
    uint32_t now = SDL_GetTicks();
    if (tried && now - t < 250) return;     /* nothing there to light: not at every look */
    t = now; tried = 1;
    *up = 4; g_menu_quiet = 1;
}

/* ---- at the game's keyboard poll ---- */
/* The debug menu has long lists: a direction held on the pad goes on by itself, as a key does. */
static void pad_repeat(void) {
    static const int b[4] = { SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT };
    static int held = -1;
    static uint32_t next;
    uint32_t now = SDL_GetTicks();
    int h = -1;
    for (int i = 0; i < 4 && s_ctl; i++) if (SDL_GameControllerGetButton(s_ctl, b[i]) || s_stick_dir[0] == i || s_stick_dir[1] == i) h = i;
    if (h != held) { held = h; next = now + 400; }
    else if (h >= 0 && (int32_t)(now - next) >= 0) { next = now + 60; debug_input(h); }
}

/* The Leaf logo has no way out in the original. In the port, OK, cancel, a mouse button or
 * hold-to-skip going down while it runs ends it at once: logo() and its fades look here. That
 * press does no more than this: it is kept from the game until its release, as the opening
 * that follows ends on a release. */
static int s_logo_cut, s_logo_eat;
int  logo_skipped(void) { return s_logo_cut; }
void logo_skip_over(void) { s_logo_cut = 0; }
static void logo_poll(uint8_t keys[256]) {
    static const uint8_t k[] = { 0x0d, 0x1b, 0x08, 'Z', 'X', 1, 2 };
    static int up;                          /* nothing was held since the logo began */
    int down = s_skip_held;
    for (int i = 0; i < (int)sizeof k; i++) down |= keys[k[i]] & 0x80;
    if (!running(logo)) up = 0;
    else if (!down) up = 1;
    else if (up) { s_logo_cut = s_logo_eat = 1; up = 0; }
    if (!down) s_logo_eat = 0;
    if (s_logo_eat) for (int i = 0; i < (int)sizeof k; i++) keys[k[i]] = 0;
}

void ov_poll(uint8_t keys[256]) {
    static int busy, s_skipping;
    static uint32_t wait_t0;
    static int auto_press;
    if (busy) return;
    busy = 1;
    static int trace = -1;
    if (trace < 0) trace = getenv("RC_STATE") != NULL;
    if (trace) {   /* one line per change of where the game is: tests read this, not pictures */
        static int last[7];
        int now[7] = { g_game.date.today, g_game.script_slot, g_game.scene, g_game.mes_id, g_game.step,
                       s_menu < 0 ? 0 : (int)k_menus[s_menu].exe, s_menu < 0 || !k_menus[s_menu].sel ? 0 : *k_menus[s_menu].sel };
        if (memcmp(now, last, sizeof now)) {
            memcpy(last, now, sizeof now);
            fprintf(stderr, "[state] %u s day %d eve %d blk %d mes %d st %d menu %x item %d\n", SDL_GetTicks() / 1000, now[0], now[1], now[2], now[3], now[4], now[5], now[6]);
        }
    }
    if (s_view == V_DEBUG) pad_repeat();
    busy = 0;
    dbg_poll();                             /* may not come back: the game starts over */
    if (ov_is_open()) { memset(keys, 0, 256); return; }
    logo_poll(keys);
    busy = 1;

    find_menu();
    int in_msg = s_menu < 0 && !s_fading && running(talk_text_log);   /* not in a menu opened over the text */
    if (in_msg) s_story = 1;
    else if (s_menu >= 0 && k_menus[s_menu].loop == (void *)title_choose && s_story) s_story = s_auto = 0;
    int seen = g_text_seen != 0;
    /* The skip mode ends at unread text, a choice or any other menu (as lvns3), and does not start again by itself */
    if (s_menu >= 0 || (in_msg && g_talk_wait_at && !seen && !s_skip_all)) s_skip_mode = 0;
    /* The game skips a message with all that happens in it: text, changes of the picture, waits.
       The staff roll has its own way out */
    int skip = s_story && s_menu < 0 && !running(end_run) && (dbg_force_skip || s_skip_held || s_skip_mode || s_seen_fast);
    g_skip_unread = skip && running(talk_item) && (dbg_force_skip || (s_skip_all && (s_skip_held || s_skip_mode)));
    if (skip) g_skip_read = s_skipping = 1;
    else if (s_skipping) g_skip_read = s_skipping = 0;     /* not when the player chose it in the game's menu */
    if (skip && (seen || g_skip_unread)) wait_t0 = 0;
    else if (in_msg && s_auto && g_talk_wait_at) {
        uint32_t now = SDL_GetTicks();
        if (auto_press) { auto_press = 0; wait_t0 = now; }
        else if (!wait_t0) wait_t0 = now;
        else if (now - wait_t0 >= (uint32_t)s_auto_ms) { keys[0x0d] = (uint8_t)(0x80 | (keys[0x0d] & 1)); auto_press = 1; }
    } else {
        wait_t0 = 0; auto_press = 0;
    }
    busy = 0;
}

/* ---- drawing ---- */
static const uint8_t s_font5x7[64][7] = {
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00}, /* ' ' */
    {0x04,0x04,0x04,0x04,0x04,0x00,0x04}, /* '!' */
    {0x0A,0x0A,0x00,0x00,0x00,0x00,0x00}, /* '"' */
    {0x0A,0x1F,0x0A,0x0A,0x1F,0x0A,0x00}, /* '#' */
    {0x04,0x0F,0x14,0x0E,0x05,0x1E,0x04}, /* '$' */
    {0x18,0x19,0x02,0x04,0x08,0x13,0x03}, /* '%' */
    {0x08,0x14,0x14,0x08,0x15,0x12,0x0D}, /* '&' */
    {0x04,0x04,0x00,0x00,0x00,0x00,0x00}, /* ''' */
    {0x02,0x04,0x08,0x08,0x08,0x04,0x02}, /* '(' */
    {0x08,0x04,0x02,0x02,0x02,0x04,0x08}, /* ')' */
    {0x00,0x0A,0x04,0x1F,0x04,0x0A,0x00}, /* '*' */
    {0x00,0x04,0x04,0x1F,0x04,0x04,0x00}, /* '+' */
    {0x00,0x00,0x00,0x00,0x00,0x04,0x08}, /* ',' */
    {0x00,0x00,0x00,0x1F,0x00,0x00,0x00}, /* '-' */
    {0x00,0x00,0x00,0x00,0x00,0x04,0x00}, /* '.' */
    {0x01,0x02,0x02,0x04,0x08,0x08,0x10}, /* '/' */
    {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}, /* '0' */
    {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}, /* '1' */
    {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F}, /* '2' */
    {0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E}, /* '3' */
    {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}, /* '4' */
    {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}, /* '5' */
    {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}, /* '6' */
    {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}, /* '7' */
    {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}, /* '8' */
    {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}, /* '9' */
    {0x00,0x04,0x00,0x00,0x00,0x04,0x00}, /* ':' */
    {0x00,0x04,0x00,0x00,0x00,0x04,0x08}, /* ';' */
    {0x02,0x04,0x08,0x10,0x08,0x04,0x02}, /* '<' */
    {0x00,0x00,0x1F,0x00,0x1F,0x00,0x00}, /* '=' */
    {0x08,0x04,0x02,0x01,0x02,0x04,0x08}, /* '>' */
    {0x0E,0x11,0x01,0x06,0x04,0x00,0x04}, /* '?' */
    {0x0E,0x11,0x17,0x15,0x17,0x10,0x0E}, /* '@' */
    {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}, /* 'A' */
    {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}, /* 'B' */
    {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}, /* 'C' */
    {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}, /* 'D' */
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}, /* 'E' */
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}, /* 'F' */
    {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}, /* 'G' */
    {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}, /* 'H' */
    {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}, /* 'I' */
    {0x07,0x02,0x02,0x02,0x12,0x12,0x0C}, /* 'J' */
    {0x11,0x12,0x14,0x18,0x14,0x12,0x11}, /* 'K' */
    {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}, /* 'L' */
    {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}, /* 'M' */
    {0x11,0x19,0x15,0x13,0x11,0x11,0x11}, /* 'N' */
    {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}, /* 'O' */
    {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}, /* 'P' */
    {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}, /* 'Q' */
    {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}, /* 'R' */
    {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}, /* 'S' */
    {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}, /* 'T' */
    {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}, /* 'U' */
    {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}, /* 'V' */
    {0x11,0x11,0x11,0x15,0x15,0x1B,0x11}, /* 'W' */
    {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}, /* 'X' */
    {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}, /* 'Y' */
    {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}, /* 'Z' */
    {0x0E,0x08,0x08,0x08,0x08,0x08,0x0E}, /* '[' */
    {0x10,0x08,0x08,0x04,0x02,0x02,0x01}, /* '\' */
    {0x0E,0x02,0x02,0x02,0x02,0x02,0x0E}, /* ']' */
    {0x04,0x0A,0x11,0x00,0x00,0x00,0x00}, /* '^' */
    {0x00,0x00,0x00,0x00,0x00,0x00,0x1F}  /* '_' */
};

static void rect(uint32_t *p, int x0, int y0, int x1, int y1, uint32_t col, int alpha) {
    uint32_t sr = (col >> 16) & 0xff, sg = (col >> 8) & 0xff, sb = col & 0xff;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > 640) x1 = 640;
    if (y1 > 480) y1 = 480;
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) {
            uint32_t d = p[y * 640 + x];
            uint32_t r = (sr * (uint32_t)alpha + ((d >> 16) & 0xff) * (uint32_t)(256 - alpha)) >> 8;
            uint32_t g = (sg * (uint32_t)alpha + ((d >> 8) & 0xff) * (uint32_t)(256 - alpha)) >> 8;
            uint32_t b = (sb * (uint32_t)alpha + (d & 0xff) * (uint32_t)(256 - alpha)) >> 8;
            p[y * 640 + x] = 0xff000000u | r << 16 | g << 8 | b;
        }
}

static void text(uint32_t *p, int x, int y, const char *s, uint32_t col) {
    for (; *s; s++, x += 12) {
        int ch = (unsigned char)*s;
        if (ch >= 'a' && ch <= 'z') ch -= 32;
        if (ch < 32 || ch > 95) ch = '?';
        for (int r = 0; r < 7; r++)
            for (int c = 0; c < 5; c++)
                if (s_font5x7[ch - 32][r] & (0x10 >> c))
                    for (int dy = 0; dy < 2; dy++)
                        for (int dx = 0; dx < 2; dx++) {
                            int px = x + c * 2 + dx, py = y + r * 2 + dy;
                            if (px >= 0 && px < 640 && py >= 0 && py < 480) p[py * 640 + px] = col;
                        }
    }
}

/* The settings look like the game's own menus: the picture darkened, its letters in white with a
 * shadow, the lit line in the game's red, and nothing else. */
static void say(uint32_t *p, int x, int y, const char *s, int lit) {
    char u[240], t[240];
    int n = 0, w = 0;
    for (; *s && n < 230; s++) {   /* capitals; in Japanese the Latin letters and figures as wide as the kana */
        int c = (unsigned char)*s;
        if (c >= 'a' && c <= 'z') c -= 32;
        if (c < 0x80 && !s_lang) {
            int cp = c == ' ' ? 0x3000 : 0xff00 + c - 0x20;
            u[n++] = (char)(0xe0 | cp >> 12); u[n++] = (char)(0x80 | (cp >> 6 & 0x3f)); u[n++] = (char)(0x80 | (cp & 0x3f));
        } else u[n++] = (char)c;
    }
    u[n] = 0;
    wa_text_from_utf8(t, sizeof t, u);
    for (const unsigned char *q = (const unsigned char *)t; *q; ) {
        if (((*q >= 0x81 && *q <= 0x9f) || *q >= 0xe0) && q[1]) { w += 24; q += 2; } else { w += 12; q++; }
    }
    if (x < 0) x = (640 - w) / 2;
    wa_text_draw(p, 640, 480, x, y, t, -1, 24, 24, lit ? 0xffff7d7du : 0xffffffffu, 0xff000000u);
}
static void line(uint32_t *p, int i, int y, int x, const char *name, int vx, const char *value) {
    say(p, x, y, name, i == s_cur);
    if (value) say(p, vx, y, value, i == s_cur);
}

#define ROW (N_SET > 12 ? 29 : 32)   /* from line to line; with the line for the window, closer */
#define ROW0 52
static int set_y(int i) { return ROW0 + i * ROW + (i > SET_LANG ? 10 : 0) + (i > SET_CTL ? 10 : 0); }   /* three groups */
#ifdef __SWITCH__
#define PRESS T("PRESS A BUTTON", "ボタンを押してください")
#else
#define PRESS T("PRESS A KEY OR BUTTON", "キーかボタンを押してください")
#endif
#define DARK 208   /* of 256: how far the picture goes to black behind the settings */
static char s_notice[64];
static uint32_t s_notice_at;
void ov_notice(const char *msg) { snprintf(s_notice, sizeof s_notice, "%s", msg); s_notice_at = SDL_GetTicks(); }
int ov_notice_active(void) { return s_notice[0] != 0; }

void ov_draw(uint32_t *p) {
    if (s_notice[0] && SDL_GetTicks() - s_notice_at > 6000) s_notice[0] = 0;
    if (s_notice[0]) {
        int w = (int)strlen(s_notice) * 12, x = (640 - w) / 2;
        rect(p, x - 10, 2, x + w + 8, 22, 0x801818, 240);
        text(p, x, 5, s_notice, 0xffffffffu);
    }
    if (!ov_is_open()) return;   /* skip and auto-read show nothing: the game looks as it did */
    if (s_view == V_DEBUG) {
        rect(p, 24, 24, 616, 456, 0x101828, 228);
        rect(p, 24, 24, 616, 26, 0x66ccff, 256);
        rect(p, 24, 454, 616, 456, 0x66ccff, 256);
        rect(p, 24, 24, 26, 456, 0x66ccff, 256);
        rect(p, 614, 24, 616, 456, 0x66ccff, 256);
        dbg_draw(p, rect);
        return;
    }
    char v[32];
    const char *on = T("ON", "する"), *off = T("OFF", "しない");
    rect(p, 0, 0, 640, 480, 0, DARK);
    if (s_view == V_SETTINGS) {
        say(p, -1, 20, T("SETTINGS", "設定"), 0);
        for (int i = 0; i < N_SET; i++) {
            const char *name = "", *value = v;
            switch (i) {
            case SET_BGM: name = T("BGM VOLUME", "BGMの音量"); snprintf(v, sizeof v, "%d%%", s_bgm); break;
            case SET_SE: name = T("SE VOLUME", "効果音の音量"); snprintf(v, sizeof v, "%d%%", s_se); break;
            case SET_AUTO: name = T("AUTO-READ", "自動送り"); value = s_auto ? on : off; break;
            case SET_AUTO_MS: name = T("AUTO SPEED", "自動送りの待ち時間"); snprintf(v, sizeof v, T("%d.%d SEC", "%d.%d秒"), s_auto_ms / 1000, s_auto_ms % 1000 / 100); break;
            case SET_SKIP: name = T("SKIP MODE", "スキップする文章"); value = s_skip_all ? T("ALL", "すべて") : T("SEEN ONLY", "見た文章だけ"); break;
            case SET_SEEN: name = T("SEEN TEXT", "見た文章を速く"); value = s_seen_fast ? T("FAST", "する") : T("NORMAL", "しない"); break;
            case SET_SCALE: name = T("SCALE MODE", "画面の拡大"); value = k_scale_names[s_lang][s_scale]; break;
#ifndef __SWITCH__
            case SET_FULL: name = T("FULLSCREEN", "フルスクリーン"); value = s_full ? on : off; break;
#endif
            case SET_ORIG: name = T("GAME OPTIONS", "ゲームの設定"); value = 0; break;
            case SET_CTL: name = T("CONTROLS", "ボタンの設定"); value = 0; break;
            case SET_LANG: name = T("LANGUAGE", "言語"); value = T("ENGLISH", "日本語"); break;
            case SET_RESET: name = T("RESET", "初期設定に戻す"); value = 0; break;
            case SET_BACK: name = T("BACK", "戻る"); value = 0; break;
            }
            line(p, i, set_y(i), 64, name, 368, value);
            if (i == SET_ORIG || i == SET_RESET) rect(p, 64, set_y(i) - 11, 576, set_y(i) - 10, 0xffffff, 112);
        }
    } else if (s_view == V_ORIG) {
        say(p, -1, 20, T("GAME OPTIONS", "ゲームの設定"), 0);
        for (int i = 0; i < N_ORIG; i++) line(p, i, ROW0 + i * ROW, 64, T(k_orig[i].label, k_orig[i].jp), 368, *k_orig[i].on ? on : off);
        line(p, N_ORIG, ROW0 + N_ORIG * ROW, 64, T("RESET", "初期設定に戻す"), 0, 0);
        line(p, N_ORIG + 1, ROW0 + (N_ORIG + 1) * ROW, 64, T("BACK", "戻る"), 0, 0);
    } else if (s_view == V_CONTROLS) {
        say(p, -1, 20, T("CONTROLS", "ボタンの設定"), 0);
#ifdef __SWITCH__                        /* the buttons alone, laid out as the other pages: there is no keyboard to speak of */
        enum { CX = 64, CV = 368, CY = ROW0, CP = ROW };
#else
        enum { CX = 24, CV = 304, CY = 100, CP = 34 };
        say(p, CV, 62, T("KEYBOARD", "キーボード"), 0);
        say(p, 544, 62, T("PAD", "パッド"), 0);
#endif
        for (int i = 0; i < N_ROW; i++) {
            int y = CY + i * CP, a = k_ctl[i];
            if (s_capture && i == s_cur) { line(p, i, y, CX, k_act_names[s_lang][a], CV, PRESS); continue; }
#ifdef __SWITCH__
            line(p, i, y, CX, k_act_names[s_lang][a], CV, pad_name(s_pad[a]));
#else
            line(p, i, y, CX, k_act_names[s_lang][a], CV, key_name(s_key[a]));
            say(p, 544, y, pad_name(s_pad[a]), i == s_cur);
#endif
        }
        line(p, N_ROW, CY + N_ROW * CP, CX, T("RESET", "初期設定に戻す"), 0, 0);
        line(p, N_ROW + 1, CY + (N_ROW + 1) * CP, CX, T("BACK", "戻る"), 0, 0);
    }
    if (s_status[0]) say(p, -1, 454, s_status, 0);
}
