/* Cutting lines to the clip rectangle */
#include "wa.h"
#include "line.h"

// SYMBOL 0x467DB8 g_clip_y1
// SYMBOL 0x467DC0 g_clip_x1
// SYMBOL 0x468220 g_clip_y0
// SYMBOL 0x468224 g_clip_x0

extern int g_clip_x0, g_clip_y0, g_clip_x1, g_clip_y1;

UINT line_cut(UINT a0, UINT b0, UINT a1, UINT b1, UINT a);

/* Cuts a line to the clip rectangle. 1: nothing of it is inside. The sums are done
 * unsigned, with 0x80000000 for 0. */
// FUNCTION 0x42B630
int line_clip(int *x0, int *y0, int *x1, int *y1)
{
    int  i;
    int  out0[4], out1[4];                  /* above, below, left, right */
    int  left, top, right, bottom;
    UINT cx0, cy0, cx1, cy1;
    UINT ax, ay, bx, by, sx, sy, t;

    left = g_clip_x0;
    top = g_clip_y0;
    right = g_clip_x1;
    bottom = g_clip_y1;
    cx0 = left - 0x80000000;
    cy0 = top - 0x80000000;
    cx1 = right - 0x80000000;
    cy1 = bottom - 0x80000000;
    for (i = 0; i < 4; i++)
        out0[i] = out1[i] = 0;
    if (*x0 < left)
        out0[2] = 1;
    else if (*x0 > right)
        out0[3] = 1;
    if (*y0 < top)
        out0[0] = 1;
    else if (*y0 > bottom)
        out0[1] = 1;
    if (*x1 < left)
        out1[2] = 1;
    else if (*x1 > right)
        out1[3] = 1;
    if (*y1 < top)
        out1[0] = 1;
    else if (*y1 > bottom)
        out1[1] = 1;
    for (i = 0; i < 4; i++)
        if (out0[i] == 1 && out1[i] == 1)
            return 1;
    sx = ax = *x0 - 0x80000000;
    sy = ay = *y0 - 0x80000000;
    bx = *x1 - 0x80000000;
    by = *y1 - 0x80000000;
    for (i = 0; i < 4; i++) {
        if (out0[i] == 1) {
            if (out0[2] == 1) {
                t = line_cut(ax, ay, bx, by, cx0);
                if (t >= cy0 && t <= cy1) {
                    ax = cx0;
                    ay = t;
                    break;
                }
            }
            if (out0[3] == 1) {
                t = line_cut(bx, by, ax, ay, cx1);
                if (t >= cy0 && t <= cy1) {
                    ax = cx1;
                    ay = t;
                    break;
                }
            }
            if (out0[0] == 1) {
                t = line_cut(ay, ax, by, bx, cy0);
                if (t >= cx0 && t <= cx1) {
                    ax = t;
                    ay = cy0;
                    break;
                }
            }
            if (out0[1] == 1) {
                t = line_cut(by, bx, ay, ax, cy1);
                if (t >= cx0 && t <= cx1) {
                    ax = t;
                    ay = cy1;
                    break;
                }
            }
            return 1;
        }
    }
    for (i = 0; i < 4; i++) {
        if (out1[i] == 1) {
            if (out1[2] == 1) {
                t = line_cut(bx, by, sx, sy, cx0);
                if (t >= cy0 && t <= cy1) {
                    bx = cx0;
                    by = t;
                    break;
                }
            }
            if (out1[3] == 1) {
                t = line_cut(sx, sy, bx, by, cx1);
                if (t >= cy0 && t <= cy1) {
                    bx = cx1;
                    by = t;
                    break;
                }
            }
            if (out1[0] == 1) {
                t = line_cut(by, bx, sy, sx, cy0);
                if (t >= cx0 && t <= cx1) {
                    bx = t;
                    by = cy0;
                    break;
                }
            }
            if (out1[1] == 1) {
                t = line_cut(sy, sx, by, bx, cy1);
                if (t >= cx0 && t <= cx1) {
                    bx = t;
                    by = cy1;
                    break;
                }
            }
            return 1;
        }
    }
    *x0 = ax + 0x80000000;
    *y0 = ay + 0x80000000;
    *x1 = bx + 0x80000000;
    *y1 = by + 0x80000000;
    return 0;
}

#ifdef WA_C      /* without assembly: the middle of two numbers whose sum may need 33 bits */
#define MIDDLE(a, b) (((a) & (b)) + (((a) ^ (b)) >> 1))
#endif

/* b where the line from a0,b0 to a1,b1 (a0 below a1) comes to a, found by halving */
// FUNCTION 0x42B9A0
UINT line_cut(UINT a0, UINT b0, UINT a1, UINT b1, UINT a)
{
#ifdef WA_C
    UINT a2 = MIDDLE(a0, a1), b2 = MIDDLE(b0, b1);

    while (a2 != a) {
        if (a2 < a) {
            a0 = a2;
            a2 = MIDDLE(a2, a1);
            if (a2 == a0) break;
            b0 = b2;
            b2 = MIDDLE(b2, b1);
        } else {
            a1 = a2;
            a2 = MIDDLE(a2, a0);
            if (a2 == a1) break;
            b1 = b2;
            b2 = MIDDLE(b2, b0);
        }
    }
    a0 = b2;
#else
    __asm {
        push esi
        push edi
        mov  eax, a0
        mov  ebx, a1
        mov  ecx, b0
        mov  edx, b1
        mov  esi, eax
        add  esi, ebx
        rcr  esi, 1
        mov  edi, ecx
        add  edi, edx
        rcr  edi, 1
    next:
        cmp  esi, a
        je   done
        ja   lower
        mov  eax, esi
        add  esi, ebx
        rcr  esi, 1
        cmp  esi, eax
        je   done
        mov  ecx, edi
        add  edi, edx
        rcr  edi, 1
        jmp  next
    lower:
        mov  ebx, esi
        add  esi, eax
        rcr  esi, 1
        cmp  esi, ebx
        je   done
        mov  edx, edi
        add  edi, ecx
        rcr  edi, 1
        jmp  next
    done:
        mov  a0, edi
        pop  edi
        pop  esi
    }
#endif
    return a0;
}
