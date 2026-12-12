#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>

#ifdef __SWITCH__
#include <switch.h>
#endif

#include "audio.h"
#include "debug_menu.h"
#include "disc.h"
#include "effects.h"
#include "ending.h"
#include "eve.h"
#include "exe_data.h"
#include "extras.h"
#include "font.h"
#include "game_state.h"
#include "gfx.h"
#include "sysui.h"
#include "schedule.h"
#include "mapsel.h"
#include "panel.h"
#include "x86_logic.h"
#include "script.h"
#include "scan.h"
#include "wa.h"

static SDL_Window   *g_win = NULL;
static SDL_Renderer *g_ren = NULL;
static SDL_Texture  *g_tex = NULL;
static uint32_t     *g_argb = NULL;
static int           g_headless = 0;
static int           g_vclock = 0;     /* --dump-ending: time moves only by wa_sleep_ms */
static uint32_t      g_vclock_ms = 0;
static int           g_quit = 0;
static int           g_mouse_x = 0, g_mouse_y = 0;
static int           g_mouse_l = 0, g_mouse_r = 0;
static int           g_audio_ready = 0;
static Disc          g_disc;
static int           g_has_disc = 0;
#ifdef __SWITCH__
static SDL_GameController *g_pad = NULL;
#endif

static uint8_t *read_whole_file(const char *path, size_t *out_len) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    if (sz <= 0) { fclose(fp); return NULL; }
    fseek(fp, 0, SEEK_SET);
    uint8_t *buf = (uint8_t *)malloc((size_t)sz);
    if (!buf) { fclose(fp); return NULL; }
    if (fread(buf, 1, (size_t)sz, fp) != (size_t)sz) {
        free(buf);
        fclose(fp);
        return NULL;
    }
    fclose(fp);
    *out_len = (size_t)sz;
    return buf;
}

static int try_load_exe_from_dir(const char *dir, char *err, size_t errlen) {
    static const char *names[] = { "WhiteAlb.exe", "WhiteAlb.org", "WHITEALB.EXE", NULL };
    int found = 0;
    for (int i = 0; names[i]; i++) {
        char path[1024];
        snprintf(path, sizeof(path), "%s/%s", dir, names[i]);
        size_t len = 0;
        uint8_t *buf = read_whole_file(path, &len);
        if (!buf) continue;
        found = 1;
        int rc = exe_data_load(buf, len, err, errlen);   /* err keeps why it was refused */
        free(buf);
        if (rc == 0) return 0;
    }
    if (!found) snprintf(err, errlen, "WhiteAlb.exe / WhiteAlb.org not found in %s", dir);
    return -1;
}

uint32_t wa_ticks_ms(void) {
    static uint32_t fake = 0;
    if (g_vclock) return g_vclock_ms;
    /* scan and headless dumps: every timed loop finishes at once */
    if (g_wa_scan || g_headless) return fake += 1000u;
    return SDL_GetTicks();
}

void wa_sleep_ms(uint32_t ms) {
    if (g_vclock) g_vclock_ms += ms;
    if (!g_headless) SDL_Delay(ms);
}

void wa_poll_input(WaInput *in) {
    memset(in, 0, sizeof(*in));
    in->mouse_x = g_mouse_x;
    in->mouse_y = g_mouse_y;
    in->mouse_left = g_mouse_l;
    in->mouse_right = g_mouse_r;
    in->quit = g_quit;
    if (g_wa_scan) in->key_skip = 1;
    if (g_headless) return;

    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) {
            g_quit = 1;
            in->quit = 1;
        } else if (ev.type == SDL_MOUSEMOTION) {
            g_mouse_x = ev.motion.x;
            g_mouse_y = ev.motion.y;
            in->mouse_x = g_mouse_x;
            in->mouse_y = g_mouse_y;
        } else if (ev.type == SDL_MOUSEBUTTONDOWN) {
            g_mouse_x = ev.button.x;
            g_mouse_y = ev.button.y;
            in->mouse_x = g_mouse_x;
            in->mouse_y = g_mouse_y;
            if (ev.button.button == SDL_BUTTON_LEFT) {
                g_mouse_l = 1;
                in->mouse_left = 1;
                in->mouse_left_click = 1;
            } else if (ev.button.button == SDL_BUTTON_RIGHT) {
                g_mouse_r = 1;
                in->mouse_right = 1;
                in->mouse_right_click = 1;
            }
        } else if (ev.type == SDL_MOUSEBUTTONUP) {
            if (ev.button.button == SDL_BUTTON_LEFT) g_mouse_l = 0;
            else if (ev.button.button == SDL_BUTTON_RIGHT) g_mouse_r = 0;
        } else if (ev.type == SDL_KEYDOWN) {
            SDL_Keycode sym = ev.key.keysym.sym;
            if (sym == SDLK_F9) {
                debug_menu_toggle();
            } else if (debug_menu_is_open()) {
                if (sym == SDLK_UP) debug_menu_input(0);
                else if (sym == SDLK_DOWN) debug_menu_input(1);
                else if (sym == SDLK_LEFT) debug_menu_input(2);
                else if (sym == SDLK_RIGHT) debug_menu_input(3);
                else if (sym == SDLK_RETURN || sym == SDLK_SPACE || sym == SDLK_z) debug_menu_input(4);
                else if (sym == SDLK_ESCAPE || sym == SDLK_x) debug_menu_input(5);
                else if (sym == SDLK_PAGEDOWN) debug_menu_input(6);
                else if (sym == SDLK_PAGEUP) debug_menu_input(7);
            } else {
                if (sym == SDLK_UP) in->key_up = 1;
                else if (sym == SDLK_DOWN) in->key_down = 1;
                else if (sym == SDLK_LEFT) in->key_left = 1;
                else if (sym == SDLK_RIGHT) in->key_right = 1;
                else if (sym == SDLK_RETURN || sym == SDLK_SPACE || sym == SDLK_z) in->key_ok = 1;
                else if (sym == SDLK_ESCAPE || sym == SDLK_x || sym == SDLK_BACKSPACE) in->key_cancel = 1;
                else if (sym == SDLK_PAGEUP || sym == SDLK_b) in->key_backlog = 1;
                else if (sym == SDLK_m || sym == SDLK_TAB) in->key_menu = 1;
            }
        } else if (ev.type == SDL_CONTROLLERBUTTONDOWN) {
            Uint8 btn = ev.cbutton.button;
            if (debug_menu_is_open()) {
                if (btn == SDL_CONTROLLER_BUTTON_DPAD_UP) debug_menu_input(0);
                else if (btn == SDL_CONTROLLER_BUTTON_DPAD_DOWN) debug_menu_input(1);
                else if (btn == SDL_CONTROLLER_BUTTON_DPAD_LEFT) debug_menu_input(2);
                else if (btn == SDL_CONTROLLER_BUTTON_DPAD_RIGHT) debug_menu_input(3);
                else if (btn == SDL_CONTROLLER_BUTTON_A) debug_menu_input(4);
                else if (btn == SDL_CONTROLLER_BUTTON_B) debug_menu_input(5);
                else if (btn == SDL_CONTROLLER_BUTTON_LEFTSHOULDER) debug_menu_input(6);
                else if (btn == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) debug_menu_input(7);
            } else {
                if (btn == SDL_CONTROLLER_BUTTON_DPAD_UP) in->key_up = 1;
                else if (btn == SDL_CONTROLLER_BUTTON_DPAD_DOWN) in->key_down = 1;
                else if (btn == SDL_CONTROLLER_BUTTON_DPAD_LEFT) in->key_left = 1;
                else if (btn == SDL_CONTROLLER_BUTTON_DPAD_RIGHT) in->key_right = 1;
                else if (btn == SDL_CONTROLLER_BUTTON_A) in->key_ok = 1;
                else if (btn == SDL_CONTROLLER_BUTTON_B) in->key_cancel = 1;
                else if (btn == SDL_CONTROLLER_BUTTON_X) in->key_backlog = 1;
                else if (btn == SDL_CONTROLLER_BUTTON_Y) in->key_menu = 1;
            }
        }
    }

    const Uint8 *ks = SDL_GetKeyboardState(NULL);
    int skip = ks[SDL_SCANCODE_LCTRL] || ks[SDL_SCANCODE_RCTRL];
#ifdef __SWITCH__
    static int prev_zlzr = 0;
    if (!g_pad && SDL_NumJoysticks() > 0 && SDL_IsGameController(0)) {
        g_pad = SDL_GameControllerOpen(0);
    }
    if (g_pad) {
        int zl = SDL_GameControllerGetAxis(g_pad, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 16000;
        int zr = SDL_GameControllerGetAxis(g_pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 16000;
        if (zl && zr && !prev_zlzr) debug_menu_toggle();
        prev_zlzr = (zl && zr);
        if (SDL_GameControllerGetButton(g_pad, SDL_CONTROLLER_BUTTON_LEFTSHOULDER) ||
            SDL_GameControllerGetButton(g_pad, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) {
            skip = 1;
        }
    }
#endif
    debug_set_force_skip(skip);
    in->key_skip = debug_force_skip_enabled();
}

static const char *g_demo_shot_dir;   /* --dump-demo: a picture every 250 ms */
static uint32_t     g_demo_shot_next;

void wa_present(void) {
    if (!g_argb || g_wa_scan) return;
    wa_script_sync_tone();
    wa_gfx_render_argb(g_argb);
    if (g_demo_shot_dir && g_vclock_ms >= g_demo_shot_next) {
        char p[512];
        snprintf(p, sizeof(p), "%s/demo_%06u.bmp", g_demo_shot_dir, (unsigned)g_vclock_ms);
        wa_save_screenshot_bmp(p);
        g_demo_shot_next = g_vclock_ms + 250;
    }
    wa_script_draw_overlay(g_argb);
    debug_menu_draw(g_argb, WA_SCREEN_W, WA_SCREEN_H);
    if (!g_headless && g_tex && g_ren) {
        SDL_UpdateTexture(g_tex, NULL, g_argb, WA_SCREEN_W * (int)sizeof(uint32_t));
        SDL_RenderClear(g_ren);
        SDL_RenderCopy(g_ren, g_tex, NULL, NULL);
        SDL_RenderPresent(g_ren);
    }
}

int wa_wait_ms_skippable(uint32_t ms) {
    if (g_headless) return 0;
    uint32_t start = SDL_GetTicks();
    while (SDL_GetTicks() - start < ms) {
        WaInput in;
        wa_poll_input(&in);
        if (in.quit || in.mouse_left_click || in.key_ok || in.key_skip)
            return 1;
        SDL_Delay(16);
    }
    return 0;
}

int wa_save_screenshot_bmp(const char *path) {
    if (!g_argb || !path) return -1;
    wa_script_sync_tone();
    wa_gfx_render_argb(g_argb);
    wa_script_draw_overlay(g_argb);
    debug_menu_draw(g_argb, WA_SCREEN_W, WA_SCREEN_H);
    FILE *fp = fopen(path, "wb");
    if (!fp) return -1;
    uint32_t row_bytes = WA_SCREEN_W * 3u;
    uint32_t img_bytes = row_bytes * WA_SCREEN_H;
    uint32_t file_size = 54u + img_bytes;
    uint8_t hdr[54];
    memset(hdr, 0, sizeof(hdr));
    hdr[0] = 'B'; hdr[1] = 'M';
    hdr[2] = (uint8_t)(file_size); hdr[3] = (uint8_t)(file_size >> 8);
    hdr[4] = (uint8_t)(file_size >> 16); hdr[5] = (uint8_t)(file_size >> 24);
    hdr[10] = 54; hdr[14] = 40;
    hdr[18] = (uint8_t)(WA_SCREEN_W); hdr[19] = (uint8_t)(WA_SCREEN_W >> 8);
    hdr[22] = (uint8_t)(WA_SCREEN_H); hdr[23] = (uint8_t)(WA_SCREEN_H >> 8);
    hdr[26] = 1; hdr[28] = 24;
    hdr[34] = (uint8_t)(img_bytes); hdr[35] = (uint8_t)(img_bytes >> 8);
    hdr[36] = (uint8_t)(img_bytes >> 16); hdr[37] = (uint8_t)(img_bytes >> 24);
    fwrite(hdr, 1, 54, fp);
    uint8_t row[WA_SCREEN_W * 3];
    for (int y = WA_SCREEN_H - 1; y >= 0; y--) {
        for (int x = 0; x < WA_SCREEN_W; x++) {
            uint32_t c = g_argb[y * WA_SCREEN_W + x];
            row[x * 3 + 0] = (uint8_t)(c & 0xFFu);
            row[x * 3 + 1] = (uint8_t)((c >> 8) & 0xFFu);
            row[x * 3 + 2] = (uint8_t)((c >> 16) & 0xFFu);
        }
        fwrite(row, 1, sizeof(row), fp);
    }
    fclose(fp);
    return 0;
}

void wa_bgm_play(int track, int loop) {
    if (g_audio_ready) audio_music_play(track, loop);
}

void wa_bgm_stop(void) {
    if (g_audio_ready) audio_music_stop();
}

void wa_bgm_fadeout(int ms) {
    if (g_audio_ready) audio_music_fadeout(ms);
}

int wa_bgm_pos_ms(void) {
    return g_audio_ready ? audio_music_pos_ms() : -1;
}

/* The exe plays every PCM through one waveOut voice (0x425980 -> 0x4369f0): a new
 * one resets the last. #pmus plays it looping (0x425980(n, 1)). */
static void se_play(int pcm_id, int loops);
void wa_se_play_id(int pcm_id) { se_play(pcm_id, 1); }
void wa_se_loop_id(int pcm_id) { se_play(pcm_id, 0); }
void wa_se_stop(void) { if (g_audio_ready) audio_se_stop(); }
int  wa_se_remaining_ms(void) { return g_audio_ready ? audio_se_remaining_ms() : 0; }

static void se_play(int pcm_id, int loops) {
    if (!g_audio_ready) return;
    char name[32];
    snprintf(name, sizeof(name), "n2pcm%03d.wav", pcm_id);
    size_t sz = 0;
    uint8_t *wav = wa_pak_load("WAPCM.pak", name, &sz);
    if (!wav || sz <= 44) { free(wav); return; }
    /* Standard RIFF PCM WAV: find "data" chunk */
    size_t pos = 12;
    while (pos + 8 <= sz) {
        uint32_t csz = (uint32_t)wav[pos + 4] | ((uint32_t)wav[pos + 5] << 8) |
                       ((uint32_t)wav[pos + 6] << 16) | ((uint32_t)wav[pos + 7] << 24);
        if (memcmp(wav + pos, "data", 4) == 0 && pos + 8 + csz <= sz) {
            audio_se_load((const int16_t *)(wav + pos + 8), csz / 2u);
            audio_se_play(loops, 0);
            break;
        }
        pos += 8u + csz;
    }
    free(wav);
}

static uint8_t *scan_load_hdr(const char *pak, const char *name, uint32_t *count) {
    size_t sz = 0;
    uint8_t *b = wa_pak_load(pak, name, &sz);
    if (!b || sz < 8) { free(b); return NULL; }
    *count = (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
    if (4u + (size_t)*count * 4u > sz) { free(b); return NULL; }
    return b;
}

static int scan_write(const char *base, const char *suffix) {
    char path[1024];
    snprintf(path, sizeof(path), "%s%s", base, suffix);
    FILE *fp = fopen(path, "w");
    if (!fp) { fprintf(stderr, "[scan] cannot write %s\n", path); return -1; }
    wa_scan_report(fp);
    fclose(fp);
    fprintf(stderr, "[scan] wrote %s\n", path);
    return 0;
}

/* --scan <out-prefix> [policy]: headless auto-play + full sweep, gap tables as TSV. */
static int run_scan(const char *out, int policy) {
    g_wa_scan = 1;
    g_wa_scan_policy = policy;

    /* 1. Play from New Game, choices by policy, until the VM halts. */
    wa_scan_reset();
    wa_scan_begin_entry(2000000);
    int rc = wa_eve_run_new_game();
    fprintf(stderr, "[scan] play: rc=%d stopped at eve=%d blk=%d mes=%d/%d\n", rc,
            g_wa_state.eve_id, g_wa_state.eve_blk, g_wa_state.cur_mes, g_wa_state.cur_block);
    wa_scan_note("scan", "play-end");
    scan_write(out, "_play.tsv");

    /* 2. Every MES block on its own (text commands, escapes, assets). */
    wa_scan_reset();
    int nmes = 0, nblk = 0;
    for (int id = 0; id < 1000; id++) {
        char name[32];
        snprintf(name, sizeof(name), "n2mes%03d.mes", id);
        uint32_t cnt = 0;
        uint8_t *b = scan_load_hdr("WAMES.pak", name, &cnt);
        if (!b) continue;
        free(b);
        nmes++;
        for (uint32_t k = 0; k < cnt; k++) {
            wa_state_reset();
            wa_sysui_apply_profile();
            wa_script_reset_view();
            g_wa_state.cur_mes = id;
            g_wa_state.cur_block = (int)k;
            g_wa_state.eve_id = -1;
            g_wa_state.eve_blk = -1;
            wa_script_run_mes_ex(id, (int)k, 0, 0);
            nblk++;
        }
    }
    fprintf(stderr, "[scan] mes sweep: %d files, %d blocks\n", nmes, nblk);
    scan_write(out, "_mes.tsv");

    /* 3. Every EVE block as an entry point (MES blocks not run; bounded steps). */
    wa_scan_reset();
    g_wa_scan_skip_mes = 1;
    int neve = 0, neblk = 0;
    for (int id = 0; id < 1000; id++) {
        char name[32];
        snprintf(name, sizeof(name), "n2eve%03d.eve", id);
        uint32_t cnt = 0;
        uint8_t *b = scan_load_hdr("WAEVE.pak", name, &cnt);
        if (!b) continue;
        free(b);
        neve++;
        for (uint32_t k = 0; k < cnt; k++) {
            wa_state_reset();
            wa_sysui_apply_profile();
            g_wa_state.eve_id = id;
            g_wa_state.eve_slot = 0;
            g_wa_state.eve_blk = (int)k;
            g_wa_state.eve_ip = 0;
            g_wa_state.cur_mes = 0;
            wa_scan_begin_entry(5000);
            wa_eve_run(0);
            neblk++;
        }
    }
    g_wa_scan_skip_mes = 0;
    fprintf(stderr, "[scan] eve sweep: %d files, %d blocks\n", neve, neblk);
    scan_write(out, "_eve.tsv");
    g_wa_scan = 0;
    return 0;
}

int main(int argc, char **argv) {
    const char *game_dir = ".";
    const char *cue_path = NULL;
    const char *font_path = NULL;
    const char *dump_title_bmp = NULL;
    const char *dump_logo_bmp = NULL;
    const char *dump_ending_dir = NULL;
    const char *dump_demo_dir = NULL;
    const char *dump_scene_bmp = NULL;
    const char *dump_prologue_bmp = NULL;
    const char *dump_save0_bmp = NULL;
    const char *dump_op_dir = NULL;
    const char *dump_sysui_what = NULL, *dump_sysui_bmp = NULL;
    const char *dump_schedule_bmp = NULL, *dump_map_bmp = NULL, *dump_panel_bmp = NULL;
    int selftest_argi = -1, selftest_eve = 0;
    int dump_scene_mes = 10, dump_scene_blk = 1, dump_scene_waits = 2;
    const char *scan_out = NULL;
    int scan_policy = 0;

#ifdef __SWITCH__
    game_dir = "sdmc:/switch/whitealbum-nx";
#endif

    for (int i = 1; i < argc; i++) {
        if ((strcmp(argv[i], "--dir") == 0 || strcmp(argv[i], "-d") == 0) && i + 1 < argc) {
            game_dir = argv[++i];
        } else if (strcmp(argv[i], "--cue") == 0 && i + 1 < argc) {
            cue_path = argv[++i];
        } else if (strcmp(argv[i], "--font") == 0 && i + 1 < argc) {
            font_path = argv[++i];
        } else if (strcmp(argv[i], "--dump-scene") == 0 && i + 4 < argc) {
            dump_scene_mes   = atoi(argv[++i]);
            dump_scene_blk   = atoi(argv[++i]);
            dump_scene_waits = atoi(argv[++i]);
            dump_scene_bmp   = argv[++i];
            g_headless = 1;
        } else if (strcmp(argv[i], "--scan") == 0 && i + 1 < argc) {
            scan_out = argv[++i];
            if (i + 1 < argc && argv[i + 1][0] != '-') scan_policy = atoi(argv[++i]);
            else if (i + 1 < argc && strcmp(argv[i + 1], "-1") == 0) scan_policy = atoi(argv[++i]);
            g_headless = 1;
        } else if (strcmp(argv[i], "--headless") == 0) {
            g_headless = 1;
        } else if (strcmp(argv[i], "--dump-title") == 0 && i + 1 < argc) {
            dump_title_bmp = argv[++i];
            g_headless = 1;
        } else if (strcmp(argv[i], "--dump-logo") == 0 && i + 1 < argc) {
            dump_logo_bmp = argv[++i];
            g_headless = 1;
        } else if (strcmp(argv[i], "--dump-prologue") == 0 && i + 1 < argc) {
            dump_prologue_bmp = argv[++i];
            g_headless = 1;
        } else if (strcmp(argv[i], "--dump-save0") == 0 && i + 1 < argc) {
            dump_save0_bmp = argv[++i];
            g_headless = 1;
        } else if (strcmp(argv[i], "--eve-selftest") == 0 && i + 3 < argc) {
            /* --eve-selftest <in.bin> <out.bin> <dword> [dword...]: one synthetic EVE block */
            selftest_argi = i;
            selftest_eve = 1;
            g_headless = 1;
            break;
        } else if (strcmp(argv[i], "--x86-selftest") == 0 && i + 3 < argc) {
            /* --x86-selftest <in.bin> <out.bin> <fn> [args...]: differential test of lifted code */
            selftest_argi = i;
            g_headless = 1;
            break;
        } else if (strcmp(argv[i], "--dump-demo") == 0 && i + 1 < argc) {
            /* --dump-demo <dir>: the map and schedule demos (EVE 0x3e9 / 0x3ea) on a stepped clock */
            dump_demo_dir = argv[++i];
        } else if (strcmp(argv[i], "--dump-ending") == 0 && i + 1 < argc) {
            /* --dump-ending <dir>: the ending on a stepped clock, a picture every 2 s */
            dump_ending_dir = argv[++i];
            g_headless = 1;
        } else if (strcmp(argv[i], "--dump-panel") == 0 && i + 1 < argc) {
            dump_panel_bmp = argv[++i];
            g_headless = 1;
        } else if (strcmp(argv[i], "--dump-map") == 0 && i + 1 < argc) {
            dump_map_bmp = argv[++i];
            g_headless = 1;
        } else if (strcmp(argv[i], "--dump-schedule") == 0 && i + 1 < argc) {
            dump_schedule_bmp = argv[++i];
            g_headless = 1;
        } else if (strcmp(argv[i], "--dump-sysui") == 0 && i + 2 < argc) {
            dump_sysui_what = argv[++i];
            dump_sysui_bmp  = argv[++i];
            g_headless = 1;
        } else if (strcmp(argv[i], "--dump-op-check") == 0 && i + 1 < argc) {
            dump_op_dir = argv[++i];
            g_headless = 1;
        }
    }

    g_wa_game_dir = game_dir;
    g_argb = (uint32_t *)calloc(WA_SCREEN_W * WA_SCREEN_H, sizeof(uint32_t));
    wa_state_reset();
    wa_gfx_init();
    wa_font_init(font_path);
    wa_script_init();

    char err[256] = { 0 };
    if (try_load_exe_from_dir(game_dir, err, sizeof(err)) != 0) {
        fprintf(stderr, "[WA-PORT] %s\n", err);
    } else {
        fprintf(stderr, "[WA-PORT] Verified WhiteAlb.exe Ver.%d.%02d (.data: %u B @ 0x%08x)\n",
                (int)g_wa_exe_version / 100, (int)g_wa_exe_version % 100,
                g_wa_exe_data_size, g_wa_exe_data_va);
        /* 0x436f30 mixes the time of day into every draw: seed from the clock, or
         * WA_SCAN_SEED for a reproducible scan; self-tests keep the fixed seed. */
        if (selftest_argi < 0) {
            const char *seed = getenv("WA_SCAN_SEED");
            if (scan_out) wa_x86_srand(seed ? (uint32_t)strtoul(seed, NULL, 0) : 1u);
            else if (!g_headless) wa_x86_srand_clock();
        }
        if (wa_global_load() == 0)
            fprintf(stderr, "[WA-PORT] WAsav99.sav: %u clear(s)\n", wa_x86_rd(0x46fe44u, 4));
    }

    if (selftest_argi >= 0 && selftest_eve) {
        uint32_t code[64];
        int n = 0;
        for (int k = selftest_argi + 3; k < argc && n < 64; k++) code[n++] = (uint32_t)strtoul(argv[k], NULL, 0);
        return wa_eve_selftest(argv[selftest_argi + 1], argv[selftest_argi + 2], code, n) ? 1 : 0;
    }
    if (selftest_argi >= 0) {
        int i = selftest_argi, n = 0;
        int32_t a[5] = {0};
        for (int k = i + 4; k < argc && n < 5; k++) a[n++] = (int32_t)strtol(argv[k], NULL, 0);
        return wa_x86_selftest(argv[i + 1], argv[i + 2], (uint32_t)strtoul(argv[i + 3], NULL, 0), n, a) ? 1 : 0;
    }

    wa_fx_init();   /* the exe's weather code: needs the exe loaded */
    if (dump_ending_dir) {
        g_vclock = 1;
        wa_ending_set_shots(dump_ending_dir);
        wa_run_ending(0);
        g_vclock = 0;
    }
    if (dump_demo_dir) {
        g_vclock = 1;
        g_demo_shot_dir = dump_demo_dir;
        wa_state_reset();
        wa_state_sync_to_raw();
        wa_gfx_load_c16("WASYS1.pak", "n2pal000.c16", 0);
        wa_gfx_load_c16("WASYS1.pak", "n2mw000.c16", 1);
        wa_gfx_pal_commit();
        for (int n = 0; n < 6; n++) fprintf(stderr, "map demo %d: place %d\n", n, wa_map_demo(n));
        wa_schedule_demo(0);
        fprintf(stderr, "schedule demo: day %d types", (int)wa_x86_rd(0x47198cu, 4));
        for (int d = 9; d <= 15; d++) fprintf(stderr, " %d", (int)wa_x86_rd(0x47199cu + 4u * (uint32_t)d, 4));
        fprintf(stderr, "\n");
        g_demo_shot_dir = NULL;
        g_vclock = 0;
        return 0;
    }
    if (dump_logo_bmp) {
        size_t sz = 0;
        uint8_t *grp = wa_pak_load("LEAFLOGO.pak", "leaflogo.grp", &sz);
        if (grp) {
            wa_gfx_clear(15);
            wa_gfx_load_c16("LEAFLOGO.pak", "leaflogo.c16", 1);
            int w = (int)grp[0] | ((int)grp[1] << 8);
            int h = (int)grp[2] | ((int)grp[3] << 8);
            wa_gfx_blit_grp(grp, sz, (WA_SCREEN_W - w) / 2, (WA_SCREEN_H - h) / 2, -1);
            wa_save_screenshot_bmp(dump_logo_bmp);
            free(grp);
        }
    }

    if (dump_title_bmp) {
        size_t bg_sz = 0, btn_sz = 0;
        uint8_t *bg = wa_pak_load("WATIT.pak", "n2tit000.gad", &bg_sz);
        uint8_t *btn = wa_pak_load("WATIT.pak", "n2tit001.gad", &btn_sz);
        if (bg && btn) {
            wa_gfx_clear(0);
            wa_gfx_load_c16("WATIT.pak", "n2tit000.c16", 0);
            wa_gfx_load_c16("WATIT.pak", "n2tit001.c16", 1);
            wa_gfx_blit_gad(bg, bg_sz, 0, 0, 0, -1);
            for (int i = 0; i < 5; i++)
                wa_gfx_blit_gad(btn, btn_sz, (uint32_t)(i * 2 + (i == 0 ? 1 : 0)),
                                178, 240 + i * 42, -1);
            wa_save_screenshot_bmp(dump_title_bmp);
        }
        free(bg);
        free(btn);
    }

    if (dump_prologue_bmp) {
        wa_state_reset();
        wa_eve_run(2);
        wa_save_screenshot_bmp(dump_prologue_bmp);
    }

    if (dump_save0_bmp) {
        if (wa_load_slot(game_dir, 0) == 0) {
            wa_eve_run(2);
            wa_save_screenshot_bmp(dump_save0_bmp);
        }
    }

    if (dump_panel_bmp) {
        if (wa_load_slot(game_dir, 0) == 0) {
            wa_eve_run(2);
            wa_panel_set(1, 1);
            wa_tpanel_set(1);
            wa_save_screenshot_bmp(dump_panel_bmp);
        }
    }

    if (dump_map_bmp) {
        if (wa_load_slot(game_dir, 0) == 0) wa_map_dump(dump_map_bmp);
    }

    if (dump_schedule_bmp) {
        if (wa_load_slot(game_dir, 0) == 0) wa_schedule_dump(dump_schedule_bmp);
    }

    if (dump_sysui_bmp) {
        if (wa_sysui_dump(dump_sysui_what, dump_sysui_bmp) != 0)
            fprintf(stderr, "[WA-PORT] unknown --dump-sysui screen '%s'\n", dump_sysui_what);
    }

    if (scan_out) run_scan(scan_out, scan_policy);

    if (dump_scene_bmp) {
        wa_script_run_mes(dump_scene_mes, dump_scene_blk, dump_scene_waits);
        wa_save_screenshot_bmp(dump_scene_bmp);
    }

    if (dump_op_dir) {
        static const struct { const char *fn; int id; int y_off; int with_gad; } k_checks[] = {
            { "op_18.bmp",     18,    0, 0 },
            { "op_05.bmp",      5,    0, 0 },
            { "op_17.bmp",     17, -240, 0 },
            { "op_21_gad.bmp", 21,    0, 1 },
            { "op_20.bmp",     20, -480, 0 }
        };
        size_t gsz = 0;
        uint8_t *gad = wa_pak_load("WAOP.pak", "n2opa000.gad", &gsz);
        for (int i = 0; i < 5; i++) {
            char gn[32], cn[32], outp[1024];
            snprintf(gn, sizeof(gn), "n2op%03d.grp", k_checks[i].id);
            snprintf(cn, sizeof(cn), "n2op%03d.c16", k_checks[i].id);
            snprintf(outp, sizeof(outp), "%s/%s", dump_op_dir, k_checks[i].fn);
            size_t sz = 0;
            uint8_t *grp = wa_pak_load("WAOP.pak", gn, &sz);
            if (grp) {
                wa_gfx_clear(0);
                wa_gfx_load_c16("WAOP.pak", cn, 1);
                wa_gfx_blit_grp(grp, sz, 0, k_checks[i].y_off, -1);
                if (k_checks[i].with_gad && gad) {
                    wa_gfx_blit_gad(gad, gsz, 12, 240, 64, -1);
                }
                wa_save_screenshot_bmp(outp);
                free(grp);
            }
        }
        free(gad);
    }

    if (g_headless) {
        wa_script_shutdown();
        wa_font_quit();
        free(g_argb);
        return g_wa_exe_version != WA_VER_NONE ? 0 : 1;
    }

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) {
        fprintf(stderr, "[WA-PORT] SDL_Init failed: %s\n", SDL_GetError());
        free(g_argb);
        return 1;
    }

    if (audio_init(game_dir) == 0) {
        g_audio_ready = 1;
        char auto_cue[1024];
        if (!cue_path) {
            static const char *cue_names[] = { "WHITEALBUM.CUE", "WhiteAlbum.cue", "whitealbum.cue", "White Album (Japan).cue", NULL };
            for (int i = 0; cue_names[i]; i++) {
                snprintf(auto_cue, sizeof(auto_cue), "%s/%s", game_dir, cue_names[i]);
                FILE *tf = fopen(auto_cue, "rb");
                if (tf) { fclose(tf); cue_path = auto_cue; break; }
            }
        }
        if (cue_path && disc_open(&g_disc, cue_path) == 0) {
            g_has_disc = 1;
            audio_use_disc(&g_disc);
        }
    }

    g_win = SDL_CreateWindow(
        "WHITE ALBUM (1998) - Ver.2.01 Decomp",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WA_SCREEN_W, WA_SCREEN_H, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    g_ren = SDL_CreateRenderer(g_win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_RenderSetLogicalSize(g_ren, WA_SCREEN_W, WA_SCREEN_H);
    g_tex = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_ARGB8888,
                              SDL_TEXTUREACCESS_STREAMING,
                              WA_SCREEN_W, WA_SCREEN_H);

    /* Main interactive loop (matches 0x00423c7d -> 0x00423cb0 -> 0x00423d46):
     * Leaf Logo -> Opening -> Title Screen -> Game / Album / Extras / Debug */
    wa_run_leaf_logo();
    if (!g_quit) wa_run_opening();
    while (!g_quit) {
        int dbg_mes = 10, dbg_blk = 1;
        WaDebugCmd cmd = debug_menu_take_cmd(&dbg_mes, &dbg_blk);
        if (cmd == WA_DBG_CMD_JUMP_SCRIPT) {
            wa_script_run_mes(dbg_mes, dbg_blk, 0);
            continue;
        } else if (cmd == WA_DBG_CMD_OPENING) {
            wa_run_opening();
            continue;
        } else if (cmd == WA_DBG_CMD_ALBUM) {
            wa_run_album();
            continue;
        } else if (cmd == WA_DBG_CMD_SOUND_MODE) {
            wa_run_sound_mode();
            continue;
        } else if (cmd == WA_DBG_CMD_STAFF_ROLL) {
            wa_run_staff_roll();
            continue;
        }

        /* In-game ロードする unwinds the running script, then resumes the chosen slot here. */
        int pending = wa_script_take_pending_load();
        if (pending >= 0) {
            wa_script_reset_view();
            if (wa_load_slot(game_dir, pending) == 0 && wa_eve_resume_loaded() < 0) break;
            continue;
        }

        wa_script_reset_view();
        /* Title items (WATIT.pak:n2tit001): 最初から始める / 続きから始める /
         * しおりの初期化 / 思い出のアルバム / 終了 */
        int sel = wa_run_title();
        if (sel < 0 || sel == 4) break; /* 終了 */
        if (sel == 0) {
            int slot = wa_sysui_new_game();
            if (slot >= 0) wa_script_sys_palette();   /* 0x423ead */
            if (slot == -2) break;
            if (slot >= 0) {
                int rc = wa_eve_run_new_game();
                if (rc < 0) break;
            }
        } else if (sel == 1) {
            int slot = wa_sysui_pick_load();
            if (slot == -2) break;
            if (slot >= 0 && wa_load_slot(game_dir, slot) == 0) {
                wa_script_sys_palette();   /* 0x423ead */
                int rc = wa_eve_resume_loaded();
                if (rc < 0) break;
            }
        } else if (sel == 2) {
            if (wa_sysui_init_saves() == -2) break;
        } else if (sel == 3) {
            wa_run_album();
        } else if (sel == 5) {
            wa_run_opening();
        }
    }

    wa_script_shutdown();
    wa_fx_shutdown();
    wa_font_quit();

    if (g_has_disc) disc_close(&g_disc);
    if (g_audio_ready) audio_quit();
    free(g_argb);
    SDL_DestroyTexture(g_tex);
    SDL_DestroyRenderer(g_ren);
    SDL_DestroyWindow(g_win);
#ifdef __SWITCH__
    if (g_pad) {
        SDL_GameControllerClose(g_pad);
        g_pad = NULL;
    }
#endif
    SDL_Quit();
    return 0;
}
