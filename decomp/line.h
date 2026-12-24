/* Lines and rectangles. Not in wa.h: how many names stand before a function can change the order of
 * its sums (see README.md), so every file includes only what it needs. */
#ifndef LINE_H
#define LINE_H

/* clip.c */
int  line_clip(int *x0, int *y0, int *x1, int *y1);

/* line.c */
void line_draw(int x0, int y0, int x1, int y1, BYTE colour);
void box_draw(int x0, int y0, int x1, int y1, BYTE colour);
void box_fill(int x0, int y0, int x1, int y1, BYTE colour);
void line_pattern(int x0, int y, int x1, BYTE colour, BYTE *pattern);
void box_pattern(int x0, int y0, int x1, int y1, BYTE colour, BYTE *pattern);
void line_tone(int x0, int y0, int x1, int y1, BYTE *tone);
void line_dither(int x0, int y0, int x1, int y1, BYTE *tone);
void box_dither(int x0, int y0, int x1, int y1, BYTE *tone);
int  line_point(int x0, int y0, int x1, int y1, int *x, int *y, int n);

#endif
