/* Pictures with their place on the screen, and other loaded files */
#include "wa.h"

// SYMBOL 0x444820 g_patterns
// SYMBOL 0x433EF0 pict_draw

extern BYTE g_patterns[104][256];

// FUNCTION 0x432650
void pict_clear(Pict *p)
{
    p->mode = 0;
    p->on = 0;
    p->x = 0;
    p->y = 0;
    p->ox = 0;
    p->oy = 0;
    p->mem = 0;
    p->data = 0;
    p->fill = -1;
    p->pattern = -1;
    p->under = -1;
    p->table = 0;
    p->kind = 0;
}

// FUNCTION 0x432680
void pict_clear_n(Pict *p, int n)
{
    int i;

    for (i = 0; i < n; i++)
        pict_clear(p + i);
}

/* palette 1 also loads the .c16 of the same name, 2 loads it as the next palette. */
// FUNCTION 0x4326A0
void pict_load(char *pak, char *name, Pict *p, int palette)
{
    char file[32];

    pict_free(p);
    pak_load(pak, name, 1, &p->mem, 0);
    if (p->mem) {
        p->data = GlobalLock(p->mem);
        if (palette == 1) {
            str_copy(file, name);
            name_set_ext(file, "c16");
            pal_load(pak, file);
        } else if (palette == 2) {
            str_copy(file, name);
            name_set_ext(file, "c16");
            pal_load_next(pak, file);
        }
    }
}

// FUNCTION 0x432760
void pict_free(Pict *p)
{
    if (p->mem) {
        GlobalUnlock(p->mem);
        GlobalFree(p->mem);
        pict_clear(p);
    }
}

// FUNCTION 0x432790
void pict_free_n(Pict *p, int n)
{
    int i;

    for (i = 0; i < n; i++)
        pict_free(p + i);
}

// FUNCTION 0x4327B0
void pict_show(Pict *p)
{
    WORD *d;
    BYTE *pattern;
    int   w, h;

    if (p->on == 1) {
        d = p->data;
        if (d) {
            if (p->pattern != -1 && p->pattern < 104)
                pattern = g_patterns[p->pattern];
            else
                pattern = 0;
            w = *d++;
            h = *d++;
            pict_draw((BYTE *)d, w, h, p->ox, p->oy, p->x, p->y, p->mode, pattern, p->under, p->fill, p->table, p->kind);
        }
    }
}

// FUNCTION 0x432830
void pict_show_n(Pict *p, int n)
{
    int i;

    for (i = 0; i < n; i++)
        pict_show(p + i);
}

// FUNCTION 0x432850
void data_load(Data *d, char *pak, char *name, int palette)
{
    char file[32];

    data_free(d);
    pak_load(pak, name, 1, &d->mem, 0);
    if (d->mem) {
        d->data = GlobalLock(d->mem);
        if (palette == 1) {
            str_copy(file, name);
            name_set_ext(file, "c16");
            pal_load(pak, file);
        } else if (palette == 2) {
            str_copy(file, name);
            name_set_ext(file, "c16");
            pal_load_next(pak, file);
        }
    }
}

// FUNCTION 0x432910
void data_free(Data *d)
{
    if (d->mem) {
        GlobalUnlock(d->mem);
        GlobalFree(d->mem);
        data_clear(d);
    }
}

/* Item i of a file that begins with a count and offsets from the start of the file. */
// FUNCTION 0x432940
BYTE *data_item(Data *d, DWORD i)
{
    BYTE *p = d->data;

    if (p && i < *(DWORD *)p)
        return p + ((DWORD *)p)[i + 1];
    return 0;
}
