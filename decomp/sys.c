/* Random numbers, clock, copying */
#include "wa.h"

// SYMBOL 0x4662C0 g_rand
// SYMBOL 0x467AD0 g_rand_hour
// SYMBOL 0x465EB8 g_rand_minute
// SYMBOL 0x467AD4 g_rand_second
// SYMBOL 0x4666C8 g_rand_ms

// SYMBOL 0x4446E0 g_sine
// SYMBOL 0x467DD0 g_cursor_on
// SYMBOL 0x46FE98 g_frame_ms
// SYMBOL 0x46FEB0 g_cd_playing
// SYMBOL 0x471350 g_dirty_x0
// SYMBOL 0x472AE0 g_cd_open
// SYMBOL 0x472B80 g_full_screen
// SYMBOL 0x42AE60 cd_position
// SYMBOL 0x433B70 screen_blit

extern BYTE  g_sine[];
extern int   g_full_screen, g_cursor_on;
extern int   g_dirty_x0;            /* part of the screen to draw, -1 for all */
extern DWORD g_frame_ms;
extern int   g_cd_open, g_cd_playing;
extern int g_rand;
extern int g_rand_hour, g_rand_minute, g_rand_second, g_rand_ms;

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
int rand_next(int mode)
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
}

// FUNCTION 0x4370B0
void mem_copy(void *dst, void *src, int n)
{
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
void wave_close(int fade)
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
