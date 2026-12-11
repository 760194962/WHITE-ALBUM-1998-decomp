#ifndef WA_ENDING_H
#define WA_ENDING_H

/* Ending staff roll (EVE 0x385). */
void wa_run_ending(int cleared_before);
/* Save a picture every 2 s of the ending into `dir` (offline checks); NULL stops. */
void wa_ending_set_shots(const char *dir);

#endif /* WA_ENDING_H */
