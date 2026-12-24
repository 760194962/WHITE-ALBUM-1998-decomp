/* The 8-bit screen the game draws on */
#include "wa.h"
#include "effect.h"
#include "line.h"

// SYMBOL 0x464ED4 g_frame_last
// SYMBOL 0x467DA4 g_hwnd
// SYMBOL 0x468274 g_bar_on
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
extern int         g_full_screen, g_bar_on;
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
    if (g_full_screen && g_bar_on) {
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
    if (g_full_screen && g_bar_on && g_top > 0)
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
#ifdef WA_C
    memset(dst, g_clear_colour, n * 4);
#else
    __asm {
        pushf
        cld
        mov  edi, dst
        mov  eax, c
        mov  ecx, n
        rep  stosd
        popf
    }
#endif
}

/* Draws a picture: point ox, oy of it goes to x, y. 1: nothing to draw.
 * mode     0 every point, 1 only where the picture is not 0
 * pattern  16 x 16 points laid over the screen: where it is set the picture is not drawn,
 *          the colour "under" is (0: the screen stays). -1 for "under": no pattern
 * fill     -1, or one colour in place of the picture's
 * table    colour table (0: none), of the kind
 *          0: screen, 1: screen and place in 2 x 2 points, 2: picture and screen, 3: all three */
// FUNCTION 0x433EF0
int pict_draw(BYTE *src, int w, int h, int ox, int oy, int x, int y, int mode, BYTE *pattern, int under, int fill,
              BYTE *table, int kind)
{
    BYTE *dst;
    BYTE  under8, fill8;
    int   cols, rows, sx, sy, right, bottom, d, how, odd_x, odd_y, pat_x, pat_y, left, top;

    if (w <= 0)
        return 1;
    if (h <= 0)
        return 1;
    x -= ox;
    y -= oy;
    right = g_clip_x1 + 1;
    bottom = g_clip_y1 + 1;
    if (x >= right)
        return 1;
    if (y >= bottom)
        return 1;
    if (x < 0) {
        sx = -x;
        cols = w - sx;
        left = 0;
    } else {
        sx = 0;
        cols = w;
        left = x;
    }
    if (y < 0) {
        sy = -y;
        rows = h - sy;
        top = 0;
    } else {
        sy = 0;
        rows = h;
        top = y;
    }
    if (cols <= 0)
        return 1;
    if (rows <= 0)
        return 1;
    if (g_clip_x0 > left) {
        d = g_clip_x0 - left;
        sx += d;
        cols -= d;
        left = g_clip_x0;
    }
    if (g_clip_y0 > top) {
        d = g_clip_y0 - top;
        sy += d;
        rows -= d;
        top = g_clip_y0;
    }
    if (right <= left)
        return 1;
    if (bottom <= top)
        return 1;
    d = right - left;
    if (d < cols)
        cols = d;
    d = bottom - top;
    if (d < rows)
        rows = d;
    if (cols <= 0)
        return 1;
    if (rows <= 0)
        return 1;
    src += sy * w + sx;
    dst = g_screen + (g_screen_h - top - 1) * g_screen_w + left;
    if (mode == 0) {
        if (pattern && under != -1) {
            if (table == 0)
                how = fill == -1 ? 4 : 6;
            else
                switch (kind) {
                case 0: how = 9; break;
                case 1: how = 13; break;
                case 2: how = 17; break;
                case 3: how = 21; break;
                }
        } else {
            if (table == 0)
                how = fill == -1 ? 0 : 2;
            else
                switch (kind) {
                case 0: how = 8; break;
                case 1: how = 12; break;
                case 2: how = 16; break;
                case 3: how = 20; break;
                }
        }
    } else {
        if (pattern && under != -1) {
            if (table == 0)
                how = fill == -1 ? 5 : 7;
            else
                switch (kind) {
                case 0: how = 11; break;
                case 1: how = 15; break;
                case 2: how = 19; break;
                case 3: how = 23; break;
                }
        } else {
            if (table == 0)
                how = fill == -1 ? 1 : 3;
            else
                switch (kind) {
                case 0: how = 10; break;
                case 1: how = 14; break;
                case 2: how = 18; break;
                case 3: how = 22; break;
                }
        }
    }
#ifdef WA_C
    pat_x = left & 15;
    pat_y = top & 15;
    odd_x = left & 1;
    odd_y = (top & 1) << 1;
    under8 = (BYTE)under;
    fill8 = (BYTE)fill;
#define ROWS        for (; rows > 0; rows--, dst -= g_screen_w, src += w, pat_y = (pat_y + 1) & 15, odd_y ^= 2)
#define POINTS      for (d = 0; d < cols; d++)
#define COVERED     pattern[pat_y * 16 + ((pat_x + d) & 15)]
#define PATTERN     if (COVERED) { if (!under8) continue; dst[d] = under8; }
#define ODD         (((odd_x + d) & 1) + odd_y)         /* place in 2 x 2 points */
#define ODD_ON      (((odd_x + n++) & 1) + odd_y)       /* the same, but not begun anew with every line */
    switch (how) {
        int n;

    case 0:     /* copy */
        ROWS memcpy(dst, src, cols);
        break;
    case 1:     /* copy, 0 is transparent */
        ROWS POINTS if (src[d]) dst[d] = src[d];
        break;
    case 2:     /* one colour; comes out as 0, whatever it is: "and" where "or" was meant */
        ROWS memset(dst, 0, cols);
        break;
    case 3:     /* one colour in the shape of the picture */
        ROWS POINTS if (src[d]) dst[d] = fill8;
        break;
    case 4:     /* picture, with colour "under" where the pattern is set */
        ROWS POINTS
            if (!COVERED) dst[d] = src[d];
            else if (under8) dst[d] = under8;
        break;
    case 5:     /* the same, 0 is transparent */
        ROWS POINTS
            if (src[d]) {
                if (!COVERED) dst[d] = src[d];
                else if (under8) dst[d] = under8;
            }
        break;
    case 6:     /* one colour, with the pattern */
        ROWS POINTS {
            PATTERN
            if (fill8) dst[d] = fill8;
        }
        break;
    case 7:     /* one colour in the shape of the picture, with the pattern */
        ROWS POINTS {
            PATTERN
            if (src[d] && fill8) dst[d] = fill8;
        }
        break;
    case 8:     /* the screen through a table */
        ROWS POINTS dst[d] = table[dst[d]];
        break;
    case 9:     /* the same, with the pattern */
        ROWS POINTS {
            PATTERN
            dst[d] = table[dst[d]];
        }
        break;
    case 10:    /* the screen through a table, in the shape of the picture */
        ROWS POINTS if (src[d]) dst[d] = table[dst[d]];
        break;
    case 11:    /* the same, with the pattern */
        ROWS POINTS {
            PATTERN
            if (src[d]) dst[d] = table[dst[d]];
        }
        break;
    case 12:    /* the screen through a table of 2 x 2 points for every colour */
        ROWS POINTS dst[d] = table[dst[d] * 4 + ODD];
        break;
    case 13:    /* the same, with the pattern; the original crashes here */
        ROWS POINTS {
            PATTERN
            dst[d] = table[dst[d] * 4 + ODD];
        }
        break;
    case 14:    /* the same in the shape of the picture */
        ROWS POINTS if (src[d]) dst[d] = table[dst[d] * 4 + ODD];
        break;
    case 15:    /* the same, with the pattern */
        n = 0;
        ROWS POINTS {
            int odd = ODD_ON;

            PATTERN
            if (src[d]) dst[d] = table[dst[d] * 4 + odd];
        }
        break;
    case 16:    /* picture and screen through a table of 256 x 256 */
        ROWS POINTS dst[d] = table[src[d] * 256 + dst[d]];
        break;
    case 17:    /* the same, with the pattern */
        ROWS POINTS {
            PATTERN
            dst[d] = table[src[d] * 256 + dst[d]];
        }
        break;
    case 18:    /* the same, 0 is transparent and the table begins at 1 */
        ROWS POINTS if (src[d]) dst[d] = table[(src[d] - 1) * 256 + dst[d]];
        break;
    case 19:    /* the same, with the pattern */
        ROWS POINTS {
            PATTERN
            if (src[d]) dst[d] = table[(src[d] - 1) * 256 + dst[d]];
        }
        break;
    case 20:    /* picture and screen through a table of 256 x 256 x 2 x 2 */
        ROWS POINTS dst[d] = table[src[d] * 1024 + dst[d] * 4 + ODD];
        break;
    case 21:    /* the same, with the pattern */
        n = 0;
        ROWS POINTS {
            int odd = ODD_ON;

            PATTERN
            dst[d] = table[src[d] * 1024 + dst[d] * 4 + odd];
        }
        break;
    case 22:    /* the same, 0 is transparent and the table begins at 1 */
        ROWS POINTS if (src[d]) dst[d] = table[(src[d] - 1) * 1024 + dst[d] * 4 + ODD];
        break;
    case 23:    /* the same, with the pattern */
        n = 0;
        ROWS POINTS {
            int odd = ODD_ON;

            PATTERN
            if (src[d]) dst[d] = table[(src[d] - 1) * 1024 + dst[d] * 4 + odd];
        }
        break;
    }
#else
    switch (how) {
    case 0:     /* copy */
        __asm {
            pushf
            cld
            mov  edi, dst
            mov  esi, src
            mov  ecx, rows
            mov  edx, g_screen_w
            mov  ebx, cols
            mov  eax, w
            add  edx, ebx
            sub  eax, ebx
        row0:
            push ecx
            mov  ecx, ebx
            shr  ecx, 2
            jz   bytes0
            rep  movsd
        bytes0:
            mov  ecx, ebx
            and  ecx, 3
            jz   end0
            rep  movsb
        end0:
            pop  ecx
            sub  edi, edx
            add  esi, eax
            dec  ecx
            jz   done0
            jmp  row0
        done0:
            popf
        }
        break;
    case 1:     /* copy, 0 is transparent */
        __asm {
            mov  edi, dst
            mov  esi, src
            mov  ecx, rows
            mov  edx, g_screen_w
            mov  ebx, w
        row1:
            push ecx
            push edi
            push esi
            mov  ecx, cols
        point1:
            mov  al, [esi]
            and  al, al
            jz   next1
            mov  [edi], al
        next1:
            inc  esi
            inc  edi
            dec  ecx
            jz   end1
            jmp  point1
        end1:
            pop  esi
            pop  edi
            pop  ecx
            sub  edi, edx
            add  esi, ebx
            dec  ecx
            jz   done1
            jmp  row1
        done1:
        }
        break;
    case 2:     /* one colour; comes out as 0, whatever it is: "and" where "or" was meant */
        __asm {
            mov  edi, dst
            mov  esi, src
            mov  eax, fill
            shl  eax, 8
            and  eax, fill
            shl  eax, 8
            and  eax, fill
            shl  eax, 8
            and  eax, fill
            mov  ecx, rows
            mov  edx, cols
        row2:
            push ecx
            mov  esi, edi
            mov  ecx, edx
            shr  ecx, 2
            jz   bytes2
            rep  stosd
        bytes2:
            mov  ecx, edx
            and  ecx, 3
            jz   end2
            rep  stosb
        end2:
            mov  edi, esi
            sub  edi, g_screen_w
            pop  ecx
            loop row2
        }
        break;
    case 3:     /* one colour in the shape of the picture */
        fill8 = (BYTE)fill;
        __asm {
            mov  edi, dst
            mov  esi, src
            mov  ah, fill8
            mov  ecx, rows
            mov  edx, g_screen_w
            mov  ebx, w
        row3:
            push ecx
            push edi
            push esi
            mov  ecx, cols
        point3:
            mov  al, [esi]
            and  al, al
            jz   next3
            mov  [edi], ah
        next3:
            inc  esi
            inc  edi
            dec  ecx
            jz   end3
            jmp  point3
        end3:
            pop  esi
            pop  edi
            pop  ecx
            sub  edi, edx
            add  esi, ebx
            dec  ecx
            jz   done3
            jmp  row3
        done3:
        }
        break;
    case 4:     /* picture, with colour "under" where the pattern is set */
        under8 = (BYTE)under;
        pat_x = left & 15;
        pat_y = top & 15;
        __asm {
            mov  edi, dst
            mov  esi, src
            mov  ah, under8
            mov  ecx, rows
        row4:
            push ecx
            push edi
            push esi
            mov  ebx, pattern
            mov  edx, pat_x
            mov  ecx, pat_y
            and  ecx, ecx
            jz   line4
        down4:
            add  ebx, 16
            loop down4
        line4:
            mov  ecx, cols
        point4:
            push ebx
            add  ebx, edx
            mov  al, [ebx]
            and  al, al
            jz   pict4
            and  ah, ah
            jz   next4
            mov  [edi], ah
            jmp  next4
        pict4:
            mov  al, [esi]
            mov  [edi], al
        next4:
            inc  esi
            inc  edi
            inc  edx
            and  edx, 15
            pop  ebx
            loop point4
            inc  pat_y
            and  pat_y, 15
            pop  esi
            pop  edi
            sub  edi, g_screen_w
            add  esi, w
            pop  ecx
            loop row4
        }
        break;
    case 5:     /* the same, 0 is transparent */
        under8 = (BYTE)under;
        pat_x = left & 15;
        pat_y = top & 15;
        __asm {
            mov  edi, dst
            mov  esi, src
            mov  ah, under8
            mov  ecx, rows
        row5:
            push ecx
            push edi
            push esi
            mov  ebx, pattern
            mov  edx, pat_x
            mov  ecx, pat_y
            and  ecx, ecx
            jz   line5
        down5:
            add  ebx, 16
            loop down5
        line5:
            mov  ecx, cols
        point5:
            push ebx
            add  ebx, edx
            mov  al, [ebx]
            and  al, al
            jz   pict5
            and  ah, ah
            jz   next5
            mov  al, [esi]
            and  al, al
            jz   next5
            mov  [edi], ah
            jmp  next5
        pict5:
            mov  al, [esi]
            and  al, al
            jz   next5
            mov  [edi], al
        next5:
            inc  esi
            inc  edi
            inc  edx
            and  edx, 15
            pop  ebx
            loop point5
            inc  pat_y
            and  pat_y, 15
            pop  esi
            pop  edi
            sub  edi, g_screen_w
            add  esi, w
            pop  ecx
            loop row5
        }
        break;
    case 6:     /* one colour, with the pattern */
        under8 = (BYTE)under;
        fill8 = (BYTE)fill;
        pat_x = left & 15;
        pat_y = top & 15;
        __asm {
            mov  edi, dst
            mov  esi, src
            mov  ah, under8
            mov  ecx, rows
        row6:
            push ecx
            push edi
            push esi
            mov  ebx, pattern
            mov  edx, pat_x
            mov  ecx, pat_y
            and  ecx, ecx
            jz   line6
        down6:
            add  ebx, 16
            loop down6
        line6:
            mov  ecx, cols
        point6:
            push ebx
            add  ebx, edx
            mov  al, [ebx]
            and  al, al
            jz   pict6
            and  ah, ah
            jz   next6
            mov  [edi], ah
        pict6:
            mov  al, fill8
            and  al, al
            jz   next6
            mov  [edi], al
        next6:
            inc  esi
            inc  edi
            inc  edx
            and  edx, 15
            pop  ebx
            loop point6
            inc  pat_y
            and  pat_y, 15
            pop  esi
            pop  edi
            sub  edi, g_screen_w
            add  esi, w
            pop  ecx
            loop row6
        }
        break;
    case 7:     /* one colour in the shape of the picture, with the pattern */
        under8 = (BYTE)under;
        fill8 = (BYTE)fill;
        pat_x = left & 15;
        pat_y = top & 15;
        __asm {
            mov  edi, dst
            mov  esi, src
            mov  ah, under8
            mov  ecx, rows
        row7:
            push ecx
            push edi
            push esi
            mov  ebx, pattern
            mov  edx, pat_x
            mov  ecx, pat_y
            and  ecx, ecx
            jz   line7
        down7:
            add  ebx, 16
            loop down7
        line7:
            mov  ecx, cols
        point7:
            push ebx
            add  ebx, edx
            mov  al, [ebx]
            and  al, al
            jz   pict7
            and  ah, ah
            jz   next7
            mov  [edi], ah
        pict7:
            mov  al, [esi]
            and  al, al
            jz   next7
            mov  al, fill8
            and  al, al
            jz   next7
            mov  [edi], al
        next7:
            inc  esi
            inc  edi
            inc  edx
            and  edx, 15
            pop  ebx
            loop point7
            inc  pat_y
            and  pat_y, 15
            pop  esi
            pop  edi
            sub  edi, g_screen_w
            add  esi, w
            pop  ecx
            loop row7
        }
        break;
    case 8:     /* the screen through a table */
        __asm {
            mov  edi, dst
            mov  ecx, rows
            mov  ebx, table
            xor  eax, eax
            mov  edx, g_screen_w
            mov  esi, cols
        row8:
            push ecx
            push edi
            mov  ecx, esi
        point8:
            mov  al, [edi]
            mov  al, [ebx + eax]
            mov  [edi], al
            inc  edi
            dec  ecx
            jz   end8
            jmp  point8
        end8:
            pop  edi
            pop  ecx
            sub  edi, edx
            dec  ecx
            jz   done8
            jmp  row8
        done8:
        }
        break;
    case 9:     /* the same, with the pattern */
        under8 = (BYTE)under;
        pat_x = left & 15;
        pat_y = top & 15;
        __asm {
            mov  edi, dst
            mov  esi, table
            mov  ecx, rows
            xor  eax, eax
        row9:
            push ecx
            push edi
            mov  ebx, pattern
            mov  edx, pat_x
            mov  ecx, pat_y
            and  ecx, ecx
            jz   line9
        down9:
            add  ebx, 16
            loop down9
        line9:
            mov  ecx, cols
        point9:
            push ebx
            add  ebx, edx
            mov  al, [ebx]
            and  al, al
            jz   pict9
            mov  al, under8
            and  al, al
            jz   next9
            mov  [edi], al
        pict9:
            mov  al, [edi]
            mov  al, [esi + eax]
            mov  [edi], al
        next9:
            inc  edi
            inc  edx
            and  edx, 15
            pop  ebx
            loop point9
            inc  pat_y
            and  pat_y, 15
            pop  edi
            sub  edi, g_screen_w
            pop  ecx
            loop row9
        }
        break;
    case 10:    /* the screen through a table, in the shape of the picture */
        __asm {
            mov  edi, dst
            mov  esi, src
            mov  ecx, rows
            mov  ebx, table
            xor  eax, eax
            mov  edx, g_screen_w
        row10:
            push ecx
            push edi
            push esi
            mov  ecx, cols
        point10:
            mov  al, [esi]
            and  al, al
            jz   next10
            mov  al, [edi]
            mov  al, [ebx + eax]
            mov  [edi], al
        next10:
            inc  esi
            inc  edi
            dec  ecx
            jz   end10
            jmp  point10
        end10:
            pop  esi
            pop  edi
            pop  ecx
            sub  edi, edx
            add  esi, w
            dec  ecx
            jz   done10
            jmp  row10
        done10:
        }
        break;
    case 11:    /* the same, with the pattern */
        under8 = (BYTE)under;
        pat_x = left & 15;
        pat_y = top & 15;
        __asm {
            mov  edi, dst
            mov  esi, src
            mov  ecx, rows
            xor  eax, eax
        row11:
            push ecx
            push edi
            push esi
            mov  ebx, pattern
            mov  edx, pat_x
            mov  ecx, pat_y
            and  ecx, ecx
            jz   line11
        down11:
            add  ebx, 16
            loop down11
        line11:
            mov  ecx, cols
        point11:
            push ebx
            add  ebx, edx
            mov  al, [ebx]
            and  al, al
            jz   pict11
            mov  al, under8
            and  al, al
            jz   next11
            mov  [edi], al
        pict11:
            mov  al, [esi]
            and  al, al
            jz   next11
            mov  ebx, table
            mov  al, [edi]
            mov  al, [ebx + eax]
            mov  [edi], al
        next11:
            inc  esi
            inc  edi
            inc  edx
            and  edx, 15
            pop  ebx
            loop point11
            inc  pat_y
            and  pat_y, 15
            pop  esi
            pop  edi
            sub  edi, g_screen_w
            add  esi, w
            pop  ecx
            loop row11
        }
        break;
    case 12:    /* the screen through a table of 2 x 2 points for every colour */
        odd_x = left & 1;
        odd_y = (top & 1) << 1;
        __asm {
            mov  edi, dst
            mov  ecx, rows
            mov  ebx, table
            mov  esi, odd_y
            mov  edx, g_screen_w
        row12:
            push ecx
            push edi
            push edx
            mov  edx, odd_x
            mov  ecx, cols
        point12:
            xor  eax, eax
            mov  al, [edi]
            shl  eax, 2
            add  eax, edx
            add  eax, esi
            mov  al, [ebx + eax]
            mov  [edi], al
            inc  edi
            xor  edx, 1
            dec  ecx
            jz   end12
            jmp  point12
        end12:
            pop  edx
            pop  edi
            pop  ecx
            xor  esi, 2
            sub  edi, edx
            dec  ecx
            jz   done12
            jmp  row12
        done12:
        }
        break;
    case 13:    /* the same, with the pattern; crashes after the first line: eax is pushed, never popped */
        under8 = (BYTE)under;
        pat_x = left & 15;
        pat_y = top & 15;
        odd_x = left & 1;
        odd_y = (top & 1) << 1;
        __asm {
            mov  edi, dst
            mov  eax, odd_y
            mov  ecx, rows
        row13:
            push ecx
            push edi
            push eax
            mov  ebx, pattern
            mov  edx, pat_x
            mov  ecx, pat_y
            and  ecx, ecx
            jz   line13
        down13:
            add  ebx, 16
            loop down13
        line13:
            mov  esi, odd_x
            mov  ecx, cols
        point13:
            push ebx
            add  ebx, edx
            mov  al, [ebx]
            and  al, al
            jz   pict13
            mov  al, under8
            and  al, al
            jz   next13
            mov  [edi], al
        pict13:
            xor  eax, eax
            mov  al, [edi]
            shl  eax, 2
            add  eax, esi
            add  eax, odd_y
            mov  ebx, table
            mov  al, [ebx + eax]
            mov  [edi], al
        next13:
            inc  edi
            xor  esi, 1
            inc  edx
            and  edx, 15
            pop  ebx
            loop point13
            xor  odd_y, 2
            inc  pat_y
            and  pat_y, 15
            pop  edi
            sub  edi, g_screen_w
            pop  ecx
            loop row13
        }
        break;
    case 14:    /* the same in the shape of the picture */
        odd_x = left & 1;
        odd_y = (top & 1) << 1;
        __asm {
            mov  edi, dst
            mov  esi, src
            mov  ecx, rows
            mov  edx, g_screen_w
        row14:
            push ecx
            push edi
            push esi
            mov  ebx, odd_x
            mov  ecx, cols
        point14:
            mov  al, [esi]
            and  al, al
            jz   next14
            xor  eax, eax
            mov  al, [edi]
            shl  eax, 2
            add  eax, ebx
            add  eax, odd_y
            push ebx
            mov  ebx, table
            mov  al, [ebx + eax]
            pop  ebx
            mov  [edi], al
        next14:
            xor  ebx, 1
            inc  esi
            inc  edi
            dec  ecx
            jz   end14
            jmp  point14
        end14:
            xor  odd_y, 2
            pop  esi
            pop  edi
            pop  ecx
            sub  edi, edx
            add  esi, w
            dec  ecx
            jz   done14
            jmp  row14
        done14:
        }
        break;
    case 15:    /* the same, with the pattern */
        under8 = (BYTE)under;
        pat_x = left & 15;
        pat_y = top & 15;
        odd_x = left & 1;
        odd_y = (top & 1) << 1;
        __asm {
            mov  edi, dst
            mov  esi, src
            mov  ecx, rows
        row15:
            push ecx
            push edi
            push esi
            mov  ebx, pattern
            mov  edx, pat_x
            mov  ecx, pat_y
            and  ecx, ecx
            jz   line15
        down15:
            add  ebx, 16
            loop down15
        line15:
            mov  ecx, cols
        point15:
            push ebx
            add  ebx, edx
            mov  al, [ebx]
            and  al, al
            jz   pict15
            mov  al, under8
            and  al, al
            jz   next15
            mov  [edi], al
        pict15:
            mov  al, [esi]
            and  al, al
            jz   next15
            xor  eax, eax
            mov  al, [edi]
            shl  eax, 2
            add  eax, odd_x
            add  eax, odd_y
            mov  ebx, table
            mov  al, [ebx + eax]
            mov  [edi], al
        next15:
            xor  odd_x, 1
            inc  esi
            inc  edi
            inc  edx
            and  edx, 15
            pop  ebx
            loop point15
            xor  odd_y, 2
            inc  pat_y
            and  pat_y, 15
            pop  esi
            pop  edi
            sub  edi, g_screen_w
            add  esi, w
            pop  ecx
            loop row15
        }
        break;
    case 16:    /* picture and screen through a table of 256 x 256 */
        __asm {
            mov  edi, dst
            mov  esi, src
            mov  ecx, rows
            mov  edx, g_screen_w
        row16:
            push ecx
            push edi
            push esi
            mov  ecx, cols
        point16:
            xor  eax, eax
            mov  al, [esi]
            shl  eax, 8
            xor  ebx, ebx
            mov  bl, [edi]
            add  eax, ebx
            mov  ebx, table
            mov  al, [ebx + eax]
            mov  [edi], al
            inc  esi
            inc  edi
            dec  ecx
            jz   end16
            jmp  point16
        end16:
            pop  esi
            pop  edi
            pop  ecx
            sub  edi, edx
            add  esi, w
            dec  ecx
            jz   done16
            jmp  row16
        done16:
        }
        break;
    case 17:    /* the same, with the pattern */
        under8 = (BYTE)under;
        pat_x = left & 15;
        pat_y = top & 15;
        __asm {
            mov  edi, dst
            mov  esi, src
            mov  ecx, rows
        row17:
            push ecx
            push edi
            push esi
            mov  ebx, pattern
            mov  edx, pat_x
            mov  ecx, pat_y
            and  ecx, ecx
            jz   line17
        down17:
            add  ebx, 16
            loop down17
        line17:
            mov  ecx, cols
        point17:
            push ebx
            add  ebx, edx
            mov  al, [ebx]
            and  al, al
            jz   pict17
            mov  al, under8
            and  al, al
            jz   next17
            mov  [edi], al
        pict17:
            xor  eax, eax
            mov  al, [esi]
            shl  eax, 8
            xor  ebx, ebx
            mov  bl, [edi]
            add  eax, ebx
            mov  ebx, table
            mov  al, [ebx + eax]
            mov  [edi], al
        next17:
            inc  esi
            inc  edi
            inc  edx
            and  edx, 15
            pop  ebx
            loop point17
            inc  pat_y
            and  pat_y, 15
            pop  esi
            add  esi, w
            pop  edi
            sub  edi, g_screen_w
            pop  ecx
            loop row17
        }
        break;
    case 18:    /* the same, 0 is transparent and the table begins at 1 */
        __asm {
            mov  edi, dst
            mov  esi, src
            mov  ecx, rows
            mov  edx, g_screen_w
        row18:
            push ecx
            push edi
            push esi
            mov  ecx, cols
        point18:
            xor  eax, eax
            mov  al, [esi]
            and  al, al
            jz   next18
            dec  eax
            shl  eax, 8
            xor  ebx, ebx
            mov  bl, [edi]
            add  eax, ebx
            mov  ebx, table
            mov  al, [ebx + eax]
            mov  [edi], al
        next18:
            inc  esi
            inc  edi
            dec  ecx
            jz   end18
            jmp  point18
        end18:
            pop  esi
            pop  edi
            pop  ecx
            sub  edi, edx
            add  esi, w
            dec  ecx
            jz   done18
            jmp  row18
        done18:
        }
        break;
    case 19:    /* the same, with the pattern */
        under8 = (BYTE)under;
        pat_x = left & 15;
        pat_y = top & 15;
        __asm {
            mov  edi, dst
            mov  esi, src
            mov  ecx, rows
        row19:
            push ecx
            push edi
            push esi
            mov  ebx, pattern
            mov  edx, pat_x
            mov  ecx, pat_y
            and  ecx, ecx
            jz   line19
        down19:
            add  ebx, 16
            loop down19
        line19:
            mov  ecx, cols
        point19:
            push ebx
            add  ebx, edx
            mov  al, [ebx]
            and  al, al
            jz   pict19
            mov  al, under8
            and  al, al
            jz   next19
            mov  [edi], al
        pict19:
            xor  eax, eax
            mov  al, [esi]
            and  al, al
            jz   next19
            dec  eax
            shl  eax, 8
            xor  ebx, ebx
            mov  bl, [edi]
            add  eax, ebx
            mov  ebx, table
            mov  al, [ebx + eax]
            mov  [edi], al
        next19:
            inc  esi
            inc  edi
            inc  edx
            and  edx, 15
            pop  ebx
            loop point19
            inc  pat_y
            and  pat_y, 15
            pop  esi
            add  esi, w
            pop  edi
            sub  edi, g_screen_w
            pop  ecx
            loop row19
        }
        break;
    case 20:    /* picture and screen through a table of 256 x 256 x 2 x 2 */
        odd_x = left & 1;
        odd_y = (top & 1) << 1;
        __asm {
            mov  edi, dst
            mov  esi, src
            mov  ecx, rows
            mov  edx, g_screen_w
        row20:
            push ecx
            push edi
            push esi
            mov  ebx, odd_x
            mov  ecx, cols
        point20:
            xor  eax, eax
            mov  al, [edi]
            shl  eax, 2
            add  eax, ebx
            add  eax, odd_y
            push ebx
            xor  ebx, ebx
            mov  bl, [esi]
            shl  ebx, 10
            add  eax, ebx
            mov  ebx, table
            mov  al, [ebx + eax]
            pop  ebx
            mov  [edi], al
            xor  ebx, 1
            inc  esi
            inc  edi
            dec  ecx
            jz   end20
            jmp  point20
        end20:
            xor  odd_y, 2
            pop  esi
            pop  edi
            pop  ecx
            sub  edi, edx
            add  esi, w
            dec  ecx
            jz   done20
            jmp  row20
        done20:
        }
        break;
    case 21:    /* the same, with the pattern */
        under8 = (BYTE)under;
        pat_x = left & 15;
        pat_y = top & 15;
        odd_x = left & 1;
        odd_y = (top & 1) << 1;
        __asm {
            mov  edi, dst
            mov  esi, src
            mov  ecx, rows
        row21:
            push ecx
            push edi
            push esi
            mov  ebx, pattern
            mov  edx, pat_x
            mov  ecx, pat_y
            and  ecx, ecx
            jz   line21
        down21:
            add  ebx, 16
            loop down21
        line21:
            mov  ecx, cols
        point21:
            push ebx
            add  ebx, edx
            mov  al, [ebx]
            and  al, al
            jz   pict21
            mov  al, under8
            and  al, al
            jz   next21
            mov  [edi], al
        pict21:
            xor  eax, eax
            mov  al, [edi]
            shl  eax, 2
            add  eax, odd_x
            add  eax, odd_y
            xor  ebx, ebx
            mov  bl, [esi]
            shl  ebx, 10
            add  eax, ebx
            mov  ebx, table
            mov  al, [ebx + eax]
            mov  [edi], al
        next21:
            xor  odd_x, 1
            inc  esi
            inc  edi
            inc  edx
            and  edx, 15
            pop  ebx
            loop point21
            xor  odd_y, 2
            inc  pat_y
            and  pat_y, 15
            pop  esi
            pop  edi
            sub  edi, g_screen_w
            add  esi, w
            pop  ecx
            loop row21
        }
        break;
    case 22:    /* the same, 0 is transparent and the table begins at 1 */
        odd_x = left & 1;
        odd_y = (top & 1) << 1;
        __asm {
            mov  edi, dst
            mov  esi, src
            mov  ecx, rows
            mov  edx, g_screen_w
        row22:
            push ecx
            push edi
            push esi
            mov  ebx, odd_x
            mov  ecx, cols
        point22:
            mov  al, [esi]
            and  al, al
            jz   next22
            xor  eax, eax
            mov  al, [edi]
            shl  eax, 2
            add  eax, ebx
            add  eax, odd_y
            push ebx
            xor  ebx, ebx
            mov  bl, [esi]
            dec  ebx
            shl  ebx, 10
            add  eax, ebx
            mov  ebx, table
            mov  al, [ebx + eax]
            pop  ebx
            mov  [edi], al
        next22:
            xor  ebx, 1
            inc  esi
            inc  edi
            dec  ecx
            jz   end22
            jmp  point22
        end22:
            xor  odd_y, 2
            pop  esi
            pop  edi
            pop  ecx
            sub  edi, edx
            add  esi, w
            dec  ecx
            jz   done22
            jmp  row22
        done22:
        }
        break;
    case 23:    /* the same, with the pattern */
        under8 = (BYTE)under;
        pat_x = left & 15;
        pat_y = top & 15;
        odd_x = left & 1;
        odd_y = (top & 1) << 1;
        __asm {
            mov  edi, dst
            mov  esi, src
            mov  ecx, rows
        row23:
            push ecx
            push edi
            push esi
            mov  ebx, pattern
            mov  edx, pat_x
            mov  ecx, pat_y
            and  ecx, ecx
            jz   line23
        down23:
            add  ebx, 16
            loop down23
        line23:
            mov  ecx, cols
        point23:
            push ebx
            add  ebx, edx
            mov  al, [ebx]
            and  al, al
            jz   pict23
            mov  al, under8
            and  al, al
            jz   next23
            mov  [edi], al
        pict23:
            mov  al, [esi]
            and  al, al
            jz   next23
            xor  eax, eax
            mov  al, [edi]
            shl  eax, 2
            add  eax, odd_x
            add  eax, odd_y
            xor  ebx, ebx
            mov  bl, [esi]
            dec  ebx
            shl  ebx, 10
            add  eax, ebx
            mov  ebx, table
            mov  al, [ebx + eax]
            mov  [edi], al
        next23:
            xor  odd_x, 1
            inc  esi
            inc  edi
            inc  edx
            and  edx, 15
            pop  ebx
            loop point23
            xor  odd_y, 2
            inc  pat_y
            and  pat_y, 15
            pop  esi
            pop  edi
            sub  edi, g_screen_w
            add  esi, w
            pop  ecx
            loop row23
        }
        break;
    }
#endif
    return 0;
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

#ifdef WA_C
/* One quarter of an enlarged picture, from the middle outwards: dx is 1 or -1, dy a line up or down.
 * With blocks the points between are left out, else they are spread. */
static void part_in(BYTE *src, BYTE *dst, int cols, int rows, int step_x, int step_y, int dx, int dy, int blocks)
{
    int i, sum_x, sum_y = 0, run_x, run_y = 0, left = rows;

    for (; left > 0; left--, dst += dy) {
        BYTE *s = src, *d = dst;

        for (i = sum_x = run_x = 0; i < cols; i++, d += dx) {
            *d = *s;
            run_x++;
            if ((sum_x += step_x) >= cols) {
                sum_x -= cols;
                s += blocks ? run_x * dx : dx;
                run_x = 0;
            }
        }
        run_y++;
        if ((sum_y += step_y) >= rows) {
            sum_y -= rows;
            src += blocks ? run_y * dy : dy;
            run_y = 0;
        }
    }
}

/* One quarter of a picture made smaller */
static void part_out(BYTE *src, BYTE *dst, int cols, int rows, int step_x, int step_y, int dx, int dy)
{
    int i, sum_x, sum_y = 0, left = rows;

    for (; left > 0; left--) {
        BYTE *s = src, *d = dst;

        for (i = cols, sum_x = 0; i > 0; i--, d += dx, s += dx) {
            if (d >= g_screen && s >= g_back) *d = *s;      /* where it is too wide the original leaves the picture */
            for (sum_x += step_x; sum_x >= cols; sum_x -= cols) {
                s += dx;
                i--;
            }
        }
        dst += dy;
        src += dy;
        for (sum_y += step_y; sum_y >= rows; sum_y -= rows) {
            src += dy;
            left--;
        }
    }
}

/* Every line moved by its own number of points, black where nothing comes in */
static void lines_move(BYTE *src, BYTE *dst, int *ofs)
{
    int i, n;

    for (i = 0; i < 480; i++, src += 640, dst += 640)
        if ((n = ofs[i]) >= 0) {
            memset(dst, 0, n);
            memcpy(dst + n, src, 640 - n);
        } else {
            memcpy(dst, src - n, 640 + n);
            memset(dst + 640 + n, 0, -n);
        }
}
#endif

/* From here to screen_split: g_back goes to the screen in a changed form. */

/* Enlarged around x, y: n 0 as it is .. 255 only that point */
// FUNCTION 0x434CB0
void screen_zoom_in(UINT n, UINT x, UINT y)
{
    UINT  left, right, above, below, step_left, step_right, step_above, step_below;
    BYTE *src, *dst;

    if (g_screen && g_back) {
        y = g_screen_h - y - 1;
        if (x < g_screen_w && y < g_screen_h) {
            left = x + 1;
            right = g_screen_w - x;
            below = y + 1;
            above = g_screen_h - y;
            if (n > 255)
                n = 255;
            step_left = left - ((left * n) >> 8);
            step_right = right - ((right * n) >> 8);
            step_below = below - ((below * n) >> 8);
            step_above = above - ((above * n) >> 8);
            dst = g_screen + y * g_screen_w + x;
            src = g_back + y * g_screen_w + x;
#ifdef WA_C
            part_in(src, dst, right, above, step_right, step_above, 1, g_screen_w, 0);
#else
            __asm {         /* right and above */
                mov  ecx, above
                mov  esi, src
                mov  edi, dst
                xor  edx, edx
                mov  eax, g_screen_w
                mov  ebx, above
            row1:
                push ecx
                push esi
                push edi
                push edx
                push eax
                push ebx
                mov  edx, right
                mov  ecx, edx
                xor  ebx, ebx
            point1:
                mov  al, [esi]
                mov  [edi], al
                inc  edi
                add  ebx, step_right
                cmp  ebx, edx
                jl   next1
                sub  ebx, edx
                inc  esi
            next1:
                loop point1
                pop  ebx
                pop  eax
                pop  edx
                pop  edi
                add  edi, eax
                pop  esi
                add  edx, step_above
                cmp  edx, ebx
                jl   end1
                sub  edx, ebx
                add  esi, eax
            end1:
                pop  ecx
                loop row1
            }
#endif
#ifdef WA_C
            part_in(src, dst, right, below, step_right, step_below, 1, -g_screen_w, 0);
#else
            __asm {         /* right and below */
                mov  ecx, below
                mov  esi, src
                mov  edi, dst
                xor  edx, edx
                mov  eax, g_screen_w
                mov  ebx, below
            row2:
                push ecx
                push esi
                push edi
                push edx
                push eax
                push ebx
                mov  edx, right
                mov  ecx, edx
                xor  ebx, ebx
            point2:
                mov  al, [esi]
                mov  [edi], al
                inc  edi
                add  ebx, step_right
                cmp  ebx, edx
                jl   next2
                sub  ebx, edx
                inc  esi
            next2:
                loop point2
                pop  ebx
                pop  eax
                pop  edx
                pop  edi
                sub  edi, eax
                pop  esi
                add  edx, step_below
                cmp  edx, ebx
                jl   end2
                sub  edx, ebx
                sub  esi, eax
            end2:
                pop  ecx
                loop row2
            }
#endif
#ifdef WA_C
            part_in(src, dst, left, above, step_left, step_above, -1, g_screen_w, 0);
#else
            __asm {         /* left and above */
                mov  ecx, above
                mov  esi, src
                mov  edi, dst
                xor  edx, edx
                mov  eax, g_screen_w
                mov  ebx, above
            row3:
                push ecx
                push esi
                push edi
                push edx
                push eax
                push ebx
                mov  edx, left
                mov  ecx, edx
                xor  ebx, ebx
            point3:
                mov  al, [esi]
                mov  [edi], al
                dec  edi
                add  ebx, step_left
                cmp  ebx, edx
                jl   next3
                sub  ebx, edx
                dec  esi
            next3:
                loop point3
                pop  ebx
                pop  eax
                pop  edx
                pop  edi
                add  edi, eax
                pop  esi
                add  edx, step_above
                cmp  edx, ebx
                jl   end3
                sub  edx, ebx
                add  esi, eax
            end3:
                pop  ecx
                loop row3
            }
#endif
#ifdef WA_C
            part_in(src, dst, left, below, step_left, step_below, -1, -g_screen_w, 0);
#else
            __asm {         /* left and below */
                mov  ecx, below
                mov  esi, src
                mov  edi, dst
                xor  edx, edx
                mov  eax, g_screen_w
                mov  ebx, below
            row4:
                push ecx
                push esi
                push edi
                push edx
                push eax
                push ebx
                mov  edx, left
                mov  ecx, edx
                xor  ebx, ebx
            point4:
                mov  al, [esi]
                mov  [edi], al
                dec  edi
                add  ebx, step_left
                cmp  ebx, edx
                jl   next4
                sub  ebx, edx
                dec  esi
            next4:
                loop point4
                pop  ebx
                pop  eax
                pop  edx
                pop  edi
                sub  edi, eax
                pop  esi
                add  edx, step_below
                cmp  edx, ebx
                jl   end4
                sub  edx, ebx
                sub  esi, eax
            end4:
                pop  ecx
                loop row4
            }
#endif
        }
    }
}

/* Made smaller around x, y: to a (1 + n / 32)th. Left and below it takes the steps of the
 * right side, so that quarter is cut off or too wide unless x is in the middle. */
// FUNCTION 0x434EA0
void screen_zoom_out(UINT n, UINT x, UINT y)
{
    UINT  left, right, above, below, step_left, step_right, step_above, step_below, whole;
    BYTE *src, *dst;

    if (g_screen && g_back) {
        y = g_screen_h - y - 1;
        if (x < g_screen_w && y < g_screen_h) {
            screen_clear();
            left = x + 1;
            right = g_screen_w - x;
            below = y + 1;
            above = g_screen_h - y;
            if (n > 255)
                n = 255;
            whole = n >> 5;
            n &= 31;
            step_left = whole * left + ((left * n) >> 5);
            step_right = whole * right + ((right * n) >> 5);
            step_below = whole * below + ((below * n) >> 5);
            step_above = whole * above + ((above * n) >> 5);
            dst = g_screen + y * g_screen_w + x;
            src = g_back + y * g_screen_w + x;
#ifdef WA_C
            part_out(src, dst, right, above, step_right, step_above, 1, g_screen_w);
#else
            __asm {         /* right and above */
                mov  esi, src
                mov  edi, dst
                mov  ebx, above
                mov  ecx, ebx
                mov  edx, g_screen_w
                xor  eax, eax
            row1:
                push ecx
                push esi
                push edi
                push ebx
                push edx
                push eax
                mov  ebx, right
                mov  ecx, ebx
                xor  edx, edx
            point1:
                mov  al, [esi]
                mov  [edi], al
                inc  edi
                inc  esi
                add  edx, step_right
                cmp  edx, ebx
                jl   next1
            over1:
                sub  edx, ebx
                inc  esi
                dec  ecx
                cmp  edx, ebx
                jge  over1
            next1:
                dec  ecx
                cmp  ecx, 0
                jle  end1
                jmp  point1
            end1:
                pop  eax
                pop  edx
                pop  ebx
                pop  edi
                pop  esi
                pop  ecx
                add  edi, edx
                add  esi, edx
                add  eax, step_above
                cmp  eax, ebx
                jl   next_row1
            over_row1:
                sub  eax, ebx
                add  esi, edx
                dec  ecx
                cmp  eax, ebx
                jge  over_row1
            next_row1:
                dec  ecx
                cmp  ecx, 0
                jle  done1
                jmp  row1
            done1:
            }
#endif
#ifdef WA_C
            part_out(src, dst, right, below, step_right, step_below, 1, -g_screen_w);
#else
            __asm {         /* right and below */
                mov  esi, src
                mov  edi, dst
                mov  ebx, below
                mov  ecx, ebx
                mov  edx, g_screen_w
                xor  eax, eax
            row2:
                push ecx
                push esi
                push edi
                push ebx
                push edx
                push eax
                mov  ebx, right
                mov  ecx, ebx
                xor  edx, edx
            point2:
                mov  al, [esi]
                mov  [edi], al
                inc  edi
                inc  esi
                add  edx, step_right
                cmp  edx, ebx
                jl   next2
            over2:
                sub  edx, ebx
                inc  esi
                dec  ecx
                cmp  edx, ebx
                jge  over2
            next2:
                dec  ecx
                cmp  ecx, 0
                jle  end2
                jmp  point2
            end2:
                pop  eax
                pop  edx
                pop  ebx
                pop  edi
                pop  esi
                pop  ecx
                sub  edi, edx
                sub  esi, edx
                add  eax, step_below
                cmp  eax, ebx
                jl   next_row2
            over_row2:
                sub  eax, ebx
                sub  esi, edx
                dec  ecx
                cmp  eax, ebx
                jge  over_row2
            next_row2:
                dec  ecx
                cmp  ecx, 0
                jle  done2
                jmp  row2
            done2:
            }
#endif
#ifdef WA_C
            part_out(src, dst, left, above, step_left, step_above, -1, g_screen_w);
#else
            __asm {         /* left and above */
                mov  esi, src
                mov  edi, dst
                mov  ebx, above
                mov  ecx, ebx
                mov  edx, g_screen_w
                xor  eax, eax
            row3:
                push ecx
                push esi
                push edi
                push ebx
                push edx
                push eax
                mov  ebx, left
                mov  ecx, ebx
                xor  edx, edx
            point3:
                mov  al, [esi]
                mov  [edi], al
                dec  edi
                dec  esi
                add  edx, step_left
                cmp  edx, ebx
                jl   next3
            over3:
                sub  edx, ebx
                dec  esi
                dec  ecx
                cmp  edx, ebx
                jge  over3
            next3:
                dec  ecx
                cmp  ecx, 0
                jle  end3
                jmp  point3
            end3:
                pop  eax
                pop  edx
                pop  ebx
                pop  edi
                pop  esi
                pop  ecx
                add  edi, edx
                add  esi, edx
                add  eax, step_above
                cmp  eax, ebx
                jl   next_row3
            over_row3:
                sub  eax, ebx
                add  esi, edx
                dec  ecx
                cmp  eax, ebx
                jge  over_row3
            next_row3:
                dec  ecx
                cmp  ecx, 0
                jle  done3
                jmp  row3
            done3:
            }
#endif
#ifdef WA_C
            part_out(src, dst, right, below, step_right, step_below, -1, -g_screen_w);
#else
            __asm {         /* left and below */
                mov  esi, src
                mov  edi, dst
                mov  ebx, below
                mov  ecx, ebx
                mov  edx, g_screen_w
                xor  eax, eax
            row4:
                push ecx
                push esi
                push edi
                push ebx
                push edx
                push eax
                mov  ebx, right
                mov  ecx, ebx
                xor  edx, edx
            point4:
                mov  al, [esi]
                mov  [edi], al
                dec  edi
                dec  esi
                add  edx, step_right
                cmp  edx, ebx
                jl   next4
            over4:
                sub  edx, ebx
                dec  esi
                dec  ecx
                cmp  edx, ebx
                jge  over4
            next4:
                dec  ecx
                cmp  ecx, 0
                jle  end4
                jmp  point4
            end4:
                pop  eax
                pop  edx
                pop  ebx
                pop  edi
                pop  esi
                pop  ecx
                sub  edi, edx
                sub  esi, edx
                add  eax, step_below
                cmp  eax, ebx
                jl   next_row4
            over_row4:
                sub  eax, ebx
                sub  esi, edx
                dec  ecx
                cmp  eax, ebx
                jge  over_row4
            next_row4:
                dec  ecx
                cmp  ecx, 0
                jle  done4
                jmp  row4
            done4:
            }
#endif
        }
    }
}

/* In blocks that grow around x, y: n 0 single points .. 255 */
// FUNCTION 0x435120
void screen_mosaic(UINT n, UINT x, UINT y)
{
    UINT  left, right, above, below, step_left, step_right, step_above, step_below, run_x, run_y;
    BYTE *src, *dst;

    if (g_screen && g_back) {
        y = g_screen_h - y - 1;
        if (x < g_screen_w && y < g_screen_h) {
            left = x + 1;
            right = g_screen_w - x;
            below = y + 1;
            above = g_screen_h - y;
            if (n > 255)
                n = 255;
            step_left = left - ((left * n) >> 8);
            step_right = right - ((right * n) >> 8);
            step_below = below - ((below * n) >> 8);
            step_above = above - ((above * n) >> 8);
            dst = g_screen + y * g_screen_w + x;
            src = g_back + y * g_screen_w + x;
#ifdef WA_C
            part_in(src, dst, right, above, step_right, step_above, 1, g_screen_w, 1);
#else
            __asm {         /* right and above */
                mov  ecx, above
                mov  esi, src
                mov  edi, dst
                xor  edx, edx
                mov  run_y, 0
                mov  eax, g_screen_w
                mov  ebx, above
            row1:
                push ecx
                push esi
                push edi
                push edx
                push eax
                push ebx
                mov  edx, right
                mov  ecx, edx
                xor  ebx, ebx
                mov  run_x, 0
            point1:
                mov  al, [esi]
                mov  [edi], al
                inc  edi
                inc  run_x
                add  ebx, step_right
                cmp  ebx, edx
                jl   next1
                sub  ebx, edx
                add  esi, run_x
                mov  run_x, 0
            next1:
                loop point1
                pop  ebx
                pop  eax
                pop  edx
                pop  edi
                add  edi, eax
                pop  esi
                inc  run_y
                add  edx, step_above
                cmp  edx, ebx
                jl   end1
                sub  edx, ebx
                mov  ecx, run_y
            line1:
                add  esi, eax
                loop line1
                mov  run_y, 0
            end1:
                pop  ecx
                loop row1
            }
#endif
#ifdef WA_C
            part_in(src, dst, right, below, step_right, step_below, 1, -g_screen_w, 1);
#else
            __asm {         /* right and below */
                mov  ecx, below
                mov  esi, src
                mov  edi, dst
                xor  edx, edx
                mov  run_y, 0
                mov  eax, g_screen_w
                mov  ebx, below
            row2:
                push ecx
                push esi
                push edi
                push edx
                push eax
                push ebx
                mov  edx, right
                mov  ecx, edx
                xor  ebx, ebx
                mov  run_x, 0
            point2:
                mov  al, [esi]
                mov  [edi], al
                inc  edi
                inc  run_x
                add  ebx, step_right
                cmp  ebx, edx
                jl   next2
                sub  ebx, edx
                add  esi, run_x
                mov  run_x, 0
            next2:
                loop point2
                pop  ebx
                pop  eax
                pop  edx
                pop  edi
                sub  edi, eax
                pop  esi
                inc  run_y
                add  edx, step_below
                cmp  edx, ebx
                jl   end2
                sub  edx, ebx
                mov  ecx, run_y
            line2:
                sub  esi, eax
                loop line2
                mov  run_y, 0
            end2:
                pop  ecx
                loop row2
            }
#endif
#ifdef WA_C
            part_in(src, dst, left, above, step_left, step_above, -1, g_screen_w, 1);
#else
            __asm {         /* left and above */
                mov  ecx, above
                mov  esi, src
                mov  edi, dst
                xor  edx, edx
                mov  run_y, 0
                mov  eax, g_screen_w
                mov  ebx, above
            row3:
                push ecx
                push esi
                push edi
                push edx
                push eax
                push ebx
                mov  edx, left
                mov  ecx, edx
                xor  ebx, ebx
                mov  run_x, 0
            point3:
                mov  al, [esi]
                mov  [edi], al
                dec  edi
                inc  run_x
                add  ebx, step_left
                cmp  ebx, edx
                jl   next3
                sub  ebx, edx
                sub  esi, run_x
                mov  run_x, 0
            next3:
                loop point3
                pop  ebx
                pop  eax
                pop  edx
                pop  edi
                add  edi, eax
                pop  esi
                inc  run_y
                add  edx, step_above
                cmp  edx, ebx
                jl   end3
                sub  edx, ebx
                mov  ecx, run_y
            line3:
                add  esi, eax
                loop line3
                mov  run_y, 0
            end3:
                pop  ecx
                loop row3
            }
#endif
#ifdef WA_C
            part_in(src, dst, left, below, step_left, step_below, -1, -g_screen_w, 1);
#else
            __asm {         /* left and below */
                mov  ecx, below
                mov  esi, src
                mov  edi, dst
                xor  edx, edx
                mov  run_y, 0
                mov  eax, g_screen_w
                mov  ebx, below
            row4:
                push ecx
                push esi
                push edi
                push edx
                push eax
                push ebx
                mov  edx, left
                mov  ecx, edx
                xor  ebx, ebx
                mov  run_x, 0
            point4:
                mov  al, [esi]
                mov  [edi], al
                dec  edi
                inc  run_x
                add  ebx, step_left
                cmp  ebx, edx
                jl   next4
                sub  ebx, edx
                sub  esi, run_x
                mov  run_x, 0
            next4:
                loop point4
                pop  ebx
                pop  eax
                pop  edx
                pop  edi
                sub  edi, eax
                pop  esi
                inc  run_y
                add  edx, step_below
                cmp  edx, ebx
                jl   end4
                sub  edx, ebx
                mov  ecx, run_y
            line4:
                sub  esi, eax
                loop line4
                mov  run_y, 0
            end4:
                pop  ecx
                loop row4
            }
#endif
        }
    }
}

/* Moved by x, y; black where nothing comes in */
// FUNCTION 0x4353B0
void screen_shift(int x, int y)
{
    int   cols, rows, dx0, dy0, sx, sy;
    BYTE *src, *dst;

    if (g_screen && g_back) {
        if (x < g_screen_w && x > -g_screen_w && y < g_screen_h && y > -g_screen_h) {
            if (x < 0)
                box_fill(x + g_screen_w, 0, g_screen_w - 1, g_screen_h - 1, 0);
            else if (x > 0)
                box_fill(0, 0, x - 1, g_screen_h - 1, 0);
            if (y < 0)
                box_fill(0, y + g_screen_h, g_screen_w - 1, g_screen_h - 1, 0);
            else if (y > 0)
                box_fill(0, 0, g_screen_w - 1, y - 1, 0);
            dx0 = x;
            dy0 = -y;           /* the bottom line comes first */
            if (dx0 < 0) {
                cols = dx0 + g_screen_w;
                dx0 = 0;
            } else
                cols = g_screen_w - dx0;
            if (dy0 < 0) {
                rows = dy0 + g_screen_h;
                dy0 = 0;
            } else
                rows = g_screen_h - dy0;
            sx = x < 0 ? -x : 0;
            sy = -y < 0 ? -(-y) : 0;
            dst = g_screen + dy0 * g_screen_w + dx0;
            src = g_back + sy * g_screen_w + sx;
#ifdef WA_C
            for (; rows > 0; rows--) {
                memcpy(dst, src, cols);
                dst += g_screen_w;
                src += g_screen_w;
            }
#else
            __asm {
                pushf
                cld
                mov  edi, dst
                mov  esi, src
                mov  ecx, rows
                mov  edx, g_screen_w
                mov  ebx, cols
                mov  eax, edx
                sub  eax, ebx
            row:
                push ecx
                mov  ecx, ebx
                shr  ecx, 2
                jz   bytes
                rep  movsd
            bytes:
                mov  ecx, ebx
                and  ecx, 3
                jz   end
                rep  movsb
            end:
                pop  ecx
                add  edi, eax
                add  esi, eax
                dec  ecx
                jz   done
                jmp  row
            done:
                popf
            }
#endif
        } else
            screen_clear();
    }
}

/* In waves: n 0 the lowest .. 255 the highest, waves 1..40 on the screen, t: time */
// FUNCTION 0x435530
void screen_wave(UINT n, UINT waves, int t)
{
    int   i, phase, step, amp;
    int   ofs[480];
    BYTE *src, *dst;

    if (g_screen && g_back) {
        phase = t * 2 % 5760;
        if (waves <= 0)
            waves = 1;
        else if (waves >= 40)
            waves = 40;
        step = 5760 / (620 / waves);
        if (n <= 0)
            n = 0;
        else if (n >= 256)
            n = 255;
        amp = sine(90) / (n * 2 + 2);
        for (i = 0; i < 480; i++) {
            ofs[i] = sine(phase >> 4) / amp;
            if (ofs[i] > 640)
                ofs[i] = 640;
            else if (ofs[i] < -640)
                ofs[i] = -640;
            phase += step;
            if (phase >= 5760)
                phase -= 5760;
        }
        dst = g_screen;
        src = g_back;
#ifdef WA_C
        lines_move(src, dst, ofs);
#else
        __asm {
                pushf
                cld
                mov  edi, dst
                mov  esi, src
                lea  ebx, ofs
                mov  ecx, 480
            row:
                push ecx
                mov  ecx, [ebx]
                cmp  ecx, 0
                jl   to_left
                mov  edx, ecx
                xor  eax, eax
                shr  ecx, 2
                jz   black1
                rep  stosd
            black1:
                and  edx, 3
                jz   pict1
                mov  ecx, edx
                rep  stosb
            pict1:
                mov  eax, [ebx]
                mov  ecx, 640
                sub  ecx, eax
                mov  edx, ecx
                shr  ecx, 2
                jz   bytes1
                rep  movsd
            bytes1:
                and  edx, 3
                jz   end1
                mov  ecx, edx
                rep  movsb
            end1:
                add  esi, [ebx]
                jmp  next
            to_left:
                neg  ecx
                add  esi, ecx
                mov  eax, 640
                sub  eax, ecx
                mov  ecx, eax
                mov  edx, ecx
                shr  ecx, 2
                jz   bytes2
                rep  movsd
            bytes2:
                and  edx, 3
                jz   black2
                mov  ecx, edx
                rep  movsb
            black2:
                mov  ecx, [ebx]
                neg  ecx
                mov  edx, ecx
                xor  eax, eax
                shr  ecx, 2
                jz   rest2
                rep  stosd
            rest2:
                and  edx, 3
                jz   next
                mov  ecx, edx
                rep  stosb
            next:
                add  ebx, 4
                pop  ecx
                loop row
                popf
        }
#endif
    }
}

/* Every other line n points to the right, those between to the left */
// FUNCTION 0x4356C0
void screen_split(UINT n)
{
    int   i;
    int   ofs[480];
    BYTE *src, *dst;

    if (g_screen && g_back) {
        if (n > 640)
            n = 640;
        for (i = 0; i < 480; i += 2) {
            ofs[i] = n;
            ofs[i + 1] = -(int)n;
        }
        dst = g_screen;
        src = g_back;
#ifdef WA_C
        lines_move(src, dst, ofs);
#else
        __asm {
                pushf
                cld
                mov  edi, dst
                mov  esi, src
                lea  ebx, ofs
                mov  ecx, 480
            row:
                push ecx
                mov  ecx, [ebx]
                cmp  ecx, 0
                jl   to_left
                mov  edx, ecx
                xor  eax, eax
                shr  ecx, 2
                jz   black1
                rep  stosd
            black1:
                and  edx, 3
                jz   pict1
                mov  ecx, edx
                rep  stosb
            pict1:
                mov  eax, [ebx]
                mov  ecx, 640
                sub  ecx, eax
                mov  edx, ecx
                shr  ecx, 2
                jz   bytes1
                rep  movsd
            bytes1:
                and  edx, 3
                jz   end1
                mov  ecx, edx
                rep  movsb
            end1:
                add  esi, [ebx]
                jmp  next
            to_left:
                neg  ecx
                add  esi, ecx
                mov  eax, 640
                sub  eax, ecx
                mov  ecx, eax
                mov  edx, ecx
                shr  ecx, 2
                jz   bytes2
                rep  movsd
            bytes2:
                and  edx, 3
                jz   black2
                mov  ecx, edx
                rep  movsb
            black2:
                mov  ecx, [ebx]
                neg  ecx
                mov  edx, ecx
                xor  eax, eax
                shr  ecx, 2
                jz   rest2
                rep  stosd
            rest2:
                and  edx, 3
                jz   next
                mov  ecx, edx
                rep  stosb
            next:
                add  ebx, 4
                pop  ecx
                loop row
                popf
        }
#endif
    }
}
