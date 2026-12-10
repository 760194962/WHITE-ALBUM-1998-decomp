#ifndef WA_EVE_H
#define WA_EVE_H

#include <stdint.h>

/* Execute WAEVE.pak:n2eve%03d.eve bytecode VM starting at current g_wa_state
 * (eve_id, eve_slot, eve_blk, eve_ip).
 * If stop_after_waits > 0, passes stop_after_waits to the first executed
 * message block and stops immediately once reached (for headless verification).
 * Returns 0 on completion, 1 if return-to-title requested, -1 on error/quit. */
int wa_eve_run(int stop_after_waits);

/* Reset state and start a fresh New Game from n2eve000.eve block 0 (Moving-In Prologue). */
int wa_eve_run_new_game(void);

/* Resume execution from currently loaded g_wa_state (e.g. after wa_load_slot). */
int wa_eve_resume_loaded(void);

/* Run one event like 0x4249c0; used by the day loop (src/dayloop.c). */
int wa_eve_run_event(int eve, int blk, int mes, int resume);

/* Present a WAsav00..09.sav slot picker overlay. Returns 0..9 or -1 if cancelled. */
int wa_select_save_slot(const char *save_dir, int for_save);

/* Draw EVE slot picker overlay (called inside wa_script_draw_overlay). */
void wa_eve_draw_overlay(uint32_t *argb);

/* Dev: run one synthetic EVE block on a memory snapshot (differential tests). */
int wa_eve_selftest(const char *in, const char *out, const uint32_t *code, int n);

#endif /* WA_EVE_H */
