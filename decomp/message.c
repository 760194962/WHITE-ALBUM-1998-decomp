/* The text window: its state, single letters, and pictures that text is written into */
#include "wa.h"
#include "font.h"

// SYMBOL 0x444000 g_letter_matrix
// SYMBOL 0x462478 g_letter_bits
// SYMBOL 0x463800 g_letter
// SYMBOL 0x464B90 g_letter_metrics
// SYMBOL 0x467DA4 g_hwnd
// SYMBOL 0x474324 g_font_descent

typedef struct {
    WORD w, h;
    BYTE data[4996];
} Letter;

extern MAT2         g_letter_matrix;
LOCAL BYTE         g_letter_bits[5000];
LOCAL Letter       g_letter;
extern int          g_font_descent;
LOCAL GLYPHMETRICS g_letter_metrics;

/* -1 leaves a value as it is */
// FUNCTION 0x42EC60
void box_set(TextBox *b, BYTE *text, int x, int y, Layer *l, WORD *signs, int mode)
{
    box_reset(b, -1, -1, -1, -1, -1, -1, -1, -1);
    b->text = text;
    b->p = text;
    if (x != -1)
        b->x = x;
    if (y != -1)
        b->y = y;
    b->layer = l;
    b->signs = signs;
    if (mode != -1)
        b->mode = mode;
}

// FUNCTION 0x42ECC0
void box_reset(TextBox *b, int size, int gap, int colour, int shade, int line_gap, int letter_gap, int cols, int rows)
{
    if (size != -1)
        b->size0 = size;
    if (gap != -1)
        b->gap0 = gap;
    if (colour != -1)
        b->colour0 = colour;
    if (shade != -1)
        b->shade0 = shade;
    if (line_gap != -1)
        b->line_gap = line_gap;
    if (letter_gap != -1)
        b->letter_gap = letter_gap;
    if (cols != -1)
        b->cols = cols;
    if (rows != -1)
        b->rows = rows;
    font_size(b->size0);
    b->size = b->size0;
    b->gap = b->gap0;
    box_colour(b, 0);
    box_shade(b, 0);
    b->hurry = 0;
    b->no_hurry = 0;
    b->key = 0;
    b->end = 0;
    b->inserting = 0;
    b->count = 0;
    b->col = 0;
    b->full = 0;
    b->u54 = 0;
    b->u58 = 0;
    b->row = 0;
    b->u84 = 0;
    b->u5c = 0;
    b->wrapped = 0;
    b->u60 = 0;
    b->u68 = 0;
    b->now_x = b->x;
    b->now_y = b->y;
    b->line_x = b->x;
}

// FUNCTION 0x42EDB0
void box_colour(TextBox *b, int colour)
{
    if (colour < 256 && colour > 0)
        b->colour = colour;
    else
        b->colour = b->colour0;
}

// FUNCTION 0x42EDE0
void box_shade(TextBox *b, int shade)
{
    if (shade < 256 && shade > 0)
        b->shade = shade;
    else
        b->shade = b->shade0;
}

/* How many digits there were */
// FUNCTION 0x42EE10
int number_read(BYTE *s, int *out)
{
    int  n;
    BYTE c;

    n = 0;
    *out = 0;
    while (1) {
        c = *s++;
        if (c < '0' || c > '9')
            break;
        n++;
        *out = *out * 10 + c - '0';
    }
    return n;
}

/* mode 0: on the screen, 1: into the layer, 2: both, there without x0, y0. shade 0: none */
// FUNCTION 0x42EE50
void letter_draw(UINT code, int x, int y, int x0, int y0, int size, BYTE colour, BYTE shade, Layer *l, int mode)
{
    WORD *p, *d;
    int   w, h, gx, gy;

    p = letter_get(code, &gx, &gy);
    d = p;
    if (p) {
        w = *p++;
        h = *p++;
        x += gx;
        y += size - gy;
        switch (mode) {
        case 2:
            if (shade) {
                pict_draw((BYTE *)p, w, h, 0, 0, x + 2, y + 2, 1, 0, -1, shade, 0, 0);
                layer_put(x - x0 + 2, y - y0 + 2, 0, 0, d, shade, l);
            }
            pict_draw((BYTE *)p, w, h, 0, 0, x, y, 1, 0, -1, colour, 0, 0);
            layer_put(x - x0, y - y0, 0, 0, d, colour, l);
            break;
        case 1:
            if (shade)
                layer_put(x + 2, y + 2, 0, 0, d, shade, l);
            layer_put(x, y, 0, 0, d, colour, l);
            break;
        case 0:
            if (shade)
                pict_draw((BYTE *)p, w, h, 0, 0, x + 2, y + 2, 1, 0, -1, shade, 0, 0);
            pict_draw((BYTE *)p, w, h, 0, 0, x, y, 1, 0, -1, colour, 0, 0);
            break;
        }
    }
}

/* One letter from Windows, a byte for every point; its place goes to x, y */
// FUNCTION 0x42F030
WORD *letter_get(UINT code, int *x, int *y)
{
    HDC   dc;
    char *s;
    BYTE *d;
    int   i, j, k, c, w, h, bytes, rest, skip;
    DWORD n;

    dc = GetDC(g_hwnd);
    if (GetGlyphOutline(dc, code, GGO_METRICS, &g_letter_metrics, 0, NULL, &g_letter_matrix) == GDI_ERROR) {
        ReleaseDC(g_hwnd, dc);
        return 0;
    }
    n = GetGlyphOutline(dc, code, GGO_BITMAP, &g_letter_metrics, 0, NULL, &g_letter_matrix);
    s = (char *)g_letter_bits;
    GetGlyphOutline(dc, code, GGO_BITMAP, &g_letter_metrics, n, g_letter_bits, &g_letter_matrix);
    w = g_letter_metrics.gmBlackBoxX;
    bytes = (UINT)(w + 7) >> 3;
    rest = w & 7;
    skip = ((UINT)(w + 31) >> 5 << 2) - bytes;
    h = g_letter_metrics.gmBlackBoxY;
    *x = g_letter_metrics.gmptGlyphOrigin.x;
    *y = g_letter_metrics.gmptGlyphOrigin.y + g_font_descent;
    g_letter.w = w;
    g_letter.h = h;
    d = g_letter.data;
    for (i = 0; i < h; i++) {
        for (j = 0; j < bytes; j++) {
            c = *s++;
            if (j == bytes - 1 && rest) {
                for (k = 0; k < rest; k++) {
                    if (c & 0x80) {
                        *d++ = 1;
                    } else {
                        *d++ = 0;
                    }
                    c <<= 1;
                }
            } else {
                for (k = 0; k < 8; k++) {
                    if (c & 0x80) {
                        *d++ = 1;
                    } else {
                        *d++ = 0;
                    }
                    c <<= 1;
                }
            }
        }
        if (skip > 0)
            s += skip;
    }
    ReleaseDC(g_hwnd, dc);
    return (WORD *)&g_letter;
}

/* One of the program's own signs, as letter_draw. The two sizes in front of the points are
 * drawn with them, so everything stands 4 points to the right. */
// FUNCTION 0x42F1A0
void sign_draw(WORD *signs, int n, int x, int y, int x0, int y0, BYTE colour, BYTE shade, Layer *l, int mode)
{
    WORD *p;
    int   size, w, h;

    p = sign_get(signs, n, &size);
    if (p) {
        w = size;
        h = size;
        switch (mode) {
        case 2:
            if (shade) {
                pict_draw((BYTE *)p, w, h, 0, 0, x + 1, y, 1, 0, -1, shade, 0, 0);
                pict_draw((BYTE *)p, w, h, 0, 0, x, y + 1, 1, 0, -1, shade, 0, 0);
                layer_put(x - x0 + 1, y - y0, 0, 0, p, shade, l);
                layer_put(x - x0, y - y0 + 1, 0, 0, p, shade, l);
            }
            pict_draw((BYTE *)p, w, h, 0, 0, x, y, 1, 0, -1, colour, 0, 0);
            layer_put(x - x0, y - y0, 0, 0, p, colour, l);
            break;
        case 1:
            if (shade) {
                layer_put(x + 1, y, 0, 0, p, shade, l);
                layer_put(x, y + 1, 0, 0, p, shade, l);
            }
            layer_put(x, y, 0, 0, p, colour, l);
            break;
        case 0:
            if (shade) {
                pict_draw((BYTE *)p, w, h, 0, 0, x + 1, y, 1, 0, -1, shade, 0, 0);
                pict_draw((BYTE *)p, w, h, 0, 0, x, y + 1, 1, 0, -1, shade, 0, 0);
            }
            pict_draw((BYTE *)p, w, h, 0, 0, x, y, 1, 0, -1, colour, 0, 0);
            break;
        }
    }
}

/* Square signs, one below the other in a picture */
// FUNCTION 0x42F3E0
WORD *sign_get(WORD *signs, int n, int *size)
{
    int w, h;

    w = *signs++;
    h = *signs++;
    if (h / w - 1 < n)
        return 0;
    *size = w;
    g_letter.w = w;
    g_letter.h = w;
    h = w * w;
    mem_copy(g_letter.data, (BYTE *)signs + h * n, h);
    return (WORD *)&g_letter;
}

// FUNCTION 0x42F440
void layer_init(Layer *l)
{
    l->on = 0;
    l->mem = 0;
    l->data = 0;
}

// FUNCTION 0x42F450
void layer_init_n(Layer *l, int n)
{
    int i;

    for (i = 0; i < n; i++) {
        l->on = 0;
        l->mem = 0;
        l->data = 0;
        l++;
    }
}

// FUNCTION 0x42F470
void layer_alloc(int w, int h, Layer *l)
{
    layer_free(l);
    l->w = w;
    l->h = h;
    l->mem = GlobalAlloc(GMEM_SHARED, w * h + 4);
    l->data = GlobalLock(l->mem);
    l->data[0] = w;
    l->data[1] = h;
}

// FUNCTION 0x42F4C0
void layer_free(Layer *l)
{
    if (l->mem) {
        GlobalUnlock(l->mem);
        GlobalFree(l->mem);
        l->mem = 0;
        l->data = 0;
        l->on = 0;
    }
}

// FUNCTION 0x42F500
void layer_free_n(Layer *l, int n)
{
    int i;

    for (i = 0; i < n; i++) {
        if (l->mem) {
            GlobalUnlock(l->mem);
            GlobalFree(l->mem);
            l->mem = 0;
            l->data = 0;
            l->on = 0;
        }
        l++;
    }
}

// FUNCTION 0x42F550
void layer_show(Layer *l)
{
    WORD *p;
    int   w, h;

    if (l->on == 1) {
        p = l->data;
        if (p) {
            w = *p++;
            h = *p++;
            pict_draw((BYTE *)p, w, h, 0, 0, l->x, l->y, 1, 0, -1, -1, 0, 0);
        }
    }
}

// FUNCTION 0x42F5A0
void layer_show_n(Layer *l, int n)
{
    WORD *p;
    int   i, w, h;

    for (i = 0; i < n; i++) {
        if (l->on == 1) {
            p = l->data;
            if (p) {
                w = *p++;
                h = *p++;
                pict_draw((BYTE *)p, w, h, 0, 0, l->x, l->y, 1, 0, -1, -1, 0, 0);
            }
        }
        l++;
    }
}

// FUNCTION 0x42F600
void layer_clear(Layer *l)
{
    BYTE *p;
    int   n, rest;

    if (!l)
        return;
    p = (BYTE *)l->data;
    if (p) {
        n = l->h * l->w;
        rest = n & 3;
        n >>= 2;
        p += 4;
#ifdef WA_C
        memset(p, 0, n * 4 + rest);
#else
        __asm {
            mov  esi, p
            xor  eax, eax
            mov  ecx, n
            cmp  n, 0
            je   bytes
        next:
            mov  [esi], eax
            add  esi, 4
            loop next
        bytes:
            cmp  rest, 0
            je   done
            mov  ecx, rest
        next_byte:
            mov  [esi], al
            inc  esi
            loop next_byte
        done:
        }
#endif
    }
}

/* Writes a picture into a layer in one colour: point ox, oy of it goes to x, y */
// FUNCTION 0x42F660
int layer_put(int x, int y, int ox, int oy, WORD *src, BYTE colour, Layer *l)
{
    BYTE *d;
    WORD *data;
    int   lw, lh, k, left, top, sx, sy, cols, rows, w, h;

    if (l) {
        data = l->data;
        if (data) {
            w = *src++;
            h = *src++;
            if (w <= 0)
                return 0;
            if (h <= 0)
                return 0;
            x -= ox;
            y -= oy;
            lw = l->w;
            if (x >= lw)
                goto out;
            lh = l->h;
            if (y >= lh)
                goto out;
            if (x < 0) {
                sx = -x;
                cols = w + x;
                if (cols <= 0)
                    goto out;
                left = 0;
            } else {
                sx = 0;
                cols = w;
                left = x;
            }
            k = lw - left;
            if (k < cols)
                cols = k;
            if (y < 0) {
                sy = -y;
                rows = h + y;
                if (rows <= 0)
                    goto out;
                top = 0;
            } else {
                sy = 0;
                rows = h;
                top = y;
            }
            if (lh - top < rows)
                rows = lh - top;
            src = (WORD *)((BYTE *)src + sy * w + sx);
            d = (BYTE *)(data + 2) + (left + top * lw);
            k = lw;
#ifdef WA_C
            for (; rows > 0; rows--) {
                int i;

                for (i = 0; i < cols; i++)
                    if (((BYTE *)src)[i]) d[i] = colour;
                src = (WORD *)((BYTE *)src + w);
                d += k;
            }
#else
            __asm {
                mov  ebx, d
                mov  esi, src
                mov  ah, colour
                mov  ecx, rows
            row:
                push ecx
                mov  edx, ebx
                mov  edi, esi
                mov  ecx, cols
            point:
                mov  al, [esi]
                and  al, al
                jz   next
                mov  [ebx], ah
            next:
                inc  esi
                inc  ebx
                loop point
                mov  ebx, edx
                mov  esi, edi
                add  ebx, k
                add  esi, w
                pop  ecx
                loop row
            }
#endif
            return;
        }
    }
out:
    return 1;
}
