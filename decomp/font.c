/* The font: chosen by the player among the Japanese TrueType fonts of the machine */
#include "wa.h"
#include "font.h"
#include "resource.h"
#include "sys.h"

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
LOCAL char     *g_font_list;
LOCAL int       g_font_n;
LOCAL int       g_font_on;         /* a font of ours is in the window's DC */
LOCAL HGDIOBJ   g_font_old;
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
        DialogBoxParam(g_instance, (LPCSTR)DLG_FONT, g_hwnd, (DLGPROC)font_dialog, 0);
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
            i = SendDlgItemMessage(w, DLG_FONT_LIST, LB_GETCURSEL, 0, 0);
            str_copy(g_font_name, g_font_list + i * 32);
            g_font_new = 1;
            EndDialog(w, 1);
            break;
        case IDCANCEL:
            EndDialog(w, 0);
            break;
        case DLG_FONT_LIST:
            if (HIWORD(wp) == LBN_DBLCLK) {
                i = SendDlgItemMessage(w, DLG_FONT_LIST, LB_GETCURSEL, 0, 0);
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
            SendDlgItemMessage(w, DLG_FONT_LIST, LB_ADDSTRING, 0, (LPARAM)p);
            p += 32;
        }
        SendDlgItemMessage(w, DLG_FONT_LIST, LB_SETCURSEL, 0, 0);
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
            x += g_font_size;
            s++;
        } else {
            letter_draw(c, x, y, x0, y, g_font_size, colour, shade, l, mode);
            x += g_font_size;
            s++;
        }
    }
}

/* Goes on with the text of a window until it is time to wait: for the next letter, a key,
 * the music. The part of the screen that changed goes to x0..y1. How many letters there were. */
// FUNCTION 0x42CB40
int text_run(TextBox *b)
{
    int  stop, letter, count, fast, now, x0, y0, x1, y1, sign, sign_n, started, wrap, k, n, t;
    UINT c, d;
    BYTE *saved;

    stop = 0;
    b->dirty = 0;
    count = 0;
    fast = 0;
    now = 0;
    y1 = 0;
    x1 = 0;
    y0 = 0;
    x0 = 0;
    if (b->full == 2) {
        b->full = 0;
        b->u54 = 1;
        b->now_x = b->line_x;
        b->col = 0;
        b->row--;
        b->u60 = 1;
    } else if (b->full == 1) {
        b->full = 0;
        b->now_x = b->line_x;
        b->col = 0;
        b->row--;
    }
    b->u58 = 0;
    b->u68 = 0;
    if (b->size != g_font_size) {
        font_size(b->size);
        b->size = g_font_size;
    }
    timer_start((DWORD *)&b->now);
    b->wait = 0;
    sign = 0;
    while (1) {
        if (b->inserting == 1) {
            saved = b->p;
            b->p = &b->insert[b->insert_i * 2];
        }
        c = *b->p;
        if (c == 0)
            break;
        b->p++;
        letter = 1;
        started = 0;
        switch (c) {
        case '#':
            b->p += tag_run(b->p);
            stop = 0;
            letter = 0;
            break;
        case '%':
            b->p += insert_make(b->p, b->insert, &b->insert_n);
            if (b->insert_n)
                started = 1;
            stop = 0;
            letter = 0;
            break;
        case 'z':
            k = number_read(b->p, &n);
            if (k) {
                b->p += k;
                sign_n = n;
            } else {
                sign_n = 0;
            }
            sign = 1;
            break;
        case 'j':
            k = number_read(b->p, &n);
            if (k) {
                b->p += k;
                b->now_x += (b->letter_gap + b->size) * n;
                stop = 0;
                letter = 0;
            } else {
                b->now_x += b->letter_gap + b->size;
                stop = 0;
                letter = 0;
            }
            break;
        case 'r':
            if (b->rows) {
                if (b->wrapped == 0) {
                    if (b->u5c) {
                        b->u5c = 0;
                        b->u84--;
                    }
                    b->row++;
                    b->u84++;
                    if (b->rows == b->row) {
                        stop = 1;
                        b->full = 1;
                        if (b->u54) {
                            if (b->rows == b->u84) {
                                b->u54 = 0;
                                b->u84 = 0;
                            }
                        } else
                            b->u84 = 0;
                        letter = 0;
                    } else {
                        k = number_read(b->p, &n);
                        if (k == 0)
                            b->now_y += b->line_gap + b->size;
                        else {
                            b->p += k;
                            b->now_y += n;
                        }
                        b->now_x = b->line_x;
                        b->col = 0;
                        stop = 0;
                        letter = 0;
                    }
                } else {
                    stop = 0;
                    letter = 0;
                }
            } else {
                k = number_read(b->p, &n);
                if (k == 0)
                    b->now_y += b->line_gap + b->size;
                else {
                    b->p += k;
                    b->now_y += n;
                }
                b->now_x = b->line_x;
                b->col = 0;
                stop = 0;
                letter = 0;
            }
            break;
        case 'x':
            k = number_read(b->p, &n);
            if (k) {
                b->p += k;
                b->now_x = n;
            }
            stop = 0;
            letter = 0;
            break;
        case 'y':
            k = number_read(b->p, &n);
            if (k) {
                b->p += k;
                b->now_y = n;
                stop = 0;
                letter = 0;
            } else {
                stop = 0;
                letter = 0;
            }
            break;
        case 'c':
            k = number_read(b->p, &n);
            if (k) {
                b->p += k;
            }
            box_colour(b, n);
            stop = 0;
            letter = 0;
            break;
        case 'b':
            k = number_read(b->p, &n);
            if (k) {
                b->p += k;
            }
            box_shade(b, n);
            stop = 0;
            letter = 0;
            break;
        case 'f':
            k = number_read(b->p, &n);
            if (k == 0) {
                font_size(b->size0);
                b->size = b->size0;
                stop = 0;
                letter = 0;
            } else {
                b->p += k;
                font_size(n);
                b->size = n;
                stop = 0;
                letter = 0;
            }
            break;
        case 'w':
            k = number_read(b->p, &n);
            if (k == 0)
                b->gap = b->gap0;
            else {
                b->p += k;
                b->gap = n;
            }
            timer_start((DWORD *)&b->now);
            stop = 1;
            letter = 0;
            break;
        case 't':
            k = number_read(b->p, &n);
            if (k) {
                b->p += k;
                t = n + b->cue;
                cd_time((DWORD *)&b->now);
                if (t > b->now) {
                    b->wait = t - b->now;
                    b->cue += n;
                    stop = 1;
                } else {
                    b->cue += n;
                    stop = 0;
                }
            } else {
                stop = 0;
            }
            letter = 0;
            break;
        case 'g':
            b->cue = 0;
            stop = 0;
            letter = 0;
            break;
        case 'i':
            stop = 1;
            letter = 0;
            now = 1;
            break;
        case 's':
            fast = 1;
            stop = 0;
            letter = 0;
            break;
        case 'e':
            fast = 0;
            stop = 0;
            letter = 0;
            break;
        case 'n':
            b->no_hurry = (b->no_hurry - 1) & 1;
            stop = 0;
            letter = 0;
            break;
        case 'u':
            b->u58 = b->row + 1;
            b->now_x = b->x;
            b->now_y = b->y;
            b->line_x = b->x;
            b->col = 0;
            b->full = 0;
            b->u54 = 0;
            b->row = 0;
            b->u60 = 0;
            b->u84 = 0;
            b->u5c = 0;
            b->wrapped = 0;
            b->u68 = 0;
            stop = 1;
            letter = 0;
            break;
        case 'q':
            b->now_x = b->x;
            b->now_y = b->y;
            b->line_x = b->x;
            stop = 0;
            letter = 0;
            break;
        case 'o':
            if (b->mode == 1 || b->mode == 2)
                layer_clear(b->layer);
            b->now_x = b->x;
            b->now_y = b->y;
            b->line_x = b->x;
            b->col = 0;
            b->full = 0;
            b->u54 = 0;
            b->u58 = 0;
            b->row = 0;
            b->u60 = 0;
            b->u84 = 0;
            b->u5c = 0;
            b->wrapped = 0;
            b->u68 = 1;
            stop = 1;
            letter = 0;
            break;
        case 'h':
            if (b->mode == 1 || b->mode == 2)
                layer_clear(b->layer);
            b->now_x = b->x;
            b->now_y = b->y;
            b->line_x = b->x;
            b->col = 0;
            b->full = 0;
            b->u54 = 0;
            b->u58 = 0;
            b->row = 0;
            b->u60 = 0;
            b->u84 = 0;
            b->u5c = 0;
            b->wrapped = 0;
            b->u68 = 0;
            stop = 1;
            letter = 0;
            break;
        case 'a':
            if (b->mode == 1 || b->mode == 2)
                layer_clear(b->layer);
            if (b->layer) {
                x0 = b->x;
                y0 = b->y;
                x1 = b->layer->w + b->x;
                y1 = b->layer->h + b->y;
                b->dirty = 1;
            }
            b->now_x = b->x;
            b->now_y = b->y;
            b->line_x = b->x;
            b->col = 0;
            b->full = 0;
            b->u54 = 0;
            b->u58 = 0;
            b->row = 0;
            b->u60 = 0;
            b->u84 = 0;
            b->u5c = 0;
            b->wrapped = 0;
            b->u68 = 0;
            stop = 1;
            letter = 0;
            break;
        case 'd':
            if (b->mode == 1 || b->mode == 2)
                layer_clear(b->layer);
            if (b->layer) {
                x0 = b->x;
                y0 = b->y;
                x1 = b->layer->w + b->x;
                y1 = b->layer->h + b->y;
                b->dirty = 1;
            }
            b->now_x = b->x;
            b->now_y = b->y;
            b->line_x = b->x;
            b->col = 0;
            b->full = 0;
            b->u54 = 0;
            b->u58 = 0;
            b->row = 0;
            b->u60 = 0;
            b->u84 = 0;
            b->u5c = 0;
            b->wrapped = 0;
            b->u68 = 0;
            stop = 0;
            letter = 0;
            break;
        case 'v':
            if (b->layer) {
                x0 = b->x;
                y0 = b->y;
                x1 = b->layer->w + b->x;
                y1 = b->layer->h + b->y;
                b->dirty = 1;
            }
            stop = 0;
            letter = 0;
            break;
        case '{':
                if (b->mode == 1 || b->mode == 2)
                    layer_clear(b->layer);
                box_reset(b, -1, -1, -1, -1, -1, -1, -1, -1);
                stop = 0;
                letter = 0;
                break;
            case 'k':
                if (b->u60 == 0) {
                    b->key = 1;
                    b->hurry = 0;
                    if (b->rows) {
                        b->u54 = 1;
                        b->u84 = 0;
                        b->u5c = 1;
                    }
                    stop = 1;
                } else {
                    b->u60 = 0;
                case ' ':
                    stop = 0;
                }
                letter = 0;
                break;
            case '}':
            b->end = 1;
            stop = 1;
            letter = 0;
            break;
        }
        if (letter) {
            stop = 1;
            b->count++;
            b->col++;
            b->insert_i++;
            count++;
            b->u5c = 0;
            b->wrapped = 0;
            b->u60 = 0;
            if (sign) {
                if (b->signs)
                    sign_draw(b->signs, sign_n, b->now_x, b->now_y, b->x, b->y, b->colour, b->shade, b->layer, b->mode);
                sign = 0;
            } else if (c >= 0x80 && (c < 0xa0 || c > 0xdf) && c < 0xfe)
                letter_draw((c << 8) | *b->p++, b->now_x, b->now_y, b->x, b->y, b->size, b->colour, b->shade, b->layer, b->mode);
            else
                letter_draw(c, b->now_x, b->now_y, b->x, b->y, b->size, b->colour, b->shade, b->layer, b->mode);
            if (b->dirty) {
                if (b->now_x < x0)
                    x0 = b->now_x;
                if (b->now_y < y0)
                    y0 = b->now_y;
                if (b->now_x + b->size > x1)
                    x1 = b->now_x + b->size;
                if (b->now_y + b->size > y1)
                    y1 = b->now_y + b->size;
            } else {
                x0 = b->now_x;
                y0 = b->now_y;
                x1 = b->now_x + b->size;
                y1 = b->now_y + b->size;
                b->dirty = 1;
            }
            b->now_x += b->letter_gap + b->size;
        }
        if (b->inserting == 1) {
            b->p = saved;
            if (b->insert_n == b->insert_i)
                b->inserting = 0;
        }
        if (started) {
            b->inserting = 1;
            b->insert_i = 0;
        }
        if (b->cols && b->col >= b->cols && letter) {
            wrap = 1;
            if (b->col == b->cols && b->rows != b->u84 + 1) {     /* these may stand past the end */
                d = *b->p;
                if (d && (d >= 0x80 || (d >= 0xa0 && d <= 0xdf) || d >= 0xfe)) {
                    d = (d << 8) | b->p[1];
                    if (d == 0x8142 || d == 0x8141 || d == 0x8149 || d == 0x8148 || d == 0x815b || d == 0x8163 ||
                            d == 0x8170 || d == 0x816a || d == 0x816e || d == 0x8176 || d == 0x8178 || d == 0x817a ||
                            d == 0x8172 || d == 0x8174 || d == 0x829f || d == 0x82a1 || d == 0x82a3 || d == 0x82a5 ||
                            d == 0x82a7 || d == 0x82e1 || d == 0x82e3 || d == 0x82e5 || d == 0x82c1 || d == 0x82ec ||
                            d == 0x8340 || d == 0x8342 || d == 0x8344 || d == 0x8346 || d == 0x8348 || d == 0x8383 ||
                            d == 0x8385 || d == 0x8387 || d == 0x8362 || d == 0x838e || d == 0x8395 || d == 0x8396)
                        wrap = 0;
                }
            }
            if (wrap) {
                b->wrapped = 1;
                if (b->u5c)
                    b->u5c = 0;
                else
                    b->u84++;
                b->row++;
                if (b->rows && b->rows == b->row) {
                    b->full = 1;
                    if (b->u54 == 0)
                        b->u84 = 0;
                    else if (b->rows == b->u84) {
                        b->u54 = 0;
                        b->u84 = 0;
                    }
                } else {
                    b->now_y += b->line_gap + b->size;
                    b->now_x = b->line_x;
                    b->col = 0;
                }
            }
        }
        if (b->full == 1 && b->u54 == 0)
            b->hurry = 0;
        if ((fast == 0 && stop == 1) || b->full == 1 || now) {
            if (b->hurry == 0 || b->no_hurry == 1 || b->key == 1 || b->full == 1 || now) {
                if (b->dirty || now) {
                    b->area.left = x0;
                    b->area.top = y0;
                    b->area.right = x1;
                    b->area.bottom = y1;
                }
                break;
            }
        }
    }
    return count;
}
