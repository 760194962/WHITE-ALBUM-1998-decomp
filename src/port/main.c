#define SDL_MAIN_HANDLED
#ifdef __SWITCH__
#include <switch.h>
#endif
/* white-album: the game of WhiteAlb.exe Ver.2.01, compiled from the C of decomp/,
 * on the Windows of src/port/win32.c.
 *
 *   white-album --dir <game directory> [--save <dir>] [--font <ttf>] [--scale n]
 *
 * The game directory is only read. Saves, the settings the game keeps in the
 * registry and every file the game writes go to the save directory
 * (default: wa-save next to the working directory). */
#include "port.h"
#include "audio.h"
#include "disc.h"
#include "font.h"

#include <SDL.h>
#include <dirent.h>
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define NO_HOOK __attribute__((no_instrument_function))

void *rc_stack[RC_DEPTH];
int   rc_depth;

/* GCC calls these at both ends of every function of decomp/ */
void NO_HOOK __cyg_profile_func_enter(void *fn, void *from) {
    (void)from;
    if (rc_depth < RC_DEPTH) rc_stack[rc_depth] = fn;
    rc_depth++;
}
void NO_HOOK __cyg_profile_func_exit(void *fn, void *from) {
    (void)fn; (void)from;
    if (rc_depth > 0) rc_depth--;
}

static jmp_buf g_exit_jmp;
static int g_exit_code;

void w32_exit(int code) {
    g_exit_code = code;
    longjmp(g_exit_jmp, 1);
}

static Disc g_disc;

/* The game cannot start: say why. On the Switch nobody sees stderr, and leaving at once looks
 * like a crash, so the text stays on libnx's console until + is pressed. */
static int cannot_start(const char *why, const char *dir) {
    fprintf(stderr, "white-album: %s\n", why);
#ifdef __SWITCH__
    PadState pad;
    consoleInit(NULL);
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&pad);
    printf("\n  WHITE ALBUM cannot start\n\n  %s\n\n", why);
    printf("  Game folder: %s\n", dir);
    printf("  It needs the .pak files of the game.\n\n  Press + to exit.\n");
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

static int has_file(const char *dir, const char *name) {   /* upper or lower case */
    DIR *d = opendir(dir);
    struct dirent *e;
    int found = 0;
    if (!d) return 0;
    while (!found && (e = readdir(d))) found = !strcasecmp(e->d_name, name);
    closedir(d);
    return found;
}

/* RC_TRACE: which functions are running, every two seconds (addr2line gives their names) */
static int watchdog(void *ud) {
    (void)ud;
    for (;;) {
        SDL_Delay(2000);
        fprintf(stderr, "[watch]");
        for (int i = 0; i < rc_depth && i < RC_DEPTH; i++) fprintf(stderr, " %p", rc_stack[i]);
        fprintf(stderr, "\n");
    }
    return 0;
}

int wa_run(void);   /* vars.c: the WinMain of the game */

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

    static const char *const need[] = { "WASYS1.pak", "WAMES.pak", "WABG.pak", "WACH.pak" };
    for (size_t i = 0; i < sizeof need / sizeof *need; i++)
        if (!has_file(dir, need[i])) {
            char why[300];
            snprintf(why, sizeof why, "%s not found", need[i]);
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

    if (setjmp(g_exit_jmp) == 0) g_exit_code = wa_run();
    audio_quit();
    rc_win32_quit();
    return g_exit_code;
}
