/* The title menu. Not in wa.h: see line.h. */
#ifndef TITLE_H
#define TITLE_H

/* title.c */
void title_init(void);
void title_free(void);
void title_load(void);
void title_open(int unused);
void title_none(void);
int title_mouse(void);
int title_move(int down, int move);
int title_choose(int cancel);
int title_run(int unused);
void title_draw(void);
void title_a_init(void);
void title_a_free(void);
void title_a_draw(void);
void title_b_init(void);
void title_b_free(void);
void title_b_draw(void);

#endif
