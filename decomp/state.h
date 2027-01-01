/* The state of a game and its files. Not in wa.h: see line.h. */
#ifndef STATE_H
#define STATE_H

#define GAME_SIZE   0x1774      /* sizeof(Game): what one save file holds */
#define SYSTEM_SIZE 0x4CB8      /* sizeof(System) */
#define SYSTEM_FILE 99

/* state.c */
void game_new(int full);
void game_keep(void);
void system_load(void);
int  save_delete(int n);
int  save_write(int n, void *data);
#ifdef WA_PORT
int  save_copy(int from, int to);
#endif
int  save_load(int n, void *data);

#endif
