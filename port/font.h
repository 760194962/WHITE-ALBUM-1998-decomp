#ifndef WA_FONT_H
#define WA_FONT_H

#include <stdint.h>

/* Initialize Japanese TrueType font (optional custom_path; NULL auto-detects
 * system font on Windows/Linux or Nintendo Switch shared font via libnx). */
int  wa_font_init(const char *custom_path);
void wa_font_quit(void);

/* Draw a single Shift-JIS or ASCII string onto an ARGB8888 framebuffer with 1px drop shadow.
 * Returns final X position. */
int  wa_font_draw_sjis(uint32_t *argb, int fb_w, int fb_h,
                       int x, int y, int px_size,
                       uint32_t color_argb, uint32_t shadow_argb,
                       const char *sjis_str, int max_chars);

/* 1-bit glyph exactly like WhiteAlb.exe 0x42f030 (GetGlyphOutlineA GGO_BITMAP,
 * "ＭＳ ゴシック" CreateFontA(size,0,...,weight 400)). The glyph's top-left lies at
 * (cell_x + ox, cell_y + oy) where (cell_x, cell_y) is the top-left of the text cell. */
typedef struct {
    int w, h;      /* black box */
    int ox, oy;    /* offset from the cell top-left */
    const uint8_t *bits; /* w*h bytes, 0/1 */
} WaGlyph;

int  wa_font_glyph(uint16_t sjis, int size, WaGlyph *out);
/* tmAscent / tmDescent of that font (GetTextMetricsA). */
void wa_font_metrics(int size, int *ascent, int *descent);

/* Draw Shift-JIS text with WhiteAlb-style 1-bit glyphs.
 * Full-width chars advance `pitch`, half-width chars advance pitch/2.
 * If shadow_argb != 0 a solid shadow is drawn at (+2,+2) first (0x42efcb).
 * Returns the x of the next cell. */
/* Inline colour change inside a text string: WA_TEXT_COLOR_ESC, palette index (1 = the caller's colour).
 * The MES 'cN' control (0x42edb0) puts these in; colours come from wa_text_set_palette(). */
#define WA_TEXT_COLOR_ESC '\x01'
void wa_text_set_palette(const uint32_t argb[256]);
/* Clip the text and its shadow to the string's box (x .. x + width - 1,
 * y .. y + size - 1), as the exe's system screens do; the message window and
 * the name grid do not. on = 2 clips only y. */
void wa_text_set_line_clip(int on);
int  wa_text_draw(uint32_t *argb, int fb_w, int fb_h, int x, int y,
                  const char *sjis, int max_chars, int size, int pitch,
                  uint32_t color_argb, uint32_t shadow_argb);
/* The same characters in Shift-JIS, from UTF-8 (what it does not have becomes a question mark). */
void wa_text_from_utf8(char *out, int n, const char *utf8);
/* Count drawable characters in a Shift-JIS string. */
int  wa_text_len(const char *sjis);

#endif /* WA_FONT_H */
