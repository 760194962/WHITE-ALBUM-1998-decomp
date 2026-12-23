/* The mark of the maker, shown once at the start: letters over which a light runs. */
#include "wa.h"
#include "font.h"
#include "game.h"
#include "day.h"
#include "effect.h"
#include "frame.h"
#include "line.h"
#include "weather.h"
#include "gallery.h"

// SYMBOL 0x43D020 g_43d020
// SYMBOL 0x44E640 g_logo

extern Pict g_logo;
extern short g_43d020[];



// FUNCTION 0x401000
void logo_clear(void)
{
    pict_clear(&g_logo);
}

// FUNCTION 0x401010
void logo_free(void)
{
    pict_free(&g_logo);
}

// FUNCTION 0x401400
void logo_shine(BYTE *c, int n)
{
    if (n < 0) {
        c[2] = 255;
        c[1] = 255;
        c[0] = 255;
    } else {
        n /= 10;
        if (n < 5) {
            n *= 3;
            c[0] += g_43d020[n];
            c[1] += g_43d020[n + 1];
            c[2] += g_43d020[n + 2];
        }
    }
}
