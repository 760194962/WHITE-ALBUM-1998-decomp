/* The 256-colour palette */
#include "wa.h"

// SYMBOL 0x467E20 g_pal
// SYMBOL 0x474318 g_hpal
// SYMBOL 0x47431C g_47431c
// SYMBOL 0x4743A0 g_pal_base
// SYMBOL 0x4747C0 g_pal_mask
// SYMBOL 0x4748C0 g_pal_next
// SYMBOL 0x474CC0 g_pal_from

typedef PALETTEENTRY Colour;

extern HPALETTE g_hpal;
extern int      g_47431c;
extern Colour   g_pal[256];         /* shown now */
extern Colour   g_pal_base[256];    /* as loaded */
extern BYTE     g_pal_mask[256];
extern Colour   g_pal_next[256];    /* the one a fade goes to */
extern Colour   g_pal_from[256];

// FUNCTION 0x435890
void pal_select(HDC dc)
{
    if (!g_47431c)
        SetPaletteEntries(g_hpal, 0, 256, g_pal);
    SelectPalette(dc, g_hpal, 0);
    RealizePalette(dc);
}

// FUNCTION 0x435930
void pal_apply(void)
{
    SetPaletteEntries(g_hpal, 0, 256, g_pal);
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
