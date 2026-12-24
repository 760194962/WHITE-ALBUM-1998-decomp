/* WhiteAlb.exe Ver.2.01 in C, function by function: shared declarations.
 * The address of every function and global is the one it has in the exe. */
#pragma once    /* and no name for it: how many names there are matters, see README.md */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>

/* A number that may be an address: the original keeps addresses in plain ints. The port, which runs
 * with 64 bits, sets another type on the command line. */
#ifndef ADDR
#define ADDR int
#endif

#ifdef WA_CHECK     /* check.c runs both versions on the same clock and message box */
HFILE WINAPI chk_OpenFile(LPCSTR name, LPOFSTRUCT of, UINT style);
void WINAPI  chk_GetLocalTime(LPSYSTEMTIME t);
DWORD WINAPI chk_GetTickCount(void);
int WINAPI   chk_MessageBoxA(HWND w, LPCSTR text, LPCSTR title, UINT type);
#define OpenFile     chk_OpenFile
#define GetLocalTime chk_GetLocalTime
#define GetTickCount chk_GetTickCount
MCIERROR WINAPI chk_mciSendCommandA(MCIDEVICEID dev, UINT msg, DWORD how, DWORD p);
#undef  mciSendCommand
#define mciSendCommand chk_mciSendCommandA
#undef  MessageBox
#define MessageBox   chk_MessageBoxA
#ifndef WA_REAL     /* all but frame.c: these only write down that they were called */
#define frame_show   chk_frame_show
#define wait_ms      chk_wait_ms
#define wait_wave    chk_wait_wave
#define sound_free   chk_sound_free
#define sound_load   chk_sound_load
#define sound_play   chk_sound_play
#define pal_load_num chk_pal_load_num
#endif
#ifdef WA_DAYS      /* day.c: the generator of the game can run into a short circle, and then it asks for ever */
#define rand_next    chk_rand_next
#endif
#ifdef WA_TAGS      /* tag.c */
#define snow_rate    chk_snow_rate
#define snow_start   chk_snow_start
#define snow_stop    chk_snow_stop
#define rain_rate    chk_rain_rate
#define rain_start   chk_rain_start
#define rain_stop    chk_rain_stop
#define blow_rate    chk_blow_rate
#define blow_start   chk_blow_start
#define blow_stop    chk_blow_stop
#endif
#endif

#define GMEM_SHARED (GMEM_DDESHARE | GMEM_MOVEABLE | GMEM_ZEROINIT)   /* 0x2042, on every allocation */

/* A variable of one file. check.c sets and compares some, so there they are its own. */
#ifdef WA_CHECK
#define LOCAL extern
#elif defined WA_PORT     /* the port looks at some of them */
#define LOCAL
#else
#define LOCAL static
#endif

typedef struct {            /* entry of a .pak directory, sorted by name */
    char  name[16];
    DWORD size;             /* bytes in the file; 0 for an empty entry */
    DWORD packed;           /* 1: LZSS, begins with its two sizes; 0: stored */
    DWORD offset;
} PakEntry;

typedef struct {            /* a picture and where to draw it (0x34 bytes) */
    int     mode;           /* 0: every point, 1: 0 is transparent */
    int     on;             /* drawn only when 1 */
    int     x, y;
    int     ox, oy;         /* point of the picture that goes to x, y */
    HGLOBAL mem;
    WORD   *data;           /* width, height, pixels */
    int     fill;           /* one colour in place of the picture's, -1: none */
    int     pattern;        /* 0..103, 16 x 16 points laid over the screen, -1: none */
    int     under;          /* colour where the pattern is set, 0: the screen stays, -1: no pattern */
    BYTE   *table;          /* colour table, and how to use it (see pict_draw) */
    int     kind;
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
void  back_alloc(void);
void  back_free(void);
void  screen_blit(void);
void  screen_paint(void);
void  clip_reset(void);
void  clip_set(int x0, int y0, int x1, int y1);
void  clip_get(int *x0, int *y0, int *x1, int *y1);
void  screen_clear(void);
int   pict_draw(BYTE *src, int w, int h, int ox, int oy, int x, int y, int mode, BYTE *pattern, int under, int fill,
                BYTE *table, int kind);

/* palette.c */
void  pal_init(HDC dc);
void  pal_select(HDC dc);
void  pal_restore(void);
void  pal_apply(void);
void  pal_set_one(int n, PALETTEENTRY *c);
void  pal_load(char *pak, char *name);
void  pal_get_one(PALETTEENTRY *c, int n);
int   pal_load_raw(char *pak, char *name, HGLOBAL *out);
void  pal_set(BYTE *p);
void  pal_mask_all(BYTE v);
void  pal_mask_range(int first, int n, BYTE v);
void  pal_load_next(char *pak, char *name);
void  pal_set_next(BYTE *p);
void  pal_fade_start(void);
void  pal_tint_next(int level, int r, int g, int b, int mode);
void  pal_fade(HDC dc, int level);
void  pal_fade_run(int step, DWORD ms);
void  fade_from_black(DWORD ms);
void  fade_to_black(DWORD ms);
void  fade_from_white(DWORD ms);
void  fade_to_white(DWORD ms);
void  pal_refresh(void);
void  pal_refresh_fade(void);

/* wave.c */
void wave_exit(HWND);
int  wave_shut_device(HWND w);
int  wave_open(HWND w);
void wave_reset(void);
int  wave_load(char *pak, char *name, int loops);
DWORD wave_find(BYTE *riff, BYTE **data);
void wave_free(int slot);
void wave_free_all(void);
void wave_stop(int wait);
int  wave_play(int slot, int rank);
void wave_shut(int fade);
void volume_devices(void);
void volume_get(void);
void volume_set(int back);
void volume_fade_out(void);
void wave_on(void);
void wave_off(void);

/* sys.c */
int  sine(int deg);
void cursor_show(int on);
DWORD rand_next(int mode);
void int_swap(int *a, int *b);
void mem_zero(void *dst, int n);
void screen_show(DWORD ms);
void screen_show_clear(DWORD ms);
int  reg_set_int(char *key, char *name, DWORD value);
int  reg_set_str(char *key, char *name, char *value);
int  wave_load_n(char *pak, char *fmt, int n, int loops, int unused, int forever);
void wave_free_n(int slot);
int  wave_play_n(int slot, int rank);
void wave_close(int fade, int, int);       /* the last two are not used */
void pal_load_n(char *pak, char *fmt, int n, int next);
void pict_load_n(Pict *p, char *pak, char *fmt, int n, int palette);
void data_load_n(Data *d, char *pak, char *fmt, int n, int palette);
void mem_copy(void *dst, void *src, int n);
void time_get(int *year, int *month, int *day, int *weekday, int *hour, int *minute, int *second, int *ms);
void timer_start(DWORD *t);
int  timer_wait(DWORD ms, DWORD start);

/* cd.c */
int  cd_init(HWND w);
int  cd_exit(HWND w);
int  cd_count_tracks(HWND w);
int  cd_read_tracks(HWND w);
void cd_free_tracks(void);
int  cd_track_len(HWND w, int track, int *min, int *sec);
int  cd_position(HWND w, int *track, int *min, int *sec, int *frame);
int  cd_play(HWND w, int tune, int min, int sec, int again, int a6);
int  cd_watch(HWND w);
int  cd_stop(HWND w, int fade);
void cd_vol_devices(void);
void cd_vol_get(void);
void cd_vol_set(int back);
void cd_vol_fade_out(void);
void cd_vol_keep(void);
void cd_vol_back(void);
void cd_on(void);
int  cd_off(HWND);

/* win.c */
void win_idle(void);

/* frame.c (the rest is in frame.h) */
void frame_show(int x0, int y0, int x1, int y1, int draw, int ms);
void wait_ms(int ms, int key);

extern HWND g_hwnd;
extern char g_msg[];
