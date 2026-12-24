/* Pieces of the port shared by main.c, win32.c and overlay.c. */
#ifndef WA_PORT_H
#define WA_PORT_H
#include <stdint.h>

int  rc_win32_init(const char *game_dir, const char *save_dir, int scale);
void rc_win32_quit(void);
void w32_exit(int code);            /* the game ends: main.c longjmps out of it */

/* The functions of the game that are running, the innermost last. The files of decomp/ are compiled
 * with -finstrument-functions for this: which menu is asking for a key, see overlay.c. */
#define RC_DEPTH 256
extern void *rc_stack[RC_DEPTH];
extern int   rc_depth;
extern uint32_t rc_count[3];        /* pictures drawn, pictures shown, polls of the keyboard: for the debug menu */
#endif
