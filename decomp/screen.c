/* The 8-bit screen the game draws on */
#include "wa.h"

// SYMBOL 0x464ED4 g_frame_last
// SYMBOL 0x467DA4 g_hwnd
// SYMBOL 0x468274 g_468274
// SYMBOL 0x4682A4 g_win_w
// SYMBOL 0x4682A8 g_win_h
// SYMBOL 0x46B1AC g_top
// SYMBOL 0x46FE98 g_frame_ms
// SYMBOL 0x46FEC0 g_stretch
// SYMBOL 0x4712E8 g_shift_x
// SYMBOL 0x4712EC g_shift_y
// SYMBOL 0x471348 g_dirty_y0
// SYMBOL 0x47134C g_dirty_y1
// SYMBOL 0x471350 g_dirty_x0
// SYMBOL 0x472AD4 g_dirty_x1
// SYMBOL 0x472B80 g_full_screen
// SYMBOL 0x47431C g_pal_animate
// SYMBOL 0x47432C g_no_wait
// SYMBOL 0x467DA8 g_clear_colour
// SYMBOL 0x467DB8 g_clip_y1
// SYMBOL 0x467DC0 g_clip_x1
// SYMBOL 0x467DC4 g_bmi
// SYMBOL 0x468220 g_clip_y0
// SYMBOL 0x468224 g_clip_x0
// SYMBOL 0x46827C g_screen_mem
// SYMBOL 0x4682C0 g_bmi_data
// SYMBOL 0x46B1B0 g_screen
// SYMBOL 0x471340 g_back
// SYMBOL 0x472AD8 g_screen_w
// SYMBOL 0x472AE4 g_screen_h
// SYMBOL 0x474328 g_back_mem

typedef struct {
    BITMAPINFOHEADER head;
    WORD             index[256];    /* for DIB_PAL_COLORS */
} ScreenInfo;

extern BYTE        g_clear_colour;
extern HGLOBAL     g_screen_mem;
extern BYTE       *g_screen;        /* bottom line first */
extern HGLOBAL     g_back_mem;
extern BYTE       *g_back;
extern int         g_screen_w, g_screen_h;
extern int         g_clip_x0, g_clip_y0, g_clip_x1, g_clip_y1;     /* x1, y1 inside */
extern ScreenInfo  g_bmi_data;
extern ScreenInfo *g_bmi;
extern DWORD       g_frame_last, g_frame_ms;
extern int         g_win_w, g_win_h;
extern int         g_full_screen, g_468274;
extern int         g_top;           /* first line shown on a lower full screen */
extern int         g_stretch;
extern int         g_shift_x, g_shift_y;
extern int         g_dirty_x0, g_dirty_y0, g_dirty_x1, g_dirty_y1;
extern int         g_pal_animate, g_no_wait;

// FUNCTION 0x433920
void data_clear(Data *d)
{
    d->mem = 0;
    d->data = 0;
}

// FUNCTION 0x433940
void data_clear_n(Data *d, int n)
{
    int i;

    for (i = 0; i < n; i++)
        data_clear(d + i);
}

// FUNCTION 0x433960
void data_load_fmt(Data *d, char *pak_fmt, int pak_n, char *name_fmt, int name_n)
{
    char name[20], pak[20];

    data_free(d);
    str_format(pak, (BYTE *)pak_fmt, pak_n);
    str_format(name, (BYTE *)name_fmt, name_n);
    pak_load(pak, name, 1, &d->mem, 0);
    d->data = GlobalLock(d->mem);
}

// FUNCTION 0x4339D0
void data_free_n(Data *d, int n)
{
    int i;

    for (i = 0; i < n; i++)
        data_free(d + i);
}

/* data_item for files whose offsets count from the end of the table. */
// FUNCTION 0x4339F0
BYTE *data_item_after(Data *d, int i)
{
    BYTE *r = 0;
    int  *p = (int *)d->data;

    if (p && i < p[0])
        r = (BYTE *)p + p[i + 1] + p[0] * 4 + 4;
    return r;
}

// FUNCTION 0x433A20
void screen_reset(void)
{
    g_clear_colour = 0;
    g_screen_mem = 0;
    g_screen = 0;
    g_back_mem = 0;
    g_back = 0;
    clip_reset();
}

// FUNCTION 0x433A40
void screen_alloc(void)
{
    if (!g_screen) {
        g_screen_mem = GlobalAlloc(GMEM_SHARED, g_screen_h * g_screen_w);
        g_screen = GlobalLock(g_screen_mem);
    }
}

// FUNCTION 0x433A80
void screen_free(void)
{
    if (g_screen_mem) {
        GlobalUnlock(g_screen_mem);
        GlobalFree(g_screen_mem);
        g_screen_mem = 0;
        g_screen = 0;
    }
}

// FUNCTION 0x433AC0
void screen_info(void)
{
    int i;
    HDC dc;
    WORD *p = g_bmi_data.index;

    g_bmi = &g_bmi_data;
    g_bmi->head.biSize = sizeof(BITMAPINFOHEADER);
    g_bmi_data.head.biWidth = g_screen_w;
    g_bmi_data.head.biHeight = g_screen_h;
    g_bmi_data.head.biPlanes = 1;
    g_bmi_data.head.biBitCount = 8;
    g_bmi_data.head.biCompression = BI_RGB;
    g_bmi_data.head.biSizeImage = (((4 - (g_screen_w & 3)) & 3) + g_screen_w) * g_screen_h;
    g_bmi_data.head.biXPelsPerMeter = 0;
    g_bmi_data.head.biYPelsPerMeter = 0;
    g_bmi_data.head.biClrUsed = 0;
    g_bmi_data.head.biClrImportant = 0;
    for (i = 0; i < 256; i++)
        *p++ = i;
    dc = GetDC(g_hwnd);
    SetStretchBltMode(dc, COLORONCOLOR);
    ReleaseDC(g_hwnd, dc);
}

/* Asks Windows to draw the changed part, or all when g_dirty_x0 is -1. */
// FUNCTION 0x433B70
void screen_blit(void)
{
    RECT r;

    if (!g_no_wait) {
        while (1)
            if (!timer_wait(g_frame_last, g_frame_ms))
                break;
        timer_start(&g_frame_last);
    }
    if (g_dirty_x0 == -1) {
        InvalidateRect(g_hwnd, NULL, FALSE);
        return;
    }
    if (g_full_screen && g_468274) {
        g_dirty_y0 -= g_top;
        g_dirty_y1 -= g_top;
    }
    g_dirty_x0 = g_dirty_x0 * g_win_w / g_screen_w;
    g_dirty_y0 = g_dirty_y0 * g_win_h / g_screen_h;
    g_dirty_x1 = g_dirty_x1 * g_win_w / g_screen_w;
    g_dirty_y1 = g_dirty_y1 * g_win_h / g_screen_h;
    SetRect(&r, g_dirty_x0, g_dirty_y0, g_dirty_x1 + 2, g_dirty_y1 + 2);
    InvalidateRect(g_hwnd, &r, FALSE);
}

// FUNCTION 0x433C90
void screen_paint(void)
{
    PAINTSTRUCT ps;
    HDC         dc;
    int         x, y, top;

    dc = BeginPaint(g_hwnd, &ps);
    if (!g_pal_animate) {
        pal_apply();
        pal_select(dc);
    }
    x = g_shift_x * g_win_w / g_screen_w;
    y = g_shift_y * g_win_h / g_screen_h;
    top = 0;
    if (g_full_screen && g_468274 && g_top > 0)
        top = g_top;
    if (g_stretch)
        StretchDIBits(dc, x, y, g_win_w, g_win_h, 0, 0, g_screen_w, g_screen_h, g_screen, (BITMAPINFO *)g_bmi, DIB_PAL_COLORS, SRCCOPY);
    else
        SetDIBitsToDevice(dc, x, y, g_screen_w, g_screen_h, 0, 0, top, g_screen_h, g_screen, (BITMAPINFO *)g_bmi, DIB_PAL_COLORS);
    EndPaint(g_hwnd, &ps);
}

// FUNCTION 0x433D90
void clip_reset(void)
{
    g_clip_x0 = 0;
    g_clip_y0 = 0;
    g_clip_x1 = g_screen_w - 1;
    g_clip_y1 = g_screen_h - 1;
}

// FUNCTION 0x433DC0
void clip_set(int x0, int y0, int x1, int y1)
{
    if (x0 > x1)
        int_swap(&x0, &x1);
    if (y0 > y1)
        int_swap(&y0, &y1);
    if (x0 < 0)
        x0 = 0;
    if (y0 < 0)
        y0 = 0;
    if (x1 >= g_screen_w)
        x1 = g_screen_w - 1;
    if (y1 >= g_screen_h)
        y1 = g_screen_h - 1;
    g_clip_x0 = x0;
    g_clip_y0 = y0;
    g_clip_x1 = x1;
    g_clip_y1 = y1;
}

// FUNCTION 0x433E60
void clip_get(int *x0, int *y0, int *x1, int *y1)
{
    *x0 = g_clip_x0;
    *y0 = g_clip_y0;
    *x1 = g_clip_x1;
    *y1 = g_clip_y1;
}

// FUNCTION 0x433E90
void screen_clear(void)
{
    int   n;
    DWORD c;
    BYTE *dst;

    c = (((((g_clear_colour << 8) | g_clear_colour) << 8) | g_clear_colour) << 8) | g_clear_colour;
    dst = g_screen;
    n = (g_screen_h * g_screen_w) >> 2;
    __asm {
        pushf
        cld
        mov  edi, dst
        mov  eax, c
        mov  ecx, n
        rep  stosd
        popf
    }
}

// FUNCTION 0x434C30
void back_alloc(void)
{
    if (!g_back) {
        g_back_mem = GlobalAlloc(GMEM_SHARED, g_screen_h * g_screen_w);
        g_back = GlobalLock(g_back_mem);
    }
}

// FUNCTION 0x434C70
void back_free(void)
{
    if (g_back_mem) {
        GlobalUnlock(g_back_mem);
        GlobalFree(g_back_mem);
        g_back_mem = 0;
        g_back = 0;
    }
}
