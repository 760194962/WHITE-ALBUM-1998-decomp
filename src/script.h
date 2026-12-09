#ifndef WA_SCRIPT_H
#define WA_SCRIPT_H

#include <stdint.h>

void wa_script_init(void);
void wa_script_shutdown(void);

/* Execute a block inside WAMES.pak:n2mes%03d.mes.
 * If stop_after_waits > 0 (for headless screenshot testing), stops after N 'k' waits. */
int  wa_script_run_mes(int mes_id, int block_id, int stop_after_waits);

/* Draw active message window + speaker name + Japanese dialogue text onto ARGB8888. */
void wa_script_draw_overlay(uint32_t *argb);

#endif /* WA_SCRIPT_H */
