#ifndef WA_PANEL_H
#define WA_PANEL_H

#include <stdint.h>

/* #pon / #poff: show or hide the date + HP panel (state kept in the save block). */
void wa_panel_set(int on, int instant);

/* Draw the panel over the frame (ARGB, 640x480) when it is shown. */
void wa_panel_draw(uint32_t *argb);

/* #ton / #toff: the heroine panel at the top right. */
void wa_tpanel_set(int on);
void wa_tpanel_draw(uint32_t *argb);

#endif /* WA_PANEL_H */
