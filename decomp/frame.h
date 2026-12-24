/* Frames, waiting, sounds by number. Not in wa.h: see line.h. */
#ifndef FRAME_H
#define FRAME_H

/* frame.c */
void game_play(int a, int b, int c);
void frame_draw(void);
void frame_part(int x0, int y0, int x1, int y1);
void wait_bare(void);
void wait_key(void);
void wait_wave(int key);
void fade_next(int ms);
void effect_run(int fade_ms, int from, int to, int ms, int fade_at, int down);
void effect_run_wave(int fade_ms, int from, int to, int ms, int fade_at, int down);
void sound_init(void);
void sound_exit(void);
int sound_free(int n);
void sound_load(int n, int forever);
void sound_load_own(int n, int forever);
void sound_play(int n, int rank);
void pal_load_num(char *pak, char *fmt, int n, int now);
void tones_make(int unused);
void pal_changed(int now);
void item_draw(Data *d, UINT n, int x, int y, int mode, int pattern, int under);
void item_shadow(Data *d, int n, int x, int y);
void item_fill(Data *d, int n, int x, int y, int unused, int colour);

#endif
