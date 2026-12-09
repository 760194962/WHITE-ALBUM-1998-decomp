#ifndef WA_DEBUG_MENU_H
#define WA_DEBUG_MENU_H

#include <stdint.h>

typedef enum {
    WA_DBG_CMD_NONE = 0,
    WA_DBG_CMD_JUMP_SCRIPT,
    WA_DBG_CMD_LEAF_LOGO,
    WA_DBG_CMD_OPENING,
    WA_DBG_CMD_ALBUM,
    WA_DBG_CMD_SOUND_MODE,
    WA_DBG_CMD_STAFF_ROLL,
    WA_DBG_CMD_TITLE
} WaDebugCmd;

/* Returns 1 if the debug overlay is currently open (F9 on PC, ZL+ZR on Switch). */
int        debug_menu_is_open(void);
void       debug_menu_toggle(void);

/* 0=up, 1=down, 2=left, 3=right, 4=ok, 5=cancel, 6=page_down, 7=page_up */
void       debug_menu_input(int action);

/* Poll and consume a queued debug jump command. */
WaDebugCmd debug_menu_take_cmd(int *out_mes_id, int *out_block_id);

/* Force-skip (Ctrl on PC, L/R on Switch) — skips even unread text. */
void       debug_set_force_skip(int held);
int        debug_force_skip_enabled(void);

/* Render HUD / Debug Menu overlay onto the 640x480 ARGB8888 framebuffer. */
void       debug_menu_draw(uint32_t *argb, int w, int h);

#endif /* WA_DEBUG_MENU_H */
