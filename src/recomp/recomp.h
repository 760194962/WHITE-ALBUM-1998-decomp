/* The recompiled WhiteAlb.exe: runtime pieces shared by rt.c, win32.c and main.c. */
#ifndef WA_RECOMP_H
#define WA_RECOMP_H
#include <stddef.h>
#include <stdint.h>

#define RC_IAT_LO 0x0047629cu   /* import address table of Ver.2.01 */
#define RC_IAT_HI 0x004764a4u
#define RC_ENTRY  0x00439720u   /* the CRT entry point */

int      rc_load_image(const uint8_t *pe, size_t len, char *err, size_t errlen);
uint32_t rc_callback(uint32_t fn, int n, const uint32_t *args);

/* win32.c */
int  rc_win32_init(const char *game_dir, const char *save_dir, int scale);
void rc_win32_quit(void);
/* ExitProcess lands here (main.c longjmps out of the program). */
void rc_exit(uint32_t code);

#endif
