/* Random numbers, clock, copying */
#include "wa.h"

// SYMBOL 0x4662C0 g_rand
// SYMBOL 0x467AD0 g_rand_hour
// SYMBOL 0x465EB8 g_rand_minute
// SYMBOL 0x467AD4 g_rand_second
// SYMBOL 0x4666C8 g_rand_ms

extern int g_rand;
extern int g_rand_hour, g_rand_minute, g_rand_second, g_rand_ms;

/* mode 0: start from the clock, 1: stir the clock in, 2: next number. Never returns 0
 * unless the clock makes it so. */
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

/* The next three load a file whose name holds a number. */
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
