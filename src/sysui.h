#ifndef WA_SYSUI_H
#define WA_SYSUI_H

#include <stdint.h>

/* WhiteAlb.exe system screens drawn over WASYS2.pak:n2s2g000 (see sysui.c). */

/* Title "最初から始める": しおり select -> confirm -> profile entry.
 * Returns the chosen slot (0..4), -1 if backed out to the title, -2 on quit.
 * On success the entered profile is applied by wa_sysui_apply_profile(). */
int  wa_sysui_new_game(void);

/* "続きから始める" / in-game "ロードする": returns slot 0..4, -1 cancel, -2 quit. */
int  wa_sysui_pick_load(void);

/* In-game "セーブする": picks a slot, confirms and writes it. Returns slot or <0. */
int  wa_sysui_save(void);

/* Title "しおりの初期化". Returns 1 if cleared, 0 if declined, -2 on quit. */
int  wa_sysui_init_saves(void);

/* Writes the profile entered by wa_sysui_new_game() into g_wa_state (call after reset). */
void wa_sysui_apply_profile(void);

/* Overlay hook: draws the active system screen; returns 1 if one is active. */
int  wa_sysui_draw(uint32_t *argb);
int  wa_sysui_active(void);

/* Headless reference dump of one screen state. */
int  wa_sysui_dump(const char *what, const char *path);

#endif /* WA_SYSUI_H */
