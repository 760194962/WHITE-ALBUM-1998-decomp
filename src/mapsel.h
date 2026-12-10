#ifndef WA_MAPSEL_H
#define WA_MAPSEL_H

/* Outing map (exe 0x41fbe0): pick where to meet; sets the next event.
 * Returns the place 0..7, or -1 if nothing was picked. */
int wa_map_select(void);

/* Dev: draw the map for the current save state into a BMP. */
int wa_map_dump(const char *path);

#endif
