/* The calendar, how much one is liked, and the choice of the next scene.
 * A scene is a pair: g_game.scene_kind (10 and up: one for each who can be met, 16, 17: others)
 * and g_game.scene, its number. Each function scene_KK_NN below asks whether that scene is due. */
#include "wa.h"
#include "game.h"
#include "day.h"
#include "frame.h"

// SYMBOL 0x438BE0 nothing
// SYMBOL 0x404DC0 view_change
// SYMBOL 0x418870 choice_add
// SYMBOL 0x419150 choice_run_log
// SYMBOL 0x423470 state_next_day
// SYMBOL 0x4239D0 karma_add
// SYMBOL 0x423A50 state_reload
// SYMBOL 0x440168 g_love_reward
// SYMBOL 0x440298 g_promise_who
// SYMBOL 0x440338 g_days_no_promise
// SYMBOL 0x440348 g_days_promise_once
// SYMBOL 0x440388 g_love_steps
// SYMBOL 0x44B0C0 g_talk_steps
// SYMBOL 0x44BD48 g_week_notes

void nothing(void);
void view_change(int, int, int, int, int);
int choice_add(int, ADDR);
int choice_run_log(int);
void state_next_day(void);
void karma_add(int);
void state_reload(void);
extern int g_love_reward[];
extern int g_promise_who[];
extern int g_days_no_promise[];
extern int g_days_promise_once[];
extern int g_love_steps[];
extern ADDR g_week_notes[];
extern int g_day_mday[];
extern int g_day_month[];
extern int g_day_wday[];
extern int g_talk_steps[][3][3];

void days_take(int who, int day, int n);
void scene_10_00(void);
void scene_10_01(void);
void scene_10_02(void);
void scene_10_03(void);
void scene_10_04(void);
void scene_10_05(void);
void scene_10_06(void);
void scene_10_07(void);
void scene_10_08(void);
void scene_10_09(void);
void scene_10_10(void);
void scene_10_11(void);
void scene_10_12(void);
void scene_10_14(void);
void scene_10_15(void);
void scene_10_16(void);
void scene_10_17(void);
void scene_10_18(void);
void scene_10_19(void);
void scene_10_20(void);
void scene_10_21(void);
void scene_10_22(void);
void scene_10_23(void);
void scene_10_24(void);
void scene_10_25(void);
void scene_10_26(void);
void scene_10_28(void);
void scene_11_00(void);
void scene_11_01(void);
void scene_11_02(void);
void scene_11_03(void);
void scene_11_04(void);
void scene_11_05(void);
void scene_11_06(void);
void scene_11_07(void);
void scene_11_08(void);
void scene_11_09(void);
void scene_11_10(void);
void scene_11_12(void);
void scene_11_13(void);
void scene_11_14(void);
void scene_11_15(void);
void scene_11_16(void);
void scene_11_17(void);
void scene_11_18(void);
void scene_11_19(void);
void scene_12_00(void);
void scene_12_01(void);
void scene_12_02(void);
void scene_12_03(void);
void scene_12_04(void);
void scene_12_05(void);
void scene_12_06(void);
void scene_12_07(void);
void scene_12_08(void);
void scene_12_09(void);
void scene_12_10(void);
void scene_12_11(void);
void scene_12_12(void);
void scene_12_13(void);
void scene_12_14(void);
void scene_12_15(void);
void scene_12_16(void);
void scene_12_17(void);
void scene_13_00(void);
void scene_13_01(void);
void scene_13_02(void);
void scene_13_03(void);
void scene_13_04(void);
void scene_13_05(void);
void scene_13_06(void);
void scene_13_07(void);
void scene_13_09(void);
void scene_13_10(void);
void scene_13_11(void);
void scene_13_12(void);
void scene_13_13(void);
void scene_13_14(void);
void scene_13_16(void);
void scene_13_17(void);
void scene_13_18(void);
void scene_13_19(void);
void scene_13_20(void);
void scene_13_21(void);
void scene_13_22(void);
void scene_13_23(void);
void scene_13_24(void);
void scene_14_00(void);
void scene_14_01(void);
void scene_14_02(void);
void scene_14_03(void);
void scene_14_05(void);
void scene_14_06(void);
void scene_14_07(void);
void scene_14_08(void);
void scene_14_09(void);
void scene_14_10(void);
void scene_14_11(void);
void scene_14_12(void);
void scene_14_13(void);
void scene_14_14(void);
void scene_14_15(void);
void scene_14_16(void);
void scene_14_17(void);
void scene_14_18(void);
void scene_14_19(void);
void scene_14_20(void);
void scene_14_21(void);
void scene_14_22(void);
void scene_14_23(void);
void scene_14_03b(void);
void scene_15_01(void);
void scene_15_02(void);
void scene_15_03(void);
void scene_15_06(void);
void scene_15_07(void);
void scene_15_08(void);
void scene_15_09(void);
void scene_15_10(void);
void scene_15_11(void);
void scene_15_13(void);
void scene_15_14(void);
void scene_15_15(void);
void scene_16_00(void);
void scene_16_10(void);
void scene_16_22(void);
void scene_16_31(void);
void scene_16_32(void);
void scene_16_40(void);
void scene_16_48(void);
void scene_16_50(void);
void scene_16_60(void);
void scene_16_61(void);
void scene_16_62(void);
void scene_16_63(void);
void scene_16_64(void);
void scene_16_65(void);
void scene_16_66(void);

// FUNCTION 0x40C650
void date_add(int days)
{
    g_game.date.today += days;
    if (g_game.date.today >= 120) g_game.date.today = 119;
    g_game.date.month = g_day_month[g_game.date.today];
    g_game.date.wday = g_day_wday[g_game.date.today];
    g_game.date.mday = g_day_mday[g_game.date.today];
    state_next_day();
}

// FUNCTION 0x40C6A0
void date_set(int day)
{
    g_game.date.today = day;
    if (g_game.date.today >= 120) g_game.date.today = 119;
    g_game.date.month = g_day_month[g_game.date.today];
    g_game.date.wday = g_day_wday[g_game.date.today];
    g_game.date.mday = g_day_mday[g_game.date.today];
    state_reload();
}

// FUNCTION 0x40C6F0
void talks_open(void)
{
    int i, k, n;

    for (i = 0; i < 8; i++) {
        n = 0;
        for (k = 0; k < 3; k++) {
            if (g_game.exp[i] < g_talk_steps[i][g_game.type][k]) break;
            n++;
        }
        g_game.talks[i] = n;
    }
}

// FUNCTION 0x40C740
void exp_add(int kind)
{
    if (g_game.exp[kind] < 99) g_game.exp[kind]++;
    talks_open();
}

// FUNCTION 0x40C760
void love_reward(int a1, int a2)
{
    g_game.people[a1].love = g_game.people[a1].love + g_love_reward[a2 + a1 * 8];
    if (a1) {
        karma_add(1);
        if (a2 == 3) karma_add(1);
    }
}

// FUNCTION 0x40C7B0
void lies_add(int a1)
{
    g_game.lies += a1;
    if (g_game.lies > 99) g_game.lies = 99;
}

// FUNCTION 0x40C7D0
void lies_sub(int a1)
{
    g_game.lies -= a1;
    if (g_game.lies < 0) g_game.lies = 0;
}

// FUNCTION 0x40C7F0
void love_add(int a1, int a2)
{
    g_game.people[a1].love += a2;
    if (g_game.people[a1].love > 99) g_game.people[a1].love = 99;
}

// FUNCTION 0x40C830
void love_sub(int a1, int a2)
{
    g_game.people[a1].love -= a2;
    if (g_game.people[a1].love < 0) g_game.people[a1].love = 0;
}

// FUNCTION 0x40C860
void love_add_type(int a1, int a2, int a3, int a4)
{
    switch (g_game.type) {
    case 2:
        g_game.people[a1].love += a4;
        break;
    case 1:
        g_game.people[a1].love += a3;
        break;
    case 0:
        g_game.people[a1].love += a2;
        break;
    }
    if (g_game.people[a1].love > 99) g_game.people[a1].love = 99;
}

// FUNCTION 0x40C8D0
void love_sub_type(int a1, int a2, int a3, int a4)
{
    switch (g_game.type) {
    case 2:
        g_game.people[a1].love -= a4;
        break;
    case 1:
        g_game.people[a1].love -= a3;
        break;
    case 0:
        g_game.people[a1].love -= a2;
        break;
    }
    if (g_game.people[a1].love < 0) g_game.people[a1].love = 0;
}

// FUNCTION 0x40C940
int karma_chance(void)
{
    int n, m;

    if (g_game.lies <= 0) n = g_game.karma - 50;
    else n = g_game.karma;
    m = (100 - n) * 10;
    if (m < 200) m = 200;
    return (int)(rand_next(2) % 1000) >= m;
}

/* Whether n days from day on are free, for someone or (who -1) for everyone;
 * how: 0: nothing at all is planned, otherwise only no day that is taken (2) */
// FUNCTION 0x40C990
int is_free(int who, int day, int n, int how)
{
    int k, i, ok;

    ok = 1;
    if (who != -1) {
        if (how == 0) {
            for (k = 0; k < n; k++) {
                if (day + k >= 120) {
                    ok = 0;
                    break;
                }
                if (g_game.people[who].day[day + k] != 0) {
                    ok = 0;
                    break;
                }
            }
        } else {
            for (k = 0; k < n; k++) {
                if (day + k >= 120) {
                    ok = 0;
                    break;
                }
                if (g_game.people[who].day[day + k] == 2) {
                    ok = 0;
                    break;
                }
            }
        }
        return ok;
    }
    for (i = 0; i < 8; i++) {
        if (how == 0) {
            for (k = 0; k < n; k++) {
                if (day + k >= 120) {
                    ok = 0;
                    break;
                }
                if (g_game.people[i].day[day + k] != 0) {
                    ok = 0;
                    break;
                }
            }
        } else {
            for (k = 0; k < n; k++) {
                if (day + k >= 120) {
                    ok = 0;
                    break;
                }
                if (g_game.people[i].day[day + k] == 2) {
                    ok = 0;
                    break;
                }
            }
        }
        if (ok == 0)
            break;
    }
    return ok;
}

// FUNCTION 0x40CAA0
int promise_make(int who, int n, int kind, int day, int days)
{
    int old, now, ok = 1;

    now = n + 9;
    old = g_game.plan[day];
    if (old >= 9) {
        choice_add(0, g_week_notes[old - 9]);
        choice_add(1, "{s\227\134\222\350\202\360\225\317\215\130\202\267\202\351e}");
        choice_add(2, "{s\202\342\202\301\202\317\202\350\201\101\202\342\202\337\202\351e}");
        wait_ms(400, 0);
        sound_play(6, 0);
        ok = choice_run_log(0) == 0;
    }
    if (ok) {
        if (old >= 9) {
            g_game.promise_state[old - 9] = 2;
            g_game.broken_how[old - 9] = kind;
        }
        g_game.promise_state[n] = 1;
        g_game.days[n] = day;
        g_game.plan[day] = now;
        days_take(who, day, days);
    }
    return ok;
}

// FUNCTION 0x40CB80
int plan_set(int a1, int a2, int a3)
{
    int m, n;

    n = g_game.plan[a3];
    m = 1;
    if (n >= 9) {
        choice_add(0, g_week_notes[n - 9]);
        choice_add(m, "{s\227\134\222\350\202\360\225\317\215\130\202\267\202\351e}");
        choice_add(2, "{s\202\342\202\301\202\317\202\350\201\101\202\342\202\337\202\351e}");
        wait_ms(400, 0);
        sound_play(6, 0);
        if (choice_run_log(0)) m = 0;
    }
    if (m) {
        if (n >= 9) {
            g_game.promise_state[n - 9] = 2;
            g_game.broken_how[n - 9] = a2;
        }
        g_game.plan[a3] = a1;
    }
    return m;
}

// FUNCTION 0x40CC30
void days_take(int who, int day, int n)
{
    int i;

    if (who != -1) {
        for (i = 0; i < n; i++) g_game.people[who].day[day + i] = 1;
        g_game.people[who].day[day] = 2;
    } else {
        for (who = 0; who < 8; who++) {
            for (i = 0; i < n; i++) g_game.people[who].day[day + i] = 1;
            g_game.people[who].day[day] = 2;
        }
    }
}

// FUNCTION 0x40CCD0
void stage_open(int a1, int a2, int a3, int a4)
{
    if (g_game.view_id != a1 && g_game.view_id) view_change(0, a2, 0, 2, 0);
    if (g_game.music != -1 && g_game.music != a4) {
        cd_stop(g_hwnd, 1);
        g_game.music = -1;
    }
    if (g_game.music != a4 && a4 != -1) {
        cd_play(g_hwnd, a4, 0, 0, 1, 1);
        g_game.music = a4;
    }
    if (g_game.view_id != a1) view_change(a1, 1, a3, 2, 0);
}

// FUNCTION 0x40CD70
void stage_close(int a1, int a2, int a3)
{
    if (g_game.view_id != a1 && g_game.view_id) view_change(0, a2, 1, 2, 0);
    if (g_game.music != -1 && g_game.music != a3) {
        cd_stop(g_hwnd, 1);
        g_game.music = -1;
    }
}

// FUNCTION 0x40CDD0
void promises_find(void)
{
    int i, j, k;

    for (i = 0; i < 8; i++) g_game.people[i].promise = -1;
    for (i = 0; i < 40; i++) {
        for (j = 0; j < 3; j++) {
            if (i == g_days_no_promise[j]) break;
        }
        for (k = 0; k < 15; k++) {
            if (i == g_days_promise_once[k] && g_game.days[i] < g_game.date.today) break;
        }
        if (j == 3 && k == 15) {
            switch (g_game.promise_state[i]) {
            case 2:
                g_game.people[g_promise_who[i]].promise = i;
                break;
            case 5:
                g_game.people[g_promise_who[i]].promise = i;
                break;
            }
        }
    }
}

// FUNCTION 0x40CE90
void promise_of_day(int a1)
{
    int i;

    g_game.promise_now = -1;
    for (i = 0; i < 40; i++) {
        if (g_promise_who[i] == 0 && g_game.promise_state[i] == 1 && g_game.days[i] == a1) {
            g_game.promise_now = i;
            return;
        }
    }
}

// FUNCTION 0x40CEE0
void scene_find_1(void)
{
    g_game.scene_kind = -1;
    scene_16_50();
    scene_16_00();
    scene_14_21();
}

// FUNCTION 0x40CF00
void scene_find_2(void)
{
    g_game.scene_kind = -1;
    scene_10_01();
    scene_10_03();
    scene_10_21();
    scene_10_22();
    scene_10_23();
    scene_10_24();
    scene_10_25();
    scene_10_26();
    scene_11_04();
    scene_11_06();
    scene_12_02();
    scene_12_14();
    scene_13_02();
    scene_13_10();
    scene_13_20();
    scene_13_21();
    scene_13_22();
    scene_13_23();
    scene_14_06();
    scene_14_10();
    scene_14_18();
    scene_14_19();
    scene_15_11();
    nothing();
    scene_16_31();
    scene_11_16();
    scene_12_15();
    scene_14_20();
}

// FUNCTION 0x40CFA0
void scene_find_3(void)
{
    g_game.scene_kind = -1;
    scene_12_11();
    scene_13_17();
    scene_11_10();
    scene_11_18();
    scene_12_05();
    scene_12_06();
    scene_12_08();
    scene_12_17();
    scene_14_22();
}

// FUNCTION 0x40CFE0
void scene_find_4(void)
{
    g_game.scene_kind = -1;
    scene_10_18();
    scene_11_13();
    scene_11_14();
    scene_11_15();
    scene_15_15();
    scene_14_03b();
    scene_14_08();
    scene_14_07();
    scene_14_05();
    scene_14_00();
    scene_14_01();
    scene_14_02();
    scene_14_03();
    nothing();
    scene_15_08();
    scene_15_09();
    scene_15_02();
    scene_15_06();
    nothing();
    scene_10_09();
    scene_12_09();
    scene_12_07();
    scene_13_03();
    scene_13_04();
    scene_16_65();
    scene_16_66();
    scene_12_04();
    scene_12_00();
    scene_12_03();
    scene_13_11();
    scene_13_13();
    scene_13_00();
    scene_13_01();
    scene_10_11();
    scene_10_05();
    scene_11_00();
    scene_11_01();
    scene_11_02();
    scene_14_14();
    scene_13_07();
    scene_10_07();
    scene_10_16();
    scene_10_14();
    scene_10_17();
    scene_14_12();
    scene_10_08();
    scene_10_10();
    scene_11_07();
    scene_15_01();
    scene_15_03();
    scene_15_07();
    nothing();
    scene_13_06();
    scene_13_05();
    scene_16_60();
    scene_16_61();
    scene_16_62();
    scene_16_63();
    scene_16_64();
}

// FUNCTION 0x40D120
void scene_find_5(int a1)
{
    g_game.scene_kind = -1;
    scene_16_22();
    if (date_is(12, 29) == 0 || g_game.flag[600] != 15) {
        scene_16_10();
        scene_10_12();
        scene_11_09();
        scene_14_16();
        scene_15_10();
        scene_10_15();
        scene_10_04();
        scene_10_06();
        scene_12_10();
        scene_13_16();
        scene_13_12();
        scene_13_14();
        nothing();
        scene_14_09();
        if (a1 == 2) {
            scene_16_48();
            scene_16_40();
        }
        scene_10_19();
        scene_10_20();
        scene_11_12();
        scene_12_12();
        scene_12_13();
        scene_13_18();
        scene_13_24();
        scene_14_11();
        scene_14_17();
        scene_14_23();
        scene_15_14();
        scene_16_32();
        scene_10_28();
        scene_13_09();
        nothing();
        scene_13_19();
        scene_14_13();
        scene_14_15();
        scene_10_00();
        scene_12_01();
        scene_10_02();
        scene_11_08();
        scene_11_03();
        scene_11_19();
        scene_11_05();
        scene_11_17();
        scene_12_16();
        scene_15_13();
        return;
    }
}

// FUNCTION 0x40D230
int promise_today(int a1)
{
    if (g_game.promise_state[a1] != 1 || g_game.days[a1] != g_game.date.today) return 0;
    return 1;
}

// FUNCTION 0x40D260
int love_over(int a1, int a2, int a3)
{
    return (g_game.people[a1].love >= g_love_steps[a2] + a3);
}

// FUNCTION 0x40D2A0
int love_over_906(void)
{
    switch (g_game.flag[906]) {
    case 0:
        if (g_game.people[0].love >= g_love_steps[1]) return 1;
        break;
    case 1:
        if (g_game.people[0].love >= g_love_steps[2]) return 1;
        break;
    case 2:
        if (g_game.people[0].love >= g_love_steps[3]) return 1;
        break;
    case 3:
        if (g_game.people[0].love >= g_love_steps[4]) return 1;
        break;
    }
    return 0;
}

// FUNCTION 0x40D320
int no_promise_left(void)
{
    int i;

    if (g_game.date.today == 28) {
        for (i = 0; i < 40; i++) {
            if (g_game.promise_state[i] == 1 && g_game.days[i] == 28) break;
        }
        return i == 40;
    }
    if (g_game.date.today == 29) {
        for (i = 0; i < 40; i++) {
            if (g_game.promise_state[i] == 1 && g_game.days[i] == 29) break;
        }
        return i == 40;
    }
    return 0;
}

// FUNCTION 0x40D390
void scene_10_00(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[0] == 0 && love_over(0, 0, 0) && g_game.people[0].promise == -1 && is_free(0, g_game.date.today, 1, 1) && date_is(11, 9)) {
        g_game.scene_kind = 10;
        g_game.scene = 0;
    }
}

// FUNCTION 0x40D400
void scene_10_01(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[1] == 0 && g_game.people[0].promise == -1 && promise_today(0)) {
        g_game.scene_kind = 10;
        g_game.scene = 1;
    }
}

// FUNCTION 0x40D450
void scene_10_02(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[2] == 0 && g_game.people[0].promise == -1 && is_free(0, g_game.date.today, 1, 1) && date_is(11, 29) && g_game.flag[303] == 0 && g_game.flag[406] == 0 && (g_game.flag[301] == 0 || g_game.flag[301] == 3 || (g_game.flag[301] == 1 && g_game.flag[302]))) {
        g_game.scene_kind = 10;
        g_game.scene = 2;
    }
}

// FUNCTION 0x40D4E0
void scene_10_03(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[3] == 0 && g_game.people[0].promise == -1 && promise_today(1)) {
        g_game.scene_kind = 10;
        g_game.scene = 3;
    }
}

// FUNCTION 0x40D530
void scene_10_04(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[4] == 0 && love_over(0, 1, 1) && g_game.people[0].promise == -1 && is_free(0, g_game.date.today, 4, 1) && date_in(12, 1, 12, 10) && (g_game.plan[g_game.date.today] == 6 || date_in(12, 9, 12, 10))) {
        g_game.scene_kind = 10;
        g_game.scene = 4;
    }
}

// FUNCTION 0x40D5D0
void scene_10_05(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[5] == 0 && love_over(5, 1, 0) && date_in(11, 1, 12, 23) && g_game.flag[4] == 1 && g_game.plan[g_game.date.today] == 6) {
        g_game.scene_kind = 10;
        g_game.scene = 5;
    }
}

// FUNCTION 0x40D640
void scene_10_06(void)
{
    if (g_game.scene_kind == -1) {
        if (g_game.flag[6] == 0 && date_is(12, 18) && g_game.flag[4] != 1 && g_game.plan[g_game.date.today] != 6 && g_game.plan[g_game.date.today] != 2 && g_game.flag[902] == 0) {
            g_game.scene_kind = 10;
            g_game.scene = 6;
        }
        if (g_game.scene_kind == -1 && g_game.flag[6] == 0 && date_is(12, 23) && g_game.plan[g_game.date.today] != 2 && g_game.flag[902] == 0) {
            g_game.scene_kind = 10;
            g_game.scene = 6;
        }
    }
}

// FUNCTION 0x40D700
void scene_10_07(void)
{
    if (g_game.scene_kind == -1) {
        if (g_game.flag[7] == 0 && date_is(12, 18) && g_game.flag[4] != 1 && g_game.plan[g_game.date.today] == 2 && g_game.flag[902] == 0) {
            g_game.scene_kind = 10;
            g_game.scene = 7;
        }
        if (g_game.scene_kind == -1 && g_game.flag[7] == 0 && date_is(12, 23) && g_game.plan[g_game.date.today] == 2 && g_game.flag[902] == 0) {
            g_game.scene_kind = 10;
            g_game.scene = 7;
        }
    }
}

// FUNCTION 0x40D7B0
void scene_10_08(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[8] == 0 && love_over(0, 0, 0) && g_game.people[0].promise == -1 && is_free(0, g_game.date.today, 1, 1) && date_in(1, 2, 2, 22) && g_game.flag[9] == 0 && g_game.plan[g_game.date.today] == 7) {
        g_game.scene_kind = 10;
        g_game.scene = 8;
    }
}

// FUNCTION 0x40D840
void scene_10_09(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[9] == 0 && love_over(0, 0, 0) && g_game.people[0].promise == -1 && is_free(0, g_game.date.today, 1, 1) && date_in(1, 2, 2, 22) && g_game.flag[8] == 0 && g_game.plan[g_game.date.today] == 3) {
        g_game.scene_kind = 10;
        g_game.scene = 9;
    }
}

// FUNCTION 0x40D8D0
void scene_10_10(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[10] == 0 && love_over(0, 3, 0) && g_game.people[0].promise == -1 && is_free(0, g_game.date.today, 1, 1) && date_in(2, 1, 2, 27) && (g_game.flag[8] == 1 || g_game.flag[9] == 1) && g_game.plan[g_game.date.today] == 7 && (g_game.flag[610] == 1 || g_game.flag[610] == 6)) {
        g_game.scene_kind = 10;
        g_game.scene = 10;
    }
}

// FUNCTION 0x40D970
void scene_10_11(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[11] == 0 && love_over(0, 4, 0) && g_game.people[0].promise == -1 && is_free(0, g_game.date.today, 1, 1) && date_in(2, 20, 2, 27) && g_game.flag[10] == 1 && g_game.flag[600] == 18 && g_game.plan[g_game.date.today] == 6) {
        g_game.scene_kind = 10;
        g_game.scene = 11;
    }
}

// FUNCTION 0x40DA10
void scene_10_12(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[12] == 0 && love_over(0, 4, 0) && g_game.people[0].promise == -1 && is_free(0, g_game.date.today, 1, 1) && date_is(2, 27) && g_game.flag[11] == 1) {
        g_game.scene_kind = 10;
        g_game.scene = 12;
    }
}

// FUNCTION 0x40DA90
void scene_10_13(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[13] == 0 && love_over(0, 0, 0) && g_game.people[0].promise == -1 && is_free(0, g_game.date.today, 1, 1) && date_in(1, 2, 2, 19) && g_game.people[0].love >= g_game.people[1].love && g_game.people[0].love >= g_game.people[5].love && g_game.flag[111] == 0 && g_game.flag[500] == 0 && g_game.flag[10] == 0 && g_game.plan[g_game.date.today] == 6) {
        g_game.scene_kind = 10;
        g_game.scene = 13;
    }
}

// FUNCTION 0x40DB50
void scene_10_14(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[14] == 0 && love_over(0, 2, 0) && g_game.people[0].promise == -1 && is_free(0, g_game.date.today, 1, 1) && date_is(2, 14) && g_game.flag[15] == 0 && g_game.flag[904] == 0 && g_game.plan[g_game.date.today] == 7) {
        g_game.scene_kind = 10;
        g_game.scene = 14;
    }
}

// FUNCTION 0x40DBE0
void scene_10_15(void)
{
    int n, i;

    if (g_game.scene_kind == -1 && g_game.flag[15] == 0 && love_over(0, 5, 0) && g_game.people[0].promise == -1 && is_free(0, g_game.date.today, 1, 1) && date_in(2, 7, 2, 13)) {
        n = g_game.people[0].love;
        for (i = 1; i < 8; i++) {
            if (n < g_game.people[i].love) break;
        }
        if (i == 8 && g_game.plan[g_game.date.today] != 2 && g_game.flag[904] == 0) {
            g_game.scene_kind = 10;
            g_game.scene = 15;
        }
    }
}

// FUNCTION 0x40DCA0
void scene_10_16(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[16] == 0 && love_over(0, 5, 0) && g_game.people[0].promise == -1 && is_free(0, g_game.date.today, 1, 1) && date_is(2, 14) && g_game.flag[15] == 1 && g_game.plan[g_game.date.today] == 7 && g_game.flag[904] == 0) {
        g_game.scene_kind = 10;
        g_game.scene = 16;
    }
}

// FUNCTION 0x40DD30
void scene_10_17(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[17] == 0 && love_over(0, 2, 0) && g_game.people[0].promise == -1 && is_free(0, g_game.date.today, 1, 1) && date_in(2, 15, 2, 21) && g_game.flag[14] == 0 && g_game.flag[16] == 0 && g_game.flag[508] == 0 && g_game.plan[g_game.date.today] == 7 && g_game.flag[904] == 0) {
        g_game.scene_kind = 10;
        g_game.scene = 17;
    }
}

// FUNCTION 0x40DDE0
void scene_10_18(void)
{
    if (g_game.scene_kind == -1 && g_game.people[0].promise != -1 && g_game.days[g_game.people[0].promise] <= g_game.date.today && g_game.who == 0) {
        g_game.scene_kind = 10;
        g_game.scene = 18;
        g_game.promise_now = g_game.people[0].promise;
    }
}

// FUNCTION 0x40DE30
void scene_10_19(void)
{
    if (g_game.scene_kind == -1 && g_game.people[0].promise != -1 && g_game.days[g_game.people[0].promise] <= g_game.date.today) {
        g_game.scene_kind = 10;
        g_game.scene = 19;
        g_game.promise_now = g_game.people[0].promise;
    }
}

// FUNCTION 0x40DE70
void scene_10_20(void)
{
    if (g_game.scene_kind == -1 && g_game.people[0].promise != -1 && g_game.days[g_game.people[0].promise] > g_game.date.today) {
        if ((int)(rand_next(2) % 1000) < (100 - g_game.date.today) * 10) {
            g_game.scene_kind = 10;
            g_game.scene = 20;
            g_game.promise_now = g_game.people[0].promise;
        } else {
            g_game.scene_kind = 10;
            g_game.scene = 27;
        }
    }
}

// FUNCTION 0x40DEF0
void scene_10_21(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[21] == 0 && g_game.people[0].promise == -1 && promise_today(13)) {
        g_game.scene_kind = 10;
        g_game.scene = 21;
    }
}

// FUNCTION 0x40DF40
void scene_10_22(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[22] == 0 && g_game.people[0].promise == -1 && promise_today(27)) {
        g_game.scene_kind = 10;
        g_game.scene = 22;
    }
}

// FUNCTION 0x40DF90
void scene_10_23(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[23] == 0 && g_game.people[0].promise == -1 && promise_today(14)) {
        g_game.scene_kind = 10;
        g_game.scene = 23;
    }
}

// FUNCTION 0x40DFE0
void scene_10_24(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[24] == 0 && g_game.people[0].promise == -1 && promise_today(15)) {
        g_game.scene_kind = 10;
        g_game.scene = 24;
    }
}

// FUNCTION 0x40E030
void scene_10_25(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[25] == 0 && g_game.people[0].promise == -1 && promise_today(16)) {
        g_game.scene_kind = 10;
        g_game.scene = 25;
    }
}

// FUNCTION 0x40E080
void scene_10_26(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[26] == 0 && g_game.people[0].promise == -1 && promise_today(17)) {
        g_game.scene_kind = 10;
        g_game.scene = 26;
    }
}

// FUNCTION 0x40E0D0
void scene_10_28(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[28] == 0 && g_game.people[0].promise == -1 && is_free(0, g_game.date.today, 3, 1) && date_in(12, 11, 12, 17) && g_game.flag[4] != 1) {
        g_game.scene_kind = 10;
        g_game.scene = 28;
    }
}

// FUNCTION 0x40E140
void scene_11_00(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[100] == 0 && love_over(1, 0, 0) && g_game.people[1].promise == -1 && is_free(1, g_game.date.today, 1, 1) && date_in(11, 1, 12, 20) && g_game.plan[g_game.date.today] == 6) {
        g_game.scene_kind = 11;
        g_game.scene = 0;
    }
}

// FUNCTION 0x40E1C0
void scene_11_01(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[101] == 0 && love_over(1, 1, 0) && g_game.people[1].promise == -1 && is_free(1, g_game.date.today, 1, 1) && date_in(11, 1, 12, 20) && g_game.flag[100] && g_game.plan[g_game.date.today] == 6) {
        g_game.scene_kind = 11;
        g_game.scene = 1;
    }
}

// FUNCTION 0x40E250
void scene_11_02(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[102] == 0 && love_over(1, 1, 0) && g_game.people[1].promise == -1 && is_free(1, g_game.date.today, 1, 1) && date_in(11, 1, 12, 20) && g_game.flag[101] && g_game.plan[g_game.date.today] == 6) {
        g_game.scene_kind = 11;
        g_game.scene = 2;
    }
}

// FUNCTION 0x40E2E0
void scene_11_03(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[103] == 0 && love_over(1, 2, 0) && g_game.people[1].promise == -1 && is_free(1, g_game.date.today, 1, 1) && is_free(1, g_game.date.today + 2, 1, 0) && date_in(11, 1, 12, 20) && date_in(11, 27, 11, 28) == 0 && g_game.flag[102] == 1 && g_game.flag[119] == 0 && (g_game.flag[908] & 255) < g_game.date.today) {
        g_game.scene_kind = 11;
        g_game.scene = 3;
    }
}

// FUNCTION 0x40E3C0
void scene_11_04(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[104] == 0 && love_over(1, 2, 0) && g_game.people[1].promise == -1 && promise_today(3)) {
        g_game.scene_kind = 11;
        g_game.scene = 4;
    }
}

// FUNCTION 0x40E410
void scene_11_05(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[105] == 0 && love_over(1, 2, 4) && g_game.people[1].promise == -1 && is_free(1, g_game.date.today, 1, 1) && is_free(1, g_game.date.today + 2, 1, 0) && date_in(11, 1, 12, 20) && (g_game.flag[103] || g_game.flag[119]) && g_game.flag[902]) {
        g_game.scene_kind = 11;
        g_game.scene = 5;
    }
}

// FUNCTION 0x40E4D0
void scene_11_06(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[106] == 0 && love_over(1, 3, 0) && g_game.people[1].promise == -1 && promise_today(4)) {
        g_game.scene_kind = 11;
        g_game.scene = 6;
    }
}

// FUNCTION 0x40E520
void scene_11_07(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[107] == 0 && love_over(1, 4, 0) && g_game.people[1].promise == -1 && is_free(1, g_game.date.today, 1, 1) && date_in(1, 2, 2, 22) && (g_game.flag[610] == 4 || g_game.flag[610] == 8) && g_game.plan[g_game.date.today] == 7) {
        g_game.scene_kind = 11;
        g_game.scene = 7;
    }
}

// FUNCTION 0x40E5B0
void scene_11_08(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[108] == 0 && love_over(1, 5, 0) && g_game.people[1].promise == -1 && is_free(1, g_game.date.today, 1, 1) && date_in(2, 15, 2, 25) && g_game.flag[107] == 1 && (g_game.flag[610] == 4 || g_game.flag[610] == 8)) {
        g_game.scene_kind = 11;
        g_game.scene = 8;
    }
}

// FUNCTION 0x40E640
void scene_11_09(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[109] == 0 && g_game.people[1].promise == -1 && is_free(1, g_game.date.today, 1, 1) && date_is(2, 26) && g_game.flag[108] == 1) {
        g_game.scene_kind = 11;
        g_game.scene = 9;
    }
}

// FUNCTION 0x40E6B0
void scene_11_10(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[110] == 0 && love_over(1, 5, 0) && g_game.people[1].promise == -1 && is_free(1, g_game.date.today, 1, 1) && date_is(2, 14)) {
        g_game.scene_kind = 11;
        g_game.scene = 10;
    }
}

// FUNCTION 0x40E720
void scene_11_11(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[111] == 0 && love_over(1, 4, 0) && g_game.people[1].promise == -1 && is_free(1, g_game.date.today, 1, 1) && date_in(1, 2, 1, 31) && g_game.people[1].love >= g_game.people[0].love && g_game.people[1].love >= g_game.people[5].love && g_game.flag[13] == 0 && g_game.flag[500] == 0 && g_game.flag[107] == 0 && (g_game.flag[610] == 4 || g_game.flag[610] == 8) && g_game.plan[g_game.date.today] == 6) {
        g_game.scene_kind = 11;
        g_game.scene = 11;
    }
}

// FUNCTION 0x40E7F0
void scene_11_12(void)
{
    if (g_game.scene_kind == -1 && g_game.people[1].promise != -1 && g_game.days[g_game.people[1].promise] > g_game.date.today && g_game.promise_state[g_game.people[1].promise] == 2) {
        g_game.scene_kind = 11;
        g_game.scene = 12;
        g_game.promise_now = g_game.people[1].promise;
    }
}

// FUNCTION 0x40E840
void scene_11_13(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[113] == 0 && (g_game.promise_state[3] == 2 || g_game.promise_state[3] == 5) && g_game.days[3] <= g_game.date.today) {
        g_game.scene_kind = 11;
        g_game.scene = 13;
        g_game.promise_now = 3;
    }
}

// FUNCTION 0x40E890
void scene_11_14(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[114] == 0 && (g_game.promise_state[4] == 2 || g_game.promise_state[4] == 5) && g_game.days[4] <= g_game.date.today) {
        g_game.scene_kind = 11;
        g_game.scene = 14;
        g_game.promise_now = 4;
    }
}

// FUNCTION 0x40E8E0
void scene_11_15(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[115] == 0 && (g_game.promise_state[5] == 2 || g_game.promise_state[5] == 5) && g_game.days[5] <= g_game.date.today) {
        g_game.scene_kind = 11;
        g_game.scene = 15;
        g_game.promise_now = 5;
    }
}

// FUNCTION 0x40E930
void scene_11_16(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[116] == 0 && g_game.people[1].promise == -1 && promise_today(30)) {
        g_game.scene_kind = 11;
        g_game.scene = 16;
    }
}

// FUNCTION 0x40E980
void scene_11_17(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[117] == 0 && g_game.people[1].promise == -1 && love_over_906() && is_free(1, g_game.date.today, 1, 1) && is_free(1, g_game.date.today + 1, 1, 0) && g_game.flag[102] == 1) {
        promise_of_day(g_game.date.today + 1);
        if (g_game.promise_now != -1) {
            g_game.scene_kind = 11;
            g_game.scene = 17;
        }
    }
}

// FUNCTION 0x40EA20
void scene_11_18(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[118] == 0 && g_game.people[1].promise == -1 && is_free(1, g_game.date.today, 1, 1) && is_free(1, 25, 1, 0) && date_is(11, 19)) {
        g_game.scene_kind = 11;
        g_game.scene = 18;
    }
}

// FUNCTION 0x40EA90
void scene_11_19(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[119] == 0 && love_over(1, 2, 5) && g_game.people[1].promise == -1 && is_free(1, g_game.date.today, 1, 1) && is_free(1, g_game.date.today + 2, 1, 0) && date_in(11, 1, 12, 20) && date_in(11, 27, 11, 28) == 0 && g_game.flag[102] == 2 && g_game.flag[103] == 0 && (g_game.flag[908] & 255) < g_game.date.today) {
        g_game.scene_kind = 11;
        g_game.scene = 19;
    }
}

// FUNCTION 0x40EB70
void scene_12_00(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[200] == 0 && love_over(2, 1, 0) && g_game.people[2].promise == -1 && is_free(2, g_game.date.today, 1, 1) && date_in(11, 5, 11, 28) && g_game.plan[g_game.date.today] == 4) {
        g_game.scene_kind = 12;
        g_game.scene = 0;
    }
}

// FUNCTION 0x40EBF0
void scene_12_01(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[201] == 0 && love_over(2, 1, 0) && g_game.people[2].promise == -1 && is_free(2, g_game.date.today, 1, 1) && date_is(11, 29)) {
        g_game.scene_kind = 12;
        g_game.scene = 1;
    }
}

// FUNCTION 0x40EC60
void scene_12_02(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[202] == 0 && love_over(2, 1, 0) && g_game.people[2].promise == -1 && promise_today(6)) {
        g_game.scene_kind = 12;
        g_game.scene = 2;
    }
}

// FUNCTION 0x40ECB0
void scene_12_03(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[203] == 0 && love_over(2, 2, 0) && g_game.people[2].promise == -1 && is_free(2, g_game.date.today, 1, 1) && date_in(12, 1, 12, 23) && g_game.plan[g_game.date.today] == 4) {
        g_game.scene_kind = 12;
        g_game.scene = 3;
    }
}

// FUNCTION 0x40ED30
void scene_12_04(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[204] == 0 && love_over(2, 2, 0) && g_game.people[2].promise == -1 && is_free(2, g_game.date.today, 1, 1) && date_is(1, 8) && g_game.flag[600] == 10 && g_game.plan[g_game.date.today] == 4) {
        g_game.scene_kind = 12;
        g_game.scene = 4;
    }
}

// FUNCTION 0x40EDC0
void scene_12_05(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[205] == 0 && love_over(2, 3, 0) && g_game.people[2].promise == -1 && is_free(2, g_game.date.today, 1, 1) && date_in(1, 9, 2, 22) && g_game.flag[600] == 10 && (g_game.plan[g_game.date.today] == 3 || g_game.plan[g_game.date.today] == 4)) {
        g_game.scene_kind = 12;
        g_game.scene = 5;
    }
}

// FUNCTION 0x40EE60
void scene_12_06(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[206] == 0 && love_over(2, 3, 0) && g_game.people[2].promise == -1 && is_free(2, g_game.date.today, 1, 1) && date_in(1, 19, 2, 28) && (g_game.flag[205] == 1 || g_game.flag[205] == 2) && g_game.flag[207] == 0 && g_game.plan[g_game.date.today] == 4) {
        g_game.scene_kind = 12;
        g_game.scene = 6;
    }
}

// FUNCTION 0x40EF00
void scene_12_07(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[207] == 0 && love_over(2, 3, 0) && g_game.people[2].promise == -1 && is_free(2, g_game.date.today, 1, 1) && date_in(1, 19, 2, 28) && (g_game.flag[205] == 1 || g_game.flag[205] == 2) && g_game.flag[206] == 0 && g_game.plan[g_game.date.today] == 3) {
        g_game.scene_kind = 12;
        g_game.scene = 7;
    }
}

// FUNCTION 0x40EFA0
void scene_12_08(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[208] == 0 && love_over(2, 4, 0) && g_game.people[2].promise == -1 && is_free(2, g_game.date.today, 1, 1) && date_is(2, 14) && (g_game.flag[206] == 1 || g_game.flag[207] == 1) && g_game.plan[g_game.date.today] != 2) {
        g_game.scene_kind = 12;
        g_game.scene = 8;
    }
}

// FUNCTION 0x40F030
void scene_12_09(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[209] == 0 && love_over(2, 5, 0) && g_game.people[2].promise == -1 && is_free(2, g_game.date.today, 1, 1) && date_in(2, 20, 2, 26) && g_game.flag[208] == 1 && g_game.plan[g_game.date.today] == 3) {
        g_game.scene_kind = 12;
        g_game.scene = 9;
    }
}

// FUNCTION 0x40F0C0
void scene_12_10(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[210] == 0 && love_over(2, 5, 0) && g_game.people[2].promise == -1 && is_free(2, g_game.date.today, 1, 1) && date_is(2, 27) && g_game.flag[209] == 1) {
        g_game.scene_kind = 12;
        g_game.scene = 10;
    }
}

// FUNCTION 0x40F140
void scene_12_11(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[211] == 0 && love_over(2, 5, 0) && g_game.people[2].promise == -1 && is_free(2, g_game.date.today, 1, 1) && date_is(2, 28) && g_game.flag[210]) {
        g_game.scene_kind = 12;
        g_game.scene = 11;
    }
}

// FUNCTION 0x40F1C0
void scene_12_12(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[212] == 0 && g_game.promise_state[6] == 2 && g_game.days[6] > g_game.date.today) {
        g_game.promise_now = 6;
        g_game.scene_kind = 12;
        g_game.scene = 12;
    }
}

// FUNCTION 0x40F210
void scene_12_13(void)
{
    if (g_game.scene_kind == -1) {
        switch (g_game.people[2].promise) {
         default:
            if (g_game.days[g_game.people[2].promise] > g_game.date.today && g_game.promise_state[g_game.people[2].promise] == 2) {
                g_game.scene_kind = 12;
                g_game.scene = 13;
                g_game.promise_now = g_game.people[2].promise;
            }
            break;
        case -1: case 6:
            break;
        }
    }
}

// FUNCTION 0x40F260
void scene_12_14(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[214] == 0 && g_game.people[1].promise == -1 && promise_today(18)) {
        g_game.scene_kind = 12;
        g_game.scene = 14;
    }
}

// FUNCTION 0x40F2B0
void scene_12_15(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[215] == 0 && g_game.people[1].promise == -1 && promise_today(28)) {
        g_game.scene_kind = 12;
        g_game.scene = 15;
    }
}

// FUNCTION 0x40F300
void scene_12_16(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[216] == 0 && g_game.people[2].promise == -1 && love_over_906() && is_free(2, g_game.date.today, 1, 1) && is_free(2, g_game.date.today + 1, 1, 0) && g_game.promise_state[13] != 1) {
        promise_of_day(g_game.date.today + 1);
        if (g_game.promise_now != -1) {
            g_game.scene_kind = 12;
            g_game.scene = 16;
        }
    }
}

// FUNCTION 0x40F3A0
void scene_12_17(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[217] == 0 && g_game.people[2].promise == -1 && is_free(2, g_game.date.today, 1, 1) && is_free(2, 106, 1, 0) && date_is(2, 8)) {
        g_game.scene_kind = 12;
        g_game.scene = 17;
    }
}

// FUNCTION 0x40F410
void scene_13_00(void)
{
    int n;

    if (g_game.scene_kind == -1 && g_game.flag[300] == 0 && g_game.people[3].promise == -1 && date_in(11, 1, 11, 25)) {
        n = date_in(11, 10, 11, 25);
        if ((n || love_over(3, n, 1)) && is_free(3, g_game.date.today, 1, 1) && g_game.plan[g_game.date.today] == 4) {
            g_game.scene_kind = 13;
            g_game.scene = 0;
        }
    }
}

// FUNCTION 0x40F4B0
void scene_13_01(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[301] == 0 && love_over(3, 1, 0) && g_game.people[3].promise == -1 && is_free(3, g_game.date.today, 1, 1) && is_free(3, g_game.date.today + 2, 1, 0) && date_in(11, 1, 11, 25) && g_game.flag[300] && g_game.plan[g_game.date.today] == 4) {
        g_game.scene_kind = 13;
        g_game.scene = 1;
    }
}

// FUNCTION 0x40F560
void scene_13_02(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[302] == 0 && love_over(3, 1, 0) && g_game.people[3].promise == -1 && promise_today(7)) {
        g_game.scene_kind = 13;
        g_game.scene = 2;
    }
}

// FUNCTION 0x40F5B0
void scene_13_03(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[303] == 0 && love_over(3, 1, 0) && g_game.people[3].promise == -1 && is_free(3, g_game.date.today, 1, 1) && date_is(11, 29) && g_game.plan[g_game.date.today] == 4 && g_game.flag[901] == 1) {
        g_game.scene_kind = 13;
        g_game.scene = 3;
    }
}

// FUNCTION 0x40F640
void scene_13_04(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[304] == 0 && love_over(3, 1, 0) && g_game.people[3].promise == -1 && is_free(3, g_game.date.today, 1, 1) && date_is(11, 30) && g_game.flag[303] == 0 && g_game.plan[g_game.date.today] == 4 && g_game.flag[901]) {
        g_game.scene_kind = 13;
        g_game.scene = 4;
    }
}

// FUNCTION 0x40F6D0
void scene_13_05(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[305] == 0 && love_over(3, 1, 0) && g_game.people[3].promise == -1 && is_free(3, g_game.date.today, 1, 1) && date_in(12, 1, 12, 20) && g_game.flag[304] && (g_game.plan[g_game.date.today] == 3 || g_game.plan[g_game.date.today] == 4 || g_game.plan[g_game.date.today] == 7)) {
        g_game.scene_kind = 13;
        g_game.scene = 5;
    }
}

// FUNCTION 0x40F770
void scene_13_06(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[306] == 0 && love_over(3, 2, 3) && g_game.people[3].promise == -1 && is_free(3, g_game.date.today, 1, 1) && date_in(12, 1, 12, 20) && g_game.flag[304] == 0 && (g_game.plan[g_game.date.today] == 3 || g_game.plan[g_game.date.today] == 4 || g_game.plan[g_game.date.today] == 7)) {
        g_game.scene_kind = 13;
        g_game.scene = 6;
    }
}

// FUNCTION 0x40F810
void scene_13_07(void)
{
    if (g_game.scene_kind == -1 && love_over(3, 1, 0) && g_game.people[3].promise == -1 && is_free(3, g_game.date.today, 1, 1) && date_in(12, 1, 12, 20) && (g_game.flag[304] || g_game.flag[306] == 1) && g_game.plan[g_game.date.today] == 2) {
        g_game.scene_kind = 13;
        g_game.scene = 7;
    }
}

// FUNCTION 0x40F8A0
void scene_13_09(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[309] == 0 && g_game.flag[308] == 0 && love_over(3, 1, 0) && g_game.people[3].promise == -1 && is_free(3, g_game.date.today, 1, 1) && date_is(12, 21) && (g_game.flag[304] || g_game.flag[306] == 1)) {
        if ((g_game.flag[304] && g_game.flag[903] >= 2) || (g_game.flag[306] == 1 && g_game.flag[903] >= 3)) {
            g_game.scene_kind = 13;
            g_game.scene = 9;
        } else {
            g_game.scene_kind = 13;
            g_game.scene = 8;
        }
    }
}

// FUNCTION 0x40F970
void scene_13_10(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[310] == 0 && love_over(3, 1, 0) && g_game.people[3].promise == -1 && promise_today(8)) {
        g_game.scene_kind = 13;
        g_game.scene = 10;
    }
}

// FUNCTION 0x40F9C0
void scene_13_11(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[311] == 0 && love_over(3, 2, 0) && g_game.people[3].promise == -1 && is_free(3, g_game.date.today, 1, 1) && date_is(1, 8) && g_game.plan[g_game.date.today] == 4 && (g_game.flag[600] == 12 || g_game.flag[600] == 13 || g_game.flag[600] == 14)) {
        g_game.scene_kind = 13;
        g_game.scene = 11;
    }
}

// FUNCTION 0x40FA50
void scene_13_12(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[312] == 0 && love_over(3, 3, 0) && g_game.people[3].promise == -1 && is_free(3, g_game.date.today, 1, 1) && date_in(1, 9, 2, 28) && g_game.plan_days[5] >= 3 && g_game.plan[g_game.date.today] == 4 && (g_game.flag[600] == 12 || g_game.flag[600] == 13 || g_game.flag[600] == 14) && g_game.flag[314] == 0 && g_game.flag[315] == 0) {
        g_game.scene_kind = 13;
        g_game.scene = 12;
    }
}

// FUNCTION 0x40FB10
void scene_13_13(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[313] == 0 && love_over(3, 4, 0) && g_game.people[3].promise == -1 && is_free(3, g_game.date.today, 1, 1) && date_in(2, 2, 2, 28) && g_game.plan[g_game.date.today] == 4 && (g_game.flag[600] == 12 || g_game.flag[600] == 13 || g_game.flag[600] == 14) && g_game.flag[314] == 0 && g_game.flag[315] == 0) {
        g_game.scene_kind = 13;
        g_game.scene = 13;
    }
}

// FUNCTION 0x40FBC0
void scene_13_14(void)
{
    if (g_game.scene_kind != -1 || g_game.flag[314] || love_over(3, 5, 0) == 0 || g_game.people[3].promise != -1 || is_free(3, g_game.date.today, 1, 1) == 0 || date_is(2, 14) == 0 || (g_game.flag[600] != 13 && g_game.flag[600] != 14) || g_game.flag[313] != 1) {
        return;
    }
    if (g_game.plan[g_game.date.today] == 3 || g_game.plan[g_game.date.today] == 4 || g_game.plan[g_game.date.today] == 7 || g_game.plan[g_game.date.today] == 5 || g_game.plan[g_game.date.today] == 6) {
        g_game.scene_kind = 13;
        g_game.scene = 14;
        return;
    }
    if (g_game.plan[g_game.date.today] == 2) {
        g_game.scene_kind = 13;
        g_game.scene = 15;
        return;
    }
}

// FUNCTION 0x40FC90
void scene_13_16(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[316] == 0 && love_over(3, 5, 0) && g_game.people[3].promise == -1 && is_free(3, g_game.date.today, 1, 1) && date_is(2, 27) && (g_game.flag[314] == 1 || g_game.flag[315] == 1 || g_game.flag[314] == 2 || g_game.flag[315] == 2)) {
        g_game.scene_kind = 13;
        g_game.scene = 16;
    }
}

// FUNCTION 0x40FD20
void scene_13_17(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[317] == 0 && love_over(3, 5, 0) && g_game.people[3].promise == -1 && is_free(3, g_game.date.today, 1, 1) && date_is(2, 28) && g_game.flag[316] == 1) {
        g_game.scene_kind = 13;
        g_game.scene = 17;
    }
}

// FUNCTION 0x40FDA0
void scene_13_18(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[318] == 0 && g_game.promise_state[7] == 2 && g_game.days[7] > g_game.date.today) {
        g_game.scene_kind = 13;
        g_game.scene = 18;
        g_game.promise_now = 7;
    }
}

// FUNCTION 0x40FDF0
void scene_13_19(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[319] == 0 && love_over(3, 3, 0) && g_game.people[3].promise == -1 && is_free(3, g_game.date.today, 1, 1) && date_in(1, 19, 2, 28) && (g_game.flag[600] == 12 || g_game.flag[600] == 13 || g_game.flag[600] == 14) && g_game.plan[g_game.date.today] != 2 && g_game.flag[314] == 0 && g_game.flag[315] == 0) {
        g_game.scene_kind = 13;
        g_game.scene = 19;
    }
}

// FUNCTION 0x40FEA0
void scene_13_20(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[320] == 0 && g_game.people[3].promise == -1 && promise_today(19)) {
        g_game.scene_kind = 13;
        g_game.scene = 20;
    }
}

// FUNCTION 0x40FEF0
void scene_13_21(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[321] == 0 && g_game.people[3].promise == -1 && promise_today(20)) {
        g_game.scene_kind = 13;
        g_game.scene = 21;
    }
}

// FUNCTION 0x40FF40
void scene_13_22(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[322] == 0 && g_game.people[3].promise == -1 && promise_today(21)) {
        g_game.scene_kind = 13;
        g_game.scene = 22;
    }
}

// FUNCTION 0x40FF90
void scene_13_23(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[323] == 0 && g_game.people[3].promise == -1 && promise_today(22)) {
        g_game.scene_kind = 13;
        g_game.scene = 23;
    }
}

// FUNCTION 0x40FFE0
void scene_13_24(void)
{
    if (g_game.scene_kind == -1) {
        switch (g_game.people[3].promise) {
         default:
            if (g_game.days[g_game.people[3].promise] > g_game.date.today && g_game.promise_state[g_game.people[3].promise] == 2) {
                g_game.scene_kind = 13;
                g_game.scene = 24;
                g_game.promise_now = g_game.people[3].promise;
            }
            break;
        case -1: case 7:
            break;
        }
    }
}

// FUNCTION 0x410030
void scene_14_00(void)
{
    if (g_game.people[4].on && g_game.scene_kind == -1 && g_game.flag[400] == 0 && love_over(4, 0, 0) && g_game.people[4].promise == -1 && is_free(4, g_game.date.today, 1, 1) && g_game.plan[g_game.date.today] == 5) {
        g_game.scene_kind = 14;
        g_game.scene = 0;
    }
}

// FUNCTION 0x4100B0
void scene_14_01(void)
{
    if (g_game.people[4].on && g_game.scene_kind == -1 && g_game.flag[401] == 0 && love_over(4, 0, 0) && g_game.people[4].promise == -1 && is_free(4, g_game.date.today, 1, 1) && g_game.flag[400] && g_game.plan[g_game.date.today] == 5) {
        g_game.scene_kind = 14;
        g_game.scene = 1;
    }
}

// FUNCTION 0x410130
void scene_14_02(void)
{
    if (g_game.people[4].on && g_game.scene_kind == -1 && g_game.flag[402] == 0 && love_over(4, 0, 0) && g_game.people[4].promise == -1 && is_free(4, g_game.date.today, 1, 1) && g_game.flag[401] && g_game.plan[g_game.date.today] == 5) {
        g_game.scene_kind = 14;
        g_game.scene = 2;
    }
}

// FUNCTION 0x4101B0
void scene_14_03(void)
{
    DWORD n;
    if (g_game.people[4].on && g_game.scene_kind == -1 && love_over(4, 0, 0) && g_game.people[4].promise == -1 && is_free(4, g_game.date.today, 1, 1) && g_game.flag[402] && g_game.plan[g_game.date.today] == 5) {
        n = rand_next(2);
        g_game.scene_kind = 14;
        g_game.scene = 3;
        if ((DWORD)(n % 100) >= 50) g_game.scene = 4;
    }
}

// FUNCTION 0x410250
void scene_14_05(void)
{
    if (g_game.people[4].on && g_game.scene_kind == -1 && g_game.flag[405] == 0 && love_over(4, 1, 0) && g_game.people[4].promise == -1 && is_free(4, g_game.date.today, 1, 1) && date_is(11, 28) && (g_game.flag[301] == 0 || g_game.flag[301] == 3) && g_game.flag[400] && g_game.plan[g_game.date.today] == 5) {
        g_game.scene_kind = 14;
        g_game.scene = 5;
    }
}

// FUNCTION 0x4102F0
void scene_14_06(void)
{
    if (g_game.people[4].on && g_game.scene_kind == -1 && g_game.flag[406] == 0 && g_game.people[4].promise == -1 && promise_today(11)) {
        g_game.scene_kind = 14;
        g_game.scene = 6;
    }
}

// FUNCTION 0x410340
void scene_14_07(void)
{
    if (g_game.people[4].on && g_game.scene_kind == -1 && g_game.flag[407] == 0 && love_over(4, 3, 0) && g_game.people[4].promise == -1 && is_free(4, g_game.date.today, 1, 1) && date_is(12, 19) && g_game.flag[402] && g_game.flag[902] && g_game.plan[g_game.date.today] == 5) {
        g_game.scene_kind = 14;
        g_game.scene = 7;
    }
}

// FUNCTION 0x4103E0
void scene_14_08(void)
{
    if (g_game.people[4].on && g_game.scene_kind == -1 && g_game.flag[408] == 0 && love_over(4, 0, 0) && g_game.people[4].promise == -1 && is_free(4, g_game.date.today, 1, 1) && date_in(1, 9, 1, 23) && g_game.flag[621] && g_game.plan[g_game.date.today] == 5) {
        g_game.scene_kind = 14;
        g_game.scene = 8;
    }
}

// FUNCTION 0x410480
void scene_14_09(void)
{
    if (g_game.people[4].on && g_game.scene_kind == -1 && g_game.flag[409] == 0 && love_over(4, 3, 0) && g_game.people[4].promise == -1 && is_free(4, g_game.date.today, 1, 1) && is_free(4, 93, 1, 0) && date_is(2, 1) && g_game.flag[621] && g_game.plan_days[5] >= 5) {
        g_game.scene_kind = 14;
        g_game.scene = 9;
    }
}

// FUNCTION 0x410530
void scene_14_10(void)
{
    if (g_game.people[4].on && g_game.scene_kind == -1 && g_game.flag[410] == 0 && love_over(4, 3, 0) && g_game.people[4].promise == -1 && g_game.flag[621] && promise_today(31)) {
        g_game.scene_kind = 14;
        g_game.scene = 10;
    }
}

// FUNCTION 0x4105A0
void scene_14_11(void)
{
    if (g_game.people[4].on && g_game.scene_kind == -1 && g_game.flag[411] == 0 && g_game.promise_state[31] == 2 && g_game.days[31] > g_game.date.today) {
        g_game.scene_kind = 14;
        g_game.scene = 11;
        g_game.promise_now = 31;
    }
}

// FUNCTION 0x410600
void scene_14_12(void)
{
    if (g_game.people[4].on && g_game.scene_kind == -1 && g_game.flag[412] == 0 && love_over(4, 4, 0) && g_game.people[0].promise == -1 && is_free(4, g_game.date.today, 1, 1) && date_in(2, 3, 2, 28) && g_game.flag[621] == 1 && g_game.flag[409] == 2 && g_game.plan[g_game.date.today] == 7) {
        g_game.scene_kind = 14;
        g_game.scene = 12;
    }
}

// FUNCTION 0x4106B0
void scene_14_13(void)
{
    if (g_game.people[4].on && g_game.scene_kind == -1 && g_game.flag[413] == 0 && love_over(4, 5, 0) && g_game.people[4].promise == -1 && is_free(4, g_game.date.today, 1, 1) && date_is(2, 13)) {
        g_game.scene_kind = 14;
        g_game.scene = 13;
    }
}

// FUNCTION 0x410730
void scene_14_14(void)
{
    if (g_game.people[4].on && g_game.scene_kind == -1 && g_game.flag[414] == 0 && love_over(4, 5, 0) && g_game.people[4].promise == -1 && is_free(4, g_game.date.today, 1, 1) && date_is(2, 14) && g_game.flag[413] == 1 && g_game.plan[g_game.date.today] == 2) {
        g_game.scene_kind = 14;
        g_game.scene = 14;
    }
}

// FUNCTION 0x4107C0
void scene_14_15(void)
{
    if (g_game.people[4].on && g_game.scene_kind == -1 && g_game.flag[415] == 0 && love_over(4, 5, 0) && g_game.people[4].promise == -1 && is_free(4, g_game.date.today, 1, 1) && date_is(2, 14) && g_game.flag[413] == 1 && g_game.plan[g_game.date.today] != 2) {
        g_game.scene_kind = 14;
        g_game.scene = 15;
    }
}

// FUNCTION 0x410850
void scene_14_16(void)
{
    if (g_game.people[4].on && g_game.scene_kind == -1 && g_game.flag[416] == 0 && love_over(4, 5, 0) && g_game.people[4].promise == -1 && is_free(4, g_game.date.today, 1, 1) && date_in(2, 16, 2, 25) && g_game.flag[621] == 1 && g_game.flag[410] == 1) {
        g_game.scene_kind = 14;
        g_game.scene = 16;
    }
}

// FUNCTION 0x4108E0
void scene_14_17(void)
{
    if (g_game.people[4].on && g_game.scene_kind == -1 && g_game.flag[417] == 0 && g_game.promise_state[11] == 2 && g_game.days[11] > g_game.date.today) {
        g_game.scene_kind = 14;
        g_game.scene = 17;
        g_game.promise_now = 11;
    }
}

// FUNCTION 0x410940
void scene_14_18(void)
{
    if (g_game.people[4].on && g_game.scene_kind == -1 && g_game.flag[418] == 0 && g_game.people[4].promise == -1 && promise_today(23)) {
        g_game.scene_kind = 14;
        g_game.scene = 18;
    }
}

// FUNCTION 0x410990
void scene_14_19(void)
{
    if (g_game.people[4].on && g_game.scene_kind == -1 && g_game.flag[419] == 0 && g_game.people[4].promise == -1 && promise_today(24)) {
        g_game.scene_kind = 14;
        g_game.scene = 19;
    }
}

// FUNCTION 0x4109E0
void scene_14_20(void)
{
    if (g_game.people[4].on && g_game.scene_kind == -1 && g_game.flag[420] == 0 && g_game.people[4].promise == -1 && promise_today(29)) {
        g_game.scene_kind = 14;
        g_game.scene = 20;
    }
}

// FUNCTION 0x410A30
void scene_14_21(void)
{
    if (g_game.people[4].on && g_game.scene_kind == -1 && g_game.flag[421] == 0 && g_game.people[4].promise == -1 && love_over_906() && is_free(4, g_game.date.today, 1, 1) && is_free(4, g_game.date.today, 1, 0) && g_game.plan_days[5] >= 1) {
        promise_of_day(g_game.date.today);
        if (g_game.promise_now != -1) {
            g_game.scene_kind = 14;
            g_game.scene = 21;
        }
    }
}

// FUNCTION 0x410AD0
void scene_14_22(void)
{
    if (g_game.people[4].on && g_game.scene_kind == -1 && g_game.flag[422] == 0 && g_game.people[4].promise == -1 && is_free(4, g_game.date.today, 1, 1) && is_free(4, 78, 1, 0) && date_is(1, 11) && g_game.plan_days[5] >= 3) {
        g_game.scene_kind = 14;
        g_game.scene = 22;
    }
}

// FUNCTION 0x410B60
void scene_14_23(void)
{
    if (g_game.people[4].on && g_game.scene_kind == -1) {
        switch (g_game.people[4].promise) {
         default:
            if (g_game.days[g_game.people[4].promise] > g_game.date.today && g_game.promise_state[g_game.people[4].promise] == 2) {
                g_game.scene_kind = 14;
                g_game.scene = 23;
                g_game.promise_now = g_game.people[4].promise;
            }
            break;
        case -1: case 11: case 31:
            break;
        }
    }
}

// FUNCTION 0x410BC0
void scene_14_03b(void)
{
    if (g_game.scene_kind == -1 && love_over(4, 0, 0) && g_game.people[4].promise == -1 && is_free(4, g_game.date.today, 1, 1) && (date_is(12, 26) || date_is(1, 2) || g_game.people[4].on == 0) && g_game.plan[g_game.date.today] == 5) {
        g_game.scene_kind = 14;
        g_game.scene = 3;
    }
}

// FUNCTION 0x410C50
void scene_15_00(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[500] == 0 && love_over(5, 2, 0) && g_game.people[5].promise == -1 && is_free(5, g_game.date.today, 1, 1) && date_in(1, 2, 1, 31) && g_game.people[5].love >= g_game.people[0].love && g_game.people[5].love >= g_game.people[1].love && g_game.flag[13] == 0 && g_game.flag[111] == 0 && g_game.flag[4] == 1 && g_game.plan[g_game.date.today] == 6) {
        g_game.scene_kind = 15;
        g_game.scene = 0;
    }
}

// FUNCTION 0x410D10
void scene_15_01(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[501] == 0 && love_over(5, 3, 0) && g_game.people[5].promise == -1 && is_free(5, g_game.date.today, 1, 1) && date_in(1, 2, 2, 28) && g_game.flag[4] == 1 && g_game.plan[g_game.date.today] == 7) {
        g_game.scene_kind = 15;
        g_game.scene = 1;
    }
}

// FUNCTION 0x410DA0
void scene_15_02(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[502] == 0 && love_over(5, 3, 0) && g_game.people[5].promise == -1 && is_free(5, g_game.date.today, 1, 1) && date_in(1, 2, 2, 28) && g_game.flag[900] && g_game.flag[503] == 0 && g_game.plan[g_game.date.today] == 8) {
        g_game.scene_kind = 15;
        g_game.scene = 2;
    }
}

// FUNCTION 0x410E40
void scene_15_03(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[503] == 0 && love_over(5, 3, 0) && g_game.people[5].promise == -1 && is_free(5, g_game.date.today, 1, 1) && date_in(1, 2, 2, 28) && g_game.date.wday == 3 && g_game.flag[900] && g_game.flag[502] == 0 && g_game.plan[g_game.date.today] == 7) {
        g_game.scene_kind = 15;
        g_game.scene = 3;
    }
}

// FUNCTION 0x410EF0
void scene_15_06(void)
{
    DWORD n;
    if (g_game.scene_kind == -1 && g_game.flag[504] == 0 && love_over(5, 3, 0) && g_game.people[5].promise == -1 && is_free(5, g_game.date.today, 1, 1) && date_in(1, 2, 2, 28) && g_game.flag[900] && (g_game.flag[502] || g_game.flag[503]) && g_game.plan[g_game.date.today] == 8) {
        n = rand_next(2);
        g_game.scene_kind = 15;
        g_game.scene = 6;
        if ((DWORD)(n % 1000) >= (g_game.people[5].love + 50) * 100) g_game.scene = 4;
    }
}

// FUNCTION 0x410FD0
void scene_15_07(void)
{
    DWORD n;
    if (g_game.scene_kind == -1 && love_over(5, 3, 0) && g_game.people[5].promise == -1 && is_free(5, g_game.date.today, 1, 1) && date_in(1, 2, 2, 28) && g_game.flag[900] && (g_game.flag[502] || g_game.flag[503]) && g_game.date.wday == 3 && g_game.plan[g_game.date.today] == 7) {
        n = rand_next(2);
        g_game.scene_kind = 15;
        g_game.scene = 7;
        if ((DWORD)(n % 1000) >= (g_game.people[5].love + 50) * 100) g_game.scene = 5;
    }
}

// FUNCTION 0x4110B0
void scene_15_08(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[508] == 0 && love_over(5, 5, 0) && g_game.people[5].promise == -1 && is_free(5, g_game.date.today, 1, 1) && date_is(2, 11) && g_game.flag[14] == 0 && g_game.flag[15] == 0 && g_game.flag[16] == 0 && g_game.flag[17] == 0 && g_game.flag[904] && g_game.flag[900] && g_game.plan[g_game.date.today] == 8) {
        g_game.scene_kind = 15;
        g_game.scene = 8;
    }
}

// FUNCTION 0x411170
void scene_15_09(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[509] == 0 && love_over(5, 5, 0) && g_game.people[5].promise == -1 && is_free(5, g_game.date.today, 1, 1) && date_is(2, 18) && g_game.flag[904] && g_game.flag[900] && g_game.flag[508] == 0 && g_game.plan[g_game.date.today] == 8) {
        g_game.scene_kind = 15;
        g_game.scene = 9;
    }
}

// FUNCTION 0x411210
void scene_15_10(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[510] == 0 && love_over(5, 5, 0) && g_game.people[5].promise == -1 && is_free(5, g_game.date.today, 1, 1) && date_is(2, 27) && (g_game.flag[508] || g_game.flag[509])) {
        g_game.scene_kind = 15;
        g_game.scene = 10;
    }
}

// FUNCTION 0x411290
void scene_15_11(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[511] == 0 && g_game.people[5].promise == -1 && promise_today(25)) {
        g_game.scene_kind = 15;
        g_game.scene = 11;
    }
}

// FUNCTION 0x4112E0
void scene_15_13(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[513] == 0 && g_game.people[5].promise == -1 && love_over_906() && is_free(5, g_game.date.today, 1, 1) && is_free(5, g_game.date.today + 1, 1, 0)) {
        promise_of_day(g_game.date.today + 1);
        if (g_game.promise_now != -1) {
            g_game.scene_kind = 15;
            g_game.scene = 13;
        }
    }
}

// FUNCTION 0x411370
void scene_15_14(void)
{
    if (g_game.scene_kind == -1 && g_game.people[5].promise != -1 && g_game.days[g_game.people[5].promise] > g_game.date.today && g_game.promise_state[g_game.people[5].promise] == 2) {
        g_game.scene_kind = 15;
        g_game.scene = 14;
        g_game.promise_now = g_game.people[5].promise;
    }
}

// FUNCTION 0x4113C0
void scene_15_15(void)
{
    if (g_game.scene_kind == -1 && g_game.people[5].promise != -1 && g_game.days[g_game.people[5].promise] <= g_game.date.today && (g_game.promise_state[g_game.people[5].promise] == 2 || g_game.promise_state[g_game.people[5].promise] == 5)) {
            g_game.scene_kind = 15;
            g_game.scene = 15;
            g_game.promise_now = g_game.people[5].promise;
    }
}

// FUNCTION 0x411410
void scene_16_00(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[600] == 0 && date_is(12, 24)) {
        g_game.scene_kind = 16;
        g_game.scene = 0;
    }
}

// FUNCTION 0x411450
void scene_16_10(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[610] == 0 && date_is(12, 31)) {
        g_game.scene_kind = 16;
        g_game.scene = 10;
    }
}

// FUNCTION 0x411490
void scene_16_20(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[620] == 0 && date_is(12, 29) && g_game.plan[g_game.date.today] != 2 && g_game.flag[600] == 15) {
        g_game.scene_kind = 16;
        g_game.scene = 20;
    }
}

// FUNCTION 0x4114E0
void scene_16_21(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[621] == 0 && date_is(12, 30) && g_game.flag[600] == 15) {
        g_game.scene_kind = 16;
        g_game.scene = 21;
    }
}

// FUNCTION 0x411520
void scene_16_22(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[622] == 0 && date_is(12, 29) && g_game.plan[g_game.date.today] != 2 && g_game.flag[600] == 15) {
        g_game.scene_kind = 16;
        g_game.scene = 22;
    }
}

// FUNCTION 0x411570
void scene_16_31(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[631] == 0 && g_game.people[6].promise == -1 && promise_today(26)) {
        g_game.scene_kind = 16;
        g_game.scene = 31;
    }
}

// FUNCTION 0x4115C0
void scene_16_32(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[632] == 0 && g_game.promise_state[26] == 2 && g_game.days[26] > g_game.date.today) {
        g_game.scene_kind = 16;
        g_game.scene = 32;
        g_game.promise_now = 26;
    }
}

// FUNCTION 0x411610
void scene_16_40(void)
{
    if (g_game.scene_kind == -1) {
        g_game.scene_kind = 16;
        g_game.scene = 40;
    }
}

// FUNCTION 0x411630
void scene_16_41(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[640] == 1) {
        g_game.scene_kind = 16;
        g_game.scene = 41;
    }
}

// FUNCTION 0x411660
void scene_16_42(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[640] == 2) {
        g_game.scene_kind = 16;
        g_game.scene = 42;
    }
}

// FUNCTION 0x411690
void scene_16_43(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[640] == 3) {
        g_game.scene_kind = 16;
        g_game.scene = 43;
    }
}

// FUNCTION 0x4116C0
void scene_16_44(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[640] == 4) {
        g_game.scene_kind = 16;
        g_game.scene = 44;
    }
}

// FUNCTION 0x4116F0
void scene_16_45(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[640] == 5) {
        g_game.scene_kind = 16;
        g_game.scene = 45;
    }
}

// FUNCTION 0x411720
void scene_16_46(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[640] == 6) {
        g_game.scene_kind = 16;
        g_game.scene = 46;
    }
}

// FUNCTION 0x411750
void scene_16_47(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[640] == 7) {
        g_game.scene_kind = 16;
        g_game.scene = 47;
    }
}

// FUNCTION 0x411780
void scene_16_48(void)
{
    if (g_game.scene_kind == -1 && (date_in(12, 21, 12, 23) || date_in(2, 25, 2, 28)) && g_game.plan[g_game.date.today + 1] != 2) {
        g_game.scene_kind = 16;
        g_game.scene = 48;
    }
}

// FUNCTION 0x4117E0
void scene_16_50(void)
{
    if (g_game.scene_kind == -1 && date_is(2, 28) && g_game.flag[210] == 0 && g_game.flag[316] == 0) {
        g_game.scene_kind = 16;
        g_game.scene = 50;
    }
}

// FUNCTION 0x411820
void scene_16_60(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[660] == 0 && g_game.meet_day[g_game.date.today] == 0 && g_game.plan[g_game.date.today] == 7 && date_in(11, 10, 11, 30)) {
        g_game.scene_kind = 16;
        g_game.scene = 60;
    }
}

// FUNCTION 0x411880
void scene_16_61(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[661] == 0 && g_game.meet_day[g_game.date.today] == 0 && g_game.plan[g_game.date.today] == 7 && date_in(11, 30, 12, 20)) {
        g_game.scene_kind = 16;
        g_game.scene = 61;
    }
}

// FUNCTION 0x4118E0
void scene_16_62(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[662] == 0 && g_game.meet_day[g_game.date.today] == 0 && g_game.plan[g_game.date.today] == 7 && date_in(12, 20, 1, 10)) {
        g_game.scene_kind = 16;
        g_game.scene = 62;
    }
}

// FUNCTION 0x411940
void scene_16_63(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[663] == 0 && g_game.meet_day[g_game.date.today] == 0 && g_game.plan[g_game.date.today] == 3 && date_in(2, 2, 2, 13) && g_game.flag[410]) {
        g_game.scene_kind = 16;
        g_game.scene = 63;
    }
}

// FUNCTION 0x4119A0
void scene_16_64(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[664] == 0 && g_game.meet_day[g_game.date.today] == 0 && g_game.plan[g_game.date.today] == 7 && date_in(2, 13, 2, 28) && g_game.flag[410]) {
        g_game.scene_kind = 16;
        g_game.scene = 64;
    }
}

// FUNCTION 0x411A00
void scene_16_65(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[665] == 0 && g_game.plan[g_game.date.today] == 4 && date_in(11, 29, 11, 30) && no_promise_left()) {
        g_game.scene_kind = 16;
        g_game.scene = 65;
    }
}

// FUNCTION 0x411A60
void scene_16_66(void)
{
    if (g_game.scene_kind == -1 && g_game.flag[666] == 0 && g_game.plan[g_game.date.today] == 4 && date_in(11, 29, 11, 30) && g_game.flag[665] == 1 && no_promise_left()) {
        g_game.scene_kind = 16;
        g_game.scene = 66;
    }
}
