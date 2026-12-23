/* The state of a game as one block of memory, 0x471360 to 0x472AD3. It must be one struct: the
 * compiler orders the reads and writes of its members otherwise than those of globals.
 * Files from before this was known name some of its members as globals; they match as well. */
#ifndef GAME_H
#define GAME_H

typedef struct {            /* one of the eight one can meet, 0x118 bytes */
    int  id;
    int  at_4;
    int  love;
    int  on;                /* can be met at all */
    int  at_10;
    char open[12];          /* places where this one can be */
    int  call;              /* how this one calls the player */
    char seen[8][3][5];     /* talks already held: kind, group, number */
    char day[120];          /* 2: not to be met on that day */
    int  promise;           /* -1: none */
} Someone;

typedef struct {            /* 47198C */
    int today;              /* number of the day, 0 to 119 */
    int month, wday, mday;
} Date;

typedef struct {
    int     head[6];        /* 471360: 1, year, month, day, hour, minute; for the save file */
    int     at_471378, at_47137c, at_471380, at_471384, at_471388;
    int     weather;        /* 47138C */
    int     weather_rate;
    int     at_471394, at_471398;
    int     at_47139c, at_4713a0, at_4713a4, at_4713a8, at_4713ac;
    int     gap_1[5];
    int     at_4713c4, at_4713c8, at_4713cc, at_4713d0, at_4713d4, at_4713d8, at_4713dc;
    int     gap_2[5];
    int     effect;         /* 4713F4 */
    int     at_4713f8, at_4713fc, at_471400, at_471404, at_471408;
    int     gap_3[5];
    int     at_471420, at_471424, at_471428, scene_kind, at_471430, scene, at_471438;
    int     at_47143c, at_471440, at_471444, at_471448, at_47144c;
    int     at_471450[30], at_4714c8[30], at_471540[30], at_4715b8[30], at_471630[30];
    char    names[4][14];   /* 4716A8: the player's, 0 family name, 1 first name, 2, 3 in kana */
    int     gap_5[21];
    int     at_471734, at_471738, at_47173c, at_471740, at_471744, at_471748;
    int     hp;             /* 47174C */
    int     at_471750, at_471754;
    int     who, place;     /* 471758: who is met today, and where; -1: none */
    int     at_471760;
    int     at_471764, at_471768;
    int     talks[8], at_47178c[8];     /* 47176C: groups of talks open, by kind */
    int     meet_day[120];  /* 4717AC: 1: someone can be met on that day */
    Date    date;           /* 47198C */
    int     plan[120];      /* 47199C: what is done on a day; 3, 4, 6, 7: out where one meets people */
    int     at_471b7c;
    int     day_from;       /* 471B80 */
    int     at_471b84[49];
    int     days[40], at_471ce8[40], at_471d88[40];
    int     at_471e28;
    BYTE    flag[1000];     /* 471E2C: set and asked by the script */
    Someone people[8];      /* 472214 */
} Game;

typedef struct {            /* for all games: 0x46B1E0, file WAsav99.sav */
    int  head[20];
    BYTE seen[200][26];     /* 46B230: a bit each */
    int  gap[3569];
    int  at_46fe44, at_46fe48[20];
} System;

typedef char game_size[sizeof(Game) == 0x1774 && sizeof(System) == 0x4CB8 ? 1 : -1];

extern Game   g_game, g_game_kept;
extern System g_system;

#endif
