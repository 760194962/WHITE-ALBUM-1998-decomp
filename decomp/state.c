/* The state of a game: how a new one begins, and the save files. */
#include "wa.h"
#include "state.h"
#include "game.h"
#include "day.h"

// SYMBOL 0x443208 g_first_day
// SYMBOL 0x4435C8 g_first_open
// SYMBOL 0x443628 g_first_on
// SYMBOL 0x44BD38 g_first_names
// SYMBOL 0x467DE4 g_467de4
// SYMBOL 0x468230 g_468230
// SYMBOL 0x4684EC g_4684ec
// SYMBOL 0x4684F8 g_4684f8
// SYMBOL 0x46B1E0 g_system
// SYMBOL 0x4712FC g_4712fc
// SYMBOL 0x471360 g_game
// SYMBOL 0x4747A8 g_4747a8
// SYMBOL 0x4395B0 _chkstk
// SYMBOL 0x472BA0 g_game_kept
// SYMBOL 0x401BC0 f_401bc0
// SYMBOL 0x40C6A0 f_40c6a0
// SYMBOL 0x4137B0 f_4137b0

extern char  g_first_day[8][120], g_first_open[8][12];
extern BYTE  g_first_on[8];
extern char *g_first_names[4];
extern int   g_467de4, g_468230, g_4684ec, g_4684f8, g_4712fc, g_4747a8;

void f_401bc0(void);
void f_40c6a0(int a);
int  f_4137b0(int a, int b);

// FUNCTION 0x425CD0
void game_new(int full)
{
    int i, k;

    g_4684f8 = 0;
    g_4747a8 = 0;
    g_4684ec = 0;
    g_468230 = 0;
    g_4712fc = 0;
    g_467de4 = 1;
    g_game.at_471378 = 3;
    g_game.at_47137c = 0;
    g_game.at_471380 = 0;
    g_game.at_471384 = 0;
    g_game.at_471388 = 0;
    g_game.weather = 0;
    g_game.at_471394 = -1;
    g_game.at_471398 = -1;
    g_game.at_4713c4 = -1;
    g_game.at_4713c8 = 2;
    g_game.effect = 0;
    g_game.at_471420 = -1;
    g_game.at_471424 = -1;
    g_game.at_471428 = 0;
    g_game.at_47142c = 0;
    g_game.at_471430 = 0;
    g_game.at_471434 = 0;
    g_game.at_471438 = 0;
    g_game.at_47143c = 0;
    g_game.at_471440 = 0;
    g_game.at_471444 = 0;
    g_game.at_471448 = 0;
    g_game.at_47144c = 0;
    if (full) {
        g_game.at_47173c = 4;
        g_game.at_471740 = 1;
        g_game.at_471734 = 0;
        g_game.at_471738 = 0;
    }
    g_game.at_471744 = 0;
    g_game.hp = 99;
    g_game.at_471750 = 40;
    g_game.at_471754 = 0;
    g_game.at_471748 = f_4137b0(g_game.at_471734, g_game.at_471738);
    if (full) {
        for (i = 0; i < 4; i++) str_copy(g_game.names[i], g_first_names[i]);
    }
    g_game.who = -1;
    g_game.place = -1;
    g_game.at_471760 = 0;
    for (i = 0; i < 8; i++) {
        g_game.talks[i] = 0;
        g_game.at_47178c[i] = 0;
    }
    g_game.talks[0] = g_game.at_47178c[0] = 1;
    g_game.date.today = 0;
    f_40c6a0(0);
    meet_init();
    for (i = 0; i < 120; i++) g_game.plan[i] = 0;
    g_game.day_from = g_game.date.today;
    g_game.at_471b7c = 0;
    for (i = 0; i < 49; i++) g_game.at_471b84[i] = 0;
    for (i = 0; i < 40; i++) {
        g_game.days[i] = 0;
        g_game.at_471ce8[i] = 0;
        g_game.at_471d88[i] = 0;
    }
    g_game.at_471e28 = -1;
    memset(g_game.flag, 0, 1000);
    g_game.flag[900] = 0;
    g_game.flag[901] = 0;
    g_game.flag[902] = 0;
    g_game.flag[903] = 0;
    for (i = 0; i < 8; i++) {
        g_game.people[i].id = i;
        g_game.people[i].at_4 = 0;
        g_game.people[i].love = 0;
        g_game.people[i].on = g_first_on[i];
        g_game.people[i].at_10 = 1;
        for (k = 0; k < 12; k++) g_game.people[i].open[k] = g_first_open[i][k];
        g_game.people[i].call = 0;
        memset(g_game.people[i].seen, 0, 120);
        for (k = 0; k < 120; k++) g_game.people[i].day[k] = g_first_day[i][k];
    }
    game_keep();
}

/* The state at the start of a passage, which is what a save file gets. */
// FUNCTION 0x425F70
void game_keep(void)
{
    mem_copy(&g_game_kept, &g_game, sizeof g_game);
}

// FUNCTION 0x425F90
void system_load(void)
{
    memset(g_system.seen, 0, sizeof g_system.seen);
    f_401bc0();
    g_system.at_46fe44 = 0;
    memset(g_system.at_46fe48, 0, sizeof g_system.at_46fe48);
    save_load(SYSTEM_FILE, &g_system);
}

/* A save file is deleted by writing nothing but zeros into it. */
// FUNCTION 0x425FD0
int save_delete(int n)
{
    char name[20];
    BYTE game[GAME_SIZE];
    BYTE system[SYSTEM_SIZE];

    str_format(name, (BYTE *)"WAsav%02d.sav", n);
    if (n == SYSTEM_FILE) {
        mem_zero(system, SYSTEM_SIZE);
        file_save(name, system, SYSTEM_SIZE, 0, 0, 0);
    } else {
        mem_zero(game, GAME_SIZE);
        file_save(name, game, GAME_SIZE, 0, 0, 0);
    }
    return 0;
}

// FUNCTION 0x426060
int save_write(int n, void *data)
{
    int *head = data;
    char name[20];
    int year, month, mday, hour, minute, x;

    str_format(name, (BYTE *)"WAsav%02d.sav", n);
    if (n == SYSTEM_FILE) {
        file_save(name, data, SYSTEM_SIZE, 0, 0, 0);
    } else {
        time_get(&year, &month, &mday, &x, &hour, &minute, &x, &x);
        head[0] = 1;
        head[1] = year;
        head[2] = month;
        head[3] = mday;
        head[4] = hour;
        head[5] = minute;
        file_save(name, data, GAME_SIZE, 0, 0, 0);
    }
    return 0;
}

// FUNCTION 0x426130
int save_load(int n, void *data)
{
    char name[20];
    HGLOBAL mem;
    void *p;
    int size, ok = 0;

    str_format(name, (BYTE *)"WAsav%02d.sav", n);
    size = file_load(name, &mem, 0);
    if (size) {
        p = GlobalLock(mem);
        if (n == SYSTEM_FILE) {
            if (size == SYSTEM_SIZE) {
                mem_copy(data, p, size);
                ok = 1;
            }
        } else {
            if (size == GAME_SIZE) {
                mem_copy(data, p, size);
                ok = 1;
            }
        }
        GlobalUnlock(mem);
        GlobalFree(mem);
    }
    return ok;
}
