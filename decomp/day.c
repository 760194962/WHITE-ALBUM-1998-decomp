/* Days and dates, and who can be met where. The story runs over 120 days, from November to
 * the end of February; day 0 is the first of November. */
#include "wa.h"
#include "names.h"
#include "game.h"
#include "day.h"

// SYMBOL 0x44362C g_days_11
// SYMBOL 0x4436A8 g_days_12
// SYMBOL 0x443724 g_days_1
// SYMBOL 0x4437A0 g_days_2
// SYMBOL 0x443830 g_place_open
// SYMBOL 0x4439B0 g_place_weight
// SYMBOL 0x443B30 g_who_weight
// SYMBOL 0x44B020 g_bit
// SYMBOL 0x44B1E0 g_talk_n
// SYMBOL 0x459A60 g_talks_left
// SYMBOL 0x459A68 g_who_out
// SYMBOL 0x459A88 g_place_out
// SYMBOL 0x46B1E0 g_system
// SYMBOL 0x471360 g_game
// SYMBOL 0x40C990 f_40c990
// SYMBOL 0x40D260 f_40d260

extern int  g_days_11[], g_days_12[], g_days_1[], g_days_2[];
extern char g_place_open[4][8][12];
extern int  g_place_weight[8][12], g_who_weight[8], g_bit[8], g_talk_n[8][8][3];
extern int  g_talks_left, g_who_out[8], g_place_out[8][12];

int f_40c990(int who, int day, int n, int a);
int f_40d260(int a, int b, int c);

// FUNCTION 0x4261D0
int month_part(int day)
{
    if (day < 4) return 1;
    if (day > 6) return 2;
    return 0;
}

// FUNCTION 0x4261F0
void seen_set(int a, int bit)
{
    g_system.seen[a][bit / 8] |= g_bit[bit % 8];
}

// FUNCTION 0x426230
int seen_get(int a, int bit)
{
    int i = bit / 8, k = bit % 8;
    BYTE b, c;

    b = g_bit[k];
    c = g_system.seen[a][i];
    return (c & b) ? 1 : 0;
}

/* The number of a day, or -1. */
// FUNCTION 0x426280
int day_of(int month, int mday)
{
    switch (month) {
    case 11: return g_days_11[mday];
    case 12: return g_days_12[mday];
    case 1:  return g_days_1[mday];
    case 2:  return g_days_2[mday];
    }
    return -1;
}

// FUNCTION 0x4262F0
int date_in(int month1, int mday1, int month2, int mday2)
{
    int a = day_of(month1, mday1), b = day_of(month2, mday2);

    if (a != -1 && b != -1 && a <= b && a <= g_game.date.today && b >= g_game.date.today) return 1;
    return 0;
}

// FUNCTION 0x426340
int date_is(int month, int mday)
{
    return day_of(month, mday) == g_game.date.today;
}

/* Give each of n places `each`, then hand out one by one until the sum is a random number
 * from lo to hi - 1; none gets more than max. */
// FUNCTION 0x426370
void share_out(int *out, int lo, int hi, int each, int max, int n)
{
    int i, left;

    for (i = 0; i < n; i++) out[i] = each;
    left = rand_next(2) % (hi - lo) - n * each + lo;
    i = 0;
    while (1) {
        if (out[i] < max && rand_next(2) % 100 < 50) {
            out[i]++;
            left--;
            if (left == 0) return;
        }
        i++;
        if (i == n) i = 0;
    }
}

/* Mark n random days out of len as days on which someone may be met. */
// FUNCTION 0x4263F0
void meet_mark(int n, int first, int len)
{
    int i, day;

    if (n >= len) {
        for (i = 0; i < len; i++) {
            day = first + i;
            if (day > 119) day -= 120;
            g_game.meet_day[day] = 1;
        }
        return;
    }
    i = rand_next(2) % len;
    while (1) {
        if (g_game.meet_day[first + i] == 0 && rand_next(2) % 100 < 20) {
            day = first + i;
            if (day > 119) day -= 120;
            g_game.meet_day[day] = 1;
            n--;
            if (n == 0) return;
        }
        i++;
        if (i == len) i = 0;
    }
}

// FUNCTION 0x4264A0
void meet_init(void)
{
    int week[17];
    int i;

    for (i = 0; i < 120; i++) g_game.meet_day[i] = 0;
    share_out(&week[0], 16, 18, 3, 6, 4);
    share_out(&week[4], 17, 19, 3, 6, 4);
    share_out(&week[8], 18, 20, 4, 6, 4);
    share_out(&week[12], 24, 28, 4, 6, 5);
    for (i = 0; i < 17; i++) meet_mark(week[i], i * 7 + 2, 7);
}

// FUNCTION 0x426540
int meet_count(int first, int len)
{
    int i, n = 0;

    for (i = 0; i < len; i++) {
        if (g_game.meet_day[first + i] == 1) n++;
    }
    return n;
}

/* Other days, as many in every week as before. */
// FUNCTION 0x426570
void meet_again(void)
{
    int week[17];
    int i;

    for (i = 0; i < 17; i++) week[i] = meet_count(i * 7 + 2, 7);
    for (i = 0; i < 120; i++) g_game.meet_day[i] = 0;
    for (i = 0; i < 17; i++) meet_mark(week[i], i * 7 + 2, 7);
}

/* Someone not yet out, by the weight of each; -1 if all are out. */
// FUNCTION 0x4265D0
int pick_someone(void)
{
    int from[8], to[8], weight[8];
    int i, r, sum = 0;

    for (i = 0; i < 8; i++) {
        from[i] = sum;
        weight[i] = g_game.people[i].love * 2 + g_who_weight[i];
        to[i] = sum + weight[i] - 1;
        sum += weight[i];
    }
    while (1) {
        for (i = 0; i < 8; i++) {
            if (g_who_out[i] == 0) break;
        }
        if (i == 8) return -1;
        r = rand_next(2) % (sum * 10) / 10;
        for (i = 0; i < 7; i++) {
            if (from[i] <= r && to[i] >= r) break;
        }
        if (g_who_out[i] == 0) return i;
    }
}

/* The same for the places from first on, until there is one with something to talk about. */
// FUNCTION 0x426670
int pick_place(int who, int first, int n)
{
    int from[8], to[8], weight[8];
    int i, k, r, sum = 0;

    for (i = 0; i < n; i++) {
        from[i] = sum;
        weight[i] = g_place_weight[who][first + i];
        to[i] = sum + weight[i] - 1;
        sum += weight[i];
        if (from[i] > to[i]) g_place_out[who][first + i] = 1;
    }
    while (1) {
        for (k = 0; k < n; k++) {
            if (g_place_out[who][first + k] == 0) break;
        }
        if (k == n) return -1;
        while (1) {
            if (n == 1) {
                i = first;
                break;
            }
            r = rand_next(2) % (sum * 10) / 10;
            for (k = 0; k < n - 1; k++) {
                if (from[k] <= r && to[k] >= r) break;
            }
            i = k + first;
            if (g_place_out[who][i] == 0) break;
        }
        g_place_out[who][i] = 1;
        g_talks_left = talk_count(who, i);
        if (g_talks_left > 0) return i;
    }
}

// FUNCTION 0x4267A0
int pick_place_today(int who)
{
    int at = -1;

    switch (g_game.plan[g_game.date.today]) {
    case 3: at = pick_place(who, 8, 4); break;
    case 4: at = pick_place(who, 1, 4); break;
    case 6: at = pick_place(who, 5, 3); break;
    case 7: at = pick_place(who, 0, 1); break;
    }
    return at;
}

// FUNCTION 0x426820
int random_place(void)
{
    int at = -1;

    switch (g_game.plan[g_game.date.today]) {
    case 3: at = rand_next(2) % 4 + 8; break;
    case 4: at = rand_next(2) % 4 + 1; break;
    case 6: at = rand_next(2) % 3 + 5; break;
    case 7: at = 0; break;
    }
    return at;
}

/* Who is met today, and where; go: the player goes there, otherwise it is only looked up. */
// FUNCTION 0x426890
int meet_today(int go)
{
    int i, k, month, who, at, met;

    if (go) {
        g_game.at_47142c = -1;
        g_game.at_471434 = -1;
    }
    g_game.who = -1;
    g_game.place = -1;
    switch (g_game.date.month) {
    case 11: month = 0; break;
    case 12: month = 1; break;
    case 1:  month = 2; break;
    case 2:  month = 3; break;
    }
    for (i = 0; i < 8; i++) {
        if (g_game.people[i].on && g_game.people[i].at_10 && g_game.people[i].day[g_game.date.today] != 2 && (go == 0 || g_game.people[i].promise == -1)) {
            g_who_out[i] = 0;
            for (k = 0; k < 12; k++) {
                if (g_place_open[month][i][k] && g_game.people[i].open[k] && g_place_weight[i][k]) g_place_out[i][k] = 0;
                else g_place_out[i][k] = 1;
            }
        } else {
            g_who_out[i] = 1;
            for (k = 0; k < 12; k++) g_place_out[i][k] = 1;
        }
    }
    met = 0;
    if (g_game.meet_day[g_game.date.today] && (g_game.plan[g_game.date.today] == 3 || g_game.plan[g_game.date.today] == 4 || g_game.plan[g_game.date.today] == 6 || g_game.plan[g_game.date.today] == 7)) {
        while (1) {
            who = pick_someone();
            if (who == -1) break;
            g_who_out[who] = 1;
            at = pick_place_today(who);
            if (at != -1) {
                g_game.who = who;
                g_game.place = at;
                if (go) meet_scene();
                met = 1;
                break;
            }
        }
    }
    if (g_game.place == -1) {
        g_game.place = random_place();
        if (go && g_game.place != -1) {
            g_game.at_47142c = 3;
            g_game.at_471434 = g_game.place;
        }
    }
    return met;
}

// FUNCTION 0x426AA0
int love_chance(int love)
{
    if (love >= 90) return rand_next(2) % 100 < 80;
    if (love >= 80) return rand_next(2) % 100 < 50;
    if (love >= 70) return rand_next(2) % 100 < 20;
    return 0;
}

/* The scene in which today's someone is met: ten for each, 0 on Sundays, 1 or 2 otherwise. */
// FUNCTION 0x426B10
void meet_scene(void)
{
    int plan = g_game.plan[g_game.date.today], scene;

    g_game.at_47142c = 1;
    scene = g_game.who * 10;
    switch (g_game.who) {
    case 0:
        if (plan != 7) {
            if (love_chance(g_game.people[g_game.who].love)) scene++;
            else scene += 2;
        }
        break;
    case 1:
        if (plan != 7) {
            if (love_chance(g_game.people[g_game.who].love)) scene++;
            else scene += 2;
        }
        break;
    case 2:
        if (plan != 7) {
            if (love_chance(g_game.people[g_game.who].love)) scene++;
            else scene += 2;
        }
        break;
    case 3:
        if (g_game.flag[600] == 12 || g_game.flag[600] == 13 || g_game.flag[600] == 14 || g_game.flag[311] || g_game.flag[312] || g_game.flag[313]) {
            scene += 2;
        } else if (plan != 7) {
            if (love_chance(g_game.people[g_game.who].love)) scene++;
            else scene += 2;
        }
        break;
    case 4:
        if (g_game.flag[402]) {
            if (plan != 7) {
                if (love_chance(g_game.people[g_game.who].love)) scene++;
                else scene += 2;
            }
        } else {
            scene += 2;
        }
        break;
    case 5:
        if (plan != 7) {
            if (love_chance(g_game.people[g_game.who].love)) scene++;
            else scene += 2;
        }
        break;
    case 6:
        if (plan != 7) {
            if (rand_next(2) % 100 < 10) scene++;
            else scene += 2;
        }
        break;
    case 7:
        if (plan != 7) {
            if (rand_next(2) % 100 < 10) scene++;
            else scene += 2;
        }
        break;
    default:
        return;
    }
    g_game.at_471434 = scene;
}

/* The next day with this weekday, today not counted. */
// FUNCTION 0x426CF0
int day_next(int wday)
{
    if (wday <= g_game.date.wday) return g_game.date.today + wday - g_game.date.wday + 7;
    return g_game.date.today + wday - g_game.date.wday;
}

// FUNCTION 0x426D20
int day_next_week(int wday)
{
    return g_game.date.today + wday - g_game.date.wday + 7;
}

/* Is there a talk number n of a group to be had with someone? Every talk has its own condition:
 * dates, what is done that day, flags of the script, other talks already held. An empty
 * switch stands where a group has no talks; without it the bytes differ. */
// FUNCTION 0x426D40
int talk_ok(int who, int at, int kind, int group, int n)
{
    int ret = 0;
    int plan;
    int hide;

    plan = g_game.plan[g_game.date.today];
    if (g_game.people[who].seen[kind][group][n] == 0) {
        switch (who) {
        case 0:
            if (g_game.flag[4] && g_game.flag[909] + 2 >= g_game.date.today) break;
            switch (kind) {
            case 0:
                switch (group) {
                case 0:
                    switch (n) {
                    case 0: if (date_in(11, 1, 11, 26)) ret = 1; break;
                    case 1: if (plan == 3 || plan == 4) ret = 1; break;
                    }
                    break;
                case 1:
                    switch (n) {
                    case 0: if (g_game.flag[10] == 0) ret = 1; break;
                    case 1: if (g_game.flag[2] == 1 && g_game.flag[10] == 0) ret = 1; break;
                    case 2: if (g_game.flag[10] == 0) ret = 1; break;
                    }
                    break;
                case 2:
                    switch (n) {
                    case 0: if (plan == 7 && g_game.flag[10] == 1) ret = 1; break;
                    case 1: if (plan == 7 && g_game.flag[10] == 1) ret = 1; break;
                    }
                    break;
                }
                break;
            case 1:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    if (n == 0 && g_game.flag[4] == 1) ret = 1;
                    break;
                case 2:
                    if (n == 0 && plan == 6 && g_game.flag[11] == 0) ret = 1;
                    break;
                }
                break;
            case 2:
                switch (group) {
                case 0:
                    if (n == 0 && f_40c990(0, g_game.date.today + 1, 2, 0) && date_in(11, 1, 11, 27) && plan == 4) ret = 1;
                    break;
                case 1:
                    switch (n) {
                    case 0: if (date_in(11, 1, 12, 22)) ret = 1; break;
                    case 1: if (date_in(1, 2, 2, 28)) ret = 1; break;
                    }
                    break;
                case 2:
                    if (n == 0 && g_game.flag[10] == 1) ret = 1;
                    break;
                }
                break;
            case 3:
                switch (group) {
                case 0:
                    if (n == 0 && g_game.flag[10] == 0) ret = 1;
                    break;
                case 1:
                    if (n == 0 && g_game.flag[11] == 0) ret = 1;
                    break;
                case 2:
                    if (n == 0 && plan == 7 && g_game.flag[11] == 1) ret = 1;
                    break;
                }
                break;
            case 4:
                switch (group) {
                case 0:
                    if (n == 0 && f_40c990(0, day_next(0), 1, 0) && date_in(11, 1, 11, 21) && g_game.flag[631] == 1 && g_game.date.wday != 0) ret = 1;
                    break;
                case 1:
                    if (n == 0 && g_game.flag[10] == 0 && g_game.people[1].seen[4][1][0]) ret = 1;
                    break;
                case 2:
                    if (n == 0 && date_in(1, 2, 2, 28) && plan == 6 && at == 5 && g_game.flag[11] == 0) ret = 1;
                    break;
                }
                break;
            case 5:
                switch (group) {
                case 0:
                    switch (n) {
                    case 0: if (date_in(11, 1, 12, 31) && g_game.flag[201] == 1 && g_game.flag[3] == 1) ret = 1; break;
                    case 1: if (date_in(11, 1, 12, 31) && g_game.flag[202] && g_game.flag[2] == 1) ret = 1; break;
                    }
                    break;
                case 1:
                    if (n == 0 && g_game.flag[10] == 0 && g_game.flag[600] != 2) ret = 1;
                    break;
                case 2:
                    if (n == 0 && g_game.flag[10] == 1) ret = 1;
                    break;
                }
                break;
            case 6:
                switch (group) {
                case 0:
                    if (n == 0 && f_40c990(0, g_game.date.today + 1, 1, 0) && date_in(11, 1, 12, 31)) ret = 1;
                    break;
                case 1:
                    if (n == 0 && f_40c990(0, day_next(6), 1, 0) && date_in(11, 1, 12, 31) && g_game.date.wday != 5 && g_game.date.wday != 6 && g_game.at_471b84[5] >= 5 && g_game.flag[24] == 1) ret = 1;
                    break;
                case 2:
                    if (n == 0 && date_in(1, 2, 2, 28) && plan == 6 && at == 5 && g_game.flag[11] == 0) ret = 1;
                    break;
                }
                break;
            case 7:
                switch (group) {
                case 0:
                    if (n == 0 && g_game.flag[11] == 0) ret = 1;
                    break;
                case 1:
                    if (n == 0 && f_40c990(0, day_next(6), 1, 0) && date_in(11, 1, 12, 23) && g_game.date.wday != 6 && plan != 6 && g_game.people[0].seen[5][0][1]) ret = 1;
                    break;
                case 2:
                    switch (n) {
                    case 0: if (date_in(1, 2, 2, 28)) ret = 1; break;
                    case 1: if (plan == 7 && g_game.flag[11]) ret = 1; break;
                    }
                    break;
                }
                break;
            }
            break;
        case 1:
            if (date_in(12, 23, 12, 31)) break;
            switch (kind) {
            case 0:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    switch (n) {}
                    break;
                case 2:
                    if (n == 0 && g_game.flag[100]) ret = 1;
                    break;
                }
                break;
            case 1:
                switch (group) {
                case 0:
                    if (n == 0 && g_game.flag[100]) ret = 1;
                    break;
                case 1:
                    if (n == 0 && g_game.flag[100]) ret = 1;
                    break;
                case 2:
                    switch (n) {
                    case 0: if (g_game.flag[100]) ret = 1; break;
                    case 1: if (g_game.people[7].seen[6][0][0] && g_game.flag[100]) ret = 1; break;
                    }
                    break;
                }
                break;
            case 2:
                switch (group) {
                case 0:
                    switch (n) {
                    case 0: if (g_game.flag[100]) ret = 1; break;
                    case 1: if (g_game.flag[100]) ret = 1; break;
                    }
                    break;
                case 1:
                    if (n == 0 && (g_game.flag[303] == 1 || (g_game.flag[304] == 1 || (g_game.flag[3] == 1 || g_game.flag[406] == 2))) && g_game.flag[100]) ret = 1;
                    break;
                case 2:
                    if (n == 0 && g_game.flag[100]) ret = 1;
                    break;
                }
                break;
            case 3:
                switch (group) {
                case 0:
                    if (n == 0 && !f_40d260(3, 2, 0)) ret = 1;
                    break;
                case 1:
                    if (n == 0 && g_game.flag[100]) ret = 1;
                    break;
                case 2:
                    switch (n) {
                    case 0: if (g_game.flag[104] == 1 && g_game.flag[100]) ret = 1; break;
                    case 1: if (g_game.flag[110] == 1 && g_game.flag[100]) ret = 1; break;
                    }
                    break;
                }
                break;
            case 4:
                switch (group) {
                case 0:
                    switch (n) {
                    case 0: if (g_game.flag[100]) ret = 1; break;
                    case 1: if (g_game.flag[100]) ret = 1; break;
                    }
                    break;
                case 1:
                    if (n == 0 && g_game.people[1].seen[4][0][1] && g_game.flag[100]) ret = 1;
                    break;
                case 2:
                    if (n == 0 && g_game.flag[631] == 1 && g_game.flag[100]) ret = 1;
                    break;
                }
                break;
            case 5:
                switch (group) {
                case 0:
                    if (n == 0 && plan == 6 && g_game.flag[100]) ret = 1;
                    break;
                case 1:
                    switch (n) {
                    case 0: if (g_game.flag[100]) ret = 1; break;
                    case 1: if (plan == 6 && g_game.flag[202] == 1 && g_game.flag[100]) ret = 1; break;
                    }
                    break;
                case 2:
                    if (n == 0 && g_game.people[1].seen[5][1][0] && g_game.flag[100]) ret = 1;
                    break;
                }
                break;
            case 6:
                switch (group) {
                case 0:
                    if (n == 0 && g_game.flag[100]) ret = 1;
                    break;
                case 1:
                    switch (n) {
                    case 0: if (plan == 7 && g_game.flag[100]) ret = 1; break;
                    case 1: if (g_game.flag[100]) ret = 1; break;
                    }
                    break;
                case 2:
                    if (n == 0 && g_game.flag[110] == 1 && g_game.flag[100]) ret = 1;
                    break;
                }
                break;
            case 7:
                switch (group) {
                case 0:
                    if (n == 0 && plan == 6 && g_game.flag[100]) ret = 1;
                    break;
                case 1:
                    if (n == 0 && plan == 7 && g_game.flag[100]) ret = 1;
                    break;
                case 2:
                    switch (n) {
                    case 0: if ((g_game.flag[610] == 4 || g_game.flag[610] == 8) && g_game.flag[100]) ret = 1; break;
                    case 1: if (g_game.flag[610] != 4 && g_game.flag[610] != 8 && g_game.flag[100]) ret = 1; break;
                    }
                    break;
                }
                break;
            }
            break;
        case 2:
            switch (kind) {
            case 0:
                switch (group) {
                case 0:
                    switch (n) {
                    case 0: ret = 1; break;
                    case 1: if (g_game.flag[201] == 1 || g_game.flag[201] == 3) ret = 1; break;
                    case 2: ret = 1; break;
                    }
                    break;
                case 1:
                    switch (n) {
                    case 0: if (plan == 3) ret = 1; break;
                    case 1: ret = 1; break;
                    }
                    break;
                case 2:
                    if (n == 0 && plan == 3 && (g_game.place == 9 || g_game.place == 11)) ret = 1;
                    break;
                }
                break;
            case 1:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    switch (n) {
                    case 0: ret = 1; break;
                    case 1: ret = 1; break;
                    }
                    break;
                case 2:
                    if (n == 0 && g_game.at_471b84[6] >= 5) ret = 1;
                    break;
                }
                break;
            case 2:
                switch (group) {
                case 0:
                    if (n == 0 && g_game.flag[200] == 1 && date_in(11, 1, 12, 24)) ret = 1;
                    break;
                case 1:
                    if (n == 0) ret = 1;
                    break;
                case 2:
                    if (n == 0) ret = 1;
                    break;
                }
                break;
            case 3:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    switch (n) {}
                    break;
                case 2:
                    if (n == 0 && g_game.flag[208] == 1) ret = 1;
                    break;
                }
                break;
            case 4:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    if (n == 0) ret = 1;
                    break;
                case 2:
                    if (n == 0) ret = 1;
                    break;
                }
                break;
            case 5:
                switch (group) {
                case 0:
                    switch (n) {
                    case 0: if (date_in(11, 1, 11, 28)) ret = 1; break;
                    case 1: ret = 1; break;
                    }
                    break;
                case 1:
                    if (n == 0 && f_40c990(2, day_next_week(3), 1, 0) && g_game.flag[202] == 1) ret = 1;
                    break;
                case 2:
                    if (n == 0 && g_game.flag[203] == 2) ret = 1;
                    break;
                }
                break;
            case 6:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    switch (n) {}
                    break;
                case 2:
                    if (n == 0) ret = 1;
                    break;
                }
                break;
            case 7:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    if (n == 0) ret = 1;
                    break;
                case 2:
                    if (n == 0 && date_in(12, 27, 2, 28) && plan == 3) ret = 1;
                    break;
                }
                break;
            }
            break;
        case 3:
            if (date_in(11, 28, 12, 21)) break;
            if (g_game.flag[314]) break;
            if (g_game.flag[600] == 12 || g_game.flag[600] == 13 || g_game.flag[600] == 14) hide = 1;
            else hide = 0;
            switch (kind) {
            case 0:
                switch (group) {
                case 0:
                    switch (n) {
                    case 0: if (hide == 0) ret = 1; break;
                    case 1: if (hide == 0 && f_40c990(3, day_next_week(6), 1, 0)) ret = 1; break;
                    }
                    break;
                case 1:
                    switch (n) {
                    case 0: if (hide == 0 && (g_game.flag[301] == 1 || g_game.flag[303] == 1 || g_game.flag[304] == 1 || g_game.flag[3] == 1 || g_game.flag[406] == 2)) ret = 1; break;
                    case 1: if (hide == 0 && g_game.flag[310] && g_game.flag[310] != 1) ret = 1; break;
                    case 2: if (hide == 0 && g_game.flag[310] == 1) ret = 1; break;
                    }
                    break;
                case 2:
                    switch (n) {
                    case 0: if (hide == 0 && plan == 3) ret = 1; break;
                    case 1: if (hide == 1 && g_game.flag[600] == 14) ret = 1; break;
                    }
                    break;
                }
                break;
            case 1:
                switch (group) {
                case 0:
                    if (n == 0 && hide == 0) ret = 1;
                    break;
                case 1:
                    if (n == 0 && hide == 0 && (g_game.flag[303] == 1 || g_game.flag[304] == 1 || g_game.flag[3] == 1 || g_game.flag[406] == 2)) ret = 1;
                    break;
                case 2:
                    if (n == 0 && hide == 1 && g_game.flag[310] == 3) ret = 1;
                    break;
                }
                break;
            case 2:
                switch (group) {
                case 0:
                    switch (n) {
                    case 0: if (hide == 0) ret = 1; break;
                    case 1: if (hide == 0) ret = 1; break;
                    case 2: if (hide == 0) ret = 1; break;
                    }
                    break;
                case 1:
                    switch (n) {
                    case 0: if (hide == 0) ret = 1; break;
                    case 1: if (hide == 0 && g_game.flag[301] == 1 && g_game.flag[304] == 0) ret = 1; break;
                    }
                    break;
                case 2:
                    if (n == 0 && hide == 1 && g_game.flag[600] == 14) ret = 1;
                    break;
                }
                break;
            case 3:
                switch (group) {
                case 0:
                    switch (n) {
                    case 0: if (hide == 0 && g_game.flag[304] == 0) ret = 1; break;
                    case 1: if (hide == 0 && g_game.flag[300] == 1 && g_game.flag[905] + 3 < g_game.date.today && date_in(11, 1, 12, 1)) ret = 1; break;
                    }
                    break;
                case 1:
                    if (n == 0 && hide == 0 && g_game.flag[304] == 0) ret = 1;
                    break;
                case 2:
                    if (n == 0 && hide == 1 && g_game.flag[600] == 14) ret = 1;
                    break;
                }
                break;
            case 4:
                switch (group) {
                case 0:
                    if (n == 0 && hide == 0) ret = 1;
                    break;
                case 1:
                    switch (n) {
                    case 0: if (hide == 0 && (g_game.flag[303] == 1 || g_game.flag[304] == 1 || g_game.flag[3] == 1 || g_game.flag[406] == 2)) ret = 1; break;
                    case 1: if (hide == 0 && g_game.people[7].seen[4][0][0]) ret = 1; break;
                    }
                    break;
                case 2:
                    switch (n) {
                    case 0: if (hide == 0) ret = 1; break;
                    case 1: if (hide == 1 && g_game.flag[600] == 14) ret = 1; break;
                    }
                    break;
                }
                break;
            case 5:
                switch (group) {
                case 0:
                    if (n == 0 && hide == 0) ret = 1;
                    break;
                case 1:
                    switch (n) {}
                    break;
                case 2:
                    switch (n) {
                    case 0: if (hide == 0 && f_40c990(3, day_next(0), 1, 0)) ret = 1; break;
                    case 1: if (hide == 1 && g_game.flag[600] == 14) ret = 1; break;
                    }
                    break;
                }
                break;
            case 6:
                switch (group) {
                case 0:
                    if (n == 0 && hide == 0) ret = 1;
                    break;
                case 1:
                    switch (n) {}
                    break;
                case 2:
                    if (n == 0 && hide == 0 && f_40c990(3, day_next_week(6), 1, 0)) ret = 1;
                    break;
                }
                break;
            case 7:
                switch (group) {
                case 0:
                    switch (n) {
                    case 0: if (hide == 0) ret = 1; break;
                    case 1: if (hide == 0) ret = 1; break;
                    }
                    break;
                case 1:
                    if (n == 0 && hide == 0 && (plan == 3 || plan == 4)) ret = 1;
                    break;
                case 2:
                    switch (n) {
                    case 0: if (hide == 0 && (plan == 3 || plan == 4)) ret = 1; break;
                    case 1: if (hide == 1 && g_game.flag[600] == 14) ret = 1; break;
                    }
                    break;
                }
                break;
            }
            break;
        case 4:
            switch (kind) {
            case 0:
                switch (group) {
                case 0:
                    if (n == 0 && g_game.flag[600] != 15) ret = 1;
                    break;
                case 1:
                    if (n == 0) ret = 1;
                    break;
                case 2:
                    switch (n) {
                    case 0: if (g_game.flag[409] == 0 && g_game.flag[600] != 15) ret = 1; break;
                    case 1: if (g_game.flag[600] == 15) ret = 1; break;
                    }
                    break;
                }
                break;
            case 1:
                switch (group) {
                case 0:
                    switch (n) {
                    case 0: ret = 1; break;
                    case 1: ret = 1; break;
                    }
                    break;
                case 1:
                    switch (n) {
                    case 0: if (g_game.flag[100] && g_game.people[4].seen[1][0][0]) ret = 1; break;
                    case 1: ret = 1; break;
                    case 2: ret = 1; break;
                    }
                    break;
                case 2:
                    if (n == 0 && g_game.people[1].seen[5][1][0]) ret = 1;
                    break;
                }
                break;
            case 2:
                switch (group) {
                case 0:
                    switch (n) {
                    case 0: ret = 1; break;
                    case 1: if (g_game.flag[600] != 15) ret = 1; break;
                    }
                    break;
                case 1:
                    switch (n) {
                    case 0: if (g_game.plan[day_next(5)] == 5 && g_game.flag[406] == 2) ret = 1; break;
                    case 1: if (g_game.flag[406] == 1) ret = 1; break;
                    }
                    break;
                case 2:
                    if (n == 0 && g_game.flag[410] == 1 && g_game.flag[416] == 0) ret = 1;
                    break;
                }
                break;
            case 3:
                switch (group) {
                case 0:
                    switch (n) {
                    case 0: if (g_game.flag[404] == 0) ret = 1; break;
                    case 1: if (g_game.flag[403] == 1 || g_game.flag[404] == 1) ret = 1; break;
                    }
                    break;
                case 1:
                    switch (n) {
                    case 0: if (g_game.flag[403] == 1 || g_game.flag[404] == 1) ret = 1; break;
                    case 1: if (g_game.flag[405] == 1) ret = 1; break;
                    }
                    break;
                case 2:
                    switch (n) {
                    case 0: if (g_game.flag[408] == 1) ret = 1; break;
                    case 1: if (g_game.flag[600] != 15) ret = 1; break;
                    case 2: if (g_game.flag[415] == 1) ret = 1; break;
                    }
                    break;
                }
                break;
            case 4:
                switch (group) {
                case 0:
                    switch (n) {
                    case 0: if (g_game.flag[401] == 1) ret = 1; break;
                    case 1: ret = 1; break;
                    }
                    break;
                case 1:
                    if (n == 0 && !date_in(2, 7, 2, 14) && f_40c990(4, day_next(6), 1, 0) && g_game.people[4].seen[4][0][1]) ret = 1;
                    break;
                case 2:
                    if (n == 0) ret = 1;
                    break;
                }
                break;
            case 5:
                switch (group) {
                case 0:
                    switch (n) {
                    case 0: ret = 1; break;
                    case 1: ret = 1; break;
                    }
                    break;
                case 1:
                    switch (n) {
                    case 0: ret = 1; break;
                    case 1: if (g_game.flag[406]) ret = 1; break;
                    }
                    break;
                case 2:
                    switch (n) {
                    case 0: if (g_game.flag[410] == 1 && g_game.flag[412] == 1) ret = 1; break;
                    case 1: if (g_game.flag[600] == 15) ret = 1; break;
                    }
                    break;
                }
                break;
            case 6:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    switch (n) {
                    case 0: ret = 1; break;
                    case 1: ret = 1; break;
                    }
                    break;
                case 2:
                    if (n == 0 && g_game.flag[621] == 1) ret = 1;
                    break;
                }
                break;
            case 7:
                switch (group) {
                case 0:
                    switch (n) {
                    case 0: if (date_in(11, 1, 12, 23)) ret = 1; break;
                    case 1: ret = 1; break;
                    }
                    break;
                case 1:
                    switch (n) {}
                    break;
                case 2:
                    if (n == 0 && g_game.flag[621] == 1) ret = 1;
                    break;
                }
                break;
            }
            break;
        case 5:
            switch (kind) {
            case 0:
                switch (group) {
                case 0:
                    switch (n) {
                    case 0: ret = 1; break;
                    case 1: if (g_game.flag[4] == 0) ret = 1; break;
                    case 2: ret = 1; break;
                    }
                    break;
                case 1:
                    switch (n) {
                    case 0: if (date_in(11, 1, 12, 31) && g_game.flag[4] == 1) ret = 1; break;
                    case 1: ret = 1; break;
                    }
                    break;
                case 2:
                    if (n == 0 && plan == 7) ret = 1;
                    break;
                }
                break;
            case 1:
                switch (group) {
                case 0:
                    switch (n) {
                    case 0: ret = 1; break;
                    case 1: ret = 1; break;
                    }
                    break;
                case 1:
                    switch (n) {
                    case 0: if (g_game.flag[4] == 1) ret = 1; break;
                    case 1: if (f_40c990(5, day_next(0), 1, 0) && g_game.flag[4] == 1) ret = 1; break;
                    }
                    break;
                case 2:
                    if (n == 0) ret = 1;
                    break;
                }
                break;
            case 2:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    if (n == 0 && g_game.flag[4] == 1) ret = 1;
                    break;
                case 2:
                    if (n == 0) ret = 1;
                    break;
                }
                break;
            case 3:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    switch (n) {}
                    break;
                case 2:
                    if (n == 0 && (g_game.flag[600] == 16 || g_game.flag[600] == 17)) ret = 1;
                    break;
                }
                break;
            case 4:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    if (n == 0) ret = 1;
                    break;
                case 2:
                    if (n == 0 && plan == 6 && g_game.flag[5] == 1) ret = 1;
                    break;
                }
                break;
            case 5:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    switch (n) {}
                    break;
                case 2:
                    if (n == 0 && g_game.people[5].seen[5][0][0]) ret = 1;
                    break;
                }
                break;
            case 6:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    switch (n) {}
                    break;
                case 2:
                    if (n == 0 && g_game.flag[4] == 1) ret = 1;
                    break;
                }
                break;
            case 7:
                switch (group) {
                case 0:
                    if (n == 0 && date_in(11, 1, 12, 23)) ret = 1;
                    break;
                case 1:
                    if (n == 0) ret = 1;
                    break;
                case 2:
                    if (n == 0) ret = 1;
                    break;
                }
                break;
            }
            break;
        case 6:
            switch (kind) {
            case 0:
                switch (group) {
                case 0:
                    switch (n) {
                    case 0: if (date_in(11, 1, 12, 23)) ret = 1; break;
                    case 1: ret = 1; break;
                    }
                    break;
                case 1:
                    switch (n) {
                    case 0: ret = 1; break;
                    case 1: if (g_game.flag[406]) ret = 1; break;
                    }
                    break;
                case 2:
                    if (n == 0) ret = 1;
                    break;
                }
                break;
            case 1:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    switch (n) {
                    case 0: ret = 1; break;
                    case 1: ret = 1; break;
                    }
                    break;
                case 2:
                    if (n == 0) ret = 1;
                    break;
                }
                break;
            case 2:
                switch (group) {
                case 0:
                    switch (n) {
                    case 0: ret = 1; break;
                    case 1: ret = 1; break;
                    }
                    break;
                case 1:
                    switch (n) {
                    case 0: if (g_game.flag[303] == 1) ret = 1; break;
                    case 1: ret = 1; break;
                    }
                    break;
                case 2:
                    if (n == 0 && g_game.flag[206]) ret = 1;
                    break;
                }
                break;
            case 3:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    switch (n) {}
                    break;
                case 2:
                    if (n == 0) ret = 1;
                    break;
                }
                break;
            case 4:
                switch (group) {
                case 0:
                    if (n == 0 && f_40c990(6, g_game.date.today + 3, 1, 0)) ret = 1;
                    break;
                case 1:
                    if (n == 0 && g_game.people[6].seen[4][0][0] == 2) ret = 1;
                    break;
                case 2:
                    switch (n) {}
                    break;
                }
                break;
            case 5:
                switch (group) {
                case 0:
                    switch (n) {
                    case 0: ret = 1; break;
                    case 1: if (g_game.flag[202]) ret = 1; break;
                    }
                    break;
                case 1:
                    switch (n) {}
                    break;
                case 2:
                    if (n == 0) ret = 1;
                    break;
                }
                break;
            case 6:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    switch (n) {}
                    break;
                case 2:
                    if (n == 0) ret = 1;
                    break;
                }
                break;
            case 7:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    if (n == 0) ret = 1;
                    break;
                case 2:
                    if (n == 0 && g_game.flag[206] == 1) ret = 1;
                    break;
                }
                break;
            }
            break;
        case 7:
            switch (kind) {
            case 0:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    if (n == 0) ret = 1;
                    break;
                case 2:
                    if (n == 0) ret = 1;
                    break;
                }
                break;
            case 1:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    if (n == 0) ret = 1;
                    break;
                case 2:
                    switch (n) {
                    case 0: if (g_game.people[5].seen[5][2][0]) ret = 1; break;
                    case 1: if (g_game.flag[11] == 0) ret = 1; break;
                    }
                    break;
                }
                break;
            case 2:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    if (n == 0) ret = 1;
                    break;
                case 2:
                    if (n == 0) ret = 1;
                    break;
                }
                break;
            case 3:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    if (n == 0) ret = 1;
                    break;
                case 2:
                    if (n == 0) ret = 1;
                    break;
                }
                break;
            case 4:
                switch (group) {
                case 0:
                    if (n == 0 && plan == 6) ret = 1;
                    break;
                case 1:
                    if (n == 0) ret = 1;
                    break;
                case 2:
                    if (n == 0) ret = 1;
                    break;
                }
                break;
            case 5:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    if (n == 0) ret = 1;
                    break;
                case 2:
                    if (n == 0 && g_game.people[7].seen[1][1][0]) ret = 1;
                    break;
                }
                break;
            case 6:
                switch (group) {
                case 0:
                    if (n == 0) ret = 1;
                    break;
                case 1:
                    switch (n) {
                    case 0: if (g_game.people[7].seen[6][1][1] == 0) ret = 1; break;
                    case 1: if (g_game.people[1].seen[6][1][0] && g_game.people[7].seen[6][1][0] == 0) ret = 1; break;
                    }
                    break;
                case 2:
                    if (n == 0) ret = 1;
                    break;
                }
                break;
            case 7:
                switch (group) {
                case 0:
                    switch (n) {
                    case 0: ret = 1; break;
                    case 1: ret = 1; break;
                    }
                    break;
                case 1:
                    if (n == 0) ret = 1;
                    break;
                case 2:
                    if (n == 0) ret = 1;
                    break;
                }
                break;
            }
            break;
        }
    }
    return ret;
}

/* How many talks there are to be had with someone at a place. */
// FUNCTION 0x428770
int talk_count(int who, int at)
{
    int i, k, n, count = 0;

    for (i = 0; i < 8; i++) {
        for (k = 0; k < g_game.talks[i]; k++) {
            for (n = 0; n < g_talk_n[who][i][k]; n++) {
                if (talk_ok(who, at, i, k, n)) count++;
            }
        }
    }
    return count;
}
