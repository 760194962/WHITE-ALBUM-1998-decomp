/* The debug menu (F9, or ZL + ZR + Plus): see debug.c. */
#ifndef WA_DEBUG_H
#define WA_DEBUG_H
#include <stdint.h>
enum { DBG_UP, DBG_DOWN, DBG_LEFT, DBG_RIGHT, DBG_OK, DBG_BACK, DBG_PREV, DBG_NEXT, DBG_LESS, DBG_MORE };
void dbg_open(void);
int  dbg_input(int a);              /* 0: the menu closes */
void dbg_poll(void);                /* at the game's poll of the keyboard */
void dbg_draw(uint32_t *fb, void (*rect)(uint32_t *, int, int, int, int, uint32_t, int));
extern int dbg_force_skip;          /* skip text that was never read, too */
#endif
