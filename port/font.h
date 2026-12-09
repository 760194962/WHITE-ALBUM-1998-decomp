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

#endif /* WA_FONT_H */
