/* From one picture to another, and to a colour, in all the ways there are. */
#include "wa.h"
#include "font.h"
#include "line.h"
#include "game.h"
#include "effect.h"
#include "frame.h"



extern BYTE g_patterns[104][256];
extern BYTE g_patterns[][256];



// FUNCTION 0x4156A0
void wipe_color(BYTE c, int kind, int n, int dir, int at_4, int at_5, int at_6)
{
    int x, i, w;

    if (kind <= 0) return;
    switch (kind) {
    case 0:
        break;
    case 1:
        if (n == 8) box_fill(0, 0, 639, 479, c);
        else box_pattern(0, 0, 639, 479, c, g_patterns[n]);
        break;
    case 2:
        if (dir == 0) {
            for (i = 1, x = n * 16; i < 8; i++) {
                box_pattern(x, 0, x + 15, 479, c, g_patterns[i]);
                x -= 16;
            }
            box_fill(0, 0, x + 15, 479, c);
        } else {
            x = n * 16;
            box_fill(x, 0, 640, 479, c);
            for (i = 7; i > 0; i--) {
                x -= 16;
                box_pattern(x, 0, x + 15, 479, c, g_patterns[i]);
            }
        }
        break;
    case 3:
        if (dir == 0) {
            x = n * 16;
            for (i = 1; i < 15; i += 2) {
                box_fill(x, 0, i + x, 479, c);
                x -= 16;
            }
            box_fill(0, 0, x + 15, 479, c);
        } else {
            x = n * 16;
            box_fill(x - 15, 0, 640, 479, c);
            for (i = 13; i > 0; i -= 2) {
                x -= 16;
                box_fill(x, 0, x - i, 479, c);
            }
        }
        break;
    case 4:
        if (dir == 0) {
            for (i = 1, x = n * 16; i < 8; i++) {
                box_pattern(0, x, 639, x + 15, c, g_patterns[i]);
                x -= 16;
            }
            box_fill(0, 0, 639, x + 15, c);
        } else {
            x = n * 16;
            box_fill(0, x, 639, 480, c);
            for (i = 7; i > 0; i--) {
                x -= 16;
                box_pattern(0, x, 639, x + 15, c, g_patterns[i]);
            }
        }
        break;
    case 5:
        if (dir == 0) {
            x = n * 16;
            for (i = 1; i < 15; i += 2) {
                box_fill(0, x, 639, i + x, c);
                x -= 16;
            }
            box_fill(0, 0, 639, x + 15, c);
        } else {
            x = n * 16;
            box_fill(0, x - 15, 639, 480, c);
            for (i = 13; i > 0; i -= 2) {
                x -= 16;
                box_fill(0, x, 639, x - i, c);
            }
        }
        break;
    case 6:
        for (x = 0, i = 0; i <= n; i++) {
            if (i > n - 4) {
                w = (i - n) * 4 + 16;
                box_fill(x, 0, x - w + 15, 479, c);
                box_fill(639 - x, 0, w - x + 624, 479, c);
            }
            else if (x + 15 > 624 - x) {
                if (i == n - 4) box_fill(624 - x, 0, x + 15, 479, c);
            } else {
                box_fill(x, 0, x + 15, 479, c);
                box_fill(639 - x, 0, 624 - x, 479, c);
            }
            x += 32;
        }
        break;
    case 7:
        for (x = 0, i = 0; i <= n; i++) {
            if (i > n - 4) {
                w = (i - n) * 4 + 16;
                box_fill(0, x, 639, x - w + 15, c);
                box_fill(0, 479 - x, 639, w - x + 464, c);
            }
            else if (x + 15 > 464 - x) {
                if (i == n - 4) box_fill(0, 464 - x, 639, x + 15, c);
            } else {
                box_fill(0, x, 639, x + 15, c);
                box_fill(0, 479 - x, 639, 464 - x, c);
            }
            x += 32;
        }
        break;
    case 8:
        for (x = 0, i = 0; i <= n; i++) {
            if (i > n - 8) {
                w = (i - n) * 2 + 16;
                box_fill(x, 0, x - w + 15, 479, c);
                box_fill(639 - x, 0, w - x + 624, 479, c);
            }
            else if (i == n - 8) {
                box_fill(0, 0, x + 15, 479, c);
                box_fill(639, 0, 624 - x, 479, c);
            }
            x += 16;
        }
        break;
    case 9:
        for (x = 0, i = 0; i <= n; i++) {
            if (i > n - 8) {
                w = (i - n) * 2 + 16;
                box_fill(0, x, 639, x - w + 15, c);
                box_fill(0, 479 - x, 639, w - x + 464, c);
            }
            else if (i == n - 8) {
                box_fill(0, 0, 639, x + 15, c);
                box_fill(0, 479, 639, 464 - x, c);
            }
            x += 16;
        }
        break;
    case 10:
        for (x = 320, i = 0; i <= n; i++) {
            if (i > n - 8) {
                w = (i - n) * 2 + 16;
                box_fill(x, 0, x - w + 15, 479, c);
                box_fill(639 - x, 0, w - x + 624, 479, c);
            }
            else if (i == n - 8) {
                box_fill(320, 0, x + 15, 479, c);
                box_fill(319, 0, 624 - x, 479, c);
            }
            x += 16;
        }
        break;
    case 11:
        for (x = 240, i = 0; i <= n; i++) {
            if (i > n - 8) {
                w = (i - n) * 2 + 16;
                box_fill(0, x, 639, x - w + 15, c);
                box_fill(0, 479 - x, 639, w - x + 464, c);
            }
            else if (i == n - 8) {
                box_fill(0, 240, 639, x + 15, c);
                box_fill(0, 239, 639, 464 - x, c);
            }
            x += 16;
        }
        break;
    case 12:
        box_fill(0, 0, 639, 479, c);
        break;
    case 13:
        if (dir == 0) {
            for (i = 1, x = n * 8; i < 8; i++) {
                box_pattern(x, 0, x + 7, 479, c, g_patterns[i]);
                x -= 8;
            }
            box_fill(0, 0, x + 7, 479, c);
        } else {
            x = n * 8;
            box_fill(x, 0, 640, 479, c);
            for (i = 7; i > 0; i--) {
                x -= 8;
                box_pattern(x, 0, x + 7, 479, c, g_patterns[i]);
            }
        }
        break;
    case 14:
        if (dir == 0) {
            for (i = 1, x = n * 8; i < 8; i++) {
                box_pattern(0, x, 639, x + 7, c, g_patterns[i]);
                x -= 8;
            }
            box_fill(0, 0, 639, x + 7, c);
        } else {
            x = n * 8;
            box_fill(0, x, 639, 480, c);
            for (i = 7; i > 0; i--) {
                x -= 8;
                box_pattern(0, x, 639, x + 7, c, g_patterns[i]);
            }
        }
        break;
    case 15:
        if (dir == 0) {
            for (i = 0, x = n * 8; i < 7; i++) {
                box_fill(x, 0, i + x, 479, c);
                x -= 8;
            }
            box_fill(0, 0, x + 7, 479, c);
        } else {
            x = n * 8;
            box_fill(x - 7, 0, 640, 479, c);
            for (i = 6; i >= 0; i--) {
                x -= 8;
                box_fill(x, 0, x - i, 479, c);
            }
        }
        break;
    case 16:
        if (dir == 0) {
            for (i = 0, x = n * 8; i < 7; i++) {
                box_fill(0, x, 639, i + x, c);
                x -= 8;
            }
            box_fill(0, 0, 639, x + 7, c);
        } else {
            x = n * 8;
            box_fill(0, x - 7, 639, 480, c);
            for (i = 6; i >= 0; i--) {
                x -= 8;
                box_fill(0, x, 639, x - i, c);
            }
        }
        break;
    }
}

// FUNCTION 0x416200
void wipe_pict(Pict *p, int kind, int n, int dir, int at_4, int at_5, int at_6)
{
    int x0, y0, x1, y1, x, i, w;

    if (kind > -1) {
        clip_get(&x0, &y0, &x1, &y1);
        switch (kind) {
        case 0:
            clip_reset();
            p->pattern = -1;
            p->under = -1;
            pict_show(p);
            break;
        case 1:
            clip_reset();
            p->pattern = n;
            pict_show(p);
            break;
        case 2:
            if (dir == 0) {
                for (i = 7, x = n * 16; i > 0; i--) {
                    clip_set(x, 0, x + 15, 479);
                    p->pattern = i;
                    pict_show(p);
                    x -= 16;
                }
                clip_set(0, 0, x + 15, 479);
                p->pattern = -1;
                pict_show(p);
            } else {
                x = n * 16;
                clip_set(x, 0, 640, 479);
                p->pattern = -1;
                pict_show(p);
                for (i = 1; i < 8; i++) {
                    x -= 16;
                    clip_set(x, 0, x + 15, 479);
                    p->pattern = i;
                    pict_show(p);
                }
            }
            break;
        case 3:
            p->pattern = -1;
            p->under = -1;
            if (dir == 0) {
                x = n * 16;
                for (i = 1; i < 15; i += 2) {
                    clip_set(x, 0, i + x, 479);
                    pict_show(p);
                    x -= 16;
                }
                clip_set(0, 0, x + 15, 479);
                pict_show(p);
            } else {
                x = n * 16;
                clip_set(x - 15, 0, 640, 479);
                pict_show(p);
                for (i = 13; i > 0; i -= 2) {
                    x -= 16;
                    clip_set(x, 0, x - i, 479);
                    pict_show(p);
                }
            }
            break;
        case 4:
            if (dir == 0) {
                for (i = 7, x = n * 16; i > 0; i--) {
                    clip_set(0, x, 639, x + 15);
                    p->pattern = i;
                    pict_show(p);
                    x -= 16;
                }
                clip_set(0, 0, 639, x + 15);
                p->pattern = -1;
                pict_show(p);
            } else {
                x = n * 16;
                clip_set(0, x, 639, 480);
                p->pattern = -1;
                pict_show(p);
                for (i = 1; i < 8; i++) {
                    x -= 16;
                    clip_set(0, x, 639, x + 15);
                    p->pattern = i;
                    pict_show(p);
                }
            }
            break;
        case 5:
            p->pattern = -1;
            p->under = -1;
            if (dir == 0) {
                x = n * 16;
                for (i = 1; i < 15; i += 2) {
                    clip_set(0, x, 639, i + x);
                    pict_show(p);
                    x -= 16;
                }
                clip_set(0, 0, 639, x + 15);
                pict_show(p);
            } else {
                x = n * 16;
                clip_set(0, x - 15, 639, 480);
                pict_show(p);
                for (i = 13; i > 0; i -= 2) {
                    x -= 16;
                    clip_set(0, x, 639, x - i);
                    pict_show(p);
                }
            }
            break;
        case 6:
            p->pattern = -1;
            p->under = -1;
            for (x = 0, i = 0; i <= n; i++) {
                if (i > n - 4) {
                    w = (i - n) * 4 + 16;
                    clip_set(x, 0, x - w + 15, 479);
                    pict_show(p);
                    clip_set(639 - x, 0, w - x + 624, 479);
                    pict_show(p);
                }
                else if (x + 15 > 624 - x) {
                    if (i == n - 4) {
                        clip_set(624 - x, 0, x + 15, 479);
                        pict_show(p);
                    }
                } else {
                    clip_set(x, 0, x + 15, 479);
                    pict_show(p);
                    clip_set(639 - x, 0, 624 - x, 479);
                    pict_show(p);
                }
                x += 32;
            }
            break;
        case 7:
            p->pattern = -1;
            p->under = -1;
            for (x = 0, i = 0; i <= n; i++) {
                if (i > n - 4) {
                    w = (i - n) * 4 + 16;
                    clip_set(0, x, 639, x - w + 15);
                    pict_show(p);
                    clip_set(0, 479 - x, 639, w - x + 464);
                    pict_show(p);
                }
                else if (x + 15 > 464 - x) {
                    if (i == n - 4) {
                        clip_set(0, 464 - x, 639, x + 15);
                        pict_show(p);
                    }
                } else {
                    clip_set(0, x, 639, x + 15);
                    pict_show(p);
                    clip_set(0, 479 - x, 639, 464 - x);
                    pict_show(p);
                }
                x += 32;
            }
            break;
        case 8:
            p->pattern = -1;
            p->under = -1;
            for (x = 0, i = 0; i <= n; i++) {
                if (i > n - 8) {
                    w = (i - n) * 2 + 16;
                    clip_set(x, 0, x - w + 15, 479);
                    pict_show(p);
                    clip_set(639 - x, 0, w - x + 624, 479);
                    pict_show(p);
                }
                else if (i == n - 8) {
                    clip_set(0, 0, x + 15, 479);
                    pict_show(p);
                    clip_set(639, 0, 624 - x, 479);
                    pict_show(p);
                }
                x += 16;
            }
            break;
        case 9:
            p->pattern = -1;
            p->under = -1;
            for (x = 0, i = 0; i <= n; i++) {
                if (i > n - 8) {
                    w = (i - n) * 2 + 16;
                    clip_set(0, x, 639, x - w + 15);
                    pict_show(p);
                    clip_set(0, 479 - x, 639, w - x + 464);
                    pict_show(p);
                }
                else if (i == n - 8) {
                    clip_set(0, 0, 639, x + 15);
                    pict_show(p);
                    clip_set(0, 479, 639, 464 - x);
                    pict_show(p);
                }
                x += 16;
            }
            break;
        case 10:
            p->pattern = -1;
            p->under = -1;
            for (x = 320, i = 0; i <= n; i++) {
                if (i > n - 8) {
                    w = (i - n) * 2 + 16;
                    clip_set(x, 0, x - w + 15, 479);
                    pict_show(p);
                    clip_set(639 - x, 0, w - x + 624, 479);
                    pict_show(p);
                }
                else if (i == n - 8) {
                    clip_set(320, 0, x + 15, 479);
                    pict_show(p);
                    clip_set(319, 0, 624 - x, 479);
                    pict_show(p);
                }
                x += 16;
            }
            break;
        case 11:
            p->pattern = -1;
            p->under = -1;
            for (x = 240, i = 0; i <= n; i++) {
                if (i > n - 8) {
                    w = (i - n) * 2 + 16;
                    clip_set(0, x, 639, x - w + 15);
                    pict_show(p);
                    clip_set(0, 479 - x, 639, w - x + 464);
                    pict_show(p);
                }
                else if (i == n - 8) {
                    clip_set(0, 240, 639, x + 15);
                    pict_show(p);
                    clip_set(0, 239, 639, 464 - x);
                    pict_show(p);
                }
                x += 16;
            }
            break;
        case 13:
            if (dir == 0) {
                for (i = 7, x = n * 8; i > 0; i--) {
                    clip_set(x, 0, x + 7, 479);
                    p->pattern = i;
                    pict_show(p);
                    x -= 8;
                }
                clip_set(0, 0, x + 7, 479);
                p->pattern = -1;
                pict_show(p);
            } else {
                x = n * 8;
                clip_set(x, 0, 640, 479);
                p->pattern = -1;
                pict_show(p);
                for (i = 1; i < 8; i++) {
                    x -= 8;
                    clip_set(x, 0, x + 7, 479);
                    p->pattern = i;
                    pict_show(p);
                }
            }
            break;
        case 14:
            if (dir == 0) {
                for (i = 7, x = n * 8; i > 0; i--) {
                    clip_set(0, x, 639, x + 7);
                    p->pattern = i;
                    pict_show(p);
                    x -= 8;
                }
                clip_set(0, 0, 639, x + 7);
                p->pattern = -1;
                pict_show(p);
            } else {
                x = n * 8;
                clip_set(0, x, 639, 480);
                p->pattern = -1;
                pict_show(p);
                for (i = 1; i < 8; i++) {
                    x -= 8;
                    clip_set(0, x, 639, x + 7);
                    p->pattern = i;
                    pict_show(p);
                }
            }
            break;
        case 15:
            p->pattern = -1;
            p->under = -1;
            if (dir == 0) {
                for (i = 0, x = n * 8; i < 7; i++) {
                    clip_set(x, 0, i + x, 479);
                    pict_show(p);
                    x -= 8;
                }
                clip_set(0, 0, x + 7, 479);
                pict_show(p);
            } else {
                x = n * 8;
                clip_set(x - 7, 0, 640, 479);
                pict_show(p);
                for (i = 6; i >= 0; i--) {
                    x -= 8;
                    clip_set(x, 0, x - i, 479);
                    pict_show(p);
                }
            }
            break;
        case 16:
            p->pattern = -1;
            p->under = -1;
            if (dir == 0) {
                for (i = 0, x = n * 8; i < 7; i++) {
                    clip_set(0, x, 639, i + x);
                    pict_show(p);
                    x -= 8;
                }
                clip_set(0, 0, 639, x + 7);
                pict_show(p);
            } else {
                x = n * 8;
                clip_set(0, x - 7, 639, 480);
                pict_show(p);
                for (i = 6; i >= 0; i--) {
                    x -= 8;
                    clip_set(0, x, 639, x - i);
                    pict_show(p);
                }
            }
            break;
        }
        clip_set(x0, y0, x1, y1);
    }
}
