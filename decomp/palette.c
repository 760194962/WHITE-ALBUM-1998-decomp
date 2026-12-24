/* The 256-colour palette */
#include "wa.h"

// SYMBOL 0x467E20 g_pal
// SYMBOL 0x474318 g_hpal
// SYMBOL 0x4682A0 g_pal_state
// SYMBOL 0x47431C g_pal_animate
// SYMBOL 0x47432C g_no_wait
// SYMBOL 0x4750C0 g_syscolour_n
// SYMBOL 0x475120 g_syscolour
// SYMBOL 0x4743A0 g_pal_base
// SYMBOL 0x4747C0 g_pal_mask
// SYMBOL 0x4748C0 g_pal_next
// SYMBOL 0x474CC0 g_pal_from

typedef PALETTEENTRY Colour;

extern HPALETTE g_hpal;
extern int      g_pal_animate;      /* the display itself has a palette */
extern int      g_pal_state;        /* 0 black, 1 the picture, 2 white */
#ifdef WA_PORT
int logo_skipped(void);             /* src/port/overlay.c: a key cut the mark of the maker short */
#endif
extern int      g_no_wait;
extern int      g_syscolour_n[20];
extern COLORREF g_syscolour[20];
extern Colour   g_pal[256];         /* shown now */
extern Colour   g_pal_base[256];    /* as loaded */
extern BYTE     g_pal_mask[256];
extern Colour   g_pal_next[256];    /* the one a fade goes to */
extern Colour   g_pal_from[256];

// FUNCTION 0x4357B0
void pal_init(HDC dc)
{
    HGLOBAL     mem;
    LOGPALETTE *lp;
    int         i;

    g_pal_state = 0;
    mem = GlobalAlloc(GMEM_SHARED, 0x2020);
    lp = GlobalLock(mem);
    lp->palVersion = 0x300;
    lp->palNumEntries = 256;
    for (i = 0; i < 256; i++) {
        g_pal_base[i].peRed = g_pal[i].peRed = lp->palPalEntry[i].peRed = 0;
        g_pal_base[i].peGreen = g_pal[i].peGreen = lp->palPalEntry[i].peGreen = 0;
        g_pal_base[i].peBlue = g_pal[i].peBlue = lp->palPalEntry[i].peBlue = 0;
        g_pal_base[i].peFlags = g_pal[i].peFlags = lp->palPalEntry[i].peFlags = PC_RESERVED;
    }
    g_hpal = CreatePalette(lp);
    GlobalUnlock(mem);
    GlobalFree(mem);
    SetPaletteEntries(g_hpal, 0, 256, g_pal_base);
    for (i = 0; i < 20; i++) {
        g_syscolour_n[i] = i;
        g_syscolour[i] = GetSysColor(i);
    }
    pal_select(dc);
}

// FUNCTION 0x435890
void pal_select(HDC dc)
{
    if (!g_pal_animate)
        SetPaletteEntries(g_hpal, 0, 256, g_pal);
    SelectPalette(dc, g_hpal, 0);
    RealizePalette(dc);
}

// FUNCTION 0x4358D0
void pal_restore(void)
{
    int i;

    for (i = 0; i < 256; i++) {
        g_pal[i].peRed = g_pal_base[i].peRed;
        g_pal[i].peGreen = g_pal_base[i].peGreen;
        g_pal[i].peBlue = g_pal_base[i].peBlue;
        g_pal[i].peFlags = g_pal_base[i].peFlags;
    }
    SetPaletteEntries(g_hpal, 0, 256, g_pal_base);
}

// FUNCTION 0x435930
void pal_apply(void)
{
    SetPaletteEntries(g_hpal, 0, 256, g_pal);
}

// FUNCTION 0x435950
void pal_set_one(int n, Colour *c)
{
    if (n < 256) {
        SetPaletteEntries(g_hpal, n, 1, c);
        g_pal_base[n].peRed = g_pal[n].peRed = c->peRed;
        g_pal_base[n].peGreen = g_pal[n].peGreen = c->peGreen;
        g_pal_base[n].peBlue = g_pal[n].peBlue = c->peBlue;
        g_pal_base[n].peFlags = g_pal[n].peFlags = c->peFlags;
    }
}

// FUNCTION 0x4359C0
void pal_load(char *pak, char *name)
{
    HGLOBAL mem;

    if (pak_load(pak, name, 1, &mem, 0)) {
        pal_set(GlobalLock(mem));
        GlobalUnlock(mem);
        GlobalFree(mem);
    }
}

// FUNCTION 0x435A10
int pal_load_raw(char *pak, char *name, HGLOBAL *out)
{
    return pak_load(pak, name, 1, out, 0);
}

/* A .c16: a count, then for each colour its number, blue, green and red. */
// FUNCTION 0x435A30
void pal_set(BYTE *p)
{
    int i, n, c;

    n = *(WORD *)p;
    p += 2;
    for (i = 0; i < n; i++) {
        c = *p++;
        g_pal_base[c].peBlue = g_pal[c].peBlue = *p++;
        g_pal_base[c].peGreen = g_pal[c].peGreen = *p++;
        g_pal_base[c].peRed = g_pal[c].peRed = *p++;
        g_pal_base[c].peFlags = g_pal[c].peFlags = PC_RESERVED;
    }
    pal_apply();
}

// FUNCTION 0x435AA0
void pal_get_one(Colour *c, int n)
{
    c->peRed = g_pal[n].peRed;
    c->peGreen = g_pal[n].peGreen;
    c->peBlue = g_pal[n].peBlue;
    c->peFlags = g_pal[n].peFlags;
}

// FUNCTION 0x435AD0
void pal_mask_all(BYTE v)
{
    int i;

    for (i = 0; i < 256; i++)
        g_pal_mask[i] = v;
}

// FUNCTION 0x435AF0
void pal_mask_range(int first, int n, BYTE v)
{
    int i;

    for (i = 0; i < n; i++) {
        if (first >= 256)
            break;
        g_pal_mask[first++] = v;
    }
}

// FUNCTION 0x435B20
void pal_load_next(char *pak, char *name)
{
    HGLOBAL mem;

    if (pak_load(pak, name, 1, &mem, 0)) {
        pal_set_next(GlobalLock(mem));
        GlobalUnlock(mem);
        GlobalFree(mem);
    }
}

// FUNCTION 0x435B70
void pal_set_next(BYTE *p)
{
    int i, n;

    n = *(WORD *)p;
    p += 2;
    for (i = 0; i < n; i++) {
        g_pal_next[p[0]].peBlue = p[1];
        g_pal_next[p[0]].peGreen = p[2];
        g_pal_next[p[0]].peRed = p[3];
        g_pal_next[p[0]].peFlags = PC_RESERVED;
        p += 4;
    }
}

// FUNCTION 0x435BD0
void pal_fade_start(void)
{
    int i;

    for (i = 0; i < 256; i++) {
        g_pal_next[i].peRed = g_pal_base[i].peRed;
        g_pal_next[i].peGreen = g_pal_base[i].peGreen;
        g_pal_next[i].peBlue = g_pal_base[i].peBlue;
        g_pal_next[i].peFlags = g_pal_base[i].peFlags;
        g_pal_from[i].peRed = g_pal[i].peRed;
        g_pal_from[i].peGreen = g_pal[i].peGreen;
        g_pal_from[i].peBlue = g_pal[i].peBlue;
        g_pal_from[i].peFlags = g_pal[i].peFlags;
    }
}

/* Moves the chosen channels of the next palette towards white (mode 0), black (1), grey (2)
 * or the inverse (3), by level / 255. */
// FUNCTION 0x435C40
void pal_tint_next(int level, int r, int g, int b, int mode)
{
    int i, y;

    if (level < 0)
        level = 0;
    if (level > 255)
        level = 255;
    switch (mode) {
    case 0:
        for (i = 0; i < 256; i++) {
            if (g_pal_mask[i]) {
                if (r)
                    g_pal_next[i].peRed += (255 - g_pal_next[i].peRed) * level / 255;
                if (g)
                    g_pal_next[i].peGreen += (255 - g_pal_next[i].peGreen) * level / 255;
                if (b)
                    g_pal_next[i].peBlue += (255 - g_pal_next[i].peBlue) * level / 255;
            }
        }
        break;
    case 1:
        for (i = 0; i < 256; i++) {
            if (g_pal_mask[i]) {
                if (r)
                    g_pal_next[i].peRed -= g_pal_next[i].peRed * level / 255;
                if (g)
                    g_pal_next[i].peGreen -= g_pal_next[i].peGreen * level / 255;
                if (b)
                    g_pal_next[i].peBlue -= g_pal_next[i].peBlue * level / 255;
            }
        }
        break;
    case 2:
        for (i = 0; i < 256; i++) {
            if (g_pal_mask[i]) {
                y = (g_pal_next[i].peRed * 30 + g_pal_next[i].peGreen * 59 + g_pal_next[i].peBlue * 11) / 100;
                if (r) {
                    if (g_pal_next[i].peRed < y)
                        g_pal_next[i].peRed += (y - g_pal_next[i].peRed) * level / 255;
                    else if (g_pal_next[i].peRed > y)
                        g_pal_next[i].peRed -= (g_pal_next[i].peRed - y) * level / 255;
                }
                if (g) {
                    if (g_pal_next[i].peGreen < y)
                        g_pal_next[i].peGreen += (y - g_pal_next[i].peGreen) * level / 255;
                    else if (g_pal_next[i].peGreen > y)
                        g_pal_next[i].peGreen -= (g_pal_next[i].peGreen - y) * level / 255;
                }
                if (b) {
                    if (g_pal_next[i].peBlue < y)
                        g_pal_next[i].peBlue += (y - g_pal_next[i].peBlue) * level / 255;
                    else if (g_pal_next[i].peBlue > y)
                        g_pal_next[i].peBlue -= (g_pal_next[i].peBlue - y) * level / 255;
                }
            }
        }
        break;
    case 3:
        for (i = 0; i < 256; i++) {
            if (g_pal_mask[i]) {
                if (r) {
                    y = 255 - g_pal_next[i].peRed;
                    if (g_pal_next[i].peRed < y)
                        g_pal_next[i].peRed += (y - g_pal_next[i].peRed) * level / 255;
                    else if (g_pal_next[i].peRed > y)
                        g_pal_next[i].peRed -= (g_pal_next[i].peRed - y) * level / 255;
                }
                if (g) {
                    y = 255 - g_pal_next[i].peGreen;
                    if (g_pal_next[i].peGreen < y)
                        g_pal_next[i].peGreen += (y - g_pal_next[i].peGreen) * level / 255;
                    else if (g_pal_next[i].peGreen > y)
                        g_pal_next[i].peGreen -= (g_pal_next[i].peGreen - y) * level / 255;
                }
                if (b) {
                    y = 255 - g_pal_next[i].peBlue;
                    if (g_pal_next[i].peBlue < y)
                        g_pal_next[i].peBlue += (y - g_pal_next[i].peBlue) * level / 255;
                    else if (g_pal_next[i].peBlue > y)
                        g_pal_next[i].peBlue -= (g_pal_next[i].peBlue - y) * level / 255;
                }
            }
        }
        break;
    }
}

/* Shows the palette at level / 255 of the way from g_pal_from to g_pal_next. */
// FUNCTION 0x4360B0
void pal_fade(HDC dc, int level)
{
    int i;

    if (level < 0)
        level = 0;
    if (level > 255)
        level = 255;
    for (i = 0; i < 256; i++) {
        if (g_pal_mask[i]) {
            if (g_pal_from[i].peRed < g_pal_next[i].peRed)
                g_pal[i].peRed = g_pal_from[i].peRed + (g_pal_next[i].peRed - g_pal_from[i].peRed) * level / 255;
            else if (g_pal_from[i].peRed > g_pal_next[i].peRed)
                g_pal[i].peRed = g_pal_from[i].peRed - (g_pal_from[i].peRed - g_pal_next[i].peRed) * level / 255;
            if (g_pal_from[i].peGreen < g_pal_next[i].peGreen)
                g_pal[i].peGreen = g_pal_from[i].peGreen + (g_pal_next[i].peGreen - g_pal_from[i].peGreen) * level / 255;
            else if (g_pal_from[i].peGreen > g_pal_next[i].peGreen)
                g_pal[i].peGreen = g_pal_from[i].peGreen - (g_pal_from[i].peGreen - g_pal_next[i].peGreen) * level / 255;
            if (g_pal_from[i].peBlue < g_pal_next[i].peBlue)
                g_pal[i].peBlue = g_pal_from[i].peBlue + (g_pal_next[i].peBlue - g_pal_from[i].peBlue) * level / 255;
            else if (g_pal_from[i].peBlue > g_pal_next[i].peBlue)
                g_pal[i].peBlue = g_pal_from[i].peBlue - (g_pal_from[i].peBlue - g_pal_next[i].peBlue) * level / 255;
        }
    }
    if (!g_pal_animate)
        screen_show(0);
    else
        AnimatePalette(g_hpal, 0, 256, g_pal);
}

/* The whole fade: step more of 255 every ms milliseconds. */
// FUNCTION 0x436280
void pal_fade_run(int step, DWORD ms)
{
    DWORD last, now, past;
    int   level = 0;
    HDC   dc;

    if (ms <= 0)
        ms = 1;
    past = ms;
    timer_start(&last);
    while (1) {
        if (g_no_wait) {
            pal_fade(dc, 255);
            break;
        }
        level += past / ms * step;
        dc = GetDC(g_hwnd);
        pal_fade(dc, level);
        ReleaseDC(g_hwnd, dc);
        if (level >= 255)
            break;
        while (1) {
            timer_start(&now);
            if (now < last)
                last = 0;
            if (now - last >= ms)
                break;
            win_idle();
        }
#ifdef WA_PORT
        if (logo_skipped())
            return;
#endif
        past = now - last;
        last = now;
    }
}

// FUNCTION 0x436340
void fade_from_black(DWORD ms)
{
    if (!g_pal_state) {
        pal_fade_start();
        pal_mask_all(1);
        pal_fade_run(5, ms);
        g_pal_state = 1;
    }
}

// FUNCTION 0x436380
void fade_to_black(DWORD ms)
{
    if (g_pal_state == 1) {
        pal_fade_start();
        pal_mask_all(1);
        pal_tint_next(255, 1, 1, 1, 1);
        pal_fade_run(5, ms);
        g_pal_state = 0;
    }
}

// FUNCTION 0x4363D0
void fade_from_white(DWORD ms)
{
    if (g_pal_state == 2) {
        pal_fade_start();
        pal_mask_all(1);
        pal_fade_run(5, ms);
        g_pal_state = 1;
    }
}

// FUNCTION 0x436410
void fade_to_white(DWORD ms)
{
    if (g_pal_state == 1) {
        pal_fade_start();
        pal_mask_all(1);
        pal_tint_next(255, 1, 1, 1, 0);
        pal_fade_run(5, ms);
        g_pal_state = 2;
    }
}

// FUNCTION 0x436460
void pal_refresh(void)
{
    HDC dc;

    pal_apply();
    dc = GetDC(g_hwnd);
    pal_select(dc);
    ReleaseDC(g_hwnd, dc);
    pal_refresh_fade();
}

/* Black or white again at once, after the palette was set anew. */
// FUNCTION 0x4364A0
void pal_refresh_fade(void)
{
    HDC dc;

    switch (g_pal_state) {
    case 0:
        dc = GetDC(g_hwnd);
        pal_fade_start();
        pal_mask_all(1);
        pal_tint_next(255, 1, 1, 1, 1);
        pal_fade(dc, 255);
        ReleaseDC(g_hwnd, dc);
        break;
    case 2:
        dc = GetDC(g_hwnd);
        pal_fade_start();
        pal_mask_all(1);
        pal_tint_next(255, 1, 1, 1, 0);
        pal_fade(dc, 255);
        ReleaseDC(g_hwnd, dc);
        break;
    }
}
