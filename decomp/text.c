/* Shift-JIS strings and the program's own printf */
#include "wa.h"

// SYMBOL 0x464BB8 g_fmt_digits
// SYMBOL 0x464BC4 g_fmt_arg
// SYMBOL 0x464BC8 g_fmt_len
// SYMBOL 0x464BCC g_fmt_pos
// SYMBOL 0x464BD0 g_fmt_kana
// SYMBOL 0x444378 g_kana_hira
// SYMBOL 0x444400 g_kana_kata
// SYMBOL 0x444488 g_digits
// SYMBOL 0x4444A0 g_digits_wide

LOCAL char g_fmt_digits[12];     /* digits of the number being printed, lowest first */
#ifdef WA_PORT
#include <stdarg.h>
static va_list g_fmt_arg;
#define NEXT_INT    va_arg(g_fmt_arg, int)
#define NEXT_TEXT   va_arg(g_fmt_arg, BYTE *)
#else
LOCAL int *g_fmt_arg;          /* next argument */
#endif
LOCAL int  g_fmt_len;          /* written so far */
LOCAL int  g_fmt_pos;          /* read so far */
LOCAL int  g_fmt_kana;         /* half-width kana: 0 as it is, 1 katakana, 2 hiragana */
extern WORD g_kana_hira[];      /* full-width forms of 0xA0..0xDF */
extern WORD g_kana_kata[];
extern BYTE g_digits[];         /* "0123456789ABCDEF- " */
extern WORD g_digits_wide[];    /* the same, full-width */

#define FMT_WIDE 1              /* %!  full-width */
#define FMT_LEFT 2              /* %-  to the left */
#define FMT_ZERO 8              /* %0  filled with zeros */

#define DIGIT_MINUS 16          /* also drawn where a number does not fit */
#define DIGIT_SPACE 17

/* %c, %s, %d and %x with a width and ! (full-width), - (left) or 0 before it.
 * ^ keeps the next character as it is. @, # and & choose what becomes of half-width
 * kana from there on: full-width katakana, full-width hiragana, no change. */
// FUNCTION 0x431F70
void str_format(char *out, BYTE *fmt, ...)
{
    int c;

    g_fmt_kana = 0;
#ifdef WA_PORT
    va_start(g_fmt_arg, fmt);
#else
    g_fmt_arg = (int *)&out + 2;
#endif
    g_fmt_pos = 0;
    g_fmt_len = 0;
    while (1) {
        c = fmt[g_fmt_pos++];
        if (c == 0)
            break;
        else if (c == '^') {
            c = fmt[g_fmt_pos++];
            out[g_fmt_len++] = c;
        } else if (c == '%')
            fmt_arg(out, fmt);
        else if (c == '&')
            g_fmt_kana = 0;
        else if (c == '@')
            g_fmt_kana = 1;
        else if (c == '#')
            g_fmt_kana = 2;
        else if (c < 0x80)
            out[g_fmt_len++] = c;
        else if (c >= 0xa0 && c <= 0xdf) {
            switch (g_fmt_kana) {
            case 0:
                out[g_fmt_len++] = c;
                break;
            case 1:
                *(WORD *)(out + g_fmt_len) = g_kana_kata[c - 0xa0];
                g_fmt_len += 2;
                break;
            case 2:
                *(WORD *)(out + g_fmt_len) = g_kana_hira[c - 0xa0];
                g_fmt_len += 2;
                break;
            }
        } else {
            out[g_fmt_len++] = c;
            out[g_fmt_len++] = fmt[g_fmt_pos++];
        }
    }
    out[g_fmt_len] = 0;
}

/* One % item. Letters it does not know are skipped. */
// FUNCTION 0x4320F0
void fmt_arg(char *out, BYTE *fmt)
{
    int flags = 0;
    int width = -1;
    int c, count;
    DWORD base, v, q;

    while (1) {
        c = fmt[g_fmt_pos++];
        if (c > 0x60)
            c -= 0x20;
        if (c == 'C') {
#ifdef WA_PORT
            out[g_fmt_len++] = (char)NEXT_INT;
#else
            out[g_fmt_len++] = *(char *)g_fmt_arg++;
#endif
            return;
        }
        if (c == 'S') {
#ifdef WA_PORT
            fmt_string(out, NEXT_TEXT, width, flags);
#else
            fmt_string(out, *(BYTE **)g_fmt_arg, width, flags);
            g_fmt_arg++;
#endif
            return;
        }
        if (c == '!')
            flags |= FMT_WIDE;
        else if (c == '-')
            flags |= FMT_LEFT;
        else if (c >= '0' && c <= '9') {
            if (c == '0')
                flags |= FMT_ZERO;
            width = c - '0';
            while (1) {
                c = fmt[g_fmt_pos++];
                if (c < '0' || c > '9')
                    break;
                width = width * 10 + c - '0';
            }
            g_fmt_pos--;
        } else if (c == 'D' || c == 'X') {
            base = c == 'D' ? 10 : 16;
#ifdef WA_PORT
            v = NEXT_INT;
#else
            v = *g_fmt_arg;
#endif
            count = 0;
            while (1) {
                q = v / base;
                g_fmt_digits[count++] = (char)(v - q * base);
                if (q == 0)
                    break;
                v = q;
            }
            fmt_number(out, count, width, flags);
#ifndef WA_PORT
            g_fmt_arg++;
#endif
            return;
        }
    }
}

// FUNCTION 0x432230
void fmt_string(char *out, BYTE *s, int width, int flags)
{
    int start, len, c, i;
    int unused1, unused2;       /* without them the compiler picks other registers */

    start = g_fmt_len;
    len = fmt_width(s);
    if (!(flags & FMT_LEFT))
        for (i = len; i < width; i++)
            out[g_fmt_len++] = ' ';
    while (1) {
        c = *s++;
        if (c == 0)
            break;
        else if (c < 0x80)
            out[g_fmt_len++] = c;
        else if (c >= 0xa0 && c <= 0xdf) {
            switch (g_fmt_kana) {
            case 0:
                out[g_fmt_len++] = c;
                break;
            case 1:
                *(WORD *)(out + g_fmt_len) = g_kana_kata[c - 0xa0];
                g_fmt_len += 2;
                break;
            case 2:
                *(WORD *)(out + g_fmt_len) = g_kana_hira[c - 0xa0];
                g_fmt_len += 2;
                break;
            }
        } else {
            out[g_fmt_len++] = c;
            out[g_fmt_len++] = *s++;
        }
        if (width > 0 && g_fmt_len - start >= width)    /* a width also cuts */
            break;
    }
    if (flags & FMT_LEFT)
        for (i = len; i < width; i++)
            out[g_fmt_len++] = ' ';
}

/* Bytes s takes once its half-width kana are converted. */
// FUNCTION 0x432360
int fmt_width(BYTE *s)
{
    int kana = g_fmt_kana;
    int n = 0;
    int c;

    while (1) {
        c = *s++;
        if (c == 0)
            break;
        else if (c < 0x80)
            n++;
        else if (c >= 0xa0 && c <= 0xdf) {
            if (kana == 0)
                n++;
            else
                n += 2;
        } else {
            n += 2;
            s++;
        }
    }
    return n;
}

/* A number that does not fit its width is drawn as a row of minus signs. */
// FUNCTION 0x4323B0
void fmt_number(char *out, int count, int width, int flags)
{
    int i, fill, c;

    if (width != -1 && count > width) {
        if (flags & FMT_WIDE)
            for (i = 0; i < width; i++) {
                *(WORD *)(out + g_fmt_len) = g_digits_wide[DIGIT_MINUS];
                g_fmt_len += 2;
            }
        else
            for (i = 0; i < width; i++)
                out[g_fmt_len++] = '-';
        return;
    }
    if (!(flags & FMT_LEFT)) {
        fill = flags & FMT_ZERO ? 0 : DIGIT_SPACE;
        if (flags & FMT_WIDE) {
            for (i = count; i < width; i++) {
                *(WORD *)(out + g_fmt_len) = g_digits_wide[fill];
                g_fmt_len += 2;
            }
        } else {
            c = g_digits[fill];
            for (i = count; i < width; i++)
                out[g_fmt_len++] = c;
        }
    }
    for (i = count - 1; i >= 0; i--) {
        c = g_fmt_digits[i];
        if (flags & FMT_WIDE) {
            *(WORD *)(out + g_fmt_len) = g_digits_wide[c];
            g_fmt_len += 2;
        } else
            out[g_fmt_len++] = g_digits[c];
    }
    if (flags & FMT_LEFT) {
        for (i = count; i < width; i++)
            out[g_fmt_len++] = ' ';
        if (flags & FMT_WIDE)               /* two half spaces for each full one */
            for (i = count; i < width; i++)
                out[g_fmt_len++] = ' ';
    }
}

/* Bytes of s with its final 0. */
// FUNCTION 0x432560
int str_size(BYTE *s)
{
    int n = 0;
    int c;

    while (1) {
        c = *s++;
        if (c == 0)
            break;
        else if (c < 0x80)
            n++;
        else if (c >= 0xa0 && c <= 0xdf)
            n++;
        else {
            n += 2;
            s++;
        }
    }
    return n + 1;
}

/* Returns the size, final 0 included. */
// FUNCTION 0x4325A0
int str_copy(char *dst, char *src)
{
    int i, n;

    n = str_size((BYTE *)src);
    for (i = 0; i < n; i++)
        *dst++ = *src++;
    return n;
}

// FUNCTION 0x4325D0
void byte_copy(char *dst, char *src, int n)
{
    int i;

    for (i = 0; i < n; i++)
        *dst++ = *src++;
}

/* 0 when a and b are the same. */
// FUNCTION 0x4325F0
int str_differs(char *a, char *b)
{
    int i, n, m;

    n = str_size((BYTE *)b);
    m = str_size((BYTE *)a);
    if (n != m)
        return 1;
    for (i = 0; i < n; i++)
        if (*a++ != *b++)
            return 1;
    return 0;
}
