/* Days, dates and the people one can meet. Not in wa.h: see line.h. */
#ifndef DAY_H
#define DAY_H

/* day.c */
int  month_part(int day);
void seen_set(int a, int bit);
int  seen_get(int a, int bit);
int  day_of(int month, int mday);
int  date_in(int month1, int mday1, int month2, int mday2);
int  date_is(int month, int mday);
void share_out(int *out, int lo, int hi, int each, int max, int n);
void meet_mark(int n, int first, int len);
void meet_init(void);
int  meet_count(int first, int len);
void meet_again(void);
int  pick_someone(void);
int  pick_place(int who, int first, int n);
int  pick_place_today(int who);
int  random_place(void);
int  meet_today(int go);
int  love_chance(int love);
void meet_scene(void);
int  day_next(int wday);
int  day_next_week(int wday);
int  talk_ok(int who, int place, int kind, int group, int n);
int  talk_count(int who, int place);

#endif
