/* Input, window and menu. Not in wa.h: how many names stand before a function can change the order of
 * its sums (see README.md), so every file includes only what it needs. */
#ifndef WIN_H
#define WIN_H

/* input.c */
void input_read(void);
void input_take(BYTE *held, BYTE *down, BYTE *up);
void input_reset(int pad);

/* win.c */
void game_run(void);
void settings_load(void);
void game_leave(void);
void window_create(HWND w, WPARAM wp, LPARAM lp);
void window_destroy(WPARAM wp, LPARAM lp);
int  window_open(void);
LRESULT CALLBACK window_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp);
void menu_show(void);
void menu_hide(void);
void win_place(int menu);
void menu_follow(void);
void window_char(WPARAM wp, LPARAM lp);
void window_command(WPARAM wp, LPARAM lp);
void display_info(void);
void win_set_size(int size);
void display_start(void);
void display_restore(void);

#endif
