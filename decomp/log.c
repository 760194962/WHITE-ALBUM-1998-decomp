/* The text already read, kept as marked-up text: {sv#nameNfNcNbNxNyN ... e} */
#include "wa.h"
#include "font.h"

// SYMBOL 0x462468 g_log_x
// SYMBOL 0x46246C g_log_y
// SYMBOL 0x462470 g_log_named
// SYMBOL 0x464B88 g_log_size
// SYMBOL 0x464BA4 g_log_shade
// SYMBOL 0x464BA8 g_log_colour
// SYMBOL 0x467DC8 g_log_p
// SYMBOL 0x467DFC g_467dfc
// SYMBOL 0x467E14 g_log_max
// SYMBOL 0x468298 g_log_index_mem
// SYMBOL 0x46829C g_log_mem
// SYMBOL 0x471338 g_471338
// SYMBOL 0x4712F8 g_log_n
// SYMBOL 0x472AE8 g_log_room
// SYMBOL 0x474314 g_log_index
// SYMBOL 0x474390 g_log

extern HGLOBAL g_log_mem, g_log_index_mem;
extern BYTE   *g_log, *g_log_p;     /* begin, end */
extern int    *g_log_index;         /* where each page begins */
extern UINT    g_log_n;
extern int     g_log_max, g_log_room;
extern int     g_log_size, g_log_colour, g_log_shade, g_log_x, g_log_y;    /* as written last */
extern int     g_log_named;
extern int     g_467dfc, g_471338;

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
        if (g_467dfc)
            log_number(g_471338);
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
