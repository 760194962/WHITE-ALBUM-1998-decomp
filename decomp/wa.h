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

typedef struct {            /* a picture and where to draw it (0x34 bytes) */
    int     mode;           /* passed on to pict_draw */
    int     on;             /* drawn only when 1 */
    int     x, y;
    int     ox, oy;         /* point of the picture that goes to x, y */
    HGLOBAL mem;
    WORD   *data;           /* width, height, pixels */
    int     u20;            /* -1: none */
    int     tone;           /* colour table 0..103, -1: none */
    int     u28;            /* -1: none */
    int     u2c, u30;
} Pict;

typedef struct {            /* a loaded file */
    HGLOBAL mem;
    BYTE   *data;
} Data;

/* text.c */
int  str_size(BYTE *s);
int  str_copy(char *dst, char *src);
void str_format(char *out, BYTE *fmt, ...);
void fmt_arg(char *out, BYTE *fmt);
void fmt_string(char *out, BYTE *s, int width, int flags);
int  fmt_width(BYTE *s);
void fmt_number(char *out, int count, int width, int flags);
void name_set_ext(char *name, char *ext);
void byte_copy(char *dst, char *src, int n);
int  str_differs(char *a, char *b);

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

/* pict.c */
void  pict_clear(Pict *p);
void  pict_clear_n(Pict *p, int n);
void  pict_load(char *pak, char *name, Pict *p, int palette);
void  pict_free(Pict *p);
void  pict_free_n(Pict *p, int n);
void  pict_show(Pict *p);
void  pict_show_n(Pict *p, int n);
void  data_load(Data *d, char *pak, char *name, int palette);
void  data_free(Data *d);
BYTE *data_item(Data *d, DWORD i);

/* screen.c */
void  data_clear(Data *d);
void  data_clear_n(Data *d, int n);
void  data_load_fmt(Data *d, char *pak_fmt, int pak_n, char *name_fmt, int name_n);
void  data_free_n(Data *d, int n);
BYTE *data_item_after(Data *d, int i);
void  screen_reset(void);
void  screen_alloc(void);
void  screen_free(void);
void  screen_info(void);
void  clip_reset(void);
void  clip_set(int x0, int y0, int x1, int y1);
void  clip_get(int *x0, int *y0, int *x1, int *y1);
void  screen_clear(void);
int   pict_draw(void *pixels, int w, int h, int ox, int oy, int x, int y, int mode, BYTE *tone, int u28, int u20, int u2c, int u30);

/* palette.c */
void  pal_select(HDC dc);
void  pal_apply(void);
void  pal_load(char *pak, char *name);
int   pal_load_raw(char *pak, char *name, HGLOBAL *out);
void  pal_set(BYTE *p);
void  pal_mask_all(BYTE v);
void  pal_mask_range(int first, int n, BYTE v);
void  pal_load_next(char *pak, char *name);
void  pal_set_next(BYTE *p);
void  pal_fade_start(void);

/* sys.c */
int  rand_next(int mode);
void int_swap(int *a, int *b);
void mem_zero(void *dst, int n);
int  reg_set_int(char *key, char *name, DWORD value);
int  reg_set_str(char *key, char *name, char *value);
void pal_load_n(char *pak, char *fmt, int n, int next);
void pict_load_n(Pict *p, char *pak, char *fmt, int n, int palette);
void data_load_n(Data *d, char *pak, char *fmt, int n, int palette);
void mem_copy(void *dst, void *src, int n);
void time_get(int *year, int *month, int *day, int *weekday, int *hour, int *minute, int *second, int *ms);
void timer_start(DWORD *t);
int  timer_wait(DWORD ms, DWORD start);

extern HWND g_hwnd;
extern char g_msg[];
#endif
