/* Windows for the game's own source (decomp/): every function it calls, done the way Windows 95/98
 * does them, on SDL2.  Nothing is shortened for the game's sake: when the game relies on a Windows
 * behaviour (SetWindowPos sending WM_SIZE at once, WM_PAINT coming when the queue is empty,
 * DIB_PAL_COLORS going through the selected palette), that behaviour is what is written here. */
#include <windows.h>
#include <mmsystem.h>
#undef exit
#include "port.h"
#include "audio.h"
#include "font.h"
#include "overlay.h"

#include <SDL.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>
#include <time.h>
#ifdef _WIN32
#include <direct.h>
#define rc_mkdir(p) _mkdir(p)
#else
#include <strings.h>
#define rc_mkdir(p) mkdir((p), 0755)
#endif

/* ---- memory: a block is zeroed and has some slack behind it, as a Windows heap block has.
 * The handle stays when the block grows, and what is no handle is left alone: the game has
 * places that unlock or free the address of a handle in place of the handle. ---- */
#define SLACK 64
#define BLOCK 0x4b4c4231u
typedef struct { uint32_t magic; DWORD size; void *data; } Block;
static Block *block(HGLOBAL p) { return p && ((Block *)p)->magic == BLOCK ? (Block *)p : NULL; }
HGLOBAL w32_GlobalAlloc(UINT how, DWORD n) {
    Block *b = (Block *)calloc(1, sizeof *b);
    (void)how;
    if (b) b->data = calloc(1, (size_t)n + SLACK);
    if (!b || !b->data) { fprintf(stderr, "[port] no memory (%u bytes)\n", n); free(b); return NULL; }
    b->magic = BLOCK;
    b->size = n;
    return b;
}
HGLOBAL w32_GlobalFree(HGLOBAL p) {
    Block *b = block(p);
    if (!b) return p;
    b->magic = 0;
    free(b->data);
    free(b);
    return NULL;
}
HGLOBAL w32_GlobalReAlloc(HGLOBAL p, DWORD n, UINT how) {
    Block *b = block(p);
    void *d = b ? realloc(b->data, (size_t)n + SLACK) : NULL;
    (void)how;
    if (!d) return NULL;
    if (n > b->size) memset((char *)d + b->size, 0, (size_t)(n - b->size) + SLACK);
    b->data = d;
    b->size = n;
    return p;
}
LPVOID w32_GlobalLock(HGLOBAL p) { Block *b = block(p); return b ? b->data : p; }
BOOL w32_GlobalUnlock(HGLOBAL p) { (void)p; return 0; }
LPVOID w32_LockResource(HGLOBAL p) { return p; }
BOOL w32_FreeResource(HGLOBAL p) { (void)p; return 0; }
int w32_lstrlen(LPCSTR p) { return p ? (int)strlen(p) : 0; }

/* ---- handles ---- */
enum { H_NONE, H_FONT, H_PAL, H_SEM, H_FILE };
typedef struct { int type; int font_h; uint32_t pal[256]; int npal; FILE *fp; char *save_to; } HObj;
#define NH 256
static HObj g_h[NH];
static HObj *h_new(int type) {
    for (int i = 1; i < NH; i++) if (g_h[i].type == H_NONE) { memset(&g_h[i], 0, sizeof g_h[i]); g_h[i].type = type; return &g_h[i]; }
    return NULL;
}
static HObj *h_get(const void *h, int type) {
    for (int i = 1; i < NH; i++) if (h == &g_h[i]) return g_h[i].type == type ? &g_h[i] : NULL;
    return NULL;
}
static HObj *file_get(HFILE h) { return h > 0 && h < NH && g_h[h].type == H_FILE ? &g_h[h] : NULL; }

/* ---- the window ---- */
static char s_main_, s_menu_, s_dc_, s_dlg_, s_wave_, s_other_;     /* something to point at */
#define HWND_MAIN ((HWND)&s_main_)
#define HMENU_MAIN ((HMENU)&s_menu_)
#define HDC_WIN ((HDC)&s_dc_)
#define HWND_DLG ((HWND)&s_dlg_)
static SDL_Window *g_win;
static SDL_Renderer *g_ren;
static SDL_Texture *g_tex;
static uint32_t g_fb[640 * 480];
static uint32_t g_shown[640 * 480];   /* what is on the screen: the picture with the port's menus over it */
static int g_fb_w = 640, g_fb_h = 480;
static WNDPROC g_wndproc;
static int g_client_w = 640, g_client_h = 480;
static int g_adj_w = 6, g_adj_h = 44;   /* window minus client, as the last AdjustWindowRect */
static int g_invalid;            /* WM_PAINT pending */
static HPALETTE g_dc_pal;        /* palette selected into the window DC */
static HFONT g_dc_font;
static uint8_t g_keys[256];
static uint32_t g_mouse_lp;      /* last mouse position, as WM_MOUSEMOVE's lParam */
static int g_mu_game = 256, g_se_game = 256;   /* the game's own volumes (0..256) */
static int g_quit;
static char g_title[128] = "WHITE ALBUM";

static int g_dlg_ended, g_dlg_result, g_lb_n, g_lb_sel;

#define QN 256
static MSG g_q[QN];
static int g_qh, g_qt;
static void post(uint32_t msg, uintptr_t wp, uintptr_t lp) {
    int n = (g_qt + 1) % QN;
    if (n == g_qh) return;   /* full: dropped, as Windows does past 10000 */
    MSG *m = &g_q[g_qt];
    m->hwnd = HWND_MAIN; m->message = msg; m->wParam = wp; m->lParam = (LPARAM)lp; m->time = SDL_GetTicks(); m->pt.x = m->pt.y = 0;
    g_qt = n;
}
static LRESULT send(uint32_t msg, uintptr_t wp, uintptr_t lp) { return g_wndproc ? g_wndproc(HWND_MAIN, msg, wp, (LPARAM)lp) : 0; }

/* RC_SHOTS=<dir>: the screen saved every second (or every RC_SHOT_MS) as <dir>/NNNN.bmp (testing) */
static void shots(void) {
    static const char *dir; static int init, n; static uint32_t next, every = 1000;
    if (!init) { init = 1; dir = getenv("RC_SHOTS"); const char *e = getenv("RC_SHOT_MS"); if (e && atoi(e) > 0) every = (uint32_t)atoi(e); }
    if (!dir || SDL_GetTicks() < next) return;
    next = SDL_GetTicks() + every;
    SDL_Surface *sf = SDL_CreateRGBSurfaceWithFormatFrom(g_shown, 640, 480, 32, 640 * 4, SDL_PIXELFORMAT_ARGB8888);
    if (!sf) return;
    char p[1100]; snprintf(p, sizeof p, "%s/%04d.bmp", dir, n++);
    SDL_SaveBMP(sf, p);
    SDL_FreeSurface(sf);
}

/* RC_FAST=n: the game's own clock and sleeps run n times as fast (testing) */
static uint32_t rc_fast(void) {
    static uint32_t n;
    if (!n) { const char *e = getenv("RC_FAST"); n = e && atoi(e) > 1 ? (uint32_t)atoi(e) : 1; }
    return n;
}

/* Switch: the picture is placed by hand (centred, 4:3) from the real output size; SDL's logical
   size gave a shifted, cropped picture there.  Elsewhere SDL's logical size does it. */
#ifdef __SWITCH__
static SDL_Rect g_dst = { 0, 0, 640, 480 };
static void layout(void) {
    int ow = 640, oh = 480;
    SDL_GetRendererOutputSize(g_ren, &ow, &oh);
    if (ow < 1 || oh < 1) return;
    int sc = ov_scale_mode();   /* 0 smooth, 1 sharp, 2 integer */
    int w, h;
    if (sc == 2 && ow >= 640 && oh >= 480) { int k = ow / 640 < oh / 480 ? ow / 640 : oh / 480; w = 640 * k; h = 480 * k; }
    else if (ow * 480 >= oh * 640) { h = oh; w = oh * 640 / 480; }
    else { w = ow; h = ow * 480 / 640; }
    g_dst.x = (ow - w) / 2; g_dst.y = (oh - h) / 2; g_dst.w = w; g_dst.h = h;
}
static uint32_t to_game(int x, int y) {
    int gx = (x - g_dst.x) * 640 / g_dst.w, gy = (y - g_dst.y) * 480 / g_dst.h;
    if (gx < 0) gx = 0;
    if (gx > 639) gx = 639;
    if (gy < 0) gy = 0;
    if (gy > 479) gy = 479;
    return ((uint32_t)gy << 16) | (uint16_t)gx;
}
#define RC_DST (layout(), &g_dst)
#else
#define RC_DST NULL
static uint32_t to_game(int x, int y) { return ((uint32_t)(uint16_t)y << 16) | (uint16_t)x; }
#endif

static uint32_t g_fb_hash, g_fb_changed;   /* when the picture last changed (RC_KEYS "s:") */
static int g_dirty;                        /* painted since the last present */
static uint64_t g_shown_at;                /* when the last present came back */
uint32_t rc_count[3];
jmp_buf w32_restart;

static void present(void) {
    rc_count[1]++;
    uint32_t h = 2166136261u;
    for (int i = 0; i < 640 * 480; i += 7) h = (h ^ g_fb[i]) * 16777619u;
    if (h != g_fb_hash) { g_fb_hash = h; g_fb_changed = SDL_GetTicks(); }
    g_dirty = 0;
    memcpy(g_shown, g_fb, sizeof g_shown);
    static int luma = -1;   /* RC_LUMA=1: the picture's mean brightness at each repaint, to time fades (testing) */
    if (luma < 0) luma = getenv("RC_LUMA") != NULL;
    if (luma) {
        uint64_t s = 0;
        for (int i = 0; i < 640 * 480; i += 5) { uint32_t c = g_fb[i]; s += ((c >> 16 & 255) * 3 + (c >> 8 & 255) * 6 + (c & 255)) / 10; }
        fprintf(stderr, "[luma] %u %.2f\n", SDL_GetTicks(), (double)s / (640 * 480 / 5));
    }
    ov_draw(g_shown);
    shots();
    g_shown_at = SDL_GetPerformanceCounter();
    if (!g_tex) return;
    SDL_UpdateTexture(g_tex, NULL, g_shown, 640 * 4);
    SDL_RenderClear(g_ren);
    SDL_RenderCopy(g_ren, g_tex, NULL, RC_DST);
    SDL_RenderPresent(g_ren);
    g_shown_at = SDL_GetPerformanceCounter();
}

/* Painting and showing are apart.  The game never waited for the display: its effects step once per
 * paint, some by "ms gone / n + 1" (0x41da60), so a paint held back by vsync slows them down.  The
 * screen gets the newest picture about 60 times a second. */
static void show(void) {
    if (SDL_GetPerformanceCounter() - g_shown_at >= SDL_GetPerformanceFrequency() * 15 / 1000) present();
    else g_dirty = 1;
}

/* What one paint took on Windows, so that the same effects run alike on any machine.  0.6 ms is
 * fitted from a recording of the original: the opening's sliding change moves 640 pixels in
 * about 0.53 s, two paints a step.  RC_PAINT_US=n: another cost (testing). */
static void paint_cost(void) {
    static uint64_t due; static int us = -1;
    if (us < 0) { const char *e = getenv("RC_PAINT_US"); us = (e ? atoi(e) : 600) / (int)rc_fast(); }
    uint64_t fq = SDL_GetPerformanceFrequency(), now = SDL_GetPerformanceCounter();
    if (due + fq / 100 < now) due = now;       /* no more than 10 ms are caught up */
    due += fq * (uint64_t)us / 1000000u;
    while (due > now + fq / 1000) { SDL_Delay(1); now = SDL_GetPerformanceCounter(); }
}

/* ---- keys ---- */
static int vk_of(SDL_Keycode k) {
    if (k >= SDLK_a && k <= SDLK_z) return 'A' + (k - SDLK_a);
    if (k >= SDLK_0 && k <= SDLK_9) return '0' + (k - SDLK_0);
    if (k >= SDLK_F1 && k <= SDLK_F12) return 0x70 + (k - SDLK_F1);
    switch (k) {
    case SDLK_RETURN: case SDLK_KP_ENTER: return 0x0d;
    case SDLK_ESCAPE: return 0x1b;   case SDLK_SPACE: return 0x20;
    case SDLK_BACKSPACE: return 0x08; case SDLK_TAB: return 0x09;
    case SDLK_LEFT: return 0x25; case SDLK_UP: return 0x26; case SDLK_RIGHT: return 0x27; case SDLK_DOWN: return 0x28;
    case SDLK_PAGEUP: return 0x21; case SDLK_PAGEDOWN: return 0x22; case SDLK_END: return 0x23; case SDLK_HOME: return 0x24;
    case SDLK_INSERT: return 0x2d; case SDLK_DELETE: return 0x2e;
    case SDLK_LSHIFT: case SDLK_RSHIFT: return 0x10;
    case SDLK_LCTRL: case SDLK_RCTRL: return 0x11;
    case SDLK_LALT: case SDLK_RALT: return 0x12;
    default: return 0;
    }
}

/* ---- sound: waveOut (one stream: the game plays one sound at a time) ---- */
static WAVEHDR *g_wave_hdr;      /* being played */
static int g_wave_cb;            /* the window hears MM_WOM_DONE */
static int16_t *g_wave_pcm;
static void wave_done(void) {
    if (!g_wave_hdr) return;
    WAVEHDR *h = g_wave_hdr;
    g_wave_hdr = NULL;
    h->dwFlags = (h->dwFlags | WHDR_DONE) & ~(DWORD)WHDR_INQUEUE;
    if (g_wave_cb) post(MM_WOM_DONE, (uintptr_t)&s_wave_, (uintptr_t)h);
}
static void wave_poll(void) {
    if (g_wave_hdr && audio_se_remaining_ms() == 0) wave_done();
}
UINT w32_waveOutGetNumDevs(void) { return 1; }
MMRESULT w32_waveOutGetDevCaps(UINT dev, WAVEOUTCAPS *c, UINT n) {
    (void)dev; (void)n;
    memset(c, 0, sizeof *c); c->dwFormats = 0xfff; c->wChannels = 2; c->dwSupport = 0x2c;
    return 0;
}
MMRESULT w32_waveOutOpen(HWAVEOUT *h, UINT dev, const WAVEFORMATEX *f, DWORD_PTR cb, DWORD_PTR ud, DWORD how) {
    (void)dev; (void)f; (void)cb; (void)ud;
    if (how & WAVE_FORMAT_QUERY) return 0;
    if (h) *h = &s_wave_;
    g_wave_cb = (how & 0x70000u) == CALLBACK_WINDOW;
    return 0;
}
MMRESULT w32_waveOutClose(HWAVEOUT h) { (void)h; audio_se_stop(); g_wave_hdr = NULL; return 0; }
MMRESULT w32_waveOutPrepareHeader(HWAVEOUT h, WAVEHDR *w, UINT n) { (void)h; (void)n; w->dwFlags |= WHDR_PREPARED; return 0; }
MMRESULT w32_waveOutUnprepareHeader(HWAVEOUT h, WAVEHDR *w, UINT n) { (void)h; (void)n; w->dwFlags &= ~(DWORD)WHDR_PREPARED; return 0; }
MMRESULT w32_waveOutWrite(HWAVEOUT h, WAVEHDR *w, UINT n) {
    (void)h; (void)n;
    audio_se_stop();
    free(g_wave_pcm);
    g_wave_pcm = (int16_t *)malloc((size_t)w->dwBufferLength + 2);
    if (!g_wave_pcm) return 7;
    memcpy(g_wave_pcm, w->lpData, w->dwBufferLength);
    audio_se_load(g_wave_pcm, w->dwBufferLength / 2);
    audio_se_play((w->dwFlags & WHDR_BEGINLOOP) ? (int)(w->dwLoops ? w->dwLoops : 1) : 1, 0);
    g_wave_hdr = w;
    w->dwFlags = (w->dwFlags | WHDR_INQUEUE) & ~(DWORD)WHDR_DONE;
    return 0;
}
MMRESULT w32_waveOutReset(HWAVEOUT h) { (void)h; audio_se_stop(); wave_done(); return 0; }
MMRESULT w32_waveOutSetVolume(HWAVEOUT h, DWORD v) { (void)h; g_se_game = (int)((v & 0xffffu) >> 8); rc_apply_volume(); return 0; }
MMRESULT w32_waveOutGetVolume(HWAVEOUT h, LPDWORD v) { (void)h; if (v) *v = 0xffffffffu; return 0; }
UINT w32_auxGetNumDevs(void) { return 1; }
MMRESULT w32_auxGetDevCaps(UINT dev, AUXCAPS *c, UINT n) {
    (void)dev; (void)n;
    memset(c, 0, sizeof *c); c->wTechnology = AUXCAPS_CDAUDIO; c->dwSupport = AUXCAPS_VOLUME;
    return 0;
}
MMRESULT w32_auxSetVolume(UINT dev, DWORD v) { (void)dev; g_mu_game = (int)((v & 0xffffu) >> 8); rc_apply_volume(); return 0; }
MMRESULT w32_auxGetVolume(UINT dev, LPDWORD v) { (void)dev; if (v) *v = 0xffffffffu; return 0; }

/* ---- CD audio through MCI ---- */
static int g_cd_tf = 0;          /* time format: 0 ms, 2 MSF, 10 TMSF */
static int g_cd_track = -1;      /* playing */
static int g_cd_ntracks;
static uint32_t g_cd_play_t0;
static int cd_len_ms(int t) { int ms = audio_track_length_ms(t); return ms < 0 ? 0 : ms; }
static uint32_t msf(int ms) { int f = ms * 75 / 1000; return (uint32_t)(f / 75 / 60) | (uint32_t)((f / 75) % 60) << 8 | (uint32_t)(f % 75) << 16; }

MCIERROR w32_mciSendCommand(MCIDEVICEID dev, UINT msg, DWORD flags, DWORD_PTR p) {
    MCI_OPEN_PARMS *op = (MCI_OPEN_PARMS *)p; MCI_SET_PARMS *se = (MCI_SET_PARMS *)p;
    MCI_PLAY_PARMS *pl = (MCI_PLAY_PARMS *)p; MCI_STATUS_PARMS *st = (MCI_STATUS_PARMS *)p;
    switch (msg) {
    case 0x803:   /* MCI_OPEN */
        if (op) op->wDeviceID = 1;
        if (!g_cd_ntracks) { g_cd_ntracks = 1; for (int t = 2; t < 99 && audio_track_length_ms(t) > 0; t++) g_cd_ntracks = t; }
        return 0;
    case 0x804: case 0x808: case 0x809:   /* CLOSE, STOP, PAUSE */
        audio_music_stop(); g_cd_track = -1; return 0;
    case 0x80d:   /* MCI_SET */
        if (flags & 0x400) g_cd_tf = (int)se->dwTimeFormat;
        return 0;
    case 0x806: { /* MCI_PLAY: from track (TMSF) to the next */
        uint32_t from = (flags & 4) ? pl->dwFrom : 0;
        int t = (g_cd_tf == 10) ? (int)(from & 0xff) : 2;
        if (getenv("RC_TRACE")) fprintf(stderr, "[cd] play track %d (flags %x, from %x, to %x, format %d) at %u ms\n", t, flags, from, (flags & 8) ? pl->dwTo : 0, g_cd_tf, SDL_GetTicks());
        if (audio_music_play(t, 0) != 0) { g_cd_track = -1; return 0; }
        g_cd_track = t; g_cd_play_t0 = SDL_GetTicks();
        return 0;
    }
    case 0x814: { /* MCI_STATUS */
        uint32_t item = st->dwItem, ret = 0;
        switch (item) {
        case 1: /* LENGTH */
            if (flags & 0x10) ret = msf(cd_len_ms((int)st->dwTrack));
            else { int s = 0; for (int t = 1; t <= g_cd_ntracks; t++) s += cd_len_ms(t); ret = msf(s); }
            break;
        case 2: /* POSITION */
            if (flags & 0x10) ret = st->dwTrack;   /* track start (TMSF: the track) */
            else if (g_cd_track > 0) { int p = audio_music_pos_ms(); ret = (uint32_t)g_cd_track | msf(p < 0 ? 0 : p) << 8; }
            break;
        case 3: ret = (uint32_t)g_cd_ntracks; break;                   /* NUMBER_OF_TRACKS */
        case 4: ret = (g_cd_track > 0 && audio_music_pos_ms() >= 0) ? 0x20eu : 0x20du; break;   /* MODE play/stop */
        case 5: ret = 1; break;                                       /* MEDIA_PRESENT */
        case 6: ret = (uint32_t)g_cd_tf; break;
        case 7: ret = 1; break;                                       /* READY */
        case 8: ret = (uint32_t)(g_cd_track > 0 ? g_cd_track : 1); break;
        default: ret = 0; break;
        }
        st->dwReturn = ret;
        return 0;
    }
    default:
        return 0;
    }
    (void)dev;
}

/* ---- files: the game directory, read-only; written files go to the save directory ---- */
static char g_game_dir[1024], g_save_dir[1024];
#define FAKE_DIR "C:\\WHITEALB\\"
static const char *base_name(const char *p) {
    if (strncmp(p, FAKE_DIR, sizeof(FAKE_DIR) - 1) == 0) return p + sizeof(FAKE_DIR) - 1;
    if (p[0] && p[1] == ':') p += 2;
    while (*p == '\\' || *p == '/') p++;
    return p;
}
/* case-insensitive path below dir; the part found goes to out */
static int find_ci(const char *dir, const char *rel, char *out, size_t cap) {
    char cur[1300], part[260];
    snprintf(cur, sizeof cur, "%s", dir);
    while (*rel) {
        size_t k = 0;
        while (*rel && *rel != '\\' && *rel != '/' && k + 1 < sizeof part) part[k++] = *rel++;
        part[k] = 0;
        while (*rel == '\\' || *rel == '/') rel++;
        char next[1300];
        snprintf(next, sizeof next, "%s/%s", cur, part);
        struct stat st;
        if (stat(next, &st) != 0) {
            DIR *d = opendir(cur);
            int ok = 0;
            if (d) {
                struct dirent *e;
                while ((e = readdir(d)) != NULL)
                    if (strcasecmp(e->d_name, part) == 0) { snprintf(next, sizeof next, "%s/%s", cur, e->d_name); ok = 1; break; }
                closedir(d);
            }
            if (!ok) { snprintf(out, cap, "%s", next); return -1; }
        }
        snprintf(cur, sizeof cur, "%s", next);
    }
    snprintf(out, cap, "%s", cur);
    return 0;
}
/* A file written whole goes to <path>.wa-tmp first and takes the old one's place only when all of
 * it is on the disk, so a full card or a power cut in between leaves the old save as it was.
 * <path>.wa-new is a finished file on its way there: the Switch cannot rename over an existing
 * file, so the old one is removed first, and rc_save_recover puts a stranded one in place. */
#define SAVE_TMP ".wa-tmp"
#define SAVE_NEW ".wa-new"
static int save_place(const char *from, const char *to) {
    if (rename(from, to) == 0) return 0;
    remove(to);
    return rename(from, to);
}
FILE *rc_save_open(const char *path, const char *mode) {
    char t[1400]; snprintf(t, sizeof t, "%s" SAVE_TMP, path);
    FILE *f = fopen(t, mode);
    if (!f) { fprintf(stderr, "[port] cannot write %s\n", t); ov_notice(SAVE_FAILED); }
    return f;
}
int rc_save_close(FILE *f, const char *path) {
    char t[1400], n[1400];
    snprintf(t, sizeof t, "%s" SAVE_TMP, path);
    snprintf(n, sizeof n, "%s" SAVE_NEW, path);
    int bad = ferror(f) != 0;
    if (fclose(f) != 0) bad = 1;
    if (bad) remove(t);
    else bad = save_place(t, n) != 0 || save_place(n, path) != 0;
    if (bad) { fprintf(stderr, "[port] writing %s failed\n", path); ov_notice(SAVE_FAILED); }
    return bad ? -1 : 0;
}
static void rc_save_recover(void) {
    char names[32][260];
    int n = 0;
    DIR *d = opendir(g_save_dir);
    if (!d) return;
    struct dirent *e;
    while (n < 32 && (e = readdir(d)) != NULL) {
        size_t l = strlen(e->d_name), s = sizeof(SAVE_NEW) - 1;
        if (l > s && l < sizeof names[0] && !strcmp(e->d_name + l - s, SAVE_NEW)) strcpy(names[n++], e->d_name);
    }
    closedir(d);
    for (int i = 0; i < n; i++) {
        char from[1300], to[1300];
        snprintf(from, sizeof from, "%s/%s", g_save_dir, names[i]);
        snprintf(to, sizeof to, "%.*s", (int)(strlen(from) - (sizeof(SAVE_NEW) - 1)), from);
        fprintf(stderr, "[port] finishing an interrupted save: %s\n", to);
        save_place(from, to);
    }
}

/* save_to: set to the path a file written whole is to have (rc_save_close), else NULL */
static FILE *open_game_file(const char *name, int write, int create, char **save_to) {
    char p[1300];
    *save_to = NULL;
    const char *rel = base_name(name);
    if (write || create) {
        rc_mkdir(g_save_dir);
        find_ci(g_save_dir, rel, p, sizeof p);
        if (create) {
            FILE *f = rc_save_open(p, "w+b");
            if (f && !(*save_to = strdup(p))) { fclose(f); f = NULL; }
            return f;
        }
        FILE *f = fopen(p, "r+b");
        if (f) return f;
        char src[1300];
        if (find_ci(g_game_dir, rel, src, sizeof src) == 0) {   /* first write: copy it over */
            FILE *in = fopen(src, "rb"), *out = fopen(p, "w+b");
            if (in && out) { char buf[8192]; size_t n; while ((n = fread(buf, 1, sizeof buf, in)) > 0) fwrite(buf, 1, n, out); }
            if (in) fclose(in);
            if (out) { fseek(out, 0, SEEK_SET); return out; }
        }
        return NULL;
    }
    if (find_ci(g_save_dir, rel, p, sizeof p) == 0) { FILE *f = fopen(p, "rb"); if (f) return f; }
    if (find_ci(g_game_dir, rel, p, sizeof p) == 0) return fopen(p, "rb");
    return NULL;
}

/* ---- registry: one flat store in the save directory ---- */
typedef struct { char key[160]; char name[64]; uint32_t type, len; uint8_t data[256]; } RegVal;
static RegVal g_reg[64];
static int g_nreg;
static char g_hkey_path[16][160];
static void reg_path(char *out, size_t cap) { snprintf(out, cap, "%s/registry.bin", g_save_dir); }
static void reg_load(void) {
    char p[1300]; reg_path(p, sizeof p);
    FILE *f = fopen(p, "rb");
    if (!f) return;
    g_nreg = (int)fread(g_reg, sizeof g_reg[0], 64, f);
    fclose(f);
}
static void reg_save(void) {
    char p[1300]; reg_path(p, sizeof p);
    rc_mkdir(g_save_dir);
    FILE *f = rc_save_open(p, "wb");
    if (!f) return;
    fwrite(g_reg, sizeof g_reg[0], (size_t)g_nreg, f);
    rc_save_close(f, p);
}
static int reg_open(HKEY parent, const char *sub) {
    uintptr_t up = (uintptr_t)parent;
    for (int i = 1; i < 16; i++)
        if (!g_hkey_path[i][0]) {
            const char *pp = up >= 0x80000000u ? (up == 0x80000001u ? "HKCU" : "HKLM") : up < 16 ? g_hkey_path[up] : "?";
            snprintf(g_hkey_path[i], sizeof g_hkey_path[i], "%s\\%s", pp, sub);
            return i;
        }
    return 0;
}
static const char *reg_key(HKEY k) { return (uintptr_t)k < 16 ? g_hkey_path[(uintptr_t)k] : ""; }
static int reg_find(HKEY k, const char *name) {
    for (int i = 0; i < g_nreg; i++) if (!strcmp(g_reg[i].key, reg_key(k)) && !strcasecmp(g_reg[i].name, name)) return i;
    return -1;
}
LONG w32_RegOpenKeyEx(HKEY up, LPCSTR sub, DWORD o, DWORD how, HKEY *k) {
    int i = reg_open(up, sub); (void)o; (void)how;
    *k = (HKEY)(uintptr_t)i;
    return i ? 0 : 1;
}
LONG w32_RegCreateKey(HKEY up, LPCSTR sub, HKEY *k) { return w32_RegOpenKeyEx(up, sub, 0, 0, k); }
LONG w32_RegCloseKey(HKEY k) { if ((uintptr_t)k < 16) g_hkey_path[(uintptr_t)k][0] = 0; return 0; }
LONG w32_RegQueryValueEx(HKEY k, LPCSTR name, LPDWORD o, LPDWORD type, LPBYTE data, LPDWORD len) {
    int i = reg_find(k, name); (void)o;
    if (i < 0) return 2;     /* ERROR_FILE_NOT_FOUND */
    DWORD cap = len ? *len : 0;
    if (type) *type = g_reg[i].type;
    if (data) memcpy(data, g_reg[i].data, g_reg[i].len < cap ? g_reg[i].len : cap);
    if (len) *len = g_reg[i].len;
    return data && cap < g_reg[i].len ? 234 : 0;
}
LONG w32_RegSetValueEx(HKEY k, LPCSTR name, DWORD o, DWORD type, const BYTE *data, DWORD len) {
    int i = reg_find(k, name); (void)o;
    if (i < 0) { if (g_nreg == 64) return 0; i = g_nreg++; }
    snprintf(g_reg[i].key, sizeof g_reg[i].key, "%s", reg_key(k));
    snprintf(g_reg[i].name, sizeof g_reg[i].name, "%s", name);
    g_reg[i].type = type;
    g_reg[i].len = len < 256 ? len : 256;
    memcpy(g_reg[i].data, data, g_reg[i].len);
    reg_save();
    return 0;
}
HFILE w32_OpenFile(LPCSTR name, LPOFSTRUCT of, UINT st) {
    char *save_to = NULL; FILE *f; (void)of;
    if (st & OF_EXIST) {
        f = open_game_file(name, 0, 0, &save_to);
        if (f) fclose(f);
        return f ? 1 : HFILE_ERROR;
    }
    f = open_game_file(name, (st & 3u) != 0, (st & OF_CREATE) != 0, &save_to);
    if (getenv("RC_TRACE")) fprintf(stderr, "[file] %s, %x: %s\n", name, st, f ? "open" : "none");
    if (!f) return HFILE_ERROR;
    HObj *h = h_new(H_FILE);
    if (!h) { fclose(f); return HFILE_ERROR; }
    h->fp = f; h->save_to = save_to;
    return (HFILE)(h - g_h);
}
UINT w32__lread(HFILE h, LPVOID p, UINT n) { HObj *o = file_get(h); return o ? (UINT)fread(p, 1, n, o->fp) : 0xffffffffu; }
UINT w32__lwrite(HFILE h, LPCSTR p, UINT n) { HObj *o = file_get(h); return o ? (UINT)fwrite(p, 1, n, o->fp) : 0xffffffffu; }
LONG w32__llseek(HFILE h, LONG at, int from) {
    HObj *o = file_get(h);
    if (!o) return -1;
    fseek(o->fp, at, from == 0 ? SEEK_SET : from == 1 ? SEEK_CUR : SEEK_END);
    return (LONG)ftell(o->fp);
}
HFILE w32__lclose(HFILE h) {
    HObj *o = file_get(h);
    if (!o) return 0;
    if (o->save_to) { rc_save_close(o->fp, o->save_to); free(o->save_to); o->save_to = NULL; }
    else fclose(o->fp);
    o->type = H_NONE;
    return 0;
}

/* ---- GDI: DIB to the window ---- */
static uint32_t pal_color(int i) {
    HObj *o = h_get(g_dc_pal, H_PAL);
    return !o || i >= o->npal ? 0xff000000u : o->pal[i];
}
/* draws src rect (sx, sy, sw, sh, in DIB coordinates, y up from the bottom) to dst rect */
static void blit_dib(int dx, int dy, int dw, int dh, int sx, int sy, int sw, int sh, const void *bits, const BITMAPINFO *bmi, uint32_t usage) {
    int32_t w = bmi->bmiHeader.biWidth, h = bmi->bmiHeader.biHeight;
    if (bmi->bmiHeader.biBitCount != 8 || w <= 0 || dw <= 0 || dh <= 0 || sw <= 0 || sh <= 0) return;
    int up = h > 0; if (!up) h = -h;
    uint32_t lut[256];
    int ncol = (int)bmi->bmiHeader.biClrUsed; if (!ncol) ncol = 256;
    const WORD *pi = (const WORD *)bmi->bmiColors;
    for (int i = 0; i < 256; i++) {
        if (usage == DIB_PAL_COLORS) lut[i] = i < ncol ? pal_color(pi[i]) : 0xff000000u;
        else { const RGBQUAD *q = &bmi->bmiColors[i]; lut[i] = 0xff000000u | (uint32_t)q->rgbRed << 16 | (uint32_t)q->rgbGreen << 8 | q->rgbBlue; }
    }
    int stride = (w + 3) & ~3;
    const uint8_t *px = (const uint8_t *)bits;
    for (int y = 0; y < dh; y++) {
        int ty = dy + y; if (ty < 0 || ty >= g_fb_h) continue;
        int syy = sy + (sh - 1) - (y * sh / dh);     /* sy counts from the bottom (top-down rect) */
        int row = up ? syy : (h - 1 - syy);
        if (row < 0 || row >= h) continue;
        const uint8_t *r = px + (size_t)row * (size_t)stride;
        if (sw == dw && dx >= 0 && sx >= 0 && dx + dw <= g_fb_w && sx + sw <= w) {   /* not scaled: the usual case */
            uint32_t *d = &g_fb[ty * 640 + dx];
            for (int x = 0; x < dw; x++) d[x] = lut[r[sx + x]];
            continue;
        }
        for (int x = 0; x < dw; x++) {
            int tx = dx + x; if (tx < 0 || tx >= g_fb_w) continue;
            int sxx = sx + x * sw / dw; if (sxx < 0 || sxx >= w) continue;
            g_fb[ty * 640 + tx] = lut[r[sxx]];
        }
    }
    rc_count[0]++;
    paint_cost();
    show();
}

/* ---- events ---- */
/* RC_KEYS="ms:vk,ms:vk,...": keys pressed at those times and held 150 ms, as a
 * player's finger would (testing) */
static void script_keys(void) {
    static const char *p; static int init, held; static uint32_t up_at, click_at, last_key, key_up_at;
    static int key_up_sc = -1;
    if (!init) { init = 1; p = getenv("RC_KEYS"); }
    if (key_up_sc >= 0 && SDL_GetTicks() >= key_up_at) {
        SDL_Event ev; memset(&ev, 0, sizeof ev);
        ev.type = SDL_KEYUP; ev.key.state = SDL_RELEASED; ev.key.keysym.scancode = (SDL_Scancode)key_up_sc;
        ev.key.keysym.sym = SDL_GetKeyFromScancode((SDL_Scancode)key_up_sc);
        SDL_PushEvent(&ev);
        key_up_sc = -1;
    }
    if (key_up_sc >= 0) return;
    if (held && SDL_GetTicks() >= up_at) {
        g_keys[held] &= 1;
        if (held == 1) post(0x202, 0, 0); else post(0x101, (uint32_t)held, 0xc0000001u);
        held = 0;
    }
    while (p && *p && !held) {
        unsigned ms = 0, vk = 0, mx = 0, my = 0, hold;
        if (p[0] == 's' && p[1] == ':') {   /* "s:vk": once the picture has been still 600 ms */
            if (sscanf(p + 2, "%x", &vk) != 1 || vk > 0xff) { p = NULL; break; }
            if (SDL_GetTicks() - g_fb_changed < 600 || SDL_GetTicks() - last_key < 700) break;
            hold = 400;
            goto press;
        }
        unsigned sc = 0, khold = 150;
        int rk = *p == '+';
        if (sscanf(p + rk, "%u:k:%u:%u", &ms, &sc, &khold) >= 2) {   /* a real key (SDL scancode), through the menus */
            if (SDL_GetTicks() < (rk ? last_key + ms : ms)) break;
            SDL_Event ev; memset(&ev, 0, sizeof ev);
            ev.type = SDL_KEYDOWN; ev.key.state = SDL_PRESSED; ev.key.keysym.scancode = (SDL_Scancode)sc;
            ev.key.keysym.sym = SDL_GetKeyFromScancode((SDL_Scancode)sc);
            SDL_PushEvent(&ev);
            key_up_sc = (int)sc; key_up_at = SDL_GetTicks() + khold; last_key = SDL_GetTicks();
            p = strchr(p, ',');
            if (p) p++;
            break;
        }
        int ax = 0, ay = 0;
        if (sscanf(p, "%u:a:%d:%d", &ms, &ax, &ay) == 3) {   /* the left stick to (x, y), -100..100 */
            if (SDL_GetTicks() < ms) break;
            SDL_Event ev; memset(&ev, 0, sizeof ev);
            ev.type = SDL_CONTROLLERAXISMOTION; ev.caxis.axis = SDL_CONTROLLER_AXIS_LEFTX; ev.caxis.value = (Sint16)(ax * 327);
            SDL_PushEvent(&ev);
            ev.caxis.axis = SDL_CONTROLLER_AXIS_LEFTY; ev.caxis.value = (Sint16)(ay * 327);
            SDL_PushEvent(&ev);
            p = strchr(p, ',');
            if (p) p++;
            continue;
        }
        if (sscanf(p, "%u:v:%u:%u", &ms, &mx, &my) == 3) {   /* the mouse to (x, y) */
            if (SDL_GetTicks() < ms) break;
            post(0x200, 0, (my << 16) | mx);
            p = strchr(p, ',');
            if (p) p++;
            continue;
        }
        if (sscanf(p, "%u:m:%u:%u", &ms, &mx, &my) == 3) {   /* the mouse to (x, y), a left click 300 ms later */
            if (SDL_GetTicks() < ms) break;
            uint32_t lp = (my << 16) | mx;
            if (!click_at) { post(0x200, 0, lp); click_at = SDL_GetTicks() + 300; break; }
            if (SDL_GetTicks() < click_at) break;
            click_at = 0;
            g_keys[1] = 0x80; post(0x201, 1, lp);
            held = 1; up_at = SDL_GetTicks() + 150;
            p = strchr(p, ',');
            if (p) p++;
            continue;
        }
        unsigned hl = 150;   /* "ms:vk" or "ms:vk:hold_ms" */
        int rel = *p == '+';   /* "+ms:vk": ms after the previous key went down */
        int nf = sscanf(p + rel, "%u:%x:%u", &ms, &vk, &hl);
        if (nf < 2 || vk > 0xff) { p = NULL; break; }
        if (SDL_GetTicks() < (rel ? last_key + ms : ms)) break;
        hold = hl;
    press:
        held = (int)vk; up_at = SDL_GetTicks() + hold; last_key = SDL_GetTicks();
        g_keys[vk] = (uint8_t)(0x80 | ((g_keys[vk] & 1) ^ 1));
        post(0x100, vk, 1u);
        p = strchr(p, ',');
        if (p) p++;
    }
}

static void pump(void) {
    SDL_Event e;
    script_keys();
    shots();
    int was_open = ov_is_open();
    while (SDL_PollEvent(&e)) {
        if (ov_event(&e)) continue;
        switch (e.type) {
        case SDL_QUIT: post(0x10, 0, 0); g_quit = 1; break;   /* WM_CLOSE */
        case SDL_KEYDOWN: case SDL_KEYUP: {
            int vk = vk_of(e.key.keysym.sym);
            if (!vk) break;
            int down = e.type == SDL_KEYDOWN;
            if (down) g_keys[vk] = (uint8_t)(0x80 | ((g_keys[vk] & 1) ^ (e.key.repeat ? 0 : 1)));
            else g_keys[vk] &= 1;
            uint32_t lp = 1u | ((uint32_t)e.key.keysym.scancode << 16) | (down ? (e.key.repeat ? 0x40000000u : 0u) : 0xc0000000u);
            post(vk == 0x12 ? (down ? 0x104u : 0x105u) : (down ? 0x100u : 0x101u), (uint32_t)vk, lp);
            break;
        }
        case SDL_MOUSEMOTION: {
            uint32_t mk = (g_keys[1] & 0x80 ? 1u : 0u) | (g_keys[2] & 0x80 ? 2u : 0u);
            g_mouse_lp = to_game(e.motion.x, e.motion.y);
            post(0x200, mk, g_mouse_lp);
            break;
        }
        case SDL_MOUSEBUTTONDOWN: case SDL_MOUSEBUTTONUP: {
            int down = e.type == SDL_MOUSEBUTTONDOWN;
            int b = e.button.button == SDL_BUTTON_LEFT ? 1 : e.button.button == SDL_BUTTON_RIGHT ? 2 : 0;
            if (!b) break;
            g_keys[b] = down ? 0x80 : 0;
            uint32_t mk = (g_keys[1] & 0x80 ? 1u : 0u) | (g_keys[2] & 0x80 ? 2u : 0u);
            uint32_t lp = to_game(e.button.x, e.button.y);
            post(b == 1 ? (down ? 0x201u : 0x202u) : (down ? 0x204u : 0x205u), mk, lp);
            break;
        }
        case SDL_WINDOWEVENT:
            if (e.window.event == SDL_WINDOWEVENT_EXPOSED) g_invalid = 1;
            break;
        default: break;
        }
    }
    if (was_open != ov_is_open()) present();   /* the menu opened or closed: show it now */
    else if (ov_is_open() || ov_cursor_active() || ov_notice_active()) {   /* the game may not repaint while it waits */
        static uint32_t last;
        if (SDL_GetTicks() - last >= 50) { last = SDL_GetTicks(); present(); }
    }
    if (g_dirty) show();
    /* A waiting game paints nothing, but the display can lose the picture meanwhile (the Switch put
       in its dock gets a new, black one), so it is sent again now and then */
    else if (SDL_GetPerformanceCounter() - g_shown_at >= SDL_GetPerformanceFrequency() / 10) present();
    wave_poll();
}
static int take(MSG *m, int remove) {
    if (g_qh == g_qt) {
        if (!g_invalid) return 0;
        memset(m, 0, sizeof *m);
        m->hwnd = HWND_MAIN; m->message = WM_PAINT; m->time = SDL_GetTicks();
        return 1;
    }
    *m = g_q[g_qh];
    if (remove) g_qh = (g_qh + 1) % QN;
    return 1;
}

int w32_GetDeviceCaps(HDC dc, int i) {
    (void)dc;
    switch (i) {
    case 8: return 640; case 10: return 480;            /* HORZRES, VERTRES */
    case BITSPIXEL: return 32; case 14: return 1;       /* PLANES: a true-colour desktop */
    case 38: return 0x7e99;                             /* RASTERCAPS, no RC_PALETTE */
    case 108: return 24;
    default: return 0;
    }
}
int w32_SetStretchBltMode(HDC dc, int m) { (void)dc; (void)m; return 1; }
HFONT w32_CreateFont(int h, int w, int e, int o, int we, DWORD i, DWORD u, DWORD s, DWORD cs, DWORD op, DWORD cp, DWORD q, DWORD pf, LPCSTR name) {
    HObj *f = h_new(H_FONT);
    (void)w; (void)e; (void)o; (void)we; (void)i; (void)u; (void)s; (void)cs; (void)op; (void)cp; (void)q; (void)pf; (void)name;
    if (f) f->font_h = h < 0 ? -h : h;
    return f;
}
HGDIOBJ w32_SelectObject(HDC dc, HGDIOBJ o) {
    HGDIOBJ old = g_dc_font ? g_dc_font : (HGDIOBJ)&s_other_;
    (void)dc;
    if (!h_get(o, H_FONT)) return NULL;
    g_dc_font = o;
    return old;
}
BOOL w32_DeleteObject(HGDIOBJ o) { HObj *h = h_get(o, H_FONT); if (!h) h = h_get(o, H_PAL); if (h) h->type = H_NONE; return 1; }
static int font_height(void) { HObj *f = h_get(g_dc_font, H_FONT); return f ? f->font_h : 16; }
BOOL w32_GetTextMetrics(HDC dc, TEXTMETRIC *t) {
    int ht = font_height(), a, d;
    (void)dc;
    wa_font_metrics(ht, &a, &d);
    memset(t, 0, sizeof *t);
    t->tmHeight = a + d; t->tmAscent = a; t->tmDescent = d;
    t->tmAveCharWidth = ht / 2; t->tmMaxCharWidth = ht; t->tmWeight = 400;
    t->tmDigitizedAspectX = t->tmDigitizedAspectY = 96;
    t->tmFirstChar = 0x20; t->tmLastChar = 0xff; t->tmDefaultChar = 0x1f; t->tmBreakChar = 0x20;
    t->tmPitchAndFamily = 0x31; t->tmCharSet = SHIFTJIS_CHARSET;    /* FIXED_PITCH | TMPF_TRUETYPE | FF_MODERN */
    return 1;
}
int w32_EnumFontFamilies(HDC dc, LPCSTR want, FONTENUMPROC f, LPARAM lp) {
    /* the TrueType Shift-JIS families of a Japanese Windows */
    static const char *const fam[] = {
        "\x82\x6c\x82\x72\x20\x83\x53\x83\x56\x83\x62\x83\x4e",           /* ＭＳ ゴシック */
        "\x82\x6c\x82\x72\x20\x82\x6f\x83\x53\x83\x56\x83\x62\x83\x4e",  /* ＭＳ Ｐゴシック */
        "\x82\x6c\x82\x72\x20\x96\xbe\x92\xa9",                               /* ＭＳ 明朝 */
        "\x82\x6c\x82\x72\x20\x82\x6f\x96\xbe\x92\xa9",                      /* ＭＳ Ｐ明朝 */
        NULL };
    int r = 1;
    (void)dc;
    for (int k = 0; fam[k] && r; k++) {
        ENUMLOGFONT e; NEWTEXTMETRIC t;
        if (want && strcmp(want, fam[k]) != 0) continue;
        memset(&e, 0, sizeof e); memset(&t, 0, sizeof t);
        e.elfLogFont.lfHeight = 16; e.elfLogFont.lfWeight = 400; e.elfLogFont.lfCharSet = SHIFTJIS_CHARSET; e.elfLogFont.lfPitchAndFamily = 0x31;
        strcpy(e.elfLogFont.lfFaceName, fam[k]);
        r = f(&e, &t, TRUETYPE_FONTTYPE, lp);
    }
    return r;
}
DWORD w32_GetGlyphOutline(HDC dc, UINT c, UINT how, GLYPHMETRICS *gm, DWORD cap, LPVOID buf, const MAT2 *mat) {
    int ht = font_height(), a, d;
    WaGlyph g;
    BYTE *out = (BYTE *)buf;
    (void)dc; (void)how; (void)mat;
    wa_font_metrics(ht, &a, &d);
    if (wa_font_glyph((uint16_t)c, ht, &g) != 0) return GDI_ERROR;
    gm->gmBlackBoxX = (UINT)(g.w ? g.w : 1); gm->gmBlackBoxY = (UINT)(g.h ? g.h : 1);
    gm->gmptGlyphOrigin.x = g.ox; gm->gmptGlyphOrigin.y = a - g.oy;
    gm->gmCellIncX = (short)(c > 0xff ? ht : ht / 2); gm->gmCellIncY = 0;
    DWORD stride = ((DWORD)g.w + 31u) / 32u * 4u, need = stride * (DWORD)g.h;
    if (!out || !cap) return need;
    memset(out, 0, cap < need ? cap : need);
    for (int y = 0; y < g.h; y++)
        for (int x = 0; x < g.w; x++)
            if (g.bits && g.bits[y * g.w + x]) {
                DWORD o = (DWORD)y * stride + (DWORD)(x >> 3);
                if (o < cap) out[o] |= (BYTE)(0x80u >> (x & 7));
            }
    return need;
}
static uint32_t pal_entry(const PALETTEENTRY *e) { return 0xff000000u | (uint32_t)e->peRed << 16 | (uint32_t)e->peGreen << 8 | e->peBlue; }
HPALETTE w32_CreatePalette(const LOGPALETTE *l) {
    HObj *o = h_new(H_PAL);
    if (!o) return NULL;
    o->npal = l->palNumEntries < 256 ? l->palNumEntries : 256;
    for (int k = 0; k < o->npal; k++) o->pal[k] = pal_entry(&l->palPalEntry[k]);
    return o;
}
UINT w32_SetPaletteEntries(HPALETTE p, UINT s, UINT n, const PALETTEENTRY *e) {
    HObj *o = h_get(p, H_PAL);
    if (!o) return 0;
    for (UINT k = 0; k < n && s + k < 256; k++) o->pal[s + k] = pal_entry(&e[k]);
    if ((int)(s + n) > o->npal) o->npal = (int)(s + n < 256 ? s + n : 256);
    return n;
}
BOOL w32_AnimatePalette(HPALETTE p, UINT s, UINT n, const PALETTEENTRY *e) { return h_get(p, H_PAL) ? (w32_SetPaletteEntries(p, s, n, e), 1) : 0; }
HPALETTE w32_SelectPalette(HDC dc, HPALETTE p, BOOL back) { HPALETTE old = g_dc_pal; (void)dc; (void)back; g_dc_pal = p; return old; }
UINT w32_RealizePalette(HDC dc) { (void)dc; return 0; }
HDC w32_GetDC(HWND w) { (void)w; return HDC_WIN; }
int w32_ReleaseDC(HWND w, HDC dc) { (void)w; (void)dc; return 1; }
HDC w32_BeginPaint(HWND w, PAINTSTRUCT *p) {
    (void)w;
    g_invalid = 0; memset(p, 0, sizeof *p); p->hdc = HDC_WIN; p->rcPaint.right = 640; p->rcPaint.bottom = 480;
    return HDC_WIN;
}
BOOL w32_EndPaint(HWND w, const PAINTSTRUCT *p) { (void)w; (void)p; return 1; }
int w32_SetDIBitsToDevice(HDC dc, int x, int y, DWORD w, DWORD h, int sx, int sy, UINT start, UINT lines, const void *bits, const BITMAPINFO *b, UINT how) {
    (void)dc; (void)start;
    blit_dib(x, y, (int)w, (int)h, sx, b->bmiHeader.biHeight - sy - (int)h, (int)w, (int)h, bits, b, how);
    return (int)lines;
}
int w32_StretchDIBits(HDC dc, int x, int y, int w, int h, int sx, int sy, int sw, int sh, const void *bits, const BITMAPINFO *b, UINT how, DWORD rop) {
    (void)dc; (void)rop;     /* sy counts from the bottom */
    blit_dib(x, y, w, h, sx, sy, sw, sh, bits, b, how);
    return sh;
}

/* ---- time ---- */
DWORD w32_GetTickCount(void) {
    static uint32_t skew;
    skew += ov_logo_skip(g_keys);
    /* Windows' clock moves 64 times a second, not every ms: effects that divide the ms gone
       by a step and drop the rest (0x41dbf0, 0x41da60) stand still on shorter ones */
    uint32_t t = SDL_GetTicks() * rc_fast();
    return (uint32_t)((uint64_t)t * 64u / 1000u * 1000u / 64u) + skew;
}
void w32_Sleep(DWORD ms) { SDL_Delay(ms / rc_fast()); pump(); }
void w32_GetLocalTime(LPSYSTEMTIME s) {
    time_t t = time(NULL); struct tm *lt = localtime(&t);
    SYSTEMTIME now = { (WORD)(lt->tm_year + 1900), (WORD)(lt->tm_mon + 1), (WORD)lt->tm_wday, (WORD)lt->tm_mday,
                       (WORD)lt->tm_hour, (WORD)lt->tm_min, (WORD)lt->tm_sec, (WORD)(SDL_GetTicks() % 1000) };
    static const SYSTEMTIME fixed = { 2000, 1, 6, 1, 12, 0, 0, 0 };
    /* tests: the game seeds its random numbers from this, so a fixed clock makes a run repeatable */
    *s = getenv("RC_FIXED_TIME") ? fixed : now;
}
/* there is one thread */
HANDLE w32_CreateSemaphore(LPVOID a, LONG n, LONG max, LPCSTR name) { (void)a; (void)n; (void)max; (void)name; return h_new(H_SEM); }
DWORD w32_WaitForSingleObject(HANDLE h, DWORD ms) { (void)h; (void)ms; return 0; }
BOOL w32_ReleaseSemaphore(HANDLE h, LONG n, LONG *old) { (void)h; (void)n; if (old) *old = 0; return 1; }

/* ---- the window's functions ---- */
WORD w32_RegisterClassEx(const WNDCLASSEX *c) { g_wndproc = c->lpfnWndProc; return 0xc001; }
HICON w32_LoadIcon(HINSTANCE i, LPCSTR n) { (void)i; (void)n; return &s_other_; }
HCURSOR w32_LoadCursor(HINSTANCE i, LPCSTR n) { (void)i; (void)n; return &s_other_; }
int w32_GetSystemMetrics(int i) {
    switch (i) {
    case SM_CXSCREEN: return 1920; case SM_CYSCREEN: return 1080; case SM_CYCAPTION: case SM_CYMENU: return 19;
    case 5: case 6: return 1; case 7: case 8: return 3; case SM_CXFRAME: case SM_CYFRAME: return 4;
    default: return 0;
    }
}
HWND w32_CreateWindowEx(DWORD ex, LPCSTR cls, LPCSTR title, DWORD style, int x, int y, int w, int h, HWND up, HMENU menu, HINSTANCE inst, LPVOID param) {
    CREATESTRUCT c = { param, inst, menu, up, h, w, y, x, (LONG)style, title, cls, ex };
    snprintf(g_title, sizeof g_title, "%s", title);
    /* Windows sends WM_CREATE before CreateWindowEx returns; this game runs its whole session inside
       that message (window_create, game_run) */
    send(WM_CREATE, 0, (uintptr_t)&c);
    return HWND_MAIN;
}
BOOL w32_UpdateWindow(HWND w) { (void)w; if (g_invalid) { g_invalid = 0; send(WM_PAINT, 0, 0); } return 1; }
int w32_ShowCursor(BOOL on) { static int c; c += on ? 1 : -1; SDL_ShowCursor(c >= 0 ? SDL_ENABLE : SDL_DISABLE); return c; }
BOOL w32_SetWindowPos(HWND w, HWND after, int x, int y, int cx, int cy, UINT fl) {
    (void)w; (void)after; (void)x; (void)y;
    if (!(fl & 1u)) {   /* not SWP_NOSIZE: a resize comes back as WM_SIZE at once */
        g_client_w = cx - g_adj_w; g_client_h = cy - g_adj_h;   /* the frame AdjustWindowRect added */
        if (g_client_w < 1) g_client_w = 640;
        if (g_client_h < 1) g_client_h = 480;
        send(WM_SIZE, 0, (uint32_t)g_client_h << 16 | (uint32_t)g_client_w);
    }
    return 1;
}
BOOL w32_AdjustWindowRect(LPRECT r, DWORD style, BOOL menu) {
    (void)style;
    r->left -= 3; r->right += 3; r->top -= 3 + 19 + (menu ? 19 : 0); r->bottom += 3;
    g_adj_w = 6; g_adj_h = 3 + 19 + (menu ? 19 : 0) + 3;
    return 1;
}
BOOL w32_GetClientRect(HWND w, LPRECT r) { (void)w; return w32_SetRect(r, 0, 0, g_client_w, g_client_h); }
BOOL w32_SetRect(LPRECT r, int a, int b, int c, int d) { r->left = a; r->top = b; r->right = c; r->bottom = d; return 1; }
BOOL w32_InvalidateRect(HWND w, const RECT *r, BOOL e) { (void)w; (void)r; (void)e; g_invalid = 1; return 1; }
BOOL w32_SetForegroundWindow(HWND w) { (void)w; return 1; }
HWND w32_GetFocus(void) { return HWND_MAIN; }
BOOL w32_EnumWindows(WNDENUMPROC f, LPARAM lp) { (void)f; (void)lp; return 1; }   /* no other window: no second copy running */
int w32_GetWindowText(HWND w, LPSTR p, int cap) { (void)w; if (cap > 0) snprintf(p, (size_t)cap, "%s", g_title); return cap > 0 ? (int)strlen(p) : 0; }
int w32_GetWindowTextLength(HWND w) { (void)w; return (int)strlen(g_title); }
BOOL w32_WINNLSEnableIME(HWND w, BOOL on) { (void)w; (void)on; return 1; }
LONG w32_ChangeDisplaySettings(DEVMODE *d, DWORD f) { (void)d; (void)f; return 0; }
DWORD w32_GetSysColor(int i) { (void)i; return 0xc0c0c0u; }
LRESULT w32_DefWindowProc(HWND w, UINT m, WPARAM wp, LPARAM lp) { (void)w; (void)m; (void)wp; (void)lp; return 0; }
/* menus: kept as the game sets them, not shown */
HMENU w32_LoadMenu(HINSTANCE i, LPCSTR n) { (void)i; (void)n; return HMENU_MAIN; }
HMENU w32_GetMenu(HWND w) { (void)w; return HMENU_MAIN; }
BOOL w32_SetMenu(HWND w, HMENU m) { (void)w; (void)m; return 1; }
BOOL w32_DestroyMenu(HMENU m) { (void)m; return 1; }
BOOL w32_ModifyMenu(HMENU m, UINT i, UINT f, UINT_PTR id, LPCSTR t) { (void)m; (void)i; (void)f; (void)id; (void)t; return 1; }
UINT w32_GetMenuState(HMENU m, UINT i, UINT f) { (void)m; (void)i; (void)f; return 0; }
int w32_DialogBoxParam(HINSTANCE i, LPCSTR n, HWND up, DLGPROC f, LPARAM lp) {
    /* A modal dialog run the way a player who just presses Enter would: WM_INITDIALOG, then the
       default button (IDOK) */
    (void)i; (void)n; (void)up;
    g_dlg_ended = 0; g_dlg_result = 0; g_lb_n = 0; g_lb_sel = -1;
    f(HWND_DLG, WM_INITDIALOG, 0, lp);
    if (!g_dlg_ended) f(HWND_DLG, WM_COMMAND, IDOK, 0);
    return g_dlg_ended ? g_dlg_result : 1;
}
BOOL w32_EndDialog(HWND w, int r) { (void)w; g_dlg_ended = 1; g_dlg_result = r; return 1; }
LRESULT w32_SendDlgItemMessage(HWND w, int id, UINT m, WPARAM wp, LPARAM lp) {
    (void)w; (void)id; (void)lp;     /* the dialog's list box */
    switch (m) {
    case LB_ADDSTRING: return g_lb_n < 64 ? g_lb_n++ : -1;
    case LB_SETCURSEL: g_lb_sel = (int)wp; return 0;
    case LB_GETCURSEL: return g_lb_sel;
    default: return 0;
    }
}
int w32_MessageBox(HWND w, LPCSTR t, LPCSTR c, UINT f) { (void)w; (void)f; fprintf(stderr, "[port] MessageBox: %s / %s\n", c, t); return 1; }   /* IDOK / yes to quitting */
/* messages */
BOOL w32_PostMessage(HWND w, UINT m, WPARAM wp, LPARAM lp) { (void)w; post(m, wp, (uintptr_t)lp); return 1; }
void w32_PostQuitMessage(int c) { post(WM_QUIT, (uintptr_t)(intptr_t)c, 0); }
BOOL w32_PeekMessage(MSG *m, HWND w, UINT lo, UINT hi, UINT how) { (void)w; (void)lo; (void)hi; pump(); return take(m, (how & PM_REMOVE) != 0); }
BOOL w32_GetMessage(MSG *m, HWND w, UINT lo, UINT hi) {
    (void)w; (void)lo; (void)hi;
    for (;;) {
        pump();
        if (take(m, 1)) return m->message != WM_QUIT;
        SDL_Delay(5);
    }
}
BOOL w32_TranslateMessage(const MSG *m) { (void)m; return 0; }
LRESULT w32_DispatchMessage(const MSG *m) {
    if (m->message == WM_PAINT && !g_invalid) return 0;     /* painted meanwhile */
    return g_wndproc ? g_wndproc(m->hwnd, m->message, m->wParam, m->lParam) : 0;
}
BOOL w32_GetKeyboardState(BYTE *k) {
    memcpy(k, g_keys, 256);
    rc_count[2]++;
    ov_poll(k);   /* the port's menus, skip and auto-read */
    return 1;
}

/* ---- set-up ---- */
int rc_win32_init(const char *game_dir, const char *save_dir, int scale) {
    snprintf(g_game_dir, sizeof g_game_dir, "%s", game_dir);
    snprintf(g_save_dir, sizeof g_save_dir, "%s", save_dir);
    rc_save_recover();
    reg_load();
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER) != 0) return -1;
#ifdef __SWITCH__
    g_win = SDL_CreateWindow("WHITE ALBUM", 0, 0, 1280, 720, SDL_WINDOW_FULLSCREEN);
    (void)scale;
#else
    g_win = SDL_CreateWindow("WHITE ALBUM", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 640 * scale, 480 * scale, SDL_WINDOW_RESIZABLE);
#endif
    if (!g_win) return -1;
#ifdef __SWITCH__
    g_ren = SDL_CreateRenderer(g_win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);   /* as lvns3 */
    if (!g_ren) g_ren = SDL_CreateRenderer(g_win, -1, SDL_RENDERER_SOFTWARE);
#else
    g_ren = SDL_CreateRenderer(g_win, -1, 0);
#endif
    if (!g_ren) return -1;
#ifndef __SWITCH__
    SDL_RenderSetLogicalSize(g_ren, 640, 480);
#endif
    g_tex = SDL_CreateTexture(g_ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 640, 480);
    if (!g_tex) return -1;
    rc_mkdir(g_save_dir);
    ov_init(g_save_dir);
    return 0;
}

/* ---- for the port's menus (overlay.c) ---- */
void rc_vk(int vk, int down) {
    if (vk <= 0 || vk > 0xff) return;
    if (down) g_keys[vk] = (uint8_t)(0x80 | ((g_keys[vk] & 1) ^ 1));
    else g_keys[vk] &= 1;
    post(down ? 0x100u : 0x101u, (uint32_t)vk, down ? 1u : 0xc0000001u);
}

void rc_rclick(int down) {
    g_keys[2] = down ? 0x80 : 0;
    uint32_t mk = (g_keys[1] & 0x80 ? 1u : 0u) | (g_keys[2] & 0x80 ? 2u : 0u);
    post(down ? 0x204u : 0x205u, mk, g_mouse_lp);
}

void rc_lclick(int down) {
    g_keys[1] = down ? 0x80 : 0;
    uint32_t mk = (g_keys[1] & 0x80 ? 1u : 0u) | (g_keys[2] & 0x80 ? 2u : 0u);
    post(down ? 0x201u : 0x202u, mk, g_mouse_lp);
}

void rc_mouse_move(int x, int y) {
    uint32_t mk = (g_keys[1] & 0x80 ? 1u : 0u) | (g_keys[2] & 0x80 ? 2u : 0u);
    g_mouse_lp = ((uint32_t)y << 16) | (uint16_t)x;
    post(0x200, mk, g_mouse_lp);
}

void rc_mouse_get(int *x, int *y) { *x = (int)(g_mouse_lp & 0xffff); *y = (int)(g_mouse_lp >> 16); }

void rc_release_keys(void) {
    for (int vk = 3; vk < 256; vk++)
        if (g_keys[vk] & 0x80) { g_keys[vk] &= 1; post(0x101, (uint32_t)vk, 0xc0000001u); }
    if (g_keys[1] & 0x80) { g_keys[1] = 0; post(0x202, 0, g_mouse_lp); }
    if (g_keys[2] & 0x80) { g_keys[2] = 0; post(0x205, 0, g_mouse_lp); }
}

void rc_apply_video(void) {
    if (!g_win || !g_ren || !g_tex) return;
    int m = ov_scale_mode();
    SDL_SetTextureScaleMode(g_tex, m == 0 ? SDL_ScaleModeLinear : SDL_ScaleModeNearest);
#ifndef __SWITCH__
    SDL_RenderSetIntegerScale(g_ren, m == 2 ? SDL_TRUE : SDL_FALSE);
    SDL_SetWindowFullscreen(g_win, ov_fullscreen() ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
#endif
    present();
}

void rc_apply_volume(void) {
    audio_music_set_volume(g_mu_game * ov_bgm_pct() / 100);
    audio_se_set_volume(g_se_game * ov_se_pct() / 100);
}

int rc_cd_track(void) { return g_cd_track; }

void rc_win32_quit(void) {
    if (g_tex) SDL_DestroyTexture(g_tex);
    if (g_ren) SDL_DestroyRenderer(g_ren);
    if (g_win) SDL_DestroyWindow(g_win);
    SDL_Quit();
}
