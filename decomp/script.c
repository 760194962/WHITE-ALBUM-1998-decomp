/* The scripts of the scenes (n2eveNNN.eve): load, find a scene in one, and go back to where one came from. */
#include "wa.h"
#include "font.h"
#include "game.h"
#include "day.h"
#include "effect.h"
#include "frame.h"
#include "line.h"
#include "weather.h"
#include "gallery.h"

// SYMBOL 0x417140 mes_load
// SYMBOL 0x451248 g_script
// SYMBOL 0x451260 g_script_mem
// SYMBOL 0x451274 g_script_from
// SYMBOL 0x451278 g_script_at

void mes_load(int, int);
extern int g_script[];
extern HGLOBAL g_script_mem[];
extern int *g_script_from;
extern int *g_script_at;

void script_free(int a1);
// day and wday of g_game.date, by names of their own: with the struct the sums come out otherwise
// SYMBOL 0x47198C g_today
// SYMBOL 0x471994 g_wday
extern int g_today, g_wday;


// FUNCTION 0x408C30
void script_clear(void)
{
    int i;

    for (i = 0; i < 5; i++) {
        g_script_mem[i] = 0;
        g_script[i] = 0;
    }
    g_script_at = 0;
}

// FUNCTION 0x408C80
void script_load(int slot, int n)
{
    char s[20];

    script_free(slot);
    str_format(s, "n2eve%03d.eve", n);
    pak_load("waeve.pak", s, 1, &g_script_mem[slot], 0);
    g_script[slot] = (int)GlobalLock(g_script_mem[slot]);
    if (slot == 0) g_game.scene_kind = n;
}

// FUNCTION 0x408CF0
void script_free(int a1)
{
    if (a1 != -1) {
        if (g_script_mem[a1]) {
            GlobalUnlock(g_script_mem[a1]);
            GlobalFree(g_script_mem[a1]);
            g_script_mem[a1] = 0;
            g_script[a1] = 0;
        }
        if (a1 == 0) g_game.scene_kind = -1;
    }
}

// FUNCTION 0x408D40
void script_at(int slot, int n, int skip)
{
    int *p;

    g_script_at = 0;
    if (slot == -1) {
        slot = g_game.at_471430;
        if (slot == -1) return;
    }
    if (n == -1) return;
    p = (int *)g_script[slot];
    if (p && n < *p) {
        g_script_at = g_script_from = p + 1 + *p + ((DWORD)p[n + 1] >> 2);
        if (skip) g_script_at += g_game.at_471438;
        g_game.at_471430 = slot;
        g_game.scene = n;
    }
}

// FUNCTION 0x408DC0
int script_push(void)
{
    if (g_game.at_47144c < 30) {
        g_game.at_471450[g_game.at_47144c] = g_game.scene_kind;
        g_game.at_4714c8[g_game.at_47144c] = g_game.at_471430;
        g_game.at_471540[g_game.at_47144c] = g_game.scene;
        g_game.at_4715b8[g_game.at_47144c] = (DWORD)((int)g_script_at - g_script[g_game.at_471430]) >> 2;
        g_game.at_471630[g_game.at_47144c] = g_game.at_47143c;
        g_game.at_47144c++;
        return 0;
    }
    return 1;
}

// FUNCTION 0x408E50
void script_pop(void)
{
    if (g_game.at_47144c > 0) {
        g_game.at_47144c--;
        g_game.at_471430 = g_game.at_4714c8[g_game.at_47144c];
        g_game.scene = g_game.at_471540[g_game.at_47144c];
        script_load(g_game.at_471430, g_game.at_471450[g_game.at_47144c]);
        script_at(g_game.at_471430, g_game.scene, 0);
        g_script_at = g_script[g_game.at_471430] + g_game.at_4715b8[g_game.at_47144c] * 4;
        mes_load(0, g_game.at_471630[g_game.at_47144c]);
    }
}

// FUNCTION 0x408EE0
void script_go(int a1, int a2, int a3, int a4, int a5)
{
    switch (a1) {
    case 0:
        script_at(-1, a4, 0);
        return;
    case 1:
        script_load(0, a2);
        script_at(0, a4, 0);
        return;
    case 2:
        script_load(0, a2);
        script_at(0, a4, 0);
        mes_load(0, a5);
        return;
    case 3:
        script_at(a3, a4, 0);
        break;
    }
}

// FUNCTION 0x408F80
void script_back(void)
{
    script_pop();
}

// FUNCTION 0x408F90
int day_from(int kind, int n)
{
    int day;

    switch (kind) {
    case 0:
        day = n;
        break;
    case 1:
        day = g_today + n;
        break;
    case 2:
        if (n <= g_wday)
            day = g_today + n - g_wday + 7;
        else
            day = g_today + n - g_wday;
        break;
    case 3:
        day = g_today + n - g_wday + 7;
        break;
    }
    return day;
}
