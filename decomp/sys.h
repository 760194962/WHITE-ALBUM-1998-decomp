/* Registry and tables of light. Not in wa.h: how many names stand before a function can change the order of
 * its sums (see README.md), so every file includes only what it needs. */
#ifndef SYS_H
#define SYS_H

/* sys.c */
int  reg_get_int(char *key, char *name, DWORD *value);
int  reg_get_str(char *key, char *name, char *value);
void light_init(BYTE *pal);
void light_table(BYTE *out, BYTE first, int n);
void light_table_from(BYTE *out, int first, int n, int floor);
void light_table_dither(BYTE *out, BYTE first, int n);

#endif
