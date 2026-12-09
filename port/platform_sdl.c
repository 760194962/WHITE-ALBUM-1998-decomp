#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __SWITCH__
#include <switch.h>
#endif

#include "audio.h"
#include "debug_menu.h"
#include "disc.h"
#include "exe_data.h"
#include "wa.h"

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
    static const char *names[] = { "WhiteAlb.org", "WhiteAlb.exe", "WHITEALB.EXE", NULL };
    for (int i = 0; names[i]; i++) {
        char path[1024];
        snprintf(path, sizeof(path), "%s/%s", dir, names[i]);
        size_t len = 0;
        uint8_t *buf = read_whole_file(path, &len);
        if (!buf) continue;
        int rc = exe_data_load(buf, len, err, errlen);
        free(buf);
        if (rc == 0) return 0;
    }
    snprintf(err, errlen, "WhiteAlb.org / WhiteAlb.exe not found in %s", dir);
    return -1;
}

int main(int argc, char **argv) {
    const char *game_dir = ".";
    int headless = 0;

#ifdef __SWITCH__
    game_dir = "sdmc:/switch/white-album";
#endif

    for (int i = 1; i < argc; i++) {
        if ((strcmp(argv[i], "--dir") == 0 || strcmp(argv[i], "-d") == 0) && i + 1 < argc) {
            game_dir = argv[++i];
        } else if (strcmp(argv[i], "--headless") == 0) {
            headless = 1;
        }
    }

    char err[256] = { 0 };
    if (try_load_exe_from_dir(game_dir, err, sizeof(err)) != 0) {
        fprintf(stderr, "[WA-PORT] %s\n", err);
    } else {
        fprintf(stderr, "[WA-PORT] Verified WhiteAlb.exe Ver.%d.%02d (.data loaded: %u bytes @ 0x%08x)\n",
                (int)g_wa_exe_version / 100, (int)g_wa_exe_version % 100,
                g_wa_exe_data_size, g_wa_exe_data_va);
    }

    /* Smoke-test LEAFLOGO.pak palette load (Phase 1 verification) */
    WaPalEntry pal[256];
    memset(pal, 0, sizeof(pal));
    size_t c16_len = 0;
    uint32_t c16_comp = 0;
    uint8_t *c16 = wa_pak_load_raw(game_dir, "LEAFLOGO.pak", "leaflogo.c16", &c16_len, &c16_comp);
    int ncolors = 0;
    if (c16) {
        ncolors = wa_c16_apply(c16, c16_len, pal);
        fprintf(stderr, "[WA-PORT] Loaded LEAFLOGO.pak:leaflogo.c16 (%zu B, comp=%u, %d colors)\n",
                c16_len, c16_comp, ncolors);
        free(c16);
    }

    if (headless) {
        return g_wa_exe_version != WA_VER_NONE ? 0 : 1;
    }

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) {
        fprintf(stderr, "[WA-PORT] SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *win = SDL_CreateWindow(
        "WHITE ALBUM (1998) - Phase 1 Skeleton",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WA_SCREEN_W, WA_SCREEN_H, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_RenderSetLogicalSize(ren, WA_SCREEN_W, WA_SCREEN_H);
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888,
                                         SDL_TEXTUREACCESS_STREAMING,
                                         WA_SCREEN_W, WA_SCREEN_H);

    uint32_t *fb = (uint32_t *)calloc(WA_SCREEN_W * WA_SCREEN_H, sizeof(uint32_t));
    int running = 1;

    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) {
                running = 0;
            } else if (ev.type == SDL_KEYDOWN) {
                if (ev.key.keysym.sym == SDLK_ESCAPE) running = 0;
                else if (ev.key.keysym.sym == SDLK_F9) debug_menu_toggle();
                else if (debug_menu_is_open()) {
                    if (ev.key.keysym.sym == SDLK_UP) debug_menu_input(0);
                    else if (ev.key.keysym.sym == SDLK_DOWN) debug_menu_input(1);
                }
            }
        }

        const Uint8 *ks = SDL_GetKeyboardState(NULL);
        debug_set_force_skip(ks[SDL_SCANCODE_LCTRL] || ks[SDL_SCANCODE_RCTRL]);

        /* Render LeafLogo palette swatches as Phase 1 visual confirmation */
        memset(fb, 0, WA_SCREEN_W * WA_SCREEN_H * sizeof(uint32_t));
        for (int i = 0; i < (ncolors > 0 ? ncolors : 16); i++) {
            uint32_t col = 0xFF000000u | ((uint32_t)pal[i].r << 16) |
                           ((uint32_t)pal[i].g << 8) | (uint32_t)pal[i].b;
            int x0 = 40 + (i % 8) * 70;
            int y0 = 160 + (i / 8) * 70;
            for (int y = y0; y < y0 + 56; y++)
                for (int x = x0; x < x0 + 56; x++)
                    fb[y * WA_SCREEN_W + x] = col;
        }
        debug_menu_draw(fb, WA_SCREEN_W, WA_SCREEN_H);

        SDL_UpdateTexture(tex, NULL, fb, WA_SCREEN_W * (int)sizeof(uint32_t));
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, NULL, NULL);
        SDL_RenderPresent(ren);
        SDL_Delay(16);
    }

    free(fb);
    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
