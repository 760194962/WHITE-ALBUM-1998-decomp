/* Keys and mouse; lines and rectangles straight into the screen (8 bits a point, bottom
 * line first). They stand one after the other in the exe. */
#include "wa.h"
#include "win.h"

// SYMBOL 0x464BD8 g_keys
// SYMBOL 0x464CD8 g_input
// SYMBOL 0x464CDC g_input_down
// SYMBOL 0x464CE0 g_input_up
// SYMBOL 0x464CE8 g_input_off
// SYMBOL 0x464D08 g_input_step
// SYMBOL 0x467DCC g_input_pad
// SYMBOL 0x467DE8 g_right_win_y
// SYMBOL 0x467DF0 g_right_win_x
// SYMBOL 0x467E04 g_right_y
// SYMBOL 0x467E08 g_right_x
// SYMBOL 0x467E10 g_input_lock
// SYMBOL 0x468234 g_left_held
// SYMBOL 0x46828C g_left_win_y
// SYMBOL 0x468290 g_left_win_x
// SYMBOL 0x468908 g_mouse_y
// SYMBOL 0x468910 g_mouse_x
// SYMBOL 0x46B1B8 g_left_y
// SYMBOL 0x46B1C0 g_left_x
// SYMBOL 0x46FE9C g_mouse_win_y
// SYMBOL 0x46FEA4 g_mouse_win_x
// SYMBOL 0x4712F0 g_right_held
// SYMBOL 0x472B00 g_pad_areas
// SYMBOL 0x46B1B0 g_screen
// SYMBOL 0x472AD8 g_screen_w
// SYMBOL 0x472AE4 g_screen_h

LOCAL char   g_keys[256];
LOCAL BYTE   g_input;              /* held: 1 up, 2 right, 4 down, 8 left, 0x10 cancel, 0x20 enter, 0x40 space */
LOCAL BYTE   g_input_down, g_input_up;     /* pressed and let go since the last input_take */
LOCAL int    g_input_off[8];       /* not held at the last look */
LOCAL int    g_input_step[8];      /* 1 held, 2 let go */
extern int    g_input_pad;          /* the mouse button on g_pad_areas gives the arrow keys */
extern HANDLE g_input_lock;
extern int    g_mouse_x, g_mouse_y, g_mouse_win_x, g_mouse_win_y;
extern int    g_left_held, g_left_x, g_left_y, g_left_win_x, g_left_win_y;
extern int    g_right_held, g_right_x, g_right_y, g_right_win_x, g_right_win_y;
extern RECT   g_pad_areas[8];
extern BYTE *g_screen;
extern int   g_screen_w, g_screen_h;

#define ON_AREA(n) (g_mouse_x >= g_pad_areas[n].left && g_mouse_x <= g_pad_areas[n].right \
                 && g_mouse_y >= g_pad_areas[n].top && g_mouse_y <= g_pad_areas[n].bottom)
#define KEY(k)     (g_keys[k] & 0x80)

int line_clip(int *, int *, int *, int *);
#ifdef WA_PORT
void menu_light_first(BYTE *up);    /* src/port/overlay.c */
#endif

// FUNCTION 0x432960
void input_read(void)
{
    WaitForSingleObject(g_input_lock, INFINITE);
    if (GetFocus() == g_hwnd)
        GetKeyboardState((BYTE *)g_keys);
    else
        memset(g_keys, 0, 256);
    if (KEY(VK_LBUTTON)) {
        if (g_input_pad == 1) {
            if (ON_AREA(0))
                g_keys[VK_UP] |= 0x80;
            else if (ON_AREA(1))
                g_keys[VK_DOWN] |= 0x80;
            else if (ON_AREA(2))
                g_keys[VK_LEFT] |= 0x80;
            else if (ON_AREA(3))
                g_keys[VK_RIGHT] |= 0x80;
            else if (ON_AREA(4)) {
                g_keys[VK_UP] |= 0x80;
                g_keys[VK_LEFT] |= 0x80;
            } else if (ON_AREA(5)) {
                g_keys[VK_UP] |= 0x80;
                g_keys[VK_RIGHT] |= 0x80;
            } else if (ON_AREA(6)) {
                g_keys[VK_DOWN] |= 0x80;
                g_keys[VK_LEFT] |= 0x80;
            } else if (ON_AREA(7)) {
                g_keys[VK_DOWN] |= 0x80;
                g_keys[VK_RIGHT] |= 0x80;
            }
        }
        g_keys[VK_RETURN] |= 0x80;
        if (g_left_held == 0) {
            g_left_held = 1;
            g_left_win_x = g_mouse_win_x;
            g_left_win_y = g_mouse_win_y;
            g_left_x = g_mouse_x;
            g_left_y = g_mouse_y;
        }
    } else if (g_left_held == 1) {
        g_left_held = 0;
        g_left_win_x = g_mouse_win_x;
        g_left_win_y = g_mouse_win_y;
        g_left_x = g_mouse_x;
        g_left_y = g_mouse_y;
    }
    if (KEY(VK_RBUTTON)) {
        g_keys[VK_ESCAPE] |= 0x80;
        if (g_right_held == 0) {
            g_right_held = 1;
            g_right_win_x = g_mouse_win_x;
            g_right_win_y = g_mouse_win_y;
            g_right_x = g_mouse_x;
            g_right_y = g_mouse_y;
        }
    } else if (g_right_held == 1) {
        g_right_held = 0;
        g_right_win_x = g_mouse_win_x;
        g_right_win_y = g_mouse_win_y;
        g_right_x = g_mouse_x;
        g_right_y = g_mouse_y;
    }
    if (!KEY(VK_UP) && !KEY(VK_NUMPAD8)) {
        g_input &= ~1;
        g_input_off[0] = 1;
        if (g_input_step[0] == 1) {
            g_input_step[0] = 2;
            g_input_up |= 1;
        }
    } else {
        g_input |= 1;
        g_input_down |= 1;
        g_input_off[0] = 0;
        if (g_input_step[0] == 0)
            g_input_step[0] = 1;
    }
    if (!KEY(VK_DOWN) && !KEY(VK_NUMPAD2)) {
        g_input &= ~4;
        g_input_off[1] = 1;
        if (g_input_step[1] == 1) {
            g_input_step[1] = 2;
            g_input_up |= 4;
        }
    } else {
        g_input |= 4;
        g_input_down |= 4;
        g_input_off[1] = 0;
        if (g_input_step[1] == 0)
            g_input_step[1] = 1;
    }
    if (!KEY(VK_LEFT) && !KEY(VK_NUMPAD4)) {
        g_input &= ~8;
        g_input_off[2] = 1;
        if (g_input_step[2] == 1) {
            g_input_step[2] = 2;
            g_input_up |= 8;
        }
    } else {
        g_input |= 8;
        g_input_down |= 8;
        g_input_off[2] = 0;
        if (g_input_step[2] == 0)
            g_input_step[2] = 1;
    }
    if (!KEY(VK_RIGHT) && !KEY(VK_NUMPAD6)) {
        g_input &= ~2;
        g_input_off[3] = 1;
        if (g_input_step[3] == 1) {
            g_input_step[3] = 2;
            g_input_up |= 2;
        }
    } else {
        g_input |= 2;
        g_input_down |= 2;
        g_input_off[3] = 0;
        if (g_input_step[3] == 0)
            g_input_step[3] = 1;
    }
    if (!KEY(VK_ESCAPE) && !KEY('Z') && !KEY(VK_BACK)) {
        g_input &= ~0x10;
        g_input_off[4] = 1;
        if (g_input_step[4] == 1) {
            g_input_step[4] = 2;
            g_input_up |= 0x10;
        }
    } else {
        g_input |= 0x10;
        g_input_down |= 0x10;
        g_input_off[4] = 0;
        if (g_input_step[4] == 0)
            g_input_step[4] = 1;
    }
    if (!KEY(VK_RETURN) && !KEY('X')) {
        g_input &= ~0x20;
        g_input_off[5] = 1;
        if (g_input_step[5] == 1) {
            g_input_step[5] = 2;
            g_input_up |= 0x20;
        }
    } else {
        g_input |= 0x20;
        g_input_down |= 0x20;
        g_input_off[5] = 0;
        if (g_input_step[5] == 0)
            g_input_step[5] = 1;
    }
    if (KEY(VK_SPACE)) {
        g_input |= 0x40;
        g_input_down |= 0x40;
        g_input_off[6] = 0;
        if (g_input_step[6] == 0)
            g_input_step[6] = 1;
    } else {
        g_input &= ~0x40;
        g_input_off[6] = 1;
        if (g_input_step[6] == 1) {
            g_input_step[6] = 2;
            g_input_up |= 0x40;
        }
    }
    ReleaseSemaphore(g_input_lock, 1, NULL);
}

/* The keys held, pressed and let go; what is not held any more is then forgotten.
 * Space (6) clears enter's bit, so its own stays in g_input_down until input_reset. */
// FUNCTION 0x432ED0
void input_take(BYTE *held, BYTE *down, BYTE *up)
{
    int i;

    WaitForSingleObject(g_input_lock, INFINITE);
    *held = g_input;
    *down = g_input_down;
    *up = g_input_up;
    if (g_input_off[0]) {
        g_input_off[0] = 0;
        g_input_down &= ~1;
    }
    if (g_input_off[1]) {
        g_input_off[1] = 0;
        g_input_down &= ~4;
    }
    if (g_input_off[2]) {
        g_input_off[2] = 0;
        g_input_down &= ~8;
    }
    if (g_input_off[3]) {
        g_input_off[3] = 0;
        g_input_down &= ~2;
    }
    if (g_input_off[4]) {
        g_input_off[4] = 0;
        g_input_down &= ~0x10;
    }
    if (g_input_off[5]) {
        g_input_off[5] = 0;
        g_input_down &= ~0x20;
    }
    if (g_input_off[6]) {
        g_input_off[6] = 0;
        g_input_down &= ~0x20;
    }
    g_input_up = 0;
    for (i = 0; i < 8; i++)
        if (g_input_step[i] == 2)
            g_input_step[i] = 0;
    ReleaseSemaphore(g_input_lock, 1, NULL);
#ifdef WA_PORT
    menu_light_first(up);
#endif
}

// FUNCTION 0x432FF0
void input_reset(int pad)
{
    WaitForSingleObject(g_input_lock, INFINITE);
    g_input = 0;
    g_input_down = 0;
    g_input_up = 0;
    memset(g_input_step, 0, sizeof g_input_step);
    memset(g_input_off, 0, sizeof g_input_off);
    g_input_pad = pad;
    ReleaseSemaphore(g_input_lock, 1, NULL);
}

// FUNCTION 0x433050
void line_draw(int x0, int y0, int x1, int y1, BYTE colour)
{
    int   sx, sy;
    BYTE *p;
    int   w, e2, e1, e, h;

    if (line_clip(&x0, &y0, &x1, &y1) == 1)
        return;
    w = x1 - x0;
    if (w < 0) {
        w = -w;
        sx = -1;
    } else
        sx = 1;
    h = y1 - y0;
    if (h < 0) {
        h = -h;
        sy = -g_screen_w;
    } else
        sy = g_screen_w;
    p = g_screen + (g_screen_h - y0 - 1) * g_screen_w + x0;
    if (h == 0) {
        if (w == 0) {
            *p = colour;
            return;
        }
#ifdef WA_C
        memset(sx < 0 ? p - w : p, colour, w + 1);
#else
        __asm {
            pushf
            cld
            mov  edi, p
            mov  ecx, w
            cmp  sx, 0
            jge  right
            sub  edi, ecx
        right:
            inc  ecx
            mov  bl, colour
            mov  al, bl
            mov  edx, ecx
            cmp  ecx, 4
            jl   bytes
            and  edx, 3
            shl  eax, 8
            mov  al, bl
            shl  eax, 8
            mov  al, bl
            shl  eax, 8
            mov  al, bl
            shr  ecx, 2
        fours:
            stosd
            loop fours
        bytes:
            cmp  edx, 0
            je   filled
            mov  ecx, edx
        ones:
            stosb
            loop ones
        filled:
            popf
        }
#endif
        return;
    }
    if (w == 0) {
#ifdef WA_C
        {
            int i;

            for (i = 0; i <= h; i++, p -= sy) *p = colour;
        }
#else
        __asm {
            mov  esi, p
            mov  al, colour
            mov  ecx, h
            inc  ecx
            mov  ebx, sy
        down:
            mov  [esi], al
            sub  esi, ebx
            loop down
        }
#endif
        return;
    }
    if (w > h) {
        e = -w;
        e1 = h * 2;
        e2 = w * 2;
#ifdef WA_C
        {
            int i;

            for (i = 0; i <= w; i++) {
                *p = colour;
                p += sx;
                e += e1;
                if (e >= 0) {
                    p -= sy;
                    e -= e2;
                }
            }
        }
#else
        __asm {
            mov  esi, p
            mov  al, colour
            mov  ecx, w
            inc  ecx
            mov  ebx, sx
            mov  edx, e
            mov  edi, e1
        flat:
            mov  [esi], al
            add  esi, ebx
            add  edx, edi
            cmp  edx, 0
            jl   flat1
            sub  esi, sy
            sub  edx, e2
        flat1:
            loop flat
        }
#endif
        return;
    }
    e = -h;
    e1 = w * 2;
    e2 = h * 2;
#ifdef WA_C
    {
        int i;

        for (i = 0; i <= h; i++) {
            *p = colour;
            p -= sy;
            e += e1;
            if (e >= 0) {
                p += sx;
                e -= e2;
            }
        }
    }
#else
    __asm {
        mov  esi, p
        mov  al, colour
        mov  ecx, h
        inc  ecx
        mov  ebx, sy
        mov  edx, e
        mov  edi, e1
    steep:
        mov  [esi], al
        sub  esi, ebx
        add  edx, edi
        cmp  edx, 0
        jl   steep1
        add  esi, sx
        sub  edx, e2
    steep1:
        loop steep
    }
#endif
}

/* Outline of a rectangle */
// FUNCTION 0x4331E0
void box_draw(int x0, int y0, int x1, int y1, BYTE colour)
{
    line_draw(x0, y0, x1, y0, colour);
    line_draw(x1, y0, x1, y1, colour);
    line_draw(x1, y1, x0, y1, colour);
    line_draw(x0, y1, x0, y0, colour);
}

// FUNCTION 0x433240
void box_fill(int x0, int y0, int x1, int y1, BYTE colour)
{
    int t;

    if (y0 > y1) {
        t = y0;
        y0 = y1;
        y1 = t;
    }
    for (; y0 <= y1; y0++)
        line_draw(x0, y0, x1, y0, colour);
}

/* Level line through a pattern of 16 x 16 points: only where the pattern is not 0.
 * From left to right only: the other way w stays below 0 and the loop runs into the wall. */
// FUNCTION 0x433280
void line_pattern(int x0, int y, int x1, BYTE colour, BYTE *pattern)
{
    int   ox, sx, w;
    BYTE *p;

    if (!pattern) {
        line_draw(x0, y, x1, y, colour);
        return;
    }
    if (line_clip(&x0, &y, &x1, &y) == 1)
        return;
    if (x1 - x0 < 0)
        sx = -1;
    else
        sx = 1;
    p = g_screen + (g_screen_h - y - 1) * g_screen_w + x0;
    pattern += (y & 15) * 16 + (x0 & 15);
    ox = x0 & 15;
    if (x0 == x1) {
        if (*pattern == 1)
            *p = colour;
        return;
    }
    w = x1 - x0;
#ifdef WA_C
    for (; w >= 0; w--) {               /* from right to left the original writes until it crashes */
        if (*pattern) *p = colour;
        p++;
        pattern++;
        if (++ox == 16) {
            ox = 0;
            pattern -= 16;
        }
    }
#else
    __asm {
        mov  edi, p
        mov  ecx, w
        cmp  sx, 0
        jge  right
        sub  edi, ecx
    right:
        inc  ecx
        mov  esi, pattern
        mov  bl, colour
        mov  edx, ox
        mov  al, bl
    next:
        cmp  byte ptr [esi], 0
        je   clear
        mov  [edi], al
    clear:
        inc  edi
        inc  esi
        inc  edx
        cmp  edx, 16
        jne  inside
        xor  edx, edx
        sub  esi, 16
    inside:
        loop next
    }
#endif
}

// FUNCTION 0x433370
void box_pattern(int x0, int y0, int x1, int y1, BYTE colour, BYTE *pattern)
{
    int t;

    if (y0 > y1) {
        t = y0;
        y0 = y1;
        y1 = t;
    }
    for (; y0 <= y1; y0++)
        line_pattern(x0, y0, x1, colour, pattern);
}

/* Line that changes the colours below it by a table */
// FUNCTION 0x4333C0
void line_tone(int x0, int y0, int x1, int y1, BYTE *tone)
{
    int   sx, sy;
    int   e2, e1, e, h;
    BYTE *p;
    int   w, i;

    if (line_clip(&x0, &y0, &x1, &y1) == 1)
        return;
    w = x1 - x0;
    if (w < 0) {
        w = -w;
        sx = -1;
    } else
        sx = 1;
    h = y1 - y0;
    if (h < 0) {
        h = -h;
        sy = -g_screen_w;
    } else
        sy = g_screen_w;
    p = g_screen + (g_screen_h - y0 - 1) * g_screen_w + x0;
    if (h == 0) {
        if (w == 0) {
            *p = tone[*p];
            return;
        }
        if (sx < 0)
            p -= w;
        for (i = 0; i <= w; i++) {
            *p = tone[*p];
            p++;
        }
        return;
    }
    if (w == 0) {
#ifdef WA_C
        {
            int i;

            for (i = 0; i <= h; i++, p -= sy) *p = tone[*p];
        }
#else
        __asm {
            mov  esi, p
            mov  ebx, tone
            mov  ecx, h
            inc  ecx
            mov  edx, sy
            xor  eax, eax
        down:
            mov  al, [esi]
            mov  al, [ebx + eax]
            mov  [esi], al
            sub  esi, edx
            dec  ecx
            je   downend
            jmp  down
        downend:
        }
#endif
        return;
    }
    if (w > h) {
        e = -w;
        e1 = h * 2;
        e2 = w * 2;
#ifdef WA_C
        {
            int i;

            for (i = 0; i <= w; i++) {
                *p = tone[*p];
                p += sx;
                e += e1;
                if (e >= 0) {
                    p -= sy;
                    e -= e2;
                }
            }
        }
#else
        __asm {
            mov  esi, p
            mov  ebx, tone
            mov  ecx, w
            inc  ecx
            mov  edx, e
            mov  edi, e1
            xor  eax, eax
        flat:
            mov  al, [esi]
            mov  al, [ebx + eax]
            mov  [esi], al
            add  esi, sx
            add  edx, edi
            cmp  edx, 0
            jl   flat1
            sub  esi, sy
            sub  edx, e2
        flat1:
            loop flat
        }
#endif
        return;
    }
    e = -h;
    e1 = w * 2;
    e2 = h * 2;
#ifdef WA_C
    {
        int i;

        for (i = 0; i <= h; i++) {
            *p = tone[*p];
            p -= sy;
            e += e1;
            if (e >= 0) {
                p += sx;
                e -= e2;
            }
        }
    }
#else
    __asm {
        mov  esi, p
        mov  ebx, tone
        mov  ecx, h
        inc  ecx
        mov  edx, e
        mov  edi, e1
        xor  eax, eax
    steep:
        mov  al, [esi]
        mov  al, [ebx + eax]
        mov  [esi], al
        sub  esi, sy
        add  edx, edi
        cmp  edx, 0
        jl   steep1
        add  esi, sx
        sub  edx, e2
    steep1:
        loop steep
    }
#endif
}

/* The same by a table of 2 x 2 points for every colour. Right only for level lines, and
 * the game draws no others: up and down are the wrong way round here. */
// FUNCTION 0x433550
void line_dither(int x0, int y0, int x1, int y1, BYTE *tone)
{
    int   w, h, sx, sy, s, e, e1, e2, i;
    BYTE *p;

    if (line_clip(&x0, &y0, &x1, &y1) == 1)
        return;
    w = x1 - x0;
    if (w < 0) {
        w = -w;
        sx = -1;
    } else
        sx = 1;
    h = y1 - y0;
    if (h < 0) {
        s = -1;
        h = -h;
        sy = -g_screen_w;
    } else {
        s = 1;
        sy = g_screen_w;
    }
    p = g_screen + (g_screen_h - y0 - 1) * g_screen_w + x0;
    if (h == 0) {
        if (w == 0) {
            *p = tone[(*p * 2 + (y0 & 1)) * 2 + (x0 & 1)];
            return;
        }
        if (sx < 0)
            p -= w;
        for (i = 0; i <= w; i++) {
            *p = tone[(*p * 2 + (y0 & 1)) * 2 + (x0 & 1)];
            p++;
            x0++;
        }
        return;
    }
    if (w == 0) {
        for (i = 0; i <= h; i++) {
            *p = tone[(*p * 2 + (y0 & 1)) * 2 + (x0 & 1)];
            p += sy;
            y0 += s;
        }
        return;
    }
    if (w > h) {
        e = -w;
        e1 = h * 2;
        e2 = w * 2;
        for (i = 0; i <= w; i++) {
            *p = tone[(*p * 2 + (y0 & 1)) * 2 + (x0 & 1)];
            p += sx;
            e += e1;
            x0 += sx;
            if (e >= 0) {
                p += sy;
                e -= e2;
                y0 += s;
            }
        }
        return;
    }
    e = -h;
    e1 = w * 2;
    e2 = h * 2;
    for (i = 0; i <= h; i++) {
        *p = tone[(*p * 2 + (y0 & 1)) * 2 + (x0 & 1)];
        p += sy;
        e += e1;
        y0 += s;
        if (e >= 0) {
            p += sx;
            e -= e2;
            x0 += sx;
        }
    }
}

// FUNCTION 0x4337B0
void box_dither(int x0, int y0, int x1, int y1, BYTE *tone)
{
    int t;

    if (y0 > y1) {
        t = y0;
        y0 = y1;
        y1 = t;
    }
    for (; y0 <= y1; y0++)
        line_dither(x0, y0, x1, y0, tone);
}

/* Point n of a line. 1: the line is shorter. */
// FUNCTION 0x4337F0
int line_point(int x0, int y0, int x1, int y1, int *x, int *y, int n)
{
    int r, w, h, sx, sy, e, e1, e2, i;

    r = 1;
    w = x1 - x0;
    if (w < 0) {
        w = -w;
        sx = -1;
    } else
        sx = 1;
    h = y1 - y0;
    if (h < 0) {
        h = -h;
        sy = -1;
    } else
        sy = 1;
    if (h == 0) {
        if (w != 0) {
            for (i = 0; i <= w; i++) {
                if (i == n) {
                    r = 0;
                    break;
                }
                x0 += sx;
            }
        }
    } else if (w == 0) {
        for (i = 0; i <= h; i++) {
            if (i == n) {
                r = 0;
                break;
            }
            y0 += sy;
        }
    } else if (w > h) {
        e = -w;
        e1 = h * 2;
        e2 = w * 2;
        for (i = 0; i <= w; i++) {
            if (i == n) {
                r = 0;
                break;
            }
            x0 += sx;
            e += e1;
            if (e >= 0) {
                y0 += sy;
                e -= e2;
            }
        }
    } else {
        e = -h;
        e1 = w * 2;
        e2 = h * 2;
        for (i = 0; i <= h; i++) {
            if (i == n) {
                r = 0;
                break;
            }
            y0 += sy;
            e += e1;
            if (e >= 0) {
                x0 += sx;
                e -= e2;
            }
        }
    }
    *x = x0;
    *y = y0;
    return r;
}
