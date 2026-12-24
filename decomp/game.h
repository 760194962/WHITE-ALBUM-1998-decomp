/* The state of a game as one block of memory, 0x471360 to 0x472AD3. It must be one struct: the
 * compiler orders the reads and writes of its members otherwise than those of globals.
 * Files from before this was known name some of its members as globals; they match as well. */
#ifndef GAME_H
#define GAME_H

typedef struct {            /* one of the eight one can meet, 0x118 bytes */
    int  id;
    int  at_4;              /* set to 0, never read */
    int  love;
    int  on;                /* can be met at all */
    int  can_meet;          /* today; the script takes it away */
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

/* The words of the original for some of these stand in tag.c, in the commands of the texts:
 * ev_hp, ev_krm (karma), ev_lie, ev_exp, ev_love_.._type, doki, settime. */
typedef struct {
    int     head[6];        /* 471360: 1, year, month, day, hour, minute; for the save file */
    int     step;           /* 471378: where the day is, see game_loop */
    int     outcome;        /* how a scene ended, for game_loop; set by the script */
    int     view_id;        /* 471380: the picture shown */
    int     view_kind;      /* 0: place, 1: event, 2: event (hg), 3: ending */
    int     view_time;      /* time of the day in it: view_id / 1000 */
    int     weather;        /* 47138C: 1: snow, 2: rain, 3: blowing snow */
    int     weather_rate;
    int     chara;          /* 471394: the figure shown; -1: none */
    int     view_wipe_kind, view_wipe_n, view_wipe_dir, view_wipe_4, view_wipe_5, view_wipe_6;
    int     gap_1[5];
    int     fade_wipe_kind, fade_wipe_colour, fade_wipe_n, fade_wipe_dir, fade_wipe_4, fade_wipe_5, fade_wipe_6;
    int     gap_2[5];
    int     effect;         /* 4713F4: see screen_effect */
    int     effect_a, effect_b, effect_c, effect_d, effect_e;
    int     gap_3[5];
    int     music, sound;   /* 471420: the track and the sound that play; -1: none */
    int     tint;
    int     scene_kind;     /* the scene played: file and number; -1: none */
    int     script_slot, scene;
    int     script_pos;     /* 471438: to go on from there */
    int     mes_id, mes_item;   /* the file of texts, and the text shown last */
    int     status_on;      /* 471444: the panel with the date */
    int     doki;           /* the figure in it shows karma as well */
    int     stack_n;        /* scenes called from scenes: */
    int     stack_kind[30], stack_slot[30], stack_scene[30], stack_pos[30], stack_mes[30];
    char    names[4][14];   /* 4716A8: the player's, 0 family name, 1 first name, 2, 3 in kana */
    int     gap_5[21];
    int     sign, blood;    /* 471734: the player's star sign and blood group */
    int     at_47173c, at_471740;   /* set to 4 and 1, never read */
    int     type, type_value;   /* 471744: 0 to 2, from the value that sign and blood give (type_from) */
    int     hp;             /* 47174C: 0 to 99, as are the next two */
    int     karma, lies;
    int     who, place;     /* 471758: who is met today, and where; -1: none */
    int     topic;          /* 471760: the one chosen, and the scene it leads to */
    int     topic_kind, topic_scene;
    int     talks[8];       /* 47176C: groups of talks open, by kind */
    int     exp[8];         /* 47178C: opens them */
    int     meet_day[120];  /* 4717AC: 1: someone can be met on that day */
    Date    date;           /* 47198C */
    int     plan[120];      /* 47199C: what is done on a day; 3, 4, 6, 7: out where one meets people */
    int     today_plan;     /* 471B7C */
    int     day_from;       /* 471B80 */
    int     plan_days[49];  /* days spent on each plan */
    int     days[40];       /* 471C48: day of each promise */
    int     promise_state[40];  /* 471CE8: 0: none, 1: made, 2: called off; the script sets 3 to 5 */
    int     broken_how[40]; /* 471D88: given when another plan takes the day */
    int     promise_now;    /* 471E28: the one of the day asked about; -1: none */
    BYTE    flag[1000];     /* 471E2C: set and asked by the script */
    Someone people[8];      /* 472214 */
} Game;

typedef struct {            /* for all games: 0x46B1E0, file WAsav99.sav */
    int  head[20];
    BYTE seen[200][26];     /* 46B230: a bit each */
    int  gap[3569];
    int  ends_n, ends_seen[20];
} System;

typedef char game_size[sizeof(Game) == 0x1774 && sizeof(System) == 0x4CB8 ? 1 : -1];

#ifndef WA_PORT
extern Game   g_game, g_game_kept;
extern System g_system;
#else       /* through pointers, since other names (g_view_id, g_cg...) reach into the same places */
extern Game   g_game_kept, *const g_game_at;
extern System *const g_system_at;
#define g_game   (*g_game_at)
#define g_system (*g_system_at)
#endif

#endif
