#ifndef WA_SCHEDULE_H
#define WA_SCHEDULE_H

/* Weekly schedule screen (exe 0x421a80): plan the coming days' activities. */
void wa_schedule_week(void);

/* Dev: draw the screen for the current save state into a BMP. */
int  wa_schedule_dump(const char *path);

#endif
