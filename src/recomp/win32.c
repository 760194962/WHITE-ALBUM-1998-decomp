/* The Windows the recompiled WhiteAlb.exe runs on: every function of its import
 * table, done the way Windows 95/98 does them, on SDL2. The program's own code
 * (all of src/recomp/wa_exe.c) is never changed; only what it asks of the system
 * is answered here. Nothing is shortened for the game's sake: when the game
 * relies on a Windows behaviour (SetWindowPos sending WM_SIZE at once, WM_PAINT
 * coming when the queue is empty, DIB_PAL_COLORS going through the selected
 * palette), that behaviour is what is written here. */
#include "recomp_rt.h"
#include "recomp.h"
#include "audio.h"
#include "font.h"
#include "overlay.h"

#include <SDL.h>
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#ifdef _WIN32
#include <direct.h>
#define rc_mkdir(p) _mkdir(p)
#else
#define rc_mkdir(p) mkdir((p), 0755)
#endif

/* ---- import table ---- */
enum {
#define X(a, n, c) API_##n = (a),
#include "win32_imports.h"
#undef X
};
static const struct { uint32_t slot; const char *name; int nargs; } k_api[] = {
#define X(a, n, c) { (a), #n, (c) },
#include "win32_imports.h"
#undef X
};
static int api_index(uint32_t slot) {
    for (size_t i = 0; i < sizeof(k_api) / sizeof(k_api[0]); i++) if (k_api[i].slot == slot) return (int)i;
    return -1;
}

#define ARG(i) RD(esp + 4u + 4u * (uint32_t)(i), 4)

/* ---- memory helpers ---- */
static void mem_get(void *dst, uint32_t a, uint32_t n) {
    uint8_t *d = (uint8_t *)dst;
    for (uint32_t i = 0; i < n; i++) d[i] = (uint8_t)RD(a + i, 1);
}
static void mem_put(uint32_t a, const void *src, uint32_t n) {
    const uint8_t *s = (const uint8_t *)src;
    for (uint32_t i = 0; i < n; i++) WR(a + i, 1, s[i]);
}
static void mem_set(uint32_t a, int v, uint32_t n) { for (uint32_t i = 0; i < n; i++) WR(a + i, 1, (uint32_t)v); }
static void str_get(char *dst, uint32_t a, size_t cap) {
    size_t i = 0;
    if (!a) { dst[0] = 0; return; }
    for (; i + 1 < cap; i++) { char c = (char)RD(a + (uint32_t)i, 1); dst[i] = c; if (!c) return; }
    dst[i] = 0;
}
/* A host pointer for a run of emulated memory that lies in one region. */
static uint8_t *host(uint32_t a, uint32_t n) { return rc_ptr(a, n ? n : 1, 1); }

/* ---- heap: VirtualAlloc regions from the top, blocks from the bottom ----
 * The block list is kept outside the program's memory, so a buffer the game
 * overruns a little (as Windows' own heap lets it) cannot break the heap; every
 * block also has 16 bytes of slack after it, as a Windows heap block has. */
typedef struct { uint32_t addr, size; int used; } Blk;
static Blk *g_blk;
static int g_nblk, g_capblk;
static uint32_t g_vtop = RC_HEAP_VA + RC_HEAP_SZ;   /* VirtualAlloc grows down */
static uint32_t g_brk = RC_HEAP_VA + 0x10000u;      /* block arena end */
static void blk_insert(int at, Blk b) {
    if (g_nblk == g_capblk) { g_capblk = g_capblk ? g_capblk * 2 : 1024; g_blk = (Blk *)realloc(g_blk, sizeof(Blk) * (size_t)g_capblk); }
    memmove(&g_blk[at + 1], &g_blk[at], sizeof(Blk) * (size_t)(g_nblk - at));
    g_blk[at] = b; g_nblk++;
}
static int blk_find(uint32_t a) {
    int lo = 0, hi = g_nblk - 1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (g_blk[m].addr == a) return m; if (g_blk[m].addr < a) lo = m + 1; else hi = m - 1; }
    return -1;
}
static uint32_t heap_alloc(uint32_t n, int zero) {
    uint32_t need = (n + 16u + 15u) & ~15u;
    for (int i = 0; i < g_nblk; i++) {
        Blk *b = &g_blk[i];
        if (b->used || b->size < need) continue;
        if (b->size - need >= 64u) {
            Blk rest = { b->addr + need, b->size - need, 0 };
            b->size = need;
            blk_insert(i + 1, rest);
            b = &g_blk[i];
        }
        b->used = 1;
        memset(host(b->addr, b->size), 0, b->size);
        (void)zero;
        return b->addr;
    }
    if (g_brk + need >= g_vtop) { fprintf(stderr, "[recomp] heap full (%u bytes)\n", n); return 0; }
    Blk b = { g_brk, need, 1 };
    blk_insert(g_nblk, b);
    g_brk += need;
    memset(host(b.addr, need), 0, need);
    return b.addr;
}
static void heap_free(uint32_t a) {
    int i = blk_find(a);
    if (i < 0 || !g_blk[i].used) return;
    g_blk[i].used = 0;
    if (i + 1 < g_nblk && !g_blk[i + 1].used) {
        g_blk[i].size += g_blk[i + 1].size;
        memmove(&g_blk[i + 1], &g_blk[i + 2], sizeof(Blk) * (size_t)(g_nblk - i - 2)); g_nblk--;
    }
    if (i > 0 && !g_blk[i - 1].used) {
        g_blk[i - 1].size += g_blk[i].size;
        memmove(&g_blk[i], &g_blk[i + 1], sizeof(Blk) * (size_t)(g_nblk - i - 1)); g_nblk--;
        i--;
    }
    if (i == g_nblk - 1 && !g_blk[i].used) { g_brk = g_blk[i].addr; g_nblk--; }
}
static uint32_t heap_size(uint32_t a) { int i = blk_find(a); return i < 0 ? 0 : g_blk[i].size - 16u; }

/* VirtualAlloc: reservations are made committed and zeroed at once */
typedef struct { uint32_t base, size; } VRegion;
static VRegion g_vreg[64];
static int g_nvreg;
static uint32_t virt_alloc(uint32_t addr, uint32_t size) {
    if (addr) {
        for (int i = 0; i < g_nvreg; i++)
            if (addr >= g_vreg[i].base && addr + size <= g_vreg[i].base + g_vreg[i].size) return addr & ~0xfffu;
        fprintf(stderr, "[recomp] VirtualAlloc at 0x%08x outside a reservation\n", addr);
        return 0;
    }
    size = (size + 0xffffu) & ~0xffffu;
    if (g_vtop - size <= g_brk || g_nvreg >= 64) return 0;
    g_vtop -= size;
    memset(host(g_vtop, size), 0, size);
    g_vreg[g_nvreg].base = g_vtop; g_vreg[g_nvreg].size = size; g_nvreg++;
    return g_vtop;
}

/* ---- handles ---- */
enum { H_NONE, H_FONT, H_PAL, H_SEM, H_DC, H_MENU, H_HEAP, H_FILE, H_WAVE };
typedef struct { int type; int font_h; uint32_t pal[256]; int npal; FILE *fp; char *save_to; } HObj;
#define NH 256
static HObj g_h[NH];
#define H_BASE 0x00c00000u
static uint32_t h_new(int type) {
    for (int i = 1; i < NH; i++) if (g_h[i].type == H_NONE) { memset(&g_h[i], 0, sizeof g_h[i]); g_h[i].type = type; return H_BASE + (uint32_t)i; }
    return 0;
}
static HObj *h_get(uint32_t h, int type) {
    if (h <= H_BASE || h >= H_BASE + NH) return NULL;
    HObj *o = &g_h[h - H_BASE];
    return (o->type == type) ? o : NULL;
}

/* ---- the window ---- */
#define HWND_MAIN 0x00b00001u
#define HMENU_MAIN 0x00b00002u
#define HDC_WIN   0x00b00003u
static SDL_Window *g_win;
static SDL_Renderer *g_ren;
static SDL_Texture *g_tex;
static uint32_t g_fb[640 * 480];
static uint32_t g_shown[640 * 480];   /* what is on the screen: the picture with the port's menus over it */
static int g_fb_w = 640, g_fb_h = 480;
static uint32_t g_wndproc;
static int g_client_w = 640, g_client_h = 480;
static int g_adj_w = 6, g_adj_h = 44;   /* window minus client, as the last AdjustWindowRect */
static int g_invalid;            /* WM_PAINT pending */
static uint32_t g_dc_pal;        /* palette selected into the window DC */
static uint32_t g_dc_font;
static uint8_t g_keys[256];
static uint32_t g_mouse_lp;      /* last mouse position, as WM_MOUSEMOVE's lParam */
static int g_mu_game = 256, g_se_game = 256;   /* the game's own volumes (0..256) */
static int g_quit;
static char g_title[128] = "WHITE ALBUM";

#define HWND_DLG 0x00b00020u
static int g_dlg_ended, g_lb_n, g_lb_sel;
static uint32_t g_dlg_result;

typedef struct { uint32_t hwnd, msg, wp, lp, time, x, y; } Msg;
#define QN 256
static Msg g_q[QN];
static int g_qh, g_qt;
static void post(uint32_t msg, uint32_t wp, uint32_t lp) {
    int n = (g_qt + 1) % QN;
    if (n == g_qh) return;   /* full: dropped, as Windows does past 10000 */
    Msg *m = &g_q[g_qt];
    m->hwnd = HWND_MAIN; m->msg = msg; m->wp = wp; m->lp = lp; m->time = SDL_GetTicks(); m->x = m->y = 0;
    g_qt = n;
}
static uint32_t send(uint32_t msg, uint32_t wp, uint32_t lp) {
    if (!g_wndproc) return 0;
    uint32_t a[4] = { HWND_MAIN, msg, wp, lp };
    return rc_callback(g_wndproc, 4, a);
}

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
static void present(void) {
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
static uint32_t g_wave_hdr;      /* WAVEHDR being played */
static uint32_t g_wave_cb;       /* window that hears MM_WOM_DONE */
static int16_t *g_wave_pcm;
static void wave_done(void) {
    if (!g_wave_hdr) return;
    uint32_t h = g_wave_hdr;
    g_wave_hdr = 0;
    WR(h + 16, 4, (RD(h + 16, 4) | 1u) & ~0x10u);   /* WHDR_DONE, not WHDR_INQUEUE */
    if (g_wave_cb) post(0x3bd, H_BASE, h);           /* MM_WOM_DONE */
}
static void wave_poll(void) {
    if (g_wave_hdr && audio_se_remaining_ms() == 0) wave_done();
}

/* ---- CD audio through MCI ---- */
static int g_cd_tf = 0;          /* time format: 0 ms, 2 MSF, 10 TMSF */
static int g_cd_track = -1;      /* playing */
static int g_cd_ntracks;
static uint32_t g_cd_play_t0;
static int cd_len_ms(int t) { int ms = audio_track_length_ms(t); return ms < 0 ? 0 : ms; }
static uint32_t msf(int ms) { int f = ms * 75 / 1000; return (uint32_t)(f / 75 / 60) | (uint32_t)((f / 75) % 60) << 8 | (uint32_t)(f % 75) << 16; }

static uint32_t mci(uint32_t dev, uint32_t msg, uint32_t flags, uint32_t parms) {
    switch (msg) {
    case 0x803:   /* MCI_OPEN */
        if (parms) WR(parms + 4, 4, 1);
        if (!g_cd_ntracks) { g_cd_ntracks = 1; for (int t = 2; t < 99 && audio_track_length_ms(t) > 0; t++) g_cd_ntracks = t; }
        return 0;
    case 0x804: case 0x808: case 0x809:   /* CLOSE, STOP, PAUSE */
        audio_music_stop(); g_cd_track = -1; return 0;
    case 0x80d:   /* MCI_SET */
        if (flags & 0x400) g_cd_tf = (int)RD(parms + 4, 4);
        return 0;
    case 0x806: { /* MCI_PLAY: from track (TMSF) to the next */
        uint32_t from = (flags & 4) ? RD(parms + 4, 4) : 0;
        int t = (g_cd_tf == 10) ? (int)(from & 0xff) : 2;
        if (getenv("RC_TRACE")) fprintf(stderr, "[cd] play track %d (flags %x, from %x, to %x, format %d) at %u ms\n", t, flags, from, (flags & 8) ? RD(parms + 8, 4) : 0, g_cd_tf, SDL_GetTicks());
        if (audio_music_play(t, 0) != 0) { g_cd_track = -1; return 0; }
        g_cd_track = t; g_cd_play_t0 = SDL_GetTicks();
        return 0;
    }
    case 0x814: { /* MCI_STATUS */
        uint32_t item = RD(parms + 8, 4), ret = 0;
        switch (item) {
        case 1: /* LENGTH */
            if (flags & 0x10) ret = msf(cd_len_ms((int)RD(parms + 12, 4)));
            else { int s = 0; for (int t = 1; t <= g_cd_ntracks; t++) s += cd_len_ms(t); ret = msf(s); }
            break;
        case 2: /* POSITION */
            if (flags & 0x10) ret = (uint32_t)RD(parms + 12, 4);   /* track start (TMSF: the track) */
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
        WR(parms + 4, 4, ret);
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
    if (!f) { fprintf(stderr, "[recomp] cannot write %s\n", t); ov_notice(SAVE_FAILED); }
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
    if (bad) { fprintf(stderr, "[recomp] writing %s failed\n", path); ov_notice(SAVE_FAILED); }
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
        fprintf(stderr, "[recomp] finishing an interrupted save: %s\n", to);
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
static uint32_t reg_open(uint32_t parent, const char *sub) {
    for (int i = 1; i < 16; i++)
        if (!g_hkey_path[i][0]) {
            const char *pp = (parent >= 0x80000000u) ? (parent == 0x80000001u ? "HKCU" : "HKLM") :
                             (parent < 16 ? g_hkey_path[parent] : "?");
            snprintf(g_hkey_path[i], sizeof g_hkey_path[i], "%s\\%s", pp, sub);
            return (uint32_t)i;
        }
    return 0;
}

/* ---- GDI: DIB to the window ---- */
static uint32_t pal_color(uint32_t pal, int i) {
    HObj *o = h_get(pal, H_PAL);
    if (!o || i >= o->npal) return 0xff000000u;
    return o->pal[i];
}
/* bmi: BITMAPINFOHEADER + 256 WORD (DIB_PAL_COLORS) or RGBQUAD; draws src rect
 * (sx, sy, sw, sh, in DIB coordinates, y up from the bottom) to dst rect */
static void blit_dib(int dx, int dy, int dw, int dh, int sx, int sy, int sw, int sh, uint32_t bits, uint32_t bmi, uint32_t usage) {
    int32_t w = (int32_t)RD(bmi + 4, 4), h = (int32_t)RD(bmi + 8, 4);
    int bpp = (int)RD(bmi + 14, 2);
    if (bpp != 8 || w <= 0 || dw <= 0 || dh <= 0 || sw <= 0 || sh <= 0) return;
    int up = h > 0; if (!up) h = -h;
    uint32_t lut[256];
    uint32_t ncol = RD(bmi + 32, 4); if (!ncol) ncol = 256;
    for (int i = 0; i < 256; i++) {
        if (usage == 1) lut[i] = i < (int)ncol ? pal_color(g_dc_pal, (int)RD(bmi + 40 + 2u * (uint32_t)i, 2)) : 0xff000000u;
        else { uint32_t q = RD(bmi + 40 + 4u * (uint32_t)i, 4); lut[i] = 0xff000000u | (q & 0xffffffu); }
    }
    int stride = (w + 3) & ~3;
    const uint8_t *px = host(bits, (uint32_t)(stride * h));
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
static int take(uint32_t m, int remove) {
    if (g_qh == g_qt) {
        if (!g_invalid) return 0;
        Msg p = { HWND_MAIN, 0x0f, 0, 0, SDL_GetTicks(), 0, 0 };   /* WM_PAINT */
        mem_put(m, &p, 28);
        return 1;
    }
    mem_put(m, &g_q[g_qh], 28);
    if (remove) g_qh = (g_qh + 1) % QN;
    return 1;
}

static void exit_now(uint32_t code) { rc_exit(code); }

/* ---- the shims ---- */
static void ret(int i, uint32_t v) { eax = v; esp += 4u + 4u * (uint32_t)k_api[i].nargs; }

void x86_api(uint32_t slot) {
    int i = api_index(slot);
    if (i < 0) { fprintf(stderr, "[recomp] call through 0x%x, not an import\n", slot); esp += 4; eax = 0; return; }
    uint32_t r = 0;
    static int trace = -1;
    if (trace < 0) trace = getenv("RC_TRACE") != NULL;
    if (trace) fprintf(stderr, "[api] %s(%x, %x, %x, %x)\n", k_api[i].name, ARG(0), ARG(1), ARG(2), ARG(3));
    switch (slot) {
    /* KERNEL32: process and C runtime start-up */
    case API_GetVersion: r = 0xc0000004u; break;   /* Windows 95 */
    case API_GetCommandLineA: {
        static uint32_t s; if (!s) { s = heap_alloc(32, 1); mem_put(s, "WhiteAlb.exe", 13); }
        r = s; break;
    }
    case API_GetEnvironmentStringsW: r = 0; break;   /* not on Windows 95: the CRT falls back to the A form */
    case API_GetEnvironmentStrings: {
        static uint32_t s; if (!s) s = heap_alloc(16, 1);
        r = s; break;
    }
    case API_FreeEnvironmentStringsA: case API_FreeEnvironmentStringsW: r = 1; break;
    case API_GetModuleHandleA: r = ARG(0) ? 0 : RC_IMG_VA; break;
    case API_GetModuleFileNameA: {
        const char *p = FAKE_DIR "WhiteAlb.exe";
        uint32_t n = (uint32_t)strlen(p), cap = ARG(2);
        if (n + 1 > cap) n = cap ? cap - 1 : 0;
        mem_put(ARG(1), p, n); WR(ARG(1) + n, 1, 0);
        r = n; break;
    }
    case API_GetStartupInfoA: mem_set(ARG(0), 0, 68); WR(ARG(0), 4, 68); break;
    case API_GetStdHandle: r = 0xffffffffu; break;
    case API_GetFileType: r = 0; break;
    case API_SetHandleCount: r = ARG(0); break;
    case API_GetACP: case API_GetOEMCP: r = 932; break;
    case API_GetCPInfo: {
        uint32_t p = ARG(1);
        mem_set(p, 0, 20);
        WR(p, 4, 2); WR(p + 4, 1, '?');
        WR(p + 6, 1, 0x81); WR(p + 7, 1, 0x9f); WR(p + 8, 1, 0xe0); WR(p + 9, 1, 0xfc);
        r = 1; break;
    }
    case API_WideCharToMultiByte: r = 0; break;
    case API_GetCurrentProcess: r = 0xffffffffu; break;
    case API_TerminateProcess: exit_now(ARG(1)); break;
    case API_ExitProcess: exit_now(ARG(0)); break;
    case API_UnhandledExceptionFilter: r = 0; break;
    case API_RtlUnwind: r = 0; break;
    case API_GetProcAddress: case API_LoadLibraryA: r = 0; break;
    case API_WriteFile: {
        uint32_t n = ARG(2);
        char buf[512]; uint32_t k = n < sizeof buf - 1 ? n : (uint32_t)sizeof buf - 1;
        mem_get(buf, ARG(1), k); buf[k] = 0;
        fputs(buf, stderr);
        if (ARG(3)) WR(ARG(3), 4, n);
        r = 1; break;
    }
    /* memory */
    case API_HeapCreate: r = h_new(H_HEAP); break;
    case API_HeapDestroy: r = 1; break;
    case API_HeapAlloc: r = heap_alloc(ARG(2), 1); break;
    case API_HeapFree: heap_free(ARG(2)); r = 1; break;
    case API_VirtualAlloc: r = virt_alloc(ARG(0), ARG(1)); break;
    case API_VirtualFree: r = 1; break;
    case API_GlobalAlloc: r = heap_alloc(ARG(1), (ARG(0) & 0x40u) != 0); break;   /* the handle is the pointer */
    case API_GlobalReAlloc: {
        uint32_t old = ARG(0), n = ARG(1), os = heap_size(old);
        uint32_t nw = heap_alloc(n, 1);
        if (nw && old) { uint32_t k = os < n ? os : n; memmove(host(nw, k), host(old, k), k); heap_free(old); }
        r = nw; break;
    }
    case API_GlobalLock: r = ARG(0); break;
    case API_GlobalUnlock: r = 0; break;
    case API_GlobalFree: heap_free(ARG(0)); r = 0; break;
    case API_LockResource: r = ARG(0); break;
    case API_FreeResource: r = 0; break;
    case API_lstrlenA: { uint32_t a = ARG(0), n = 0; if (a) while (RD(a + n, 1)) n++; r = n; break; }
    /* time */
    case API_GetTickCount: {
        static uint32_t skew;
        skew += ov_logo_skip(g_keys);
        /* Windows' clock moves 64 times a second, not every ms: effects that divide the ms gone
           by a step and drop the rest (0x41dbf0, 0x41da60) stand still on shorter ones */
        uint32_t t = SDL_GetTicks() * rc_fast();
        r = (uint32_t)((uint64_t)t * 64u / 1000u * 1000u / 64u) + skew;
        break;
    }
    case API_Sleep: SDL_Delay(ARG(0) / rc_fast()); pump(); break;
    case API_GetLocalTime: {
        time_t t = time(NULL); struct tm *lt = localtime(&t);
        uint16_t st[8] = { (uint16_t)(lt->tm_year + 1900), (uint16_t)(lt->tm_mon + 1), (uint16_t)lt->tm_wday, (uint16_t)lt->tm_mday,
                           (uint16_t)lt->tm_hour, (uint16_t)lt->tm_min, (uint16_t)lt->tm_sec, (uint16_t)(SDL_GetTicks() % 1000) };
        if (getenv("RC_FIXED_TIME")) {   /* tests: the game seeds its random numbers from this, so a fixed clock makes a run repeatable */
            uint16_t f[8] = { 2000, 1, 6, 1, 12, 0, 0, 0 };
            memcpy(st, f, sizeof st);
        }
        mem_put(ARG(0), st, 16); break;
    }
    /* sync: there is one thread */
    case API_CreateSemaphoreA: r = h_new(H_SEM); break;
    case API_WaitForSingleObject: r = 0; break;
    case API_ReleaseSemaphore: if (ARG(2)) WR(ARG(2), 4, 0); r = 1; break;
    /* files */
    case API_OpenFile: {
        char name[260]; str_get(name, ARG(0), sizeof name);
        uint32_t st = ARG(2);
        if (trace) fprintf(stderr, "[api]   OpenFile \"%s\" style %x\n", name, st);
        FILE *f = NULL; char *save_to = NULL;
        if (st & 0x4000u) {   /* OF_EXIST */
            f = open_game_file(name, 0, 0, &save_to);
            if (f) { fclose(f); r = 1; } else r = 0xffffffffu;
            break;
        }
        f = open_game_file(name, (st & 3u) != 0, (st & 0x1000u) != 0, &save_to);
        if (!f) { r = 0xffffffffu; break; }
        uint32_t h = h_new(H_FILE);
        g_h[h - H_BASE].fp = f;
        g_h[h - H_BASE].save_to = save_to;
        r = h; break;
    }
    case API__lread: {
        HObj *o = h_get(ARG(0), H_FILE);
        if (!o) { r = 0xffffffffu; break; }
        uint32_t n = ARG(2), dst = ARG(1), got = 0;
        uint8_t buf[16384];
        while (got < n) {
            size_t k = fread(buf, 1, (n - got) < sizeof buf ? (n - got) : sizeof buf, o->fp);
            if (!k) break;
            mem_put(dst + got, buf, (uint32_t)k); got += (uint32_t)k;
        }
        r = got; break;
    }
    case API__lwrite: {
        HObj *o = h_get(ARG(0), H_FILE);
        if (!o) { r = 0xffffffffu; break; }
        uint32_t n = ARG(2), src = ARG(1);
        uint32_t k = 0;
        while (k < n && fputc((int)RD(src + k, 1), o->fp) != EOF) k++;
        r = k; break;   /* the exe does not look at it: rc_save_close tells the player */
    }
    case API__llseek: {
        HObj *o = h_get(ARG(0), H_FILE);
        if (!o) { r = 0xffffffffu; break; }
        fseek(o->fp, (long)(int32_t)ARG(1), ARG(2) == 0 ? SEEK_SET : ARG(2) == 1 ? SEEK_CUR : SEEK_END);
        r = (uint32_t)ftell(o->fp); break;
    }
    case API__lclose: {
        HObj *o = h_get(ARG(0), H_FILE);
        if (o) {
            if (o->save_to) { rc_save_close(o->fp, o->save_to); free(o->save_to); o->save_to = NULL; }
            else fclose(o->fp);
            o->type = H_NONE;
        }
        r = 0; break;
    }
    /* registry */
    case API_RegOpenKeyExA: case API_RegCreateKeyA: {
        char sub[160]; str_get(sub, ARG(1), sizeof sub);
        uint32_t k = reg_open(ARG(0), sub);
        WR(slot == API_RegCreateKeyA ? ARG(2) : ARG(4), 4, k);
        r = k ? 0 : 1; break;
    }
    case API_RegCloseKey: if (ARG(0) < 16) g_hkey_path[ARG(0)][0] = 0; r = 0; break;
    case API_RegQueryValueExA: {
        char name[64]; str_get(name, ARG(1), sizeof name);
        const char *key = ARG(0) < 16 ? g_hkey_path[ARG(0)] : "";
        r = 2;   /* ERROR_FILE_NOT_FOUND */
        for (int k = 0; k < g_nreg; k++)
            if (!strcmp(g_reg[k].key, key) && !strcasecmp(g_reg[k].name, name)) {
                if (ARG(3)) WR(ARG(3), 4, g_reg[k].type);
                uint32_t cap = ARG(5) ? RD(ARG(5), 4) : 0;
                if (ARG(4)) mem_put(ARG(4), g_reg[k].data, g_reg[k].len < cap ? g_reg[k].len : cap);
                if (ARG(5)) WR(ARG(5), 4, g_reg[k].len);
                r = (ARG(4) && cap < g_reg[k].len) ? 234u : 0u;
                break;
            }
        break;
    }
    case API_RegSetValueExA: {
        char name[64]; str_get(name, ARG(1), sizeof name);
        const char *key = ARG(0) < 16 ? g_hkey_path[ARG(0)] : "";
        int k;
        for (k = 0; k < g_nreg; k++) if (!strcmp(g_reg[k].key, key) && !strcasecmp(g_reg[k].name, name)) break;
        if (k == g_nreg && g_nreg < 64) g_nreg++;
        if (k < 64) {
            snprintf(g_reg[k].key, sizeof g_reg[k].key, "%s", key);
            snprintf(g_reg[k].name, sizeof g_reg[k].name, "%s", name);
            g_reg[k].type = ARG(3);
            g_reg[k].len = ARG(5) < 256 ? ARG(5) : 256;
            mem_get(g_reg[k].data, ARG(4), g_reg[k].len);
            reg_save();
        }
        r = 0; break;
    }
    /* GDI */
    case API_GetDeviceCaps:
        switch (ARG(1)) {
        case 8: r = 640; break; case 10: r = 480; break;    /* HORZRES, VERTRES */
        case 12: r = 32; break; case 14: r = 1; break;      /* BITSPIXEL, PLANES: a true-colour desktop */
        case 38: r = 0x7e99; break;                          /* RASTERCAPS, no RC_PALETTE */
        case 104: r = 0; break; case 106: r = 0; break; case 108: r = 24; break;
        default: r = 0; break;
        }
        break;
    case API_SetStretchBltMode: r = 1; break;
    case API_CreateFontA: { uint32_t h = h_new(H_FONT); int32_t ht = (int32_t)ARG(0); g_h[h - H_BASE].font_h = ht < 0 ? -ht : ht; r = h; break; }
    case API_SelectObject: {
        uint32_t o = ARG(1);
        if (h_get(o, H_FONT)) { r = g_dc_font ? g_dc_font : H_BASE + NH + 1; g_dc_font = o; }
        else r = 0;
        break;
    }
    case API_DeleteObject: { HObj *o = (ARG(0) > H_BASE && ARG(0) < H_BASE + NH) ? &g_h[ARG(0) - H_BASE] : NULL; if (o) o->type = H_NONE; r = 1; break; }
    case API_GetTextMetricsA: {
        HObj *f = h_get(g_dc_font, H_FONT);
        int ht = f ? f->font_h : 16, a, d;
        wa_font_metrics(ht, &a, &d);
        uint32_t p = ARG(1);
        mem_set(p, 0, 56);
        WR(p, 4, (uint32_t)(a + d)); WR(p + 4, 4, (uint32_t)a); WR(p + 8, 4, (uint32_t)d);
        WR(p + 20, 4, (uint32_t)(ht / 2)); WR(p + 24, 4, (uint32_t)ht); WR(p + 28, 4, 400);
        WR(p + 36, 4, 96); WR(p + 40, 4, 96);
        WR(p + 44, 1, 0x20); WR(p + 45, 1, 0xff); WR(p + 46, 1, 0x1f); WR(p + 47, 1, 0x20);
        WR(p + 51, 1, 0x31); WR(p + 52, 1, 128);   /* FIXED_PITCH|TMPF_TRUETYPE|FF_MODERN, SHIFTJIS_CHARSET */
        r = 1; break;
    }
    case API_EnumFontFamiliesA: {
        /* the TrueType Shift-JIS families of a Japanese Windows */
        static const char *const fam[] = {
            "\x82\x6c\x82\x72\x20\x83\x53\x83\x56\x83\x62\x83\x4e",           /* ＭＳ ゴシック */
            "\x82\x6c\x82\x72\x20\x82\x6f\x83\x53\x83\x56\x83\x62\x83\x4e",  /* ＭＳ Ｐゴシック */
            "\x82\x6c\x82\x72\x20\x96\xbe\x92\xa9",                               /* ＭＳ 明朝 */
            "\x82\x6c\x82\x72\x20\x82\x6f\x96\xbe\x92\xa9",                      /* ＭＳ Ｐ明朝 */
            NULL };
        char want[64]; str_get(want, ARG(1), sizeof want);
        uint32_t lf = heap_alloc(64, 1), tm = heap_alloc(64, 1);
        r = 1;
        for (int k = 0; fam[k] && r; k++) {
            if (ARG(1) && strcmp(want, fam[k]) != 0) continue;
            mem_set(lf, 0, 60);
            WR(lf, 4, 16); WR(lf + 16, 4, 400); WR(lf + 23, 1, 128); WR(lf + 27, 1, 0x31);
            mem_put(lf + 28, fam[k], (uint32_t)strlen(fam[k]) + 1);
            uint32_t a[4] = { lf, tm, 4u, ARG(3) };   /* TRUETYPE_FONTTYPE */
            r = rc_callback(ARG(2), 4, a);
        }
        heap_free(lf); heap_free(tm);
        break;
    }
    case API_GetGlyphOutlineA: {
        HObj *f = h_get(g_dc_font, H_FONT);
        int ht = f ? f->font_h : 16, a, d;
        wa_font_metrics(ht, &a, &d);
        WaGlyph g;
        if (wa_font_glyph((uint16_t)ARG(1), ht, &g) != 0) { r = 0xffffffffu; break; }
        uint32_t gm = ARG(3);
        WR(gm, 4, (uint32_t)(g.w ? g.w : 1)); WR(gm + 4, 4, (uint32_t)(g.h ? g.h : 1));
        WR(gm + 8, 4, (uint32_t)g.ox); WR(gm + 12, 4, (uint32_t)(a - g.oy));
        WR(gm + 16, 2, (uint32_t)((ARG(1) > 0xff) ? ht : ht / 2)); WR(gm + 18, 2, 0);
        uint32_t stride = (((uint32_t)g.w + 31u) / 32u) * 4u, need = stride * (uint32_t)g.h;
        if (!ARG(5) || !ARG(4)) { r = need; break; }
        uint32_t out = ARG(5);
        mem_set(out, 0, ARG(4) < need ? ARG(4) : need);
        for (int y = 0; y < g.h; y++)
            for (int x = 0; x < g.w; x++)
                if (g.bits && g.bits[y * g.w + x]) {
                    uint32_t o = out + (uint32_t)y * stride + (uint32_t)(x >> 3);
                    if (o < out + ARG(4)) WR(o, 1, RD(o, 1) | (0x80u >> (x & 7)));
                }
        r = need; break;
    }
    case API_CreatePalette: {
        uint32_t lp = ARG(0), h = h_new(H_PAL);
        HObj *o = &g_h[h - H_BASE];
        o->npal = (int)RD(lp + 2, 2); if (o->npal > 256) o->npal = 256;
        for (int k = 0; k < o->npal; k++) { uint32_t e = RD(lp + 4 + 4u * (uint32_t)k, 4); o->pal[k] = 0xff000000u | (e & 0xffu) << 16 | (e & 0xff00u) | ((e >> 16) & 0xffu); }
        r = h; break;
    }
    case API_SetPaletteEntries: case API_AnimatePalette: {
        HObj *o = h_get(ARG(0), H_PAL);
        uint32_t s = ARG(1), n = ARG(2), e = ARG(3);
        if (!o) { r = 0; break; }
        for (uint32_t k = 0; k < n && s + k < 256; k++) {
            uint32_t v = RD(e + 4 * k, 4);
            o->pal[s + k] = 0xff000000u | (v & 0xffu) << 16 | (v & 0xff00u) | ((v >> 16) & 0xffu);
        }
        if ((int)(s + n) > o->npal) o->npal = (int)(s + n);
        r = (slot == API_SetPaletteEntries) ? n : 1;
        break;
    }
    case API_SelectPalette: r = g_dc_pal; g_dc_pal = ARG(1); break;
    case API_RealizePalette: r = 0; break;
    case API_GetDC: case API_BeginPaint: r = HDC_WIN; if (slot == API_BeginPaint) { g_invalid = 0; mem_set(ARG(1), 0, 64); WR(ARG(1), 4, HDC_WIN); WR(ARG(1) + 16, 4, 640); WR(ARG(1) + 20, 4, 480); } break;
    case API_ReleaseDC: case API_EndPaint: r = 1; break;
    case API_SetDIBitsToDevice:
        /* hdc, xDest, yDest, w, h, xSrc, ySrc, uStartScan, cScanLines, bits, bmi, usage */
        blit_dib((int)ARG(1), (int)ARG(2), (int)ARG(3), (int)ARG(4),
                 (int)ARG(5), (int)RD(ARG(10) + 8, 4) - (int)ARG(6) - (int)ARG(4), (int)ARG(3), (int)ARG(4),
                 ARG(9), ARG(10), ARG(11));
        r = ARG(8); break;
    case API_StretchDIBits: {
        /* hdc, xD, yD, wD, hD, xS, yS, wS, hS, bits, bmi, usage, rop: yS counts from the bottom */
        int hS = (int)ARG(8);
        blit_dib((int)ARG(1), (int)ARG(2), (int)ARG(3), (int)ARG(4),
                 (int)ARG(5), (int)ARG(6), (int)ARG(7), hS, ARG(9), ARG(10), ARG(11));
        r = (uint32_t)hS; break;
    }
    /* USER32: the window */
    case API_RegisterClassExA: g_wndproc = RD(ARG(0) + 8, 4); r = 0xc001; break;
    case API_LoadIconA: case API_LoadCursorA: r = 0x00b00010u; break;
    case API_GetSystemMetrics:
        switch (ARG(0)) { case 0: r = 1920; break; case 1: r = 1080; break; case 4: r = 19; break; case 5: case 6: r = 1; break;
                          case 7: case 8: r = 3; break; case 15: r = 19; break; case 32: case 33: r = 4; break; default: r = 0; break; }
        break;
    case API_CreateWindowExA: {
        str_get(g_title, ARG(2), sizeof g_title);
        uint32_t cs = heap_alloc(48, 1);
        WR(cs + 0, 4, ARG(11)); WR(cs + 4, 4, ARG(10)); WR(cs + 8, 4, ARG(9)); WR(cs + 12, 4, ARG(8));
        WR(cs + 16, 4, ARG(7)); WR(cs + 20, 4, ARG(6)); WR(cs + 24, 4, ARG(5)); WR(cs + 28, 4, ARG(4));
        WR(cs + 32, 4, ARG(3)); WR(cs + 36, 4, ARG(2)); WR(cs + 40, 4, ARG(1)); WR(cs + 44, 4, ARG(0));
        /* Windows sends WM_CREATE before CreateWindowEx returns; this game runs
           its whole session inside that message (0x4386fb -> 0x438010) */
        uint32_t args[4] = { HWND_MAIN, 0x01, 0, cs };
        rc_callback(g_wndproc, 4, args);
        r = HWND_MAIN;
        break;
    }
    case API_UpdateWindow: if (g_invalid) { g_invalid = 0; send(0x0f, 0, 0); } r = 1; break;
    case API_ShowCursor: { static int c = 0; c += ARG(0) ? 1 : -1; SDL_ShowCursor(c >= 0 ? SDL_ENABLE : SDL_DISABLE); r = (uint32_t)c; break; }
    case API_SetWindowPos: {
        /* hwnd, after, x, y, cx, cy, flags: a resize comes back as WM_SIZE at once */
        uint32_t fl = ARG(6);
        if (!(fl & 1u)) {   /* not SWP_NOSIZE */
            int cx = (int)ARG(4), cy = (int)ARG(5);
            g_client_w = cx - g_adj_w; g_client_h = cy - g_adj_h;   /* the frame AdjustWindowRect added */
            if (getenv("RC_TRACE")) fprintf(stderr, "[recomp] window %dx%d -> client %dx%d\n", cx, cy, g_client_w, g_client_h);
            if (g_client_w < 1) g_client_w = 640;
            if (g_client_h < 1) g_client_h = 480;
            send(0x05, 0, ((uint32_t)g_client_h << 16) | (uint32_t)g_client_w);
        }
        r = 1; break;
    }
    case API_AdjustWindowRect: {
        uint32_t p = ARG(0);
        int32_t l = (int32_t)RD(p, 4), t = (int32_t)RD(p + 4, 4), rr = (int32_t)RD(p + 8, 4), b = (int32_t)RD(p + 12, 4);
        l -= 3; rr += 3; t -= 3 + 19 + (ARG(2) ? 19 : 0); b += 3;
        g_adj_w = 6; g_adj_h = 3 + 19 + (ARG(2) ? 19 : 0) + 3;
        WR(p, 4, (uint32_t)l); WR(p + 4, 4, (uint32_t)t); WR(p + 8, 4, (uint32_t)rr); WR(p + 12, 4, (uint32_t)b);
        r = 1; break;
    }
    case API_GetClientRect: { uint32_t p = ARG(1); WR(p, 4, 0); WR(p + 4, 4, 0); WR(p + 8, 4, (uint32_t)g_client_w); WR(p + 12, 4, (uint32_t)g_client_h); r = 1; break; }
    case API_SetRect: { uint32_t p = ARG(0); WR(p, 4, ARG(1)); WR(p + 4, 4, ARG(2)); WR(p + 8, 4, ARG(3)); WR(p + 12, 4, ARG(4)); r = 1; break; }
    case API_InvalidateRect: g_invalid = 1; r = 1; break;
    case API_SetForegroundWindow: r = 1; break;
    case API_GetFocus: r = HWND_MAIN; break;
    case API_EnumWindows: r = 1; break;   /* no other window: no second copy running */
    case API_GetWindowTextA: { uint32_t n = (uint32_t)strlen(g_title), cap = ARG(2); if (n + 1 > cap) n = cap ? cap - 1 : 0; mem_put(ARG(1), g_title, n); WR(ARG(1) + n, 1, 0); r = n; break; }
    case API_GetWindowTextLengthA: r = (uint32_t)strlen(g_title); break;
    case API_WINNLSEnableIME: r = 1; break;
    case API_ChangeDisplaySettingsA: r = 0; break;
    case API_GetSysColor: r = 0xc0c0c0u; break;
    case API_DefWindowProcA: r = 0; break;
    /* menus: kept as the exe sets them, not shown */
    case API_LoadMenuA: case API_GetMenu: r = HMENU_MAIN; break;
    case API_SetMenu: case API_DestroyMenu: case API_ModifyMenuA: r = 1; break;
    case API_GetMenuState: r = 0; break;
    case API_DialogBoxParamA: {
        /* A modal dialog run the way a player who just presses Enter would:
           WM_INITDIALOG, then the default button (IDOK) */
        uint32_t proc = ARG(3), lp = ARG(4);
        g_dlg_ended = 0; g_dlg_result = 0; g_lb_n = 0; g_lb_sel = -1;
        uint32_t a[4] = { HWND_DLG, 0x110, 0, lp };
        rc_callback(proc, 4, a);
        if (!g_dlg_ended) { uint32_t c[4] = { HWND_DLG, 0x111, 1, 0 }; rc_callback(proc, 4, c); }
        r = g_dlg_ended ? g_dlg_result : 1;
        break;
    }
    case API_EndDialog: g_dlg_ended = 1; g_dlg_result = ARG(1); r = 1; break;
    case API_SendDlgItemMessageA:
        /* the dialog's list box */
        switch (ARG(2)) {
        case 0x180: r = g_lb_n < 64 ? (uint32_t)g_lb_n++ : 0xffffffffu; break;   /* LB_ADDSTRING */
        case 0x184: g_lb_n = 0; g_lb_sel = -1; r = 0; break;                      /* LB_RESETCONTENT */
        case 0x186: g_lb_sel = (int)ARG(3); r = 0; break;                         /* LB_SETCURSEL */
        case 0x188: r = (uint32_t)g_lb_sel; break;                                /* LB_GETCURSEL */
        case 0x18b: r = (uint32_t)g_lb_n; break;                                  /* LB_GETCOUNT */
        default: r = 0; break;
        }
        break;
    case API_MessageBoxA: {
        char t[256], c[128]; str_get(t, ARG(1), sizeof t); str_get(c, ARG(2), sizeof c);
        fprintf(stderr, "[recomp] MessageBox: %s / %s\n", c, t);
        r = 1; break;   /* IDOK / yes to quitting */
    }
    /* messages */
    case API_PostMessageA: post(ARG(1), ARG(2), ARG(3)); r = 1; break;
    case API_PostQuitMessage: post(0x12, ARG(0), 0); r = 0; break;
    case API_PeekMessageA: pump(); r = (uint32_t)take(ARG(0), (ARG(4) & 1u) != 0); break;
    case API_GetMessageA:
        for (;;) {
            pump();
            if (take(ARG(0), 1)) { r = RD(ARG(0) + 4, 4) == 0x12 ? 0u : 1u; break; }
            SDL_Delay(5);
        }
        break;
    case API_TranslateMessage: r = 0; break;
    case API_DispatchMessageA: {
        uint32_t m = ARG(0);
        uint32_t a[4] = { RD(m, 4), RD(m + 4, 4), RD(m + 8, 4), RD(m + 12, 4) };
        if (getenv("RC_TRACE")) fprintf(stderr, "[recomp] dispatch msg %x wp %x lp %x\n", a[1], a[2], a[3]);
        if (a[1] == 0x0f && !g_invalid) { r = 0; break; }   /* painted meanwhile */
        r = rc_callback(g_wndproc, 4, a);
        break;
    }
    case API_GetKeyboardState: {
        uint8_t k[256];
        memcpy(k, g_keys, sizeof k);
        ov_poll(k);   /* the port's menus, skip and auto-read */
        mem_put(ARG(0), k, 256);
        r = 1; break;
    }
    /* sound */
    case API_waveOutGetNumDevs: case API_auxGetNumDevs: r = 1; break;
    case API_waveOutGetDevCapsA: { uint32_t p = ARG(1); mem_set(p, 0, ARG(2)); WR(p + 40, 4, 0xfffu); WR(p + 44, 2, 2); WR(p + 48, 4, 0x2cu); r = 0; break; }   /* 52 bytes */
    case API_auxGetDevCapsA: { uint32_t p = ARG(1); mem_set(p, 0, ARG(2)); WR(p + 40, 2, 1); WR(p + 44, 4, 1); r = 0; break; }
    case API_waveOutOpen:
        if (ARG(5) & 1u) { r = 0; break; }   /* WAVE_FORMAT_QUERY */
        if (ARG(0)) WR(ARG(0), 4, H_BASE);
        if (trace) { uint32_t f = ARG(2); fprintf(stderr, "[wave] format %u, %u ch, %u Hz, %u bits\n", RD(f, 2), RD(f + 2, 2), RD(f + 4, 4), RD(f + 14, 2)); }
        g_wave_cb = ((ARG(5) & 0x70000u) == 0x10000u) ? ARG(3) : 0;
        r = 0; break;
    case API_waveOutClose: audio_se_stop(); g_wave_hdr = 0; r = 0; break;
    case API_waveOutPrepareHeader: WR(ARG(1) + 16, 4, RD(ARG(1) + 16, 4) | 2u); r = 0; break;
    case API_waveOutUnprepareHeader: WR(ARG(1) + 16, 4, RD(ARG(1) + 16, 4) & ~2u); r = 0; break;
    case API_waveOutWrite: {
        uint32_t h = ARG(1), data = RD(h, 4), len = RD(h + 4, 4), fl = RD(h + 16, 4), loops = RD(h + 20, 4);
        if (trace) fprintf(stderr, "[wave] write %u bytes, flags %x, loops %u, at %u ms\n", len, fl, loops, SDL_GetTicks());
        audio_se_stop();
        free(g_wave_pcm);
        g_wave_pcm = (int16_t *)malloc(len + 2);
        if (!g_wave_pcm) { r = 7; break; }
        mem_get(g_wave_pcm, data, len);
        audio_se_load(g_wave_pcm, len / 2);
        audio_se_play((fl & 4u) ? (int)(loops ? loops : 1) : 1, 0);
        g_wave_hdr = h;
        WR(h + 16, 4, (fl | 0x10u) & ~1u);   /* WHDR_INQUEUE */
        r = 0; break;
    }
    case API_waveOutReset: audio_se_stop(); wave_done(); r = 0; break;
    case API_waveOutSetVolume: g_se_game = (int)((ARG(1) & 0xffffu) >> 8); rc_apply_volume(); r = 0; break;
    case API_waveOutGetVolume: if (ARG(1)) WR(ARG(1), 4, 0xffffffffu); r = 0; break;
    case API_auxSetVolume: g_mu_game = (int)((ARG(1) & 0xffffu) >> 8); rc_apply_volume(); r = 0; break;
    case API_auxGetVolume: if (ARG(1)) WR(ARG(1), 4, 0xffffffffu); r = 0; break;
    case API_mciSendCommandA: r = mci(ARG(0), ARG(1), ARG(2), ARG(3)); break;
    default:
        fprintf(stderr, "[recomp] %s not done\n", k_api[i].name);
        r = 0; break;
    }
    if (trace && slot != API_mciSendCommandA) fprintf(stderr, "[api]   -> %x\n", r);
    ret(i, r);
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
