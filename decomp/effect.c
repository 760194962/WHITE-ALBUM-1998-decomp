/* Which way the picture changes on the screen */
#include "wa.h"
#include "effect.h"

// SYMBOL 0x46B1B0 g_screen
// SYMBOL 0x471340 g_back

extern BYTE *g_screen, *g_back;

/* Changes the screen by way of its second copy: 1 mosaic, 2 larger, 3 and 4 moved,
 * 5 smaller, 6 waves, 7 every other line to the other side */
// FUNCTION 0x42A8C0
void screen_effect(int kind, int a, int b, int c, int unused1, int unused2)
{
    BYTE *p;

    if (kind == 0)
        return;
    p = g_screen;
    g_screen = g_back;
    g_back = p;
    switch (kind) {
    case 0:
        break;
    case 1:
        screen_mosaic(a, b, c);
        break;
    case 2:
        screen_zoom_in(a, b, c);
        break;
    case 3:
        screen_shift(a, b);
        break;
    case 4:
        screen_shift(b, a);
        break;
    case 5:
        screen_zoom_out(a, b, c);
        break;
    case 6:
        screen_wave(a, c, b);
        break;
    case 7:
        screen_split(a);
        break;
    }
}
