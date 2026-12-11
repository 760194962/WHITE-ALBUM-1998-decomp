#ifndef WA_MAPSEL_H
#define WA_MAPSEL_H

/* Outing map (exe 0x41fbe0): pick where to meet; sets the next event.
 * Returns the place 0..7, or -1 if nothing was picked. */
int wa_map_select(void);

/* EVE 0x3e9 (exe 0x41fe80): the map run by input script n, as a demo. */
int wa_map_demo(int n);

/* Dev: draw the map for the current save state into a BMP. */
int wa_map_dump(const char *path);

#endif
