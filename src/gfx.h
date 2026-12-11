#ifndef WA_GFX_H
#define WA_GFX_H

#include "wa.h"

/* 8-bit 640x480 top-down indexed backbuffer & 256-entry active/target palettes. */
extern uint8_t    g_wa_fb[WA_SCREEN_W * WA_SCREEN_H];
extern WaPalEntry g_wa_pal[256];        /* logical / target palette */
extern WaPalEntry g_wa_pal_cur[256];    /* currently displayed palette (for fades) */
/* Called before each step of a palette fade to redraw the picture (the ending's
 * layers move during fades, as 0x4251a0 redraws with 0x424c20); NULL: no redraw. */
extern void (*g_wa_fade_redraw)(void);

void wa_gfx_init(void);
void wa_gfx_clear(uint8_t color_idx);
void wa_gfx_hline(int x0, int x1, int y, uint8_t color_idx);

/* Palette load & fade operations */
int  wa_gfx_load_c16(const char *pak_name, const char *c16_name, int apply_now);
void wa_gfx_pal_commit(void);
void wa_gfx_pal_fill(uint8_t r, uint8_t g, uint8_t b);
void wa_gfx_pal_lerp_to(const WaPalEntry target[256], uint8_t tr, uint8_t tg, uint8_t tb, int factor_0_255);
void wa_gfx_fade_from_black(int steps);
void wa_gfx_fade_to_black(int steps);
void wa_gfx_fade_from_white(int steps);
void wa_gfx_fade_to_white(int steps);
/* Time-based palette fade (0x4251a0) to (to_solid) or from a solid black/white over ms. */
void wa_gfx_fade_solid_ms(int white, int to_solid, int ms);

/* Blit a standard GRP buffer { uint16_t w, h; uint8_t pixels[w*h]; }.
 * If trans_idx >= 0, pixels equal to trans_idx are skipped. */
void wa_gfx_blit_grp(const uint8_t *grp, size_t grp_size,
                     int dst_x, int dst_y, int trans_idx);

/* 8-step stripe/dither dissolve blit of a 640x480 GRP buffer (step 0..7). */
void wa_gfx_blit_grp_dissolve(const uint8_t *grp, size_t grp_size, int step_0_7);

/* Horizontal curtain fill helper (for x in [x0..x1], fills full screen height). */
void wa_gfx_curtain_x(int x0, int x1, uint8_t col_idx);

/* Blend previous ARGB image with current framebuffer during wa_gfx_render_argb():
 * mode 0 = off, mode 1 = full cross-fade (param=alpha 0..255),
 * mode 2 = left-to-right 64px feathered sweep (param=edge_x 0..704). */
void wa_gfx_blend_start(const uint32_t *from_argb, int mode, int param);
void wa_gfx_blend_stop(void);

/* Blit a specific frame from a decompressed GAD container. */
void wa_gfx_blit_gad(const uint8_t *gad, size_t gad_size, uint32_t frame,
                     int dst_x, int dst_y, int trans_idx);

/* #setp colour preset (0..17) applied at render time to palette indices >= first_idx,
 * and the uniform tone-150 darkening used by novel mode / the in-game menu. */
void wa_gfx_set_setp(int preset, int first_idx);
int  wa_gfx_get_setp(void);
void wa_gfx_set_darken(int amt, int first_idx);
/* The same tone on palette indices first..last only (the schedule dims the room 0x24..0xb3). */
void wa_gfx_set_darken_range(int amt, int first_idx, int last_idx);
/* White flash level (0 = off) for the MES 'f' command (0x40ba00). */
void wa_gfx_set_flash(int amt);

/* Render g_wa_fb + g_wa_pal_cur into a 640x480 ARGB8888 texture buffer. */
void wa_gfx_render_argb(uint32_t *argb);

#endif /* WA_GFX_H */
