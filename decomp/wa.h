/* WhiteAlb.exe Ver.2.01 in C, function by function: shared declarations.
 * The address of every function and global is the one it has in the exe. */
#ifndef WA_H
#define WA_H
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#ifdef WA_CHECK     /* check.c runs both versions on the same clock and message box */
HFILE WINAPI chk_OpenFile(LPCSTR name, LPOFSTRUCT of, UINT style);
void WINAPI  chk_GetLocalTime(LPSYSTEMTIME t);
DWORD WINAPI chk_GetTickCount(void);
int WINAPI   chk_MessageBoxA(HWND w, LPCSTR text, LPCSTR title, UINT type);
#define OpenFile     chk_OpenFile
#define GetLocalTime chk_GetLocalTime
#define GetTickCount chk_GetTickCount
#undef  MessageBox
#define MessageBox   chk_MessageBoxA
#endif

#define GMEM_SHARED (GMEM_DDESHARE | GMEM_MOVEABLE | GMEM_ZEROINIT)   /* 0x2042, on every allocation */

typedef struct {            /* entry of a .pak directory, sorted by name */
    char  name[16];
    DWORD size;             /* bytes in the file; 0 for an empty entry */
    DWORD packed;           /* 1: LZSS, begins with its two sizes; 0: stored */
    DWORD offset;
} PakEntry;

/* text.c */
int  str_size(BYTE *s);
int  str_copy(char *dst, char *src);
void str_format(char *out, BYTE *fmt, ...);
void fmt_arg(char *out, BYTE *fmt);
void fmt_string(char *out, BYTE *s, int width, int flags);
int  fmt_width(BYTE *s);
void fmt_number(char *out, int count, int width, int flags);
void name_set_ext(char *name, char *ext);

/* pak.c */
int  lz_unpack(BYTE *src, HGLOBAL *out);
int  file_check(char *name, int saving, int confirm);
int  file_load(char *name, HGLOBAL *out, int check);
int  file_save(char *name, void *data, UINT size, int check, int append, int confirm);
int  pak_load(char *pak, char *name, int unpack, HGLOBAL *out, int check);
int  pak_load_res(HGLOBAL res, char *name, int unpack, HGLOBAL *out, int check);
int  pak_load_open(char *pak, char *name, int unpack, HGLOBAL *out, int check);
void pak_open(char *pak);
void pak_close(void);

/* sys.c */
int  rand_next(int mode);
void mem_copy(void *dst, void *src, int n);
void time_get(int *year, int *month, int *day, int *weekday, int *hour, int *minute, int *second, int *ms);
void timer_start(DWORD *t);
int  timer_wait(DWORD ms, DWORD start);

extern HWND g_hwnd;
extern char g_msg[];
#endif
