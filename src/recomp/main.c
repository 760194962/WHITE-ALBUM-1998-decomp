#define SDL_MAIN_HANDLED
#ifdef __SWITCH__
#include <switch.h>
#endif
/* white-album-recomp: WhiteAlb.exe Ver.2.01 itself, recompiled to C
 * (src/recomp/wa_exe.c), on the Windows of src/recomp/win32.c.
 *
 *   white-album-recomp --dir <game directory> [--save <dir>] [--font <ttf>] [--scale n]
 *
 * The game directory is only read. Saves, the settings the game keeps in the
 * registry and every file the game writes go to the save directory
 * (default: wa-save next to the working directory). */
#include "recomp_rt.h"
#include "recomp.h"
#include "audio.h"
#include "disc.h"
#include "exe_data.h"
#include "font.h"

#include <SDL.h>
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static jmp_buf g_exit_jmp;
static uint32_t g_exit_code;

void rc_exit(uint32_t code) {
    g_exit_code = code;
    longjmp(g_exit_jmp, 1);
}

static uint8_t *read_file(const char *path, size_t *len) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *b = (uint8_t *)malloc((size_t)n);
    if (b && fread(b, 1, (size_t)n, f) != (size_t)n) { free(b); b = NULL; }
    fclose(f);
    *len = (size_t)n;
    return b;
}

static Disc g_disc;

/* The game cannot start: say why. On the Switch nobody sees stderr, and leaving at once looks
 * like a crash, so the text stays on libnx's console until + is pressed. */
static int cannot_start(const char *why, const char *dir) {
    fprintf(stderr, "white-album-recomp: %s\n", why);
#ifdef __SWITCH__
    PadState pad;
    consoleInit(NULL);
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&pad);
    printf("\n  WHITE ALBUM cannot start\n\n  %s\n\n", why);
    printf("  Game folder: %s\n", dir);
    printf("  It needs WhiteAlb.exe (Ver.2.01) and the game's .pak files.\n\n  Press + to exit.\n");
    while (appletMainLoop()) {
        padUpdate(&pad);
        if (padGetButtonsDown(&pad) & HidNpadButton_Plus) break;
        consoleUpdate(NULL);
    }
    consoleExit(NULL);
#else
    (void)dir;
#endif
    return 1;
}

/* RC_TRACE: where the program is, every two seconds */
static int watchdog(void *ud) {
    (void)ud;
    for (;;) {
        SDL_Delay(2000);
        fprintf(stderr, "[watch] in 0x%06x, esp %08x, stack:", (unsigned)x86_fn, (unsigned)esp);
        for (uint32_t a = esp; a < RC_STK_TOP - 64u && a < esp + 0x400u; a += 4) {
            uint32_t v = RD(a, 4);
            if (v > 0x401000u && v < 0x43a000u) fprintf(stderr, " %06x", (unsigned)v);
        }
        fprintf(stderr, "\n[watch] eax %08x ecx %08x edx %08x ebx %08x esi %08x edi %08x ebp %08x\n",
                (unsigned)eax, (unsigned)ecx, (unsigned)edx, (unsigned)ebx, (unsigned)esi, (unsigned)edi, (unsigned)ebp);
    }
    return 0;
}

int main(int argc, char **argv) {
    const char *dir = ".", *save = "wa-save", *font = NULL;
    int scale = 1;
#ifdef __SWITCH__
    dir = "sdmc:/switch/whitealbum-nx";   /* the game files go here; saves in its save folder */
    save = "sdmc:/switch/whitealbum-nx/save";
#endif
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--dir") && i + 1 < argc) dir = argv[++i];
        else if (!strcmp(argv[i], "--save") && i + 1 < argc) save = argv[++i];
        else if (!strcmp(argv[i], "--font") && i + 1 < argc) font = argv[++i];
        else if (!strcmp(argv[i], "--scale") && i + 1 < argc) scale = atoi(argv[++i]);
    }
    if (scale < 1) scale = 1;

    static const char *names[] = { "WhiteAlb.org", "WhiteAlb.exe", "WHITEALB.EXE", NULL };
    char err[256] = "WhiteAlb.exe not found";
    int ok = 0;
    for (int i = 0; names[i] && !ok; i++) {
        char p[1100];
        size_t len = 0;
        snprintf(p, sizeof p, "%s/%s", dir, names[i]);
        uint8_t *pe = read_file(p, &len);
        if (!pe) continue;
        if (exe_data_load(pe, len, err, sizeof err) == 0) {
            if (g_wa_exe_version != WA_VER_201) snprintf(err, sizeof err, "%s is another version", names[i]);
            else if (rc_load_image(pe, len, err, sizeof err) == 0) ok = 1;
        }
        free(pe);
    }
    if (!ok) {
        char why[300];
        snprintf(why, sizeof why, "%s (Ver.2.01 is needed)", err);
        return cannot_start(why, dir);
    }

    SDL_SetMainReady();
    if (rc_win32_init(dir, save, scale) != 0) {
        char why[300];
        snprintf(why, sizeof why, "SDL: %s", SDL_GetError());
        rc_win32_quit();   /* the console needs the screen */
        return cannot_start(why, dir);
    }
    if (!font || !*font) {   /* a font the user put next to the game (Switch has no MS Gothic of its own) */
        static const char *own[] = { "msgothic.ttc", "MSGOTHIC.TTC", "font.ttc", "font.ttf", NULL };
        static char fp[1100];
        for (int i = 0; own[i]; i++) {
            FILE *t_ = NULL; snprintf(fp, sizeof fp, "%s/%s", dir, own[i]);
            if ((t_ = fopen(fp, "rb"))) { fclose(t_); font = fp; break; }
        }
    }
    wa_font_init(font);
    if (getenv("RC_TRACE")) SDL_CreateThread(watchdog, "watch", NULL);
    if (audio_init(dir) == 0) {
        static const char *cues[] = { "WHITEALBUM.CUE", "WhiteAlbum.cue", "whitealbum.cue", "White Album (Japan).cue", NULL };
        for (int i = 0; cues[i]; i++) {
            char p[1100];
            snprintf(p, sizeof p, "%s/%s", dir, cues[i]);
            if (disc_open(&g_disc, p) == 0) { audio_use_disc(&g_disc); break; }
        }
    }

    if (setjmp(g_exit_jmp) == 0) {
        WR(0x00100000u, 4, 0xffffffffu);   /* TEB: no exception handler yet */
        WR(0x00100018u, 4, 0x00100000u);   /* its own address */
        esp = RC_STK_TOP - 64u;
        PUSH(0u);   /* the entry point's return address */
        x86_dispatch(RC_ENTRY);
    }
    audio_quit();
    rc_win32_quit();
    return (int)g_exit_code;
}
