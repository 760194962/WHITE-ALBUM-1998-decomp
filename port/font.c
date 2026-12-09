#include "font.h"
#include "sjis_table.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

    int off = stbtt_GetFontOffsetForIndex(buf, 0);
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
