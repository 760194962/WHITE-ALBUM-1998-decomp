/* Changes of the whole picture. Not in wa.h: see line.h. */
#ifndef EFFECT_H
#define EFFECT_H

/* screen.c */
void screen_zoom_in(UINT n, UINT x, UINT y);
void screen_zoom_out(UINT n, UINT x, UINT y);
void screen_mosaic(UINT n, UINT x, UINT y);
void screen_shift(int x, int y);
void screen_wave(UINT n, UINT waves, int t);
void screen_split(UINT n);

/* effect.c */
void screen_effect(int kind, int a, int b, int c, int, int);

#endif
