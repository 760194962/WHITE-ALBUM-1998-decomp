#ifndef WA_SCHEDULE_H
#define WA_SCHEDULE_H

/* Weekly schedule screen (exe 0x421a80): plan the coming days' activities. */
void wa_schedule_week(void);

/* EVE 0x3ea (exe 0x422390): the screen as a demo, worked by an input script. */
void wa_schedule_demo(int script);

/* Dev: draw the screen for the current save state into a BMP. */
int  wa_schedule_dump(const char *path);

#endif
