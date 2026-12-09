#ifndef WA_DEBUG_MENU_H
#define WA_DEBUG_MENU_H

#include <stdint.h>

/* Returns 1 if the debug overlay is currently open (F9 on PC, ZL+ZR on Switch). */
int  debug_menu_is_open(void);
void debug_menu_toggle(void);

/* 0=up, 1=down, 2=left, 3=right, 4=ok, 5=cancel */
void debug_menu_input(int action);

/* Force-skip (Ctrl on PC, L/R on Switch) — skips even unread text. */
void debug_set_force_skip(int held);
int  debug_force_skip_enabled(void);

/* Render HUD / Debug Menu overlay onto the 640x480 ARGB8888 framebuffer. */
void debug_menu_draw(uint32_t *argb, int w, int h);

#endif /* WA_DEBUG_MENU_H */
