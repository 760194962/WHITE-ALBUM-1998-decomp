#ifndef WA_SCRIPT_H
#define WA_SCRIPT_H

#include <stdint.h>

void wa_script_init(void);
void wa_script_shutdown(void);

/* Execute a block inside WAMES.pak:n2mes%03d.mes.
 * window_mode: 0 = bottom dialogue box (n2mw000.gad),
 *              1 = system/mini window,
 *              2 = full-screen novel {a ...} mode.
 * If stop_after_waits > 0 (for headless screenshot testing), stops after N 'k' waits.
 * Returns 0 on block completion, 1 if return-to-title requested, -1 on quit. */
int  wa_script_run_mes_ex(int mes_id, int block_id, int stop_after_waits, int window_mode);
int  wa_script_run_mes(int mes_id, int block_id, int stop_after_waits);
void wa_script_set_choice(int idx, const char *text);

/* Choice result helpers for EVE choice-branch opcodes (0x32, 0x33, 0x3eb). */
int  wa_script_last_choice(void);
int  wa_script_run_pending_choice(void);

/* Clear active message text, character sprites, and overlays. */
void wa_script_clear_screen(void);

/* Draw active message window + speaker name + Japanese dialogue text onto ARGB8888. */
void wa_script_draw_overlay(uint32_t *argb);

/* Push the script's #setp preset / novel-mode darkening into the renderer (call before render). */
void wa_script_sync_tone(void);

/* Drop message/menu/tone state when leaving the game (e.g. back to the title). */
void wa_script_reset_view(void);

/* Slot chosen from the in-game ロードする menu (-1 if none); clears it. */
int  wa_script_take_pending_load(void);

/* Date eyecatch shown when a new day starts (exe 0x406200). */
void wa_script_date_eyecatch(int day);
/* Close the message window if it is open (exe 0x417e40). */
void wa_script_close_window(void);
/* Show background id if another scene is up (exe 0x40ccd0), dropping the characters. */
void wa_script_scene_bg(int id);
/* Put MES block (mes, blk) in the message window at once, without waiting (help lines). */
void wa_script_show_text(int mes, int blk);
/* Empty and hide the message window. */
void wa_script_clear_screen_text(void);
/* Dim the room behind the weekly schedule (palette 0x24..0xb3, tone 150). */
void wa_script_set_room_dim(int on);
/* End of the day (state 21): scene out to black, music faded and stopped. */
void wa_script_night_out(void);

/* Ending (src/ending.c): layers drawn over the picture, palettes kept over a new
 * picture's, the scene change 0x404dc0 and the background move 0x405e50. */
void wa_script_ending_hooks(void (*draw)(void), void (*pal)(void));
void wa_script_scene(int kind, int id, int out, int in, int col);
void wa_script_bg_move(int x, int y, int ms_per_px);
void wa_script_compose(void);
/* 0x40cd70(2003, 2, mus): the day end goes out to black; other music stops. */
void wa_script_day_end_out(int mus);
void wa_script_sys_palette(void);

#endif /* WA_SCRIPT_H */
