/* The font: chosen by the player among the Japanese TrueType fonts of the machine */
#include "wa.h"
#include "font.h"

// SYMBOL 0x443FA0 g_font_name
// SYMBOL 0x462454 g_font_list
// SYMBOL 0x462458 g_font_n
// SYMBOL 0x46245C g_font_on
// SYMBOL 0x462460 g_font_old
// SYMBOL 0x467DA4 g_hwnd
// SYMBOL 0x4684FC g_font_new
// SYMBOL 0x46B1BC g_instance
// SYMBOL 0x471344 g_font_size
// SYMBOL 0x474324 g_font_descent

typedef struct {
    HGLOBAL mem;            /* names, 32 bytes each */
    int     n;
} FontNames;

extern char      g_font_name[32];
extern char     *g_font_list;
extern int       g_font_n;
extern int       g_font_on;         /* a font of ours is in the window's DC */
extern HGDIOBJ   g_font_old;
extern int       g_font_new;        /* chosen, not made yet */
extern HINSTANCE g_instance;
extern int       g_font_size, g_font_descent;

BOOL CALLBACK font_dialog(HWND w, UINT msg, WPARAM wp, LPARAM lp);
int CALLBACK font_enum(ENUMLOGFONT *lf, NEWTEXTMETRIC *tm, int type, LPARAM lp);

// FUNCTION 0x42C540
void font_set(char *name)
{
    str_copy(g_font_name, name);
    g_font_new = 1;
}

// FUNCTION 0x42C560
void font_get(char *name)
{
    str_copy(name, g_font_name);
}

// FUNCTION 0x42C580
void font_ask(void)
{
    FontNames f;
    HDC       dc;

    f.n = 0;
    f.mem = GlobalAlloc(GMEM_SHARED, 1);
    if (!f.mem) {
        MessageBox(g_hwnd, "\203t\203H\203\223\203g\203\212\203X\203g\227p\202\314\203\201\203\202\203\212\202\314\212m\225\333\202\311\216\270\224s\202\265\202\334\202\265\202\275\201B", "ERR1", 0);
        return;
    }
    dc = GetDC(g_hwnd);
    EnumFontFamilies(dc, NULL, (FONTENUMPROC)font_enum, (LPARAM)&f);
    ReleaseDC(g_hwnd, dc);
    if (f.n > 0) {
        g_font_list = GlobalLock(f.mem);
        g_font_n = f.n;
        DialogBoxParam(g_instance, (LPCSTR)105, g_hwnd, (DLGPROC)font_dialog, 0);
        GlobalUnlock(f.mem);
    }
    GlobalFree(f.mem);
}

// FUNCTION 0x42C650
BOOL CALLBACK font_dialog(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
    int   i;
    char *p;

    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDOK:
            i = SendDlgItemMessage(w, 1000, LB_GETCURSEL, 0, 0);
            str_copy(g_font_name, g_font_list + i * 32);
            g_font_new = 1;
            EndDialog(w, 1);
            break;
        case IDCANCEL:
            EndDialog(w, 0);
            break;
        case 1000:
            if (HIWORD(wp) == LBN_DBLCLK) {
                i = SendDlgItemMessage(w, 1000, LB_GETCURSEL, 0, 0);
                str_copy(g_font_name, g_font_list + i * 32);
                g_font_new = 1;
                EndDialog(w, 1);
            }
            break;
        }
        break;
    case WM_INITDIALOG:
        p = g_font_list;
        for (i = 0; i < g_font_n; i++) {
            SendDlgItemMessage(w, 1000, LB_ADDSTRING, 0, (LPARAM)p);
            p += 32;
        }
        SendDlgItemMessage(w, 1000, LB_SETCURSEL, 0, 0);
        break;
    case WM_CLOSE:
        EndDialog(w, 0);
        return 1;
    }
    return 0;
}

/* 1 when the machine has the font g_font_name */
// FUNCTION 0x42C770
int font_exists(void)
{
    FontNames f;
    HDC       dc;
    int       i, found;
    char     *p;

    f.n = 0;
    f.mem = GlobalAlloc(GMEM_SHARED, 1);
    if (!f.mem) {
        MessageBox(g_hwnd, "\203t\203H\203\223\203g\203\212\203X\203g\227p\202\314\203\201\203\202\203\212\202\314\212m\225\333\202\311\216\270\224s\202\265\202\334\202\265\202\275\201B", "ERR1", 0);
        return 0;
    }
    dc = GetDC(g_hwnd);
    EnumFontFamilies(dc, NULL, (FONTENUMPROC)font_enum, (LPARAM)&f);
    ReleaseDC(g_hwnd, dc);
    found = 0;
    if (f.n > 0) {
        p = GlobalLock(f.mem);
        for (i = 0; i < f.n; i++) {
            if (strcmp(p, g_font_name) == 0) {
                found = 1;
                break;
            }
            p += 32;
        }
        GlobalUnlock(f.mem);
    }
    GlobalFree(f.mem);
    return found;
}

// FUNCTION 0x42C870
int CALLBACK font_enum(ENUMLOGFONT *lf, NEWTEXTMETRIC *tm, int type, LPARAM lp)
{
    FontNames *f;
    char      *name, *p;

    if (type & TRUETYPE_FONTTYPE) {
        if (lf->elfLogFont.lfCharSet == SHIFTJIS_CHARSET) {
            name = lf->elfLogFont.lfFaceName;
            if (*name != '@') {
                f = (FontNames *)lp;
                if (!GlobalReAlloc(f->mem, (f->n + 1) * 32, GMEM_MOVEABLE)) {
                    MessageBox(g_hwnd, "\203t\203H\203\223\203g\203\212\203X\203g\227p\202\314\203\201\203\202\203\212\202\314\212m\225\333\202\311\216\270\224s\202\265\202\334\202\265\202\275\201B", "ERR2", 0);
                    return 0;
                }
                p = GlobalLock(f->mem);
                str_copy(p + f->n * 32, name);
                GlobalUnlock(f->mem);
                f->n++;
            }
        }
    }
    return 1;
}

/* Up to 60 points; asks for another font until there is one */
// FUNCTION 0x42C900
void font_size(int size)
{
    if (g_font_size != size || g_font_new == 1) {
        if (size > 60)
            size = 60;
        while (1) {
            if (!font_create(g_font_name, size, 0, FW_NORMAL))
                break;
            font_ask();
        }
    }
}

// FUNCTION 0x42C950
int font_create(char *name, int size, int width, int weight)
{
    TEXTMETRIC tm;
    HFONT      font;
    HDC        dc;

    if (!font_exists())
        return 1;
    if (size == -1)
        size = g_font_size;
    font = CreateFont(size, width, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, name);
    dc = GetDC(g_hwnd);
    if (!g_font_on) {
        g_font_old = SelectObject(dc, font);
        g_font_on = 1;
    } else
        DeleteObject(SelectObject(dc, font));
    GetTextMetrics(dc, &tm);
    g_font_descent = tm.tmDescent;
    g_font_size = size;
    g_font_new = 0;
    ReleaseDC(g_hwnd, dc);
    return 0;
}

// FUNCTION 0x42CA20
void font_free(void)
{
    HDC dc;

    if (g_font_on == 1) {
        dc = GetDC(g_hwnd);
        DeleteObject(SelectObject(dc, g_font_old));
        g_font_on = 0;
        ReleaseDC(g_hwnd, dc);
    }
}

/* mode: see letter_draw */
// FUNCTION 0x42CA70
void text_draw(BYTE *s, int x, int y, BYTE colour, BYTE shade, int size, Layer *l, int mode)
{
    int  x0;
    UINT c;

    x0 = x;
    font_size(size);
    if (mode == 1 || mode == 2)
        layer_clear(l);
    while (1) {
        c = *s;
        if (c == 0)
            break;
        if (c >= 0x80 && (c < 0xa0 || c > 0xdf) && c < 0xfe) {
            s++;
            letter_draw((c << 8) | *s, x, y, x0, y, g_font_size, colour, shade, l, mode);
        } else
            letter_draw(c, x, y, x0, y, g_font_size, colour, shade, l, mode);
        x += g_font_size;
        s++;
    }
}
