/* Random numbers, clock, copying */
#include "wa.h"

// SYMBOL 0x4662C0 g_rand
// SYMBOL 0x467AD0 g_rand_hour
// SYMBOL 0x465EB8 g_rand_minute
// SYMBOL 0x467AD4 g_rand_second
// SYMBOL 0x4666C8 g_rand_ms

// SYMBOL 0x4446E0 g_sine
// SYMBOL 0x465EBC g_light_pal
// SYMBOL 0x465EC0 g_light_sorted
// SYMBOL 0x4662C8 g_light
// SYMBOL 0x4666D0 g_hue_code2
// SYMBOL 0x466AD0 g_hue_kind
// SYMBOL 0x466ED0 g_hue_code8
// SYMBOL 0x4672D0 g_hue_code4
// SYMBOL 0x4676D0 g_light_order
// SYMBOL 0x467DD0 g_cursor_on
// SYMBOL 0x46FE98 g_frame_ms
// SYMBOL 0x46FEB0 g_cd_playing
// SYMBOL 0x471350 g_dirty_x0
// SYMBOL 0x472AE0 g_cd_open
// SYMBOL 0x472B80 g_full_screen

extern BYTE  g_sine[];
extern int   g_full_screen, g_cursor_on;
extern int   g_dirty_x0;            /* part of the screen to draw, -1 for all */
extern DWORD g_frame_ms;
extern int   g_cd_open, g_cd_playing;
LOCAL BYTE *g_light_pal;
LOCAL int   g_light[256];          /* light of the colours, 25500 for white */
LOCAL int   g_light_sorted[256], g_light_order[256];   /* the same from dark to light, and their numbers */
LOCAL int   g_hue_kind[256], g_hue_code8[256], g_hue_code4[256], g_hue_code2[256];
LOCAL int g_rand;
LOCAL int g_rand_hour, g_rand_minute, g_rand_second, g_rand_ms;

/* mode 0: start from the clock, 1: stir the clock in, 2: next number. Never returns 0
 * unless the clock makes it so. */
/* A sine from a table of 0..90 degrees, times 128. */
// FUNCTION 0x436E70
int sine(int deg)
{
    int a, v;

    while (deg > 360)
        deg -= 360;
    a = deg;
    if (a > 180)
        a -= 180;
    if (a > 90)
        a = 180 - a;
    v = g_sine[a] << 7;
    if (deg > 180)
        v = -v;
    return v;
}

// FUNCTION 0x436ED0
void cursor_show(int on)
{
    if (on == 0) {
        if (g_full_screen)
            while (1)
                if (ShowCursor(FALSE) < 0)
                    break;
        g_cursor_on = 0;
    } else if (on == 1) {
        if (g_full_screen)
            while (1)
                if (ShowCursor(TRUE) > 0)
                    break;
        g_cursor_on = 1;
    }
}

// FUNCTION 0x436F30
DWORD rand_next(int mode)
{
    int year, month, day, weekday;
    int r, a, b;

    if (mode == 2) {
        r = g_rand & 1 ? g_rand >> 1 : g_rand >> 2;
        g_rand = r * 33;
    } else {
        time_get(&year, &month, &day, &weekday, &g_rand_hour, &g_rand_minute, &g_rand_second, &g_rand_ms);
        if (mode == 0)
            g_rand = g_rand_ms % 33 + g_rand_ms + g_rand_second + g_rand_minute + g_rand_hour;
        if (mode == 1) {
            a = g_rand_second + g_rand_minute + g_rand_hour;
            b = g_rand_ms % 33 + g_rand_second + g_rand_minute;
            r = (g_rand + a) ^ a;
            r += b;
            a <<= 8;
            r = (r + a) ^ a;
            b <<= 8;
            r += b;
            a <<= 8;
            r = (a + r) ^ a;
            b <<= 8;
            r += b;
            a <<= 8;
            g_rand = (a + r) ^ a;
            b <<= 8;
            g_rand += b;
        }
    }
    if (g_rand == 0)
        g_rand = (g_rand_second + g_rand_minute + g_rand_hour + 6254) * 33;
    return g_rand;
}

// FUNCTION 0x437060
void int_swap(int *a, int *b)
{
    int t = *a;

    *a = *b;
    *b = t;
}

// FUNCTION 0x437080
void mem_zero(void *dst, int n)
{
#ifdef WA_C
    memset(dst, 0, n);
#else
    __asm {
        pushf
        cld
        mov  edi, dst
        mov  ecx, n
        mov  ebx, ecx
        xor  eax, eax
        shr  ecx, 2
        je   rest
        rep  stosd
    rest:
        and  ebx, 3
        je   done
        mov  ecx, ebx
        rep  stosb
    done:
        popf
    }
#endif
}

// FUNCTION 0x4370B0
void mem_copy(void *dst, void *src, int n)
{
#ifdef WA_C
    BYTE *d = dst, *s = src;
    DWORD four;

    if (d + n <= s || s + n <= d) {
        memcpy(d, s, n);
        return;
    }
    for (; n >= 4; n -= 4, d += 4, s += 4) {    /* one lies over the other: forwards, as the original */
        memcpy(&four, s, 4);
        memcpy(d, &four, 4);
    }
    while (n-- > 0) *d++ = *s++;
#else
    __asm {
        pushf
        cld
        mov  esi, src
        mov  edi, dst
        mov  ecx, n
        mov  ebx, ecx
        shr  ecx, 2
        and  ebx, 3
        cmp  ecx, 0
        je   rest
    dwords:
        movsd
        loop dwords
    rest:
        cmp  ebx, 0
        je   done
        mov  ecx, ebx
    bytes:
        movsb
        loop bytes
    done:
        popf
    }
#endif
}

/* Draws the whole screen into the window, not sooner than ms after the last time. */
// FUNCTION 0x4370F0
void screen_show(DWORD ms)
{
    g_dirty_x0 = -1;
    g_frame_ms = ms;
    screen_blit();
    win_idle();
}

// FUNCTION 0x437110
void screen_show_clear(DWORD ms)
{
    screen_clear();
    g_dirty_x0 = -1;
    g_frame_ms = ms;
    screen_blit();
    win_idle();
}

/* Settings under HKEY_CURRENT_USER. Both return 0 when it worked. */
// FUNCTION 0x437140
int reg_set_int(char *key, char *name, DWORD value)
{
    HKEY h;
    LONG r;

    if (RegCreateKey(HKEY_CURRENT_USER, key, &h) == ERROR_SUCCESS) {
        r = RegSetValueEx(h, name, 0, REG_DWORD, (BYTE *)&value, 4);
        RegCloseKey(h);
        return r != ERROR_SUCCESS;
    }
    return 1;
}

// FUNCTION 0x437190
int reg_set_str(char *key, char *name, char *value)
{
    HKEY h;
    LONG r;

    if (RegCreateKey(HKEY_CURRENT_USER, key, &h) == ERROR_SUCCESS) {
        r = RegSetValueEx(h, name, 0, REG_SZ, (BYTE *)value, str_size((BYTE *)value) - 1);
        RegCloseKey(h);
        return r != ERROR_SUCCESS;
    }
    return 1;
}

// FUNCTION 0x4371F0
int reg_get_int(char *key, char *name, DWORD *value)
{
    HKEY  k;
    DWORD type, size;
    LONG  r;

    if (RegOpenKeyEx(HKEY_CURRENT_USER, key, 0, KEY_ALL_ACCESS, &k) == ERROR_SUCCESS) {
        type = REG_DWORD;
        size = sizeof(DWORD);
        r = RegQueryValueEx(k, name, NULL, &type, (BYTE *)value, &size);
        RegCloseKey(k);
        return r != ERROR_SUCCESS;
    }
    return 1;
}

/* value: room for 20 characters */
// FUNCTION 0x437270
int reg_get_str(char *key, char *name, char *value)
{
    HKEY  k;
    DWORD type, size;
    LONG  r;

    if (RegOpenKeyEx(HKEY_CURRENT_USER, key, 0, KEY_ALL_ACCESS, &k) == ERROR_SUCCESS) {
        type = REG_SZ;
        size = 20;
        r = RegQueryValueEx(k, name, NULL, &type, (BYTE *)value, &size);
        RegCloseKey(k);
        return r != ERROR_SUCCESS;
    }
    return 1;
}

/* What kind of colour: 0 grey, else which of red, green and blue are the strongest */
// FUNCTION 0x4372F0
int hue_kind(int r, int g, int b)
{
    int max, n;

    max = r;
    if (max < g)
        max = g;
    if (b > max)
        max = b;
    n = (max >> 5) + 1;
    r /= n;
    g /= n;
    b /= n;
    if (r == g) {
        if (r == b)
            return 0;
        return r > b ? 2 : 1;
    }
    if (r > g) {
        if (r == b)
            return 4;
        if (r > b) {
            if (g == b)
                return 5;
            return g > b ? 7 : 8;
        }
        return 11;
    }
    if (r == b)
        return 3;
    if (r > b)
        return 9;
    if (g == b)
        return 6;
    return g > b ? 10 : 12;
}

// FUNCTION 0x4373B0
int hue_step(int a, int b, int n)
{
    int d;

    d = a >> n;
    if (d) {
        a /= d;
        b /= d;
    }
    return a - b;
}

/* A number for the colour: its kind and how far its parts are apart, in 8, 4 and 2 steps */
// FUNCTION 0x4373F0
int hue_code8(int kind, int r, int g, int b)
{
    int code;

    code = kind * 64;
    switch (kind) {
    case 0:
        break;
    case 1:
        return code + hue_step(b, r, 2);
    case 2:
        return code + hue_step(r, b, 2);
    case 3:
        return code + hue_step(g, r, 2);
    case 4:
        return code + hue_step(r, g, 2);
    case 5:
        return code + hue_step(r, b, 2);
    case 6:
        return code + hue_step(b, r, 2);
    case 7:
        return code + hue_step(r, g, 2) * 8 + hue_step(g, b, 2);
    case 8:
        return code + hue_step(r, b, 2) * 8 + hue_step(b, g, 2);
    case 9:
        return code + hue_step(g, r, 2) * 8 + hue_step(r, b, 2);
    case 10:
        return code + hue_step(g, b, 2) * 8 + hue_step(b, r, 2);
    case 11:
        return code + hue_step(b, r, 2) * 8 + hue_step(r, g, 2);
    case 12:
        return code + hue_step(b, g, 2) * 8 + hue_step(g, r, 2);
    }
    return r;
}

// FUNCTION 0x4375D0
int hue_code4(int kind, int r, int g, int b)
{
    int code;

    code = kind * 16;
    switch (kind) {
    case 0:
        break;
    case 1:
        return code + hue_step(b, r, 3);
    case 2:
        return code + hue_step(r, b, 3);
    case 3:
        return code + hue_step(g, r, 3);
    case 4:
        return code + hue_step(r, g, 3);
    case 5:
        return code + hue_step(r, b, 3);
    case 6:
        return code + hue_step(b, r, 3);
    case 7:
        return code + hue_step(r, g, 3) * 4 + hue_step(g, b, 3);
    case 8:
        return code + hue_step(r, b, 3) * 4 + hue_step(b, g, 3);
    case 9:
        return code + hue_step(g, r, 3) * 4 + hue_step(r, b, 3);
    case 10:
        return code + hue_step(g, b, 3) * 4 + hue_step(b, r, 3);
    case 11:
        return code + hue_step(b, r, 3) * 4 + hue_step(r, g, 3);
    case 12:
        return code + hue_step(b, g, 3) * 4 + hue_step(g, r, 3);
    }
    return r;
}

// FUNCTION 0x4377B0
int hue_code2(int kind, int r, int g, int b)
{
    int code;

    code = kind * 4;
    switch (kind) {
    case 0:
        break;
    case 1:
        return code + hue_step(b, r, 4);
    case 2:
        return code + hue_step(r, b, 4);
    case 3:
        return code + hue_step(g, r, 4);
    case 4:
        return code + hue_step(r, g, 4);
    case 5:
        return code + hue_step(r, b, 4);
    case 6:
        return code + hue_step(b, r, 4);
    case 7:
        return code + hue_step(r, g, 4) * 2 + hue_step(g, b, 4);
    case 8:
        return code + hue_step(r, b, 4) * 2 + hue_step(b, g, 4);
    case 9:
        return code + hue_step(g, r, 4) * 2 + hue_step(r, b, 4);
    case 10:
        return code + hue_step(g, b, 4) * 2 + hue_step(b, r, 4);
    case 11:
        return code + hue_step(b, r, 4) * 2 + hue_step(r, g, 4);
    case 12:
        return code + hue_step(b, g, 4) * 2 + hue_step(g, r, 4);
    }
    return r;
}

/* Works out for a palette what the two functions below and the tone tables need */
// FUNCTION 0x437990
void light_init(BYTE *pal)
{
    int   i, j, t;
    BYTE *p;

    g_light_pal = pal;
    p = pal;
    for (i = 0; i < 236; i++) {
        g_light_sorted[i] = g_light[i] = p[0] * 30 + p[1] * 59 + p[2] * 11;
        g_light_order[i] = i;
        p += 4;
    }
    for (i = 0; i < 236; i++) {
        for (j = i + 1; j < 236; j++) {
            if (g_light_sorted[i] > g_light_sorted[j]) {
                t = g_light_sorted[j];
                g_light_sorted[j] = g_light_sorted[i];
                g_light_sorted[i] = t;
                t = g_light_order[j];
                g_light_order[j] = g_light_order[i];
                g_light_order[i] = t;
            }
        }
    }
    for (i = 0; i < 236; i++) {
        p = &pal[g_light_order[i] * 4];
        t = hue_kind(p[0], p[1], p[2]);
        g_hue_code8[i] = hue_code8(t, p[0], p[1], p[2]);
        g_hue_code4[i] = hue_code4(t, p[0], p[1], p[2]);
        g_hue_code2[i] = hue_code2(t, p[0], p[1], p[2]);
        g_hue_kind[i] = t;
    }
}

/* Table that turns the colours into n steps of light from colour first on. 25500 is white. */
// FUNCTION 0x437B00
void light_table(BYTE *out, BYTE first, int n)
{
    int i, v, step;

    if (n) {
        step = 25500 / n;
        for (i = 0; i < 236; i++) {
            v = g_light[i] / step;
            if (v >= n)
                *out++ = n + first - 1;
            else
                *out++ = v + first;
        }
    }
}

/* The same, all of it lighter: only from floor up to 255 */
// FUNCTION 0x437B50
void light_table_from(BYTE *out, int first, int n, int floor)
{
    int i, v, step, l, add;

    if (n && floor <= 255) {
        step = 25500 / n;
        add = (255 - floor) * 100;
        for (i = 0; i < 236; i++) {
            l = g_light[i];
            v = (add + l) / step;
            if (v >= n) {
                *out = n + first - 1;
                out++;
            } else {
                while (1) {
                    if (v == n - 1)
                        break;
                    if (l <= g_light[v + first])
                        break;
                    v++;
                }
                *out = v + first;
                out++;
            }
        }
    }
}

/* The same with 2 x 2 points for every colour, mixed out of two neighbouring steps */
// FUNCTION 0x437C00
void light_table_dither(BYTE *out, BYTE first, int n)
{
    int  i, v, step;
    BYTE c;

    if (n) {
        if (n > 1)
            n = n * 4 - 3;
        step = 25500 / n;
        for (i = 0; i < 236; i++) {
            v = g_light[i] / step;
            if (v >= n) {
                c = (n >> 2) + first;
                *out++ = c;
                *out++ = c;
                *out++ = c;
                *out++ = c;
            } else {
                c = (v >> 2) + first;
                switch (v & 3) {
                case 0:
                    *out++ = c;
                    *out++ = c;
                    *out++ = c;
                    *out++ = c;
                    break;
                case 1:
                    *out++ = c;
                    *out++ = c + 1;
                    *out++ = c;
                    *out++ = c;
                    break;
                case 2:
                    *out++ = c;
                    *out++ = c + 1;
                    *out++ = c + 1;
                    *out++ = c;
                    break;
                case 3:
                    *out++ = c + 1;
                    *out++ = c + 1;
                    *out++ = c + 1;
                    *out++ = c;
                    break;
                }
            }
        }
    }
}

/* The next four load a file whose name holds a number. */
// FUNCTION 0x437CC0
int wave_load_n(char *pak, char *fmt, int n, int loops, int unused, int forever)
{
    char name[20];

    str_format(name, (BYTE *)fmt, n);
    if (forever == 1)
        return wave_load(pak, name, 0);
    else
        return wave_load(pak, name, loops);
}

// FUNCTION 0x437D10
void wave_free_n(int slot)
{
    wave_free(slot);
}

// FUNCTION 0x437D20
int wave_play_n(int slot, int rank)
{
    return wave_play(slot, rank);
}

// FUNCTION 0x437D40
void wave_close(int fade, int unused1, int unused2)
{
    wave_shut(fade);
}

// FUNCTION 0x437D50
void pal_load_n(char *pak, char *fmt, int n, int next)
{
    char name[32];

    str_format(name, (BYTE *)fmt, n);
    name_set_ext(name, "c16");
    if (next)
        pal_load_next(pak, name);
    else
        pal_load(pak, name);
}

// FUNCTION 0x437DB0
void pict_load_n(Pict *p, char *pak, char *fmt, int n, int palette)
{
    char name[20];

    str_format(name, (BYTE *)fmt, n);
    pict_load(pak, name, p, palette);
}

// FUNCTION 0x437DF0
void data_load_n(Data *d, char *pak, char *fmt, int n, int palette)
{
    char name[20];

    str_format(name, (BYTE *)fmt, n);
    data_load(d, pak, name, palette);
}

// FUNCTION 0x437E30
void time_get(int *year, int *month, int *day, int *weekday, int *hour, int *minute, int *second, int *ms)
{
    SYSTEMTIME t;

    GetLocalTime(&t);
    *year = t.wYear;
    *month = t.wMonth;
    *day = t.wDay;
    *weekday = t.wDayOfWeek;
    *hour = t.wHour;
    *minute = t.wMinute;
    *second = t.wSecond;
    *ms = t.wMilliseconds;
}

// FUNCTION 0x437EC0
void timer_start(DWORD *t)
{
    *t = GetTickCount();
}

/* 1 while the ms after start are not over. More than 1000 s to go counts as over:
 * the tick count wrapped. */
// FUNCTION 0x437ED0
int timer_wait(DWORD ms, DWORD start)
{
    DWORD now, end;

    if (ms == 0)
        return 0;
    now = GetTickCount();
    end = start + ms;
    if (now >= end)
        return 0;
    if (end - now > 1000000)
        return 0;
    return 1;
}

/* Time played of the CD track, in milliseconds. */
// FUNCTION 0x437F00
void cd_time(DWORD *t)
{
    int track, min, sec, frame;

    cd_position(g_hwnd, &track, &min, &sec, &frame);
    *t = (min * 60 + sec) * 1000 + frame * 1000 / 75;
}

/* 1 while the track has not come to t. */
// FUNCTION 0x437F70
int cd_before(DWORD t)
{
    int   track, min, sec, frame;
    DWORD now;

    cd_position(g_hwnd, &track, &min, &sec, &frame);
    now = (min * 60 + sec) * 1000 + frame * 1000 / 75;
    if (g_cd_open && g_cd_playing == 1 && (now < t || now >= 10000000))
        return 1;
    return 0;
}
