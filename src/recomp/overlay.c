/* The port's menus over the recompiled WhiteAlb.exe (see overlay.h).
 *
 * Nothing here draws into the game or changes how it runs, except what the
 * menus are for: skip and auto-read press Enter for the player while the exe
 * waits in its message loop, and the debug view writes the game's own
 * variables or calls its own functions (weather) at a safe point, the
 * keyboard poll of the exe.
 */
#include "overlay.h"
#include "recomp.h"
#include "recomp_rt.h"
#include "audio.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- the exe's own state (Ver.2.01 addresses) ---- */
#define VA_MSG_WAIT   0x453278u   /* nonzero while a message waits for the click */
#define MSG_LOOP_LO   0x417500u   /* the message display and wait loop */
#define MSG_LOOP_HI   0x417d14u
#define VA_WEATHER    0x47138cu   /* 1 snow, 2 rain, 3 heavy snow (saved) */
#define VA_WEATHER_W  0x471390u
#define VA_EVE        0x47142cu
#define VA_BLK        0x471434u
#define VA_MES        0x47143cu
#define VA_HP         0x47174cu
#define VA_KARMA      0x471750u
#define VA_DAY        0x47198cu
#define VA_MSG_SEEN   0x468230u   /* the message on screen was read before (0x417d20) */
#define VA_STR_WASYS1 0x43d0f4u   /* "wasys1.pak" */
#define VA_STR_PAL    0x43d100u   /* "n2pal%03d.c16" */
static const uint32_t k_wx_start[3] = { 0x428e60u, 0x429740u, 0x42a020u };   /* (mode, wait) */
static const uint32_t k_wx_stop[3]  = { 0x428f90u, 0x429840u, 0x42a150u };   /* (mode) */

/* ---- actions and their bindings ---- */
enum { ACT_OK, ACT_CANCEL, ACT_RCLICK, ACT_SKIP, ACT_AUTO, ACT_HIDE, ACT_CLICK, ACT_SKIPTOG, ACT_COUNT };
static const char *const k_act_names[ACT_COUNT] = { "OK / ENTER", "CANCEL / ESC", "GAME MENU", "HOLD TO SKIP", "AUTO-READ", "HIDE TEXT BOX", "LEFT KEY (BACK)", "SKIP MODE" };
static const int k_key_default[ACT_COUNT] = { SDL_SCANCODE_RETURN, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_BACKSPACE, SDL_SCANCODE_LCTRL, SDL_SCANCODE_A,
                                              SDL_SCANCODE_H, -1, SDL_SCANCODE_TAB };
#define PAD_ZR 64   /* the triggers, as button codes of their own */
#define PAD_ZL 65
static const int k_pad_default[ACT_COUNT] = { SDL_CONTROLLER_BUTTON_A, -1, SDL_CONTROLLER_BUTTON_Y,
                                              PAD_ZR, SDL_CONTROLLER_BUTTON_LEFTSHOULDER,
                                              SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER };
#define CFG_VER 3   /* bindings saved by an older layout are dropped */

/* ---- settings (saved in <save>/recomp.cfg) ---- */
static int s_bgm = 100, s_se = 100;      /* percent */
static int s_auto = 0, s_auto_ms = 2000;   /* s_auto is not saved: each start is by hand */
#ifdef __SWITCH__
static int s_scale = 0, s_full = 1;
#else
static int s_scale = 0, s_full = 0;
#endif
static int s_key[ACT_COUNT], s_pad[ACT_COUNT];
static char s_cfg[1100];

/* The exe's own five options (its menu bar, which the port does not show). */
#define N_ORIG 5
static const struct { const char *cfg, *label; uint32_t va, dirty; } k_orig[N_ORIG] = {
    { "no_weather",  "NO RAIN OR SNOW ", 0x471354u, 0x472b8cu },
    { "fast_pal",    "FAST PALETTE    ", 0x467de0u, 0 },
    { "fast_bg",     "FAST BACKGROUND ", 0x46fea0u, 0 },
    { "fast_chara",  "FAST CHARACTER  ", 0x468278u, 0 },
    { "fast_message","FAST MESSAGE    ", 0x46890cu, 0 },
};
static int s_orig[N_ORIG], s_orig_set[N_ORIG];   /* set: chosen here, else the exe's value stays */
static int s_skip_all, s_seen_fast;

static void orig_apply(int i) {
    if (!s_orig_set[i]) return;
    WR(k_orig[i].va, 4, (uint32_t)s_orig[i]);
    if (s_orig[i] && k_orig[i].dirty) WR(k_orig[i].dirty, 4, 1u);
}

/* ---- menu state ---- */
enum { V_CLOSED, V_SETTINGS, V_CONTROLS, V_ORIG, V_DEBUG };
static int s_view = V_CLOSED, s_cur, s_capture;
static char s_status[64];
static int s_force_skip, s_skip_held, s_skip_mode;   /* s_skip_mode: R toggles it, skipping on its own */
static int s_weather_sel;
static int s_pending_weather = -1;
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
    fprintf(f, "skip_all=%d\nseen_fast=%d\nver=%d\n", s_skip_all, s_seen_fast, CFG_VER);
    for (int i = 0; i < N_ORIG; i++) if (s_orig_set[i]) fprintf(f, "%s=%d\n", k_orig[i].cfg, s_orig[i]);
    for (int i = 0; i < ACT_COUNT; i++) fprintf(f, "key%d=%d\npad%d=%d\n", i, s_key[i], i, s_pad[i]);
    rc_save_close(f, s_cfg);
}

static void binds_reset(void) {
    memcpy(s_key, k_key_default, sizeof s_key);
    memcpy(s_pad, k_pad_default, sizeof s_pad);
}

void ov_init(const char *save_dir) {
    binds_reset();
    for (int i = 0; i < SDL_NumJoysticks() && !s_ctl; i++)   /* a pad already plugged in (the Switch's) */
        if (SDL_IsGameController(i)) s_ctl = SDL_GameControllerOpen(i);
    snprintf(s_cfg, sizeof s_cfg, "%s/recomp.cfg", save_dir);
    FILE *f = fopen(s_cfg, "r");
    if (f) {
        char line[128];
        int ver = 0, kk[ACT_COUNT], pp[ACT_COUNT];
        memcpy(kk, s_key, sizeof kk); memcpy(pp, s_pad, sizeof pp);
        while (fgets(line, sizeof line, f)) {
            char k[32]; int v, i;
            if (sscanf(line, "%31[^=]=%d", k, &v) != 2) continue;
            if (!strcmp(k, "ver")) { ver = v; continue; }
            for (i = 0; i < N_ORIG; i++) if (!strcmp(k, k_orig[i].cfg)) { s_orig[i] = v != 0; s_orig_set[i] = 1; }
            if (!strcmp(k, "bgm")) s_bgm = clampi(v, 0, 100);
            else if (!strcmp(k, "se")) s_se = clampi(v, 0, 100);
            else if (!strcmp(k, "auto_ms")) s_auto_ms = clampi(v, 500, 10000);
            else if (!strcmp(k, "scale")) s_scale = clampi(v, 0, 2);
            else if (!strcmp(k, "fullscreen")) s_full = v != 0;
            else if (!strcmp(k, "skip_all")) s_skip_all = v != 0;
            else if (!strcmp(k, "seen_fast")) s_seen_fast = v != 0;
            else if (sscanf(k, "key%d", &i) == 1 && i >= 0 && i < ACT_COUNT) s_key[i] = v;
            else if (sscanf(k, "pad%d", &i) == 1 && i >= 0 && i < ACT_COUNT) s_pad[i] = v;
        }
        fclose(f);
        if (ver < CFG_VER) { memcpy(s_key, kk, sizeof kk); memcpy(s_pad, pp, sizeof pp); }   /* the old layout: defaults again */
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
static void open_view(int v) {
    if (s_view == v || (v == V_SETTINGS && (s_view == V_CONTROLS || s_view == V_ORIG))) { s_view = V_CLOSED; s_capture = 0; return; }
    s_view = v; s_cur = 0; s_capture = 0; s_status[0] = 0;
    if (v == V_DEBUG) { int w = (int)RD(VA_WEATHER, 4); s_weather_sel = w >= 0 && w <= 3 ? w : 0; }
    s_skip_held = 0;
    memset(s_eaten, 0, sizeof s_eaten);
    rc_release_keys();
}

/* ---- menu input: 0 up 1 down 2 left 3 right 4 ok 5 cancel 6 page- 7 page+ ---- */
#define N_SET 10
#define SET_ORIG 8
#define SET_CTL 9
#define N_CTL (ACT_COUNT + 2)
#define N_DBG 4
static int item_count(void) { return s_view == V_SETTINGS ? N_SET : s_view == V_CONTROLS ? N_CTL : s_view == V_ORIG ? N_ORIG + 1 : N_DBG; }
static const char *const k_scale_names[3] = { "4:3 FIT (SMOOTH)", "4:3 FIT (SHARP)", "INTEGER (PIXEL)" };
static const char *const k_weather_names[4] = { "OFF", "SNOW", "RAIN", "HEAVY SNOW" };

static void adjust(int step) {   /* left/right on the current item */
    if (s_view == V_SETTINGS) {
        switch (s_cur) {
        case 0: s_bgm = clampi(s_bgm + step * 5, 0, 100); rc_apply_volume(); break;
        case 1: s_se = clampi(s_se + step * 5, 0, 100); rc_apply_volume(); break;
        case 2: s_auto = !s_auto; break;
        case 3: s_auto_ms = clampi(s_auto_ms + (step > 0 ? 500 : -500), 500, 10000); break;
        case 4: s_skip_all = !s_skip_all; break;
        case 5: s_seen_fast = !s_seen_fast; break;
        case 6: s_scale = (s_scale + (step > 0 ? 1 : 2)) % 3; rc_apply_video(); break;
        case 7: s_full = !s_full; rc_apply_video(); break;
        default: return;
        }
        cfg_save();
    } else if (s_view == V_ORIG) {
        if (s_cur >= N_ORIG) return;
        s_orig[s_cur] = !RD(k_orig[s_cur].va, 4); s_orig_set[s_cur] = 1;
        orig_apply(s_cur);
        cfg_save();
    } else if (s_view == V_DEBUG) {
        switch (s_cur) {
        case 0: s_force_skip = !s_force_skip; break;
        case 1: s_weather_sel = (s_weather_sel + (step > 0 ? 1 : 3)) % 4; break;
        case 2: WR(VA_HP, 4, (uint32_t)clampi((int)RD(VA_HP, 4) + step, 0, 99)); break;
        case 3: WR(VA_KARMA, 4, (uint32_t)clampi((int)RD(VA_KARMA, 4) + step, -99, 99)); break;
        }
    }
}

static void activate(void) {
    if (s_view == V_SETTINGS) {
        if (s_cur == SET_CTL) { s_view = V_CONTROLS; s_cur = 0; s_status[0] = 0; }
        else if (s_cur == SET_ORIG) { s_view = V_ORIG; s_cur = 0; s_status[0] = 0; }
        else adjust(1);
    } else if (s_view == V_ORIG) {
        if (s_cur == N_ORIG) { s_view = V_SETTINGS; s_cur = SET_ORIG; }
        else adjust(1);
    } else if (s_view == V_CONTROLS) {
        if (s_cur < ACT_COUNT) { s_capture = 1; snprintf(s_status, sizeof s_status, "PRESS A KEY OR BUTTON (ESC: CANCEL)"); }
        else if (s_cur == ACT_COUNT) { binds_reset(); cfg_save(); snprintf(s_status, sizeof s_status, "CONTROLS RESET"); }
        else { s_view = V_SETTINGS; s_cur = SET_CTL; s_status[0] = 0; }
    } else if (s_view == V_DEBUG) {
        if (s_cur == 1) { s_pending_weather = s_weather_sel; snprintf(s_status, sizeof s_status, "WEATHER: %s", k_weather_names[s_weather_sel]); }
        else adjust(1);
    }
}

static void menu_input(int a) {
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
        else if (s_view == V_ORIG) { s_view = V_SETTINGS; s_cur = SET_ORIG; }
        else s_view = V_CLOSED;
        break;
    }
}

static int capture(int is_pad, int code) {   /* a new binding for the action under the cursor */
    s_capture = 0;
    if ((!is_pad && (code == SDL_SCANCODE_ESCAPE || code == SDL_SCANCODE_F1 || code == SDL_SCANCODE_F9 ||
                     (code >= SDL_SCANCODE_RIGHT && code <= SDL_SCANCODE_UP))) ||
        (is_pad && (code == SDL_CONTROLLER_BUTTON_START ||
                    (code >= SDL_CONTROLLER_BUTTON_DPAD_UP && code <= SDL_CONTROLLER_BUTTON_DPAD_RIGHT)))) {
        snprintf(s_status, sizeof s_status, "NOT CHANGED");
        return 1;
    }
    if (is_pad) s_pad[s_cur] = code; else s_key[s_cur] = code;
    cfg_save();
    snprintf(s_status, sizeof s_status, "%s -> %s", k_act_names[s_cur], is_pad ? pad_name(code) : key_name(code));
    return 1;
}

/* ---- the game's side of the bindings ---- */
static int s_stick_used;                 /* the left stick is the pointer (until the real mouse moves) */
static float s_ax, s_ay;                 /* left stick, -1..1 */
static int s_zr, s_zl;                   /* the triggers, held past half-way */
static int s_mouse_used;                 /* the mouse came last, not a key or button */

/* ---- which of the game's loops is asking for input ----
 * Every menu has a loop of its own, so the innermost return address into one names the menu (the
 * loops also paint through helpers of theirs, so not only the topmost call counts).  sel is its lit item, -1 for none:
 * the game opens them with nothing lit, waiting for the mouse or a first arrow key. */
#define MENU_TITLE 0x428a00u
enum { M_LIST, M_YESNO, M_NONE };   /* M_NONE: left as the game opens it */
static const struct { uint32_t lo, hi, sel; int kind, hides; } k_menus[] = {
    { 0x402b60u, 0x402cd0u, 0x44e710u, M_LIST,  0 },   /* the album's lists */
    { 0x4036d0u, 0x4037c0u, 0x44e938u, M_LIST,  0 },
    { 0x4045e0u, 0x4048f0u, 0x44ed8cu, M_LIST,  0 },
    { 0x4031c0u, 0x403260u, 0x44e870u, M_YESNO, 0 },
    { 0x4122f0u, 0x412430u, 0x4512e8u, M_LIST,  0 },   /* save and load */
    { 0x412dd0u, 0x412e80u, 0x4519f0u, M_YESNO, 0 },
    { 0x413590u, 0x413630u, 0x451b50u, M_YESNO, 0 },
    { 0x414240u, 0x4142d0u, 0x45289cu, M_LIST,  0 },   /* adding to the album */
    { 0x414b20u, 0x414b90u, 0x452a34u, M_LIST,  0 },
    { 0x415570u, 0x415630u, 0x452c68u, M_LIST,  0 },
    { 0x41b150u, 0x41b260u, 0x4541a0u, M_LIST,  0 },
    { 0x41ceb0u, 0x41d190u, 0x455ff8u, M_LIST,  0 },
    { 0x418b40u, 0x419150u, 0x453668u, M_NONE,  1 },   /* the story's choices: never lit, so that an OK meant for the text picks nothing */
    { 0x419750u, 0x4198c0u, 0x4539c8u, M_NONE,  1 },
    { 0x419bd0u, 0x419d10u, 0x453c60u, M_LIST,  0 },   /* the right-click menu */
    { 0x41a550u, 0x41a5f0u, 0x453de8u, M_YESNO, 0 },
    { 0x41fa00u, 0x41fbe0u, 0x457e70u, M_LIST,  1 },   /* the conversation panel */
    { 0x4212b0u, 0x421790u, 0x458050u, M_LIST,  1 },   /* the week's plan and its sub-menu */
    { 0x422c20u, 0x422dc0u, 0x459338u, M_NONE,  1 },   /* a choice asked over the plan (break a promise?): never lit, as above */
    { MENU_TITLE, 0x428b40u, 0x459ca4u, M_LIST,  0 },   /* the title */
    { 0x424fa0u, 0x425040u, 0,         M_NONE,  1 },   /* the text box hidden (Space) */
};
static int s_menu = -1;                  /* the k_menus index of the loop that polled last, -1: none */

static void find_menu(void) {
    s_menu = -1;
    for (uint32_t a = esp; a < esp + 0x400u && a < RC_STK_TOP - 4u; a += 4) {
        uint32_t v = RD(a, 4);
        if (v < 0x401005u || v >= 0x43c000u || RD(v - 5u, 1) != 0xe8u) continue;   /* only what follows a call */
        if (v >= MSG_LOOP_LO && v < MSG_LOOP_HI) return;
        for (int i = 0; i < (int)(sizeof k_menus / sizeof k_menus[0]); i++)
            if (v >= k_menus[i].lo && v < k_menus[i].hi) { s_menu = i; return; }
    }
}

/* Auto-read and the skip mode end when the player takes over in the story (as lvns3); menus and
 * choices leave auto-read on. */
static int s_story;                      /* the story's text has come up since the title */
static void auto_off(void) { if (s_story && s_menu < 0) s_auto = 0; }
static int skip_stop(void) {             /* 1: text was running by in the skip mode, and the press does nothing but stop it */
    if (!s_story || s_menu >= 0 || !s_skip_mode || !(s_skip_all || RD(VA_MSG_SEEN, 4))) return 0;
    s_skip_mode = s_auto = 0;
    return 1;
}

static void action(int act, int down) {
    if (act == ACT_OK || act == ACT_CANCEL || act == ACT_HIDE) {
        if (s_eaten[act]) { s_eaten[act] = (uint8_t)down; return; }
        if (down && skip_stop()) { s_eaten[act] = 1; return; }
    }
    if (down && act != ACT_SKIP && act != ACT_AUTO) auto_off();   /* the skip mode's button too */
    switch (act) {
    case ACT_OK: if (s_stick_used) rc_lclick(down); else rc_vk(0x0d, down); break;
    case ACT_CLICK: rc_vk(0x25, down); break;   /* the left arrow: the previous text */
    case ACT_CANCEL: rc_vk(0x1b, down); break;
    case ACT_RCLICK: rc_rclick(down); break;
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

int ov_event(const SDL_Event *e) {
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
            default: break;
            }
            return 1;
        }
        if (down && b >= SDL_CONTROLLER_BUTTON_DPAD_UP && b <= SDL_CONTROLLER_BUTTON_DPAD_RIGHT) s_stick_used = 0;   /* the d-pad hides the pointer */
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
        float v = e->caxis.value / 32767.0f;
        if (v > -0.25f && v < 0.25f) v = 0;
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
        if (e->caxis.axis == SDL_CONTROLLER_AXIS_LEFTX) s_ax = v;
        else if (e->caxis.axis == SDL_CONTROLLER_AXIS_LEFTY) s_ay = v;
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
        if (e->type == SDL_MOUSEMOTION && !(s_ax || s_ay)) s_stick_used = 0;
        return ov_is_open();
    default:
        return 0;
    }
}

/* ---- at the exe's keyboard poll ---- */
static int in_message_loop(void) {   /* a return address of the message loop on the stack */
    for (uint32_t a = esp; a < esp + 0x400u && a < RC_STK_TOP - 4u; a += 4) {
        uint32_t v = RD(a, 4);
        if (v >= MSG_LOOP_LO && v < MSG_LOOP_HI) return 1;
    }
    return 0;
}

static void set_weather(int kind) {   /* as the scenario's #snow / #rain / #snowex, at once */
    uint32_t a[4];
    for (int k = 0; k < 3; k++) { a[0] = 0; rc_callback(k_wx_stop[k], 1, a); }
    WR(VA_WEATHER, 4, (uint32_t)kind);
    WR(VA_WEATHER_W, 4, 0);
    if (kind < 1 || kind > 3) return;
    a[0] = 1; a[1] = 0;
    rc_callback(k_wx_start[kind - 1], 2, a);
    a[0] = VA_STR_WASYS1; a[1] = VA_STR_PAL; a[2] = 2; a[3] = 1;   /* the flake colours, n2pal002 */
    rc_callback(0x4259b0u, 4, a);
}

void ov_poll(uint8_t keys[256]) {
    static int busy, phase;
    static uint32_t wait_t0;
    static int auto_press;
    if (busy) return;
    busy = 1;
    static int applied;
    if (!applied) { applied = 1; for (int i = 0; i < N_ORIG; i++) orig_apply(i); }
    static int trace = -1;
    if (trace < 0) trace = getenv("RC_STATE") != NULL;
    if (trace) {   /* one line per change of where the game is: tests read this, not pictures */
        static uint32_t last[7];
        uint32_t now[7] = { RD(VA_DAY, 4), RD(VA_EVE, 4), RD(VA_BLK, 4), RD(VA_MES, 4), RD(0x471378u, 4),
                            s_menu < 0 ? 0 : k_menus[s_menu].lo, s_menu < 0 || !k_menus[s_menu].sel ? 0 : RD(k_menus[s_menu].sel, 4) };
        if (memcmp(now, last, sizeof now)) {
            memcpy(last, now, sizeof now);
            fprintf(stderr, "[state] %u s day %d eve %d blk %d mes %d st %d menu %x item %d\n", SDL_GetTicks() / 1000, (int)now[0], (int)now[1], (int)now[2], (int)now[3], (int)now[4], now[5], (int)now[6]);
        }
    }
    uint32_t r[8] = { eax, ebx, ecx, edx, esi, edi, ebp, esp };
    if (s_pending_weather >= 0) { int k = s_pending_weather; s_pending_weather = -1; set_weather(k); }
    eax = r[0]; ebx = r[1]; ecx = r[2]; edx = r[3]; esi = r[4]; edi = r[5]; ebp = r[6]; esp = r[7];

    if (ov_is_open()) { memset(keys, 0, 256); busy = 0; return; }

    uint32_t tnow = SDL_GetTicks();
    static uint32_t last_t;
    if (s_ax || s_ay) {   /* the left stick moves the pointer, ~420 px/s at full tilt */
        static float fx, fy;
        if (!s_stick_used) { int mx, my; rc_mouse_get(&mx, &my); fx = (float)mx; fy = (float)my; s_stick_used = 1; }
        uint32_t dt = tnow - last_t; if (dt > 50) dt = 50;
        fx += s_ax * (float)dt * 0.42f; fy += s_ay * (float)dt * 0.42f;
        if (fx < 0) fx = 0; if (fx > 639) fx = 639; if (fy < 0) fy = 0; if (fy > 479) fy = 479;
        rc_mouse_move((int)fx, (int)fy);
    }
    last_t = tnow;

    /* Light an item of a menu that has none lit, unless something is pointing (as lvns3): the first
       that can be chosen, by the game's own Down; in yes / no the No, so that OK twice confirms nothing.
       The game moves on the key's release: one poll sees it down, the next sees it up. */
    find_menu();
    static int lit_menu = -1, lit_down, lit_tried;
    static uint32_t lit_t;
    if (lit_down) { rc_vk(0x28, 0); lit_down = 0; }
    if (s_menu != lit_menu) { lit_menu = s_menu; lit_tried = 0; }
    else if (s_menu >= 0 && k_menus[s_menu].kind != M_NONE && !s_mouse_used && !s_stick_used
        && RD(k_menus[s_menu].sel, 4) == 0xffffffffu && (!lit_tried || tnow - lit_t >= 250)) {
        lit_t = tnow; lit_tried = 1;
        if (k_menus[s_menu].kind == M_YESNO) WR(k_menus[s_menu].sel, 4, 1u);
        else { rc_vk(0x28, 1); lit_down = 1; }
    }
    int in_msg = s_menu < 0 && in_message_loop();   /* not in a menu opened over the text */
    if (in_msg) s_story = 1;
    else if (s_menu >= 0 && k_menus[s_menu].lo == MENU_TITLE && s_story) s_story = s_auto = 0;
    int seen = RD(VA_MSG_SEEN, 4) != 0;
    /* The skip mode ends at unread text, a choice or any other menu (as lvns3), and does not start again by itself */
    if (s_menu >= 0 || (in_msg && RD(VA_MSG_WAIT, 4) && !seen && !s_skip_all)) s_skip_mode = 0;
    if (in_msg && (s_force_skip || ((s_skip_held || s_skip_mode) && (s_skip_all || seen)) || (s_seen_fast && seen))) {   /* Enter pressed and let go on every other poll */
        phase ^= 1;
        if (phase) keys[0x0d] = (uint8_t)(0x80 | (keys[0x0d] & 1));
        wait_t0 = 0;
    } else if (in_msg && s_auto && RD(VA_MSG_WAIT, 4)) {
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

static void items(uint32_t *p, char lines[][80], int n, int y0, int dy, uint32_t sel_bg) {
    for (int i = 0; i < n; i++) {
        int y = y0 + i * dy;
        if (i == s_cur) { rect(p, 34, y - 4, 606, y + 18, sel_bg, 220); text(p, 40, y, ">", 0xffffff66u); }
        text(p, 56, y, lines[i], i == s_cur ? 0xffffffffu : 0xffaaaaaau);
    }
}

int ov_cursor_active(void) { return s_stick_used; }

static void draw_pointer(uint32_t *p) {   /* a small arrow where the stick has put the pointer */
    int x0, y0; rc_mouse_get(&x0, &y0);
    for (int r = 0; r < 14; r++)
        for (int c = 0; c <= r * 2 / 3 && c < 9; c++) {
            int x = x0 + c, y = y0 + r;
            if (x < 0 || x > 639 || y < 0 || y > 479) continue;
            p[y * 640 + x] = (c == 0 || c == r * 2 / 3 || r == 13) ? 0xff000000u : 0xffffffffu;
        }
}

static char s_notice[64];
static uint32_t s_notice_at;
void ov_notice(const char *msg) { snprintf(s_notice, sizeof s_notice, "%s", msg); s_notice_at = SDL_GetTicks(); }
int ov_notice_active(void) { return s_notice[0] != 0; }

void ov_draw(uint32_t *p) {
    if (s_stick_used) draw_pointer(p);
    if (s_notice[0] && SDL_GetTicks() - s_notice_at > 6000) s_notice[0] = 0;
    if (s_notice[0]) {
        int w = (int)strlen(s_notice) * 12, x = (640 - w) / 2;
        rect(p, x - 10, 2, x + w + 8, 22, 0x801818, 240);
        text(p, x, 5, s_notice, 0xffffffffu);
    }
    if (!ov_is_open()) return;   /* skip and auto-read show nothing: the game looks as it did */
    char lines[10][80], hdr[96];
    rect(p, 24, 24, 616, 456, 0x101828, 228);
    rect(p, 24, 24, 616, 26, 0x66ccff, 256);
    rect(p, 24, 454, 616, 456, 0x66ccff, 256);
    rect(p, 24, 24, 26, 456, 0x66ccff, 256);
    rect(p, 614, 24, 616, 456, 0x66ccff, 256);

    if (s_view == V_SETTINGS) {
        text(p, 40, 36, "PORT SETTINGS (F1 / START)", 0xff66ddffu);
        snprintf(lines[0], 80, "BGM VOLUME  : <%3d%%>", s_bgm);
        snprintf(lines[1], 80, "SE VOLUME   : <%3d%%>", s_se);
        snprintf(lines[2], 80, "AUTO-READ   : <%s>", s_auto ? "ON" : "OFF");
        snprintf(lines[3], 80, "AUTO SPEED  : <%d.%d SEC>", s_auto_ms / 1000, s_auto_ms % 1000 / 100);
        snprintf(lines[4], 80, "SKIP MODE   : <%s>", s_skip_all ? "ALL (UNREAD OK)" : "SEEN ONLY");
        snprintf(lines[5], 80, "SEEN TEXT   : <%s>", s_seen_fast ? "FAST" : "NORMAL");
        snprintf(lines[6], 80, "SCALE MODE  : <%s>", k_scale_names[s_scale]);
        snprintf(lines[7], 80, "FULLSCREEN  : <%s>", s_full ? "ON" : "OFF");
        snprintf(lines[8], 80, "GAME OPTIONS: [OPEN]");
        snprintf(lines[9], 80, "CONTROLS    : [CONFIGURE]");
        items(p, lines, N_SET, 70, 30, 0x225588);
        text(p, 40, 408, "UP/DOWN:SELECT LEFT/RIGHT:CHANGE ESC:CLOSE", 0xff88aabbu);
    } else if (s_view == V_ORIG) {
        text(p, 40, 36, "GAME OPTIONS (THE ORIGINAL'S OWN)", 0xff66ddffu);
        for (int i = 0; i < N_ORIG; i++) snprintf(lines[i], 80, "%s: <%s>", k_orig[i].label, RD(k_orig[i].va, 4) ? "ON" : "OFF");
        snprintf(lines[N_ORIG], 80, "BACK");
        items(p, lines, N_ORIG + 1, 90, 30, 0x225588);
    } else if (s_view == V_CONTROLS) {
        text(p, 40, 36, "CONTROLS", 0xff66ddffu);
        text(p, 40, 58, s_capture ? "PRESS A KEY OR BUTTON" : "ENTER: CHANGE THE SELECTED ONE", s_capture ? 0xffffdd66u : 0xffccccccu);
        for (int i = 0; i < ACT_COUNT; i++) {
            if (s_capture && i == s_cur) snprintf(lines[i], 80, "%-14s: [PRESS INPUT...]", k_act_names[i]);
            else snprintf(lines[i], 80, "%-14s: [%-10s / PAD %-2s]", k_act_names[i], key_name(s_key[i]), pad_name(s_pad[i]));
        }
        snprintf(lines[ACT_COUNT], 80, "RESET DEFAULTS");
        snprintf(lines[ACT_COUNT + 1], 80, "BACK");
        items(p, lines, N_CTL, 90, 30, s_capture ? 0x663355 : 0x225588);
        text(p, 40, 408, "ARROWS, F1, F9, ESC, START ARE FIXED", 0xff88aabbu);
    } else {
        text(p, 40, 36, "DEBUG (F9 / ZL+ZR+START)", 0xff66ddffu);
        int tr = rc_cd_track(), w = (int)RD(VA_WEATHER, 4);
        snprintf(hdr, sizeof hdr, "DAY %d  EVE %d  BLK %d  MES %d", (int)RD(VA_DAY, 4), (int)RD(VA_EVE, 4), (int)RD(VA_BLK, 4), (int)RD(VA_MES, 4));
        text(p, 40, 58, hdr, 0xffccccccu);
        snprintf(hdr, sizeof hdr, "TRACK %d  WEATHER %s", tr, w >= 0 && w <= 3 ? k_weather_names[w] : "?");
        text(p, 40, 78, hdr, 0xffccccccu);
        snprintf(lines[0], 80, "FORCE SKIP  : <%s>", s_force_skip ? "ON (UNREAD TOO)" : "OFF");
        snprintf(lines[1], 80, "WEATHER     : <%s> [GO]", k_weather_names[s_weather_sel]);
        snprintf(lines[2], 80, "HP          : <%d>", (int)RD(VA_HP, 4));
        snprintf(lines[3], 80, "KARMA       : <%d>", (int)RD(VA_KARMA, 4));
        items(p, lines, N_DBG, 116, 32, 0x225588);
        text(p, 40, 408, "LEFT/RIGHT:CHANGE PGUP/PGDN:10 ENTER:GO", 0xff88aabbu);
    }
    if (s_status[0]) text(p, 40, 380, s_status, 0xffffcc44u);
}

/* The Leaf logo (0x401020) has no way out in the exe. Once OK, cancel, a mouse
 * button or hold-to-skip goes down while it runs, the game's clock runs ahead so
 * that its waits end at once. Returns the milliseconds to add. */
uint32_t ov_logo_skip(const uint8_t keys[256]) {
    static int skipping;
    int in_logo = 0;
    for (uint32_t a = esp; a < esp + 0x400u && a < RC_STK_TOP - 4u; a += 4) {
        uint32_t v = RD(a, 4);
        if (v > 0x401020u && v < 0x401463u) { in_logo = 1; break; }
    }
    if (!in_logo) return skipping = 0;
    if (!ov_is_open() && (s_skip_held || ((keys[0x0d] | keys[0x1b] | keys[1] | keys[2]) & 0x80))) skipping = 1;
    return skipping ? 1000u : 0u;
}
