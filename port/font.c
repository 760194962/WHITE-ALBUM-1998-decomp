#include "font.h"
#include "sjis_table.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#ifdef __SWITCH__
#include <switch.h>
#endif

#define STB_TRUETYPE_IMPLEMENTATION
#include "third_party/stb_truetype.h"

static uint8_t     *g_font_buf = NULL;
static int          g_font_owned = 0;
static stbtt_fontinfo g_font_info;
static int          g_font_ready = 0;

static int load_font_file(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return -1;
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    if (sz <= 0) { fclose(fp); return -1; }
    fseek(fp, 0, SEEK_SET);
    uint8_t *buf = (uint8_t *)malloc((size_t)sz);
    if (!buf) { fclose(fp); return -1; }
    if (fread(buf, 1, (size_t)sz, fp) != (size_t)sz) {
        free(buf);
        fclose(fp);
        return -1;
    }
    fclose(fp);

    /* the original asks for "ＭＳ Ｐゴシック", the third face of msgothic.ttc (the first is the fixed-width MS Gothic) */
    int idx = 0;
    { size_t n = strlen(path); if (n >= 11 && strcasecmp(path + n - 11, "msgothic.ttc") == 0 && stbtt_GetFontOffsetForIndex(buf, 2) >= 0) idx = 2; }
    int off = stbtt_GetFontOffsetForIndex(buf, idx);
    if (off < 0 || !stbtt_InitFont(&g_font_info, buf, off)) {
        free(buf);
        return -1;
    }
    g_font_buf = buf;
    g_font_owned = 1;
    g_font_ready = 1;
    fprintf(stderr, "[WA-FONT] Loaded TrueType font: %s\n", path);
    return 0;
}

int wa_font_init(const char *custom_path) {
    if (g_font_ready) return 0;
    if (custom_path && load_font_file(custom_path) == 0) return 0;

#ifdef __SWITCH__
    if (R_SUCCEEDED(plInitialize(PlServiceType_User))) {
        PlFontData font;
        if (R_SUCCEEDED(plGetSharedFontByType(&font, PlSharedFontType_Standard))) {
            int off = stbtt_GetFontOffsetForIndex((const unsigned char *)font.address, 0);
            if (off >= 0 && stbtt_InitFont(&g_font_info, (const unsigned char *)font.address, off)) {
                g_font_buf = (uint8_t *)font.address;
                g_font_owned = 0;
                g_font_ready = 1;
                return 0;
            }
        }
    }
#elif defined(_WIN32)
    static const char *win_fonts[] = {
        "C:/Windows/Fonts/msgothic.ttc",
        "C:/Windows/Fonts/YuGothM.ttc",
        "C:/Windows/Fonts/meiryo.ttc",
        "C:/Windows/Fonts/msmincho.ttc",
        "C:/Windows/Fonts/yumin.ttf",
        NULL
    };
    for (int i = 0; win_fonts[i]; i++) {
        if (load_font_file(win_fonts[i]) == 0) return 0;
    }
#else
    static const char *linux_fonts[] = {
        "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
        "/usr/share/fonts/noto-cjk/NotoSansCJK-Regular.ttc",
        "/usr/share/fonts/truetype/fonts-japanese-gothic.ttf",
        "/usr/share/fonts/truetype/takao-gothic/TakaoPGothic.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        NULL
    };
    for (int i = 0; linux_fonts[i]; i++) {
        if (load_font_file(linux_fonts[i]) == 0) return 0;
    }
#endif
    fprintf(stderr, "[WA-FONT] Warning: no Japanese TrueType font found!\n");
    return -1;
}

void wa_font_quit(void) {
    if (g_font_owned && g_font_buf) free(g_font_buf);
    g_font_buf = NULL;
    g_font_owned = 0;
    g_font_ready = 0;
#ifdef __SWITCH__
    plExit();
#endif
}

static inline void blend_pixel(uint32_t *dst, uint32_t col, uint8_t alpha) {
    if (alpha == 0) return;
    if (alpha == 255) { *dst = col; return; }
    uint32_t d = *dst;
    uint32_t inv = 255u - alpha;
    uint32_t r = (((col >> 16) & 0xFFu) * alpha + ((d >> 16) & 0xFFu) * inv) / 255u;
    uint32_t g = (((col >> 8)  & 0xFFu) * alpha + ((d >> 8)  & 0xFFu) * inv) / 255u;
    uint32_t b = ((col & 0xFFu)         * alpha + (d & 0xFFu)         * inv) / 255u;
    *dst = 0xFF000000u | (r << 16) | (g << 8) | b;
}

static void draw_glyph(uint32_t *argb, int fb_w, int fb_h,
                       int pen_x, int baseline_y, float scale,
                       uint32_t cp, uint32_t col, uint32_t shadow,
                       int *out_adv) {
    int adv = 0, lsb = 0;
    stbtt_GetCodepointHMetrics(&g_font_info, (int)cp, &adv, &lsb);
    if (out_adv) *out_adv = (int)(adv * scale + 0.5f);

    int gw = 0, gh = 0, xoff = 0, yoff = 0;
    unsigned char *bmp = stbtt_GetCodepointBitmap(&g_font_info, 0, scale, (int)cp,
                                                  &gw, &gh, &xoff, &yoff);
    if (!bmp) return;

    int gx = pen_x + xoff;
    int gy = baseline_y + yoff;

    /* 1px drop shadow */
    if (shadow != 0) {
        for (int j = 0; j < gh; j++) {
            int dy = gy + j + 1;
            if (dy < 0 || dy >= fb_h) continue;
            for (int i = 0; i < gw; i++) {
                int dx = gx + i + 1;
                if (dx < 0 || dx >= fb_w) continue;
                uint8_t a = bmp[j * gw + i];
                if (a > 24) blend_pixel(&argb[dy * fb_w + dx], shadow, a);
            }
        }
    }

    /* Foreground glyph */
    for (int j = 0; j < gh; j++) {
        int dy = gy + j;
        if (dy < 0 || dy >= fb_h) continue;
        for (int i = 0; i < gw; i++) {
            int dx = gx + i;
            if (dx < 0 || dx >= fb_w) continue;
            uint8_t a = bmp[j * gw + i];
            if (a > 16) blend_pixel(&argb[dy * fb_w + dx], col, a);
        }
    }
    stbtt_FreeBitmap(bmp, NULL);
}

int wa_font_draw_sjis(uint32_t *argb, int fb_w, int fb_h,
                      int x, int y, int px_size,
                      uint32_t color_argb, uint32_t shadow_argb,
                      const char *sjis_str, int max_chars) {
    if (!g_font_ready || !argb || !sjis_str) return x;
    float scale = stbtt_ScaleForPixelHeight(&g_font_info, (float)px_size);
    int ascent = 0, descent = 0, line_gap = 0;
    stbtt_GetFontVMetrics(&g_font_info, &ascent, &descent, &line_gap);
    int baseline = y + (int)(ascent * scale + 0.5f);

    const uint8_t *p = (const uint8_t *)sjis_str;
    int drawn = 0;
    int pen_x = x;

    while (*p && (max_chars < 0 || drawn < max_chars)) {
        uint32_t cp = 0;
        if (p[0] < 0x80) {
            cp = p[0];
            p += 1;
        } else if (p[0] >= 0xA1 && p[0] <= 0xDF) {
            cp = 0xFF61u + (p[0] - 0xA1u);
            p += 1;
        } else if (p[1] != 0) {
            cp = sjis_to_ucs2(p[0], p[1]);
            p += 2;
        } else {
            break;
        }
        if (cp == 0) cp = 0x3000u; /* full-width space fallback */
        int adv = px_size;
        draw_glyph(argb, fb_w, fb_h, pen_x, baseline, scale, cp, color_argb, shadow_argb, &adv);
        pen_x += adv;
        drawn++;
    }
    return pen_x;
}

/* ------------------------------------------------------------------------- */
/* 1-bit glyph renderer (WhiteAlb.exe 0x42c950 CreateFontA + 0x42f030          */
/* GetGlyphOutlineA(GGO_BITMAP)).                                             */
/* ------------------------------------------------------------------------- */

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#define WA_GLYPH_CACHE 4096
#define WA_GLYPH_MAX   (64 * 64)

typedef struct {
    uint32_t key;   /* (size << 16) | sjis, 0 = empty */
    int      w, h, ox, oy;
    uint8_t *bits;
} WaGlyphSlot;

static WaGlyphSlot g_gcache[WA_GLYPH_CACHE];

#ifdef _WIN32
static HDC   g_gdi_dc = NULL;
static HFONT g_gdi_font = NULL;
static int   g_gdi_size = 0;
static int   g_gdi_ascent = 0;
static int   g_gdi_descent = 0;
static int   g_gdi_failed = 0;

static int gdi_select(int size) {
    if (g_gdi_failed) return -1;
    if (g_gdi_dc && g_gdi_size == size) return 0;
    if (!g_gdi_dc) {
        g_gdi_dc = CreateCompatibleDC(NULL);
        if (!g_gdi_dc) { g_gdi_failed = 1; return -1; }
        /* The exe asks its own window DC, which is true colour today. GDI hints
           glyphs differently for a DC of 8 bits or less (a bare memory DC is
           1-bit): select a 32-bit DIB so the bitmaps match the original. */
        BITMAPINFO bi;
        memset(&bi, 0, sizeof(bi));
        bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
        bi.bmiHeader.biWidth = 8;
        bi.bmiHeader.biHeight = 8;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        void *px = NULL;
        HBITMAP bmp = CreateDIBSection(g_gdi_dc, &bi, DIB_RGB_COLORS, &px, NULL, 0);
        if (bmp) SelectObject(g_gdi_dc, bmp);
    }
    /* "ＭＳ ゴシック" in Shift-JIS (registry font_name default) */
    static const char face[] = "\x82\x6c\x82\x72\x20\x83\x53\x83\x56\x83\x62\x83\x4e";
    HFONT f = CreateFontA(size, 0, 0, 0, 400, 0, 0, 0, DEFAULT_CHARSET,
                          0, 0, 0, 0, face);
    if (!f) { g_gdi_failed = 1; return -1; }
    SelectObject(g_gdi_dc, f);
    if (g_gdi_font) DeleteObject(g_gdi_font);
    g_gdi_font = f;
    g_gdi_size = size;
    TEXTMETRICA tm;
    GetTextMetricsA(g_gdi_dc, &tm);
    g_gdi_ascent = tm.tmAscent;
    g_gdi_descent = tm.tmDescent;
    return 0;
}

static int gdi_glyph(uint16_t code, int size, WaGlyphSlot *s) {
    if (gdi_select(size) != 0) return -1;
    GLYPHMETRICS gm;
    MAT2 m = { {0, 1}, {0, 0}, {0, 0}, {0, 1} };
    DWORD need = GetGlyphOutlineA(g_gdi_dc, code, GGO_BITMAP, &gm, 0, NULL, &m);
    if (need == GDI_ERROR) return -1;
    s->w = (int)gm.gmBlackBoxX;
    s->h = (int)gm.gmBlackBoxY;
    s->ox = gm.gmptGlyphOrigin.x;
    s->oy = g_gdi_ascent - gm.gmptGlyphOrigin.y;
    if (need == 0) { s->w = s->h = 0; s->bits = NULL; return 0; }
    uint8_t *raw = (uint8_t *)malloc(need);
    if (!raw) return -1;
    GetGlyphOutlineA(g_gdi_dc, code, GGO_BITMAP, &gm, need, raw, &m);
    int stride = ((s->w + 31) / 32) * 4;
    s->bits = (uint8_t *)calloc((size_t)(s->w * s->h) + 1, 1);
    for (int y = 0; y < s->h; y++)
        for (int x = 0; x < s->w; x++)
            s->bits[y * s->w + x] = (raw[y * stride + (x >> 3)] >> (7 - (x & 7))) & 1;
    free(raw);
    return 0;
}
#endif

static uint32_t sjis_to_cp(uint16_t code) {
    if (code < 0x80) return code;
    if (code >= 0xA1 && code <= 0xDF) return 0xFF61u + (code - 0xA1u);
    uint32_t cp = sjis_to_ucs2((uint8_t)(code >> 8), (uint8_t)code);
    return cp ? cp : 0x3000u;
}

static int stb_glyph(uint16_t code, int size, WaGlyphSlot *s) {
    if (!g_font_ready) return -1;
    float scale = stbtt_ScaleForPixelHeight(&g_font_info, (float)size);
    int ascent = 0, descent = 0, gap = 0;
    stbtt_GetFontVMetrics(&g_font_info, &ascent, &descent, &gap);
    int base = (int)(ascent * scale + 0.5f);
    int gw = 0, gh = 0, xo = 0, yo = 0;
    unsigned char *bmp = stbtt_GetCodepointBitmap(&g_font_info, 0, scale, (int)sjis_to_cp(code),
                                                  &gw, &gh, &xo, &yo);
    s->w = gw; s->h = gh; s->ox = xo; s->oy = base + yo; s->bits = NULL;
    if (!bmp) return 0;
    s->bits = (uint8_t *)calloc((size_t)(gw * gh) + 1, 1);
    for (int i = 0; i < gw * gh; i++) s->bits[i] = bmp[i] >= 128;
    stbtt_FreeBitmap(bmp, NULL);
    return 0;
}

void wa_font_metrics(int size, int *ascent, int *descent) {
#ifdef _WIN32
    if (gdi_select(size) == 0) { *ascent = g_gdi_ascent; *descent = g_gdi_descent; return; }
#endif
    int a = 0, d = 0, gap = 0;
    if (g_font_ready) {
        float scale = stbtt_ScaleForPixelHeight(&g_font_info, (float)size);
        stbtt_GetFontVMetrics(&g_font_info, &a, &d, &gap);
        *ascent = (int)(a * scale + 0.5f);
        *descent = size - *ascent;
        return;
    }
    *ascent = size * 7 / 8; *descent = size - *ascent;
}

int wa_font_glyph(uint16_t sjis, int size, WaGlyph *out) {
    uint32_t key = ((uint32_t)size << 16) | sjis;
    uint32_t h = (key * 2654435761u) % WA_GLYPH_CACHE;
    for (int probe = 0; probe < WA_GLYPH_CACHE; probe++) {
        WaGlyphSlot *s = &g_gcache[(h + (uint32_t)probe) % WA_GLYPH_CACHE];
        if (s->key == key) {
            out->w = s->w; out->h = s->h; out->ox = s->ox; out->oy = s->oy; out->bits = s->bits;
            return 0;
        }
        if (s->key == 0) {
            int rc = -1;
#ifdef _WIN32
            rc = gdi_glyph(sjis, size, s);
#endif
            if (rc != 0) rc = stb_glyph(sjis, size, s);
            if (rc != 0) return -1;
            s->key = key;
            out->w = s->w; out->h = s->h; out->ox = s->ox; out->oy = s->oy; out->bits = s->bits;
            return 0;
        }
    }
    return -1;
}

void wa_text_from_utf8(char *out, int n, const char *s) {
    static uint16_t *back;                  /* character -> code, made at the first use */
    char *end = out + n - 2;
    if (!back && (back = (uint16_t *)calloc(65536, sizeof *back)))
        for (int hi = 0xFC; hi >= 0x81; hi--)
            for (int lo = 0xFC; lo >= 0x40 && !(hi >= 0xA0 && hi < 0xE0); lo--) {
                uint16_t c = lo == 0x7F ? 0 : sjis_to_ucs2((uint8_t)hi, (uint8_t)lo);
                if (c) back[c] = (uint16_t)(hi << 8 | lo);
            }
    while (*s && out < end) {
        uint32_t c = (uint8_t)*s++;
        int more = c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        if (more) c &= more == 2 ? 0x0F : 0x1F;
        while (more-- && *s) c = c << 6 | ((uint8_t)*s++ & 0x3F);
        if (c < 0x80) *out++ = (char)c;
        else if (c >= 0xFF61 && c <= 0xFF9F) *out++ = (char)(c - 0xFF61 + 0xA1);
        else if (back && c < 65536 && back[c]) { *out++ = (char)(back[c] >> 8); *out++ = (char)back[c]; }
        else *out++ = '?';
    }
    *out = 0;
}

static const uint8_t *next_sjis(const uint8_t *p, uint16_t *code, int *wide) {
    if (p[0] >= 0x81 && p[0] != 0xA0 && (p[0] < 0xA1 || p[0] > 0xDF) && p[0] < 0xFD && p[1]) {
        *code = (uint16_t)((p[0] << 8) | p[1]);
        *wide = 1;
        return p + 2;
    }
    *code = p[0];
    *wide = 0;
    return p + 1;
}

static uint32_t g_text_pal[256];

void wa_text_set_palette(const uint32_t argb[256]) {
    memcpy(g_text_pal, argb, sizeof(g_text_pal));
}

int wa_text_len(const char *sjis) {
    const uint8_t *p = (const uint8_t *)sjis;
    int n = 0;
    while (p && *p) {
        if (*p == (uint8_t)WA_TEXT_COLOR_ESC) { p += p[1] ? 2 : 1; continue; }
        uint16_t c; int w; p = next_sjis(p, &c, &w); n++;
    }
    return n;
}

static void put_glyph(uint32_t *argb, int fb_w, int fb_h, int x, int y, int y_end,
                      int x_end, const WaGlyph *g, uint32_t col) {
    if (!g->bits) return;
    for (int j = 0; j < g->h; j++) {
        int dy = y + g->oy + j;
        if (dy < 0 || dy >= fb_h || dy >= y_end) continue;
        for (int i = 0; i < g->w; i++) {
            int dx = x + g->ox + i;
            if (dx < 0 || dx >= fb_w || dx >= x_end) continue;
            if (g->bits[j * g->w + i]) argb[dy * fb_w + dx] = col;
        }
    }
}

static int g_line_clip = 0;

void wa_text_set_line_clip(int on) { g_line_clip = on; }

int wa_text_draw(uint32_t *argb, int fb_w, int fb_h, int x, int y,
                 const char *sjis, int max_chars, int size, int pitch,
                 uint32_t color_argb, uint32_t shadow_argb) {
    if (!argb || !sjis) return x;
    const uint8_t *p = (const uint8_t *)sjis;
    int n = 0;
    const uint32_t base_col = color_argb;
    /* line clip: the box of the whole string, x .. x + width - 1, y .. y + size - 1 */
    int x_end = fb_w, y_end = fb_h;
    if (g_line_clip) {
        const uint8_t *q = p;
        int w = 0, k = 0;
        while (*q && (max_chars < 0 || k < max_chars)) {
            if (*q == (uint8_t)WA_TEXT_COLOR_ESC) { q += q[1] ? 2 : 1; continue; }
            uint16_t c; int wd;
            q = next_sjis(q, &c, &wd);
            w += wd ? pitch : pitch / 2;
            k++;
        }
        if (g_line_clip != 2) x_end = x + w;
        y_end = y + size;
    }
    while (*p && (max_chars < 0 || n < max_chars)) {
        if (*p == (uint8_t)WA_TEXT_COLOR_ESC) {
            uint8_t idx = p[1];
            color_argb = (idx <= 1 || !g_text_pal[idx]) ? base_col : g_text_pal[idx];
            p += idx ? 2 : 1;
            continue;
        }
        uint16_t code; int wide;
        p = next_sjis(p, &code, &wide);
        WaGlyph g;
        if (code != 0x8140 && code != 0x20 && wa_font_glyph(code, size, &g) == 0) {
            if (shadow_argb) put_glyph(argb, fb_w, fb_h, x + 2, y + 2, y_end, x_end, &g, shadow_argb);
            put_glyph(argb, fb_w, fb_h, x, y, y_end, x_end, &g, color_argb);
        }
        x += wide ? pitch : pitch / 2;
        n++;
    }
    return x;
}
