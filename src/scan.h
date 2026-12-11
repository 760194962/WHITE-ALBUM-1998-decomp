#ifndef WA_SCAN_H
#define WA_SCAN_H

#include <stdio.h>

/* Headless auto-play scan (--scan): runs scripts with no waits, picks choices by a
 * fixed policy and counts every gap the port hits (unimplemented EVE opcodes, MES
 * commands/escapes, missing pak entries). */
extern int g_wa_scan;          /* 1 while a scan is running */
extern int g_wa_scan_policy;
extern int g_wa_scan_skip_mes; /* 1: EVE 0x15-0x1a do not run the MES block (EVE-only sweep) */   /* >= 0: always pick that choice (clamped); -1: seeded random */

void wa_scan_note(const char *kind, const char *key);
int  wa_scan_pick_choice(int count);
/* Route file (WA_SCAN_ROUTE): follow a walkthrough's schedule, places and choices. */
int  wa_scan_pick_choice_text(int count, const char *const *texts);
int  wa_scan_route_heroine(void);                 /* -1: none */
int  wa_scan_route_topic(int heroine, unsigned open_mask); /* route "topic h t..": first open preferred, -1 */
int  wa_scan_route_day_type(int day, int pos);    /* -1: any */
int  wa_scan_tick(void);       /* counts one VM step; returns 1 once the step budget is used */
void wa_scan_begin_entry(int budget);
void wa_scan_report(FILE *fp);
void wa_scan_reset(void);

/* Operand dword count for an EVE opcode, as WhiteAlb.exe 0x409000 reads it; -1 if unknown. */
int  wa_eve_op_args(unsigned op);

#endif
