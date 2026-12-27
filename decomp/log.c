/* The text already read, kept as marked-up text: {sv#nameNfNcNbNxNyN ... e} */
#include "wa.h"
#include "font.h"
#include "sys.h"

// SYMBOL 0x462468 g_log_x
// SYMBOL 0x46246C g_log_y
// SYMBOL 0x462470 g_log_named
// SYMBOL 0x464B88 g_log_size
// SYMBOL 0x464BA4 g_log_shade
// SYMBOL 0x464BA8 g_log_colour
// SYMBOL 0x467DC8 g_log_p
// SYMBOL 0x467DFC g_talk_named
// SYMBOL 0x467E14 g_log_max
// SYMBOL 0x468298 g_log_index_mem
// SYMBOL 0x46829C g_log_mem
// SYMBOL 0x471338 g_talk_name_who
// SYMBOL 0x4712F8 g_log_n
// SYMBOL 0x472AE8 g_log_room
// SYMBOL 0x474314 g_log_index
// SYMBOL 0x474390 g_log
// SYMBOL 0x471344 g_font_size

extern HGLOBAL g_log_mem, g_log_index_mem;
extern BYTE   *g_log, *g_log_p;     /* begin, end */
extern int    *g_log_index;         /* where each page begins */
extern UINT    g_log_n;
extern int     g_log_max, g_log_room;
LOCAL int     g_log_size, g_log_colour, g_log_shade, g_log_x, g_log_y;    /* as written last */
LOCAL int     g_log_named;
extern int     g_talk_named, g_talk_name_who;
extern int     g_font_size;

#ifdef WA_PORT
void hist_page(const unsigned char *page);      /* src/port/history.c */
#endif

#define PUT(c) *g_log_p = c; g_log_p++

// FUNCTION 0x42D850
void log_clear(void)
{
    g_log_n = 0;
    g_log_mem = 0;
    g_log = 0;
    g_log_p = 0;
    g_log_room = 0;
    g_log_index_mem = 0;
    g_log_index = 0;
    g_log_max = 0;
}

/* n: room for the text, pages: for its pages */
// FUNCTION 0x42D880
void log_alloc(int n, int pages)
{
    g_log_room = n * 2;
    g_log_mem = GlobalAlloc(GMEM_SHARED, n * 2 + 4000);
    g_log_p = g_log = GlobalLock(g_log_mem);
    g_log_max = pages;
    g_log_index_mem = GlobalAlloc(GMEM_SHARED, (pages + 10) * 4);
    g_log_index = GlobalLock(g_log_index_mem);
    if (g_log) {
        PUT('{');
        PUT('s');
        PUT('v');
    }
    g_log_index[0] = 0;
    g_log_y = g_log_x = g_log_shade = g_log_colour = g_log_size = -1;
    g_log_named = 0;
}

// FUNCTION 0x42D950
void log_free(void)
{
    if (g_log_mem)
        GlobalFree(g_log_mem);
    if (g_log_index_mem)
        GlobalFree(g_log_index_mem);
    log_clear();
}

/* Writes what is different for the next letter */
// FUNCTION 0x42D980
void log_letter(int size, int colour, int shade, int x, int y)
{
    if (!g_log_named) {
        PUT('#');
        PUT('n');
        PUT('a');
        PUT('m');
        PUT('e');
        if (g_talk_named)
            log_number(g_talk_name_who);
        g_log_named = 1;
    }
    if (g_log_size != size) {
        PUT('f');
        log_number(size);
        g_log_size = size;
    }
    if (g_log_colour != colour) {
        PUT('c');
        log_number(colour);
        g_log_colour = colour;
    }
    if (g_log_shade != shade) {
        PUT('b');
        log_number(shade);
        g_log_shade = shade;
    }
    if (g_log_x != x) {
        PUT('x');
        log_number(x);
        g_log_x = x;
    }
    if (g_log_y != y) {
        PUT('y');
        log_number(y);
        g_log_y = y;
    }
    g_log_x += g_log_size;
}

// FUNCTION 0x42DB10
void log_number(UINT n)
{
    int m;

    if (n < 10000000) {
        if (n >= 1000000) {
            PUT(n / 1000000 + '0');
            m = n % 1000000;
            PUT(m / 100000 + '0');
            m = m % 100000;
            PUT(m / 10000 + '0');
            m = m % 10000;
            PUT(m / 1000 + '0');
            m = m % 1000;
            PUT(m / 100 + '0');
            m = m % 100;
            PUT(m / 10 + '0');
            m = m % 10;
            PUT(m + '0');
        } else if (n >= 100000) {
            PUT(n / 100000 + '0');
            m = n % 100000;
            PUT(m / 10000 + '0');
            m = m % 10000;
            PUT(m / 1000 + '0');
            m = m % 1000;
            PUT(m / 100 + '0');
            m = m % 100;
            PUT(m / 10 + '0');
            m = m % 10;
            PUT(m + '0');
        } else if (n >= 10000) {
            PUT(n / 10000 + '0');
            m = n % 10000;
            PUT(m / 1000 + '0');
            m = m % 1000;
            PUT(m / 100 + '0');
            m = m % 100;
            PUT(m / 10 + '0');
            m = m % 10;
            PUT(m + '0');
        } else if (n >= 1000) {
            PUT(n / 1000 + '0');
            m = n % 1000;
            PUT(m / 100 + '0');
            m = m % 100;
            PUT(m / 10 + '0');
            m = m % 10;
            PUT(m + '0');
        } else if (n >= 100) {
            PUT(n / 100 + '0');
            m = n % 100;
            PUT(m / 10 + '0');
            m = m % 10;
            PUT(m + '0');
        } else if (n >= 10) {
            PUT(n / 10 + '0');
            m = n % 10;
            PUT(m + '0');
        } else {
            PUT(n + '0');
        }
    }
}

// FUNCTION 0x42DD90
void log_page(void)
{
    PUT('e');
    PUT('}');
    PUT(0);
#ifdef WA_PORT
    hist_page(g_log + g_log_index[g_log_n]);
#endif
    g_log_n++;
    g_log_index[g_log_n] = g_log_p - g_log;
    PUT('{');
    PUT('s');
    PUT('v');
    g_log_named = 0;
    g_log_y = g_log_x = g_log_shade = g_log_colour = g_log_size = -1;
}

/* The text of so many pages ago */
// FUNCTION 0x42DE40
BYTE *log_text(int back)
{
    if (g_log_index && g_log && (UINT)back <= g_log_n)
        return g_log + g_log_index[g_log_n - back];
    return 0;
}

/* As text_run, and writes what it shows into the text already read */
// FUNCTION 0x42DE70
int text_run_log(TextBox *b)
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
        b->u54 = 0;
        b->now_x = b->x;
        b->now_y = b->y;
        b->line_x = b->x;
        b->col = 0;
        b->row = 0;
        b->u60 = 1;
        if (g_log)
            log_page();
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
            if (g_log)
                log_page();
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
            if (g_log)
                log_page();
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
            if (g_log)
                log_page();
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
            if (g_log)
                log_letter(b->size, b->colour, b->shade, b->now_x, b->now_y);
            if (sign) {
                if (g_log) {
                    PUT('z');
                    log_number(sign_n);
                }
                if (b->signs)
                    sign_draw(b->signs, sign_n, b->now_x, b->now_y, b->x, b->y, b->colour, b->shade, b->layer, b->mode);
                sign = 0;
            } else {
                if (c >= 0x80 && (c < 0xa0 || c > 0xdf) && c < 0xfe) {
                    if (g_log) {
                        PUT(c);
                        PUT(*b->p);
                    }
                    letter_draw((c << 8) | *b->p++, b->now_x, b->now_y, b->x, b->y, b->size, b->colour, b->shade, b->layer, b->mode);
                } else {
                    if (g_log) {
                        PUT(c);
                    }
                    letter_draw(c, b->now_x, b->now_y, b->x, b->y, b->size, b->colour, b->shade, b->layer, b->mode);
                }
            }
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
    if (g_log) {
        g_log_p[0] = 'e';
        g_log_p[1] = '}';
    g_log_p[2] = 0;
}
return count;
}
