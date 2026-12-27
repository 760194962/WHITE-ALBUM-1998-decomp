/* What comes after what: title, new game or a kept one, and a day from morning to night. */
#include "wa.h"
#include "font.h"
#include "line.h"
#include "game.h"
#include "effect.h"
#include "frame.h"

// SYMBOL 0x438BE0 nothing
// SYMBOL 0x401020 logo
// SYMBOL 0x459730 g_game_went_on
// SYMBOL 0x459734 g_play_first
// SYMBOL 0x467E0C g_right_button_on
// SYMBOL 0x4684EC g_window_was
// SYMBOL 0x4684F8 g_scene_left
// SYMBOL 0x46FEA8 g_part
// SYMBOL 0x472ADC g_slot_answer
// SYMBOL 0x474394 g_slot_chosen
// SYMBOL 0x475600 g_end_on

void nothing(void);
void logo(void);
void game_loop(void);
static int g_game_went_on;
extern int g_play_first;
extern int g_right_button_on;
extern int g_window_was;
extern int g_scene_left;
extern int g_part;
extern int g_slot_answer;
extern int g_slot_chosen;
extern int g_end_on;
void game_keep(void);
void game_new(int full);
void menu_show(void);
void title_free(void);
void title_init(void);

void game_begin(void);
void game_go_on(void);
// SYMBOL 0x404DC0 view_change
// SYMBOL 0x406200 card_show
// SYMBOL 0x406440 chara_place
// SYMBOL 0x4066F0 chara_set
// SYMBOL 0x40C6A0 date_set
// SYMBOL 0x40CCD0 stage_open
// SYMBOL 0x40CD70 stage_close
// SYMBOL 0x40CDD0 promises_find
// SYMBOL 0x40CEE0 scene_find_1
// SYMBOL 0x40CF00 scene_find_2
// SYMBOL 0x40CFA0 scene_find_3
// SYMBOL 0x40CFE0 scene_find_4
// SYMBOL 0x40D120 scene_find_5
// SYMBOL 0x40DA90 scene_10_13
// SYMBOL 0x40E720 scene_11_11
// SYMBOL 0x410C50 scene_15_00
// SYMBOL 0x411490 scene_16_20
// SYMBOL 0x4114E0 scene_16_21
// SYMBOL 0x411630 scene_16_41
// SYMBOL 0x411660 scene_16_42
// SYMBOL 0x411690 scene_16_43
// SYMBOL 0x4116C0 scene_16_44
// SYMBOL 0x4116F0 scene_16_45
// SYMBOL 0x411720 scene_16_46
// SYMBOL 0x411750 scene_16_47
// SYMBOL 0x417120 window_free
// SYMBOL 0x417E40 talk_close
// SYMBOL 0x41FBE0 topic_choose
// SYMBOL 0x421A80 week_run
// SYMBOL 0x423600 state_slide
// SYMBOL 0x423A50 state_reload
// SYMBOL 0x426570 meet_again
// SYMBOL 0x426890 meet_today
// SYMBOL 0x428E60 snow_start
// SYMBOL 0x429740 rain_start
// SYMBOL 0x42A020 blow_start
// SYMBOL 0x467DA4 g_hwnd
// SYMBOL 0x467DB0 g_page_shown
// SYMBOL 0x467DB4 g_line_shown
// SYMBOL 0x467DDC g_topics_on
// SYMBOL 0x471360 g_game
extern int g_line_shown, g_page_shown, g_topics_on;
void state_slide(int on, int now);
void window_free(void);
void state_reload(void);
void view_change(int n, int out, int in, int tint, int kind);
void blow_start(int mode, int ms);
void rain_start(int mode, int ms);
void snow_start(int mode, int ms);
void chara_place(int a1);
void chara_set(int a1);
void date_set(int day);
void card_show(int a1, int a2);
void scene_16_20(void);
void scene_16_21(void);
void scene_16_41(void);
void scene_16_42(void);
void scene_16_43(void);
void scene_16_44(void);
void scene_16_45(void);
void scene_16_46(void);
void scene_16_47(void);
void scene_10_13(void);
void scene_11_11(void);
void scene_15_00(void);
void promises_find(void);
void scene_find_1(void);
void scene_find_2(void);
void scene_find_3(void);
int meet_today(int go);
void scene_find_4(void);
void topic_choose(void);
void scene_find_5(int a1);
void stage_close(int a1, int a2, int a3);
void stage_open(int a1, int a2, int a3, int a4);
void meet_again(void);
void week_run(void);
void talk_close(void);


// FUNCTION 0x423A90
void parts_init(void)
{
    menu_show();
    logo_clear();
    sound_init();
    game_new(1);
    title_init();
    sys_clear();
    slots_clear();
    op_clear();
    end_clear();
    player_clear();
    reset_clear();
    gal_clear();
    room_clear();
    card_clear();
    topic_clear();
    week_clear();
    state_load();
    view_clear();
    chara_clear();
    talk_clear();
    pages_clear();
    choice_clear();
    pick_clear();
    answer_clear();
    script_clear();
    snow_init();
    snow_load();
    rain_init();
    nothing();
    blow_init();
    blow_load();
    g_game.tint = 0;
    g_end_on = 0;
}

// FUNCTION 0x423B40
void parts_exit(void)
{
    snow_stop(0);
    snow_free();
    rain_stop(0);
    nothing();
    blow_stop(0);
    blow_free();
    cd_stop(g_hwnd, 0);
    wave_close(0, 0, 0);
    if (g_game.sound != -1) {
        sound_free(g_game.sound);
        g_game.sound = -1;
    }
    logo_free();
    sound_exit();
    title_free();
    sys_free();
    slots_free();
    op_free();
    end_free();
    player_free();
    reset_free();
    gal_free();
    room_free();
    card_free();
    topic_free();
    week_free();
    state_free();
    view_free(0);
    chara_free();
    talk_free();
    pages_free();
    choice_free();
    pick_free();
    answer_free();
    script_free(-1);
    g_end_on = 0;
}

#ifdef WA_PORT
extern int g_title_at;
void hist_clear(void);                  /* src/port/history.c */

static int saves_any(void)
{
    Game g;
    int i;

    for (i = 0; i < 5; i++)
        if (save_load(i, &g) && g.head[0]) return 1;
    return 0;
}
#endif

// FUNCTION 0x423C30
void main_run(void)
{
    int n, done;

    g_slot_chosen = -1;
    system_load();
    g_part = 4;
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 0, 0);
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 1, 0);
    logo();
    g_part = 4;
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 0, 0);
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 1, 0);
    opening();
#ifdef WA_PORT      /* the debug menu of the port comes back here, with a state to go on from */
    if (setjmp(w32_restart)) {
        g_scene_left = 0;
        g_slot_chosen = -3;
        fade_to_black(10);
        screen_show_clear(0);
    }
#endif
    while (1) {
#ifdef WA_PORT
        hist_clear();
        if (saves_any()) g_title_at = 1;    /* the title opens on going on with a save */
#endif
        parts_exit();
        parts_init();
        done = 0;
        g_right_button_on = 1;
        g_window_was = 0;
        game_new(1);
        while (done == 0) {
            if (g_slot_chosen != -1) {
                n = g_slot_chosen;
                g_slot_chosen = -1;
                if (n == -2) {
                    cd_play(g_hwnd, 21, 0, 0, 1, 1);
                    if (player_run()) {
                        game_begin();
                        done = 1;
                    } else {
                        cd_stop(g_hwnd, 1);
                    }
                } else if (n != -1) {
#ifdef WA_PORT
                    if (n == -3) dbg_state(&g_game); else
#endif
                    save_load(n, &g_game);
                    game_go_on();
                    done = 1;
                }
            } else {
                switch (title_run(0)) {
                case -1:
                    opening();
                    break;
                case 0:
                    n = slots_run(3, 1);
                    if (n == -2) {
                        game_new(1);
                        cd_play(g_hwnd, 21, 0, 0, 1, 1);
                        if (player_run()) {
                            game_begin();
                            done = 1;
                        } else {
                            cd_stop(g_hwnd, 1);
                        }
                    } else if (n != -1) {
                        if (g_slot_answer == 1) {
                            game_new(1);
                            cd_play(g_hwnd, 21, 0, 0, 1, 1);
                            if (player_run()) {
                                game_begin();
                                done = 1;
                            } else {
                                cd_stop(g_hwnd, 1);
                            }
                        } else {
                            game_new(0);
                            cd_play(g_hwnd, 21, 0, 0, 1, 1);
                            game_begin();
                            done = 1;
                        }
                    }
                    break;
                case 1:
                    n = slots_run(0, 1);
                    if (n == -2) {
                        cd_play(g_hwnd, 21, 0, 0, 1, 1);
                        if (player_run()) {
                            game_begin();
                            done = 1;
                        } else {
                            cd_stop(g_hwnd, 1);
                        }
                    } else if (n != -1) {
                        game_go_on();
                        done = 1;
                    }
                    break;
                case 2:
                    reset_run();
                    break;
                case 3:
                    cd_play(g_hwnd, 19, 0, 0, 1, 1);
                    gallery();
                    cd_stop(g_hwnd, 1);
                    break;
                case 5:
                    music_room();
                    break;
                case 4:
                    PostMessageA(g_hwnd, 16, 0, 0);
                    break;
                }
            }
        }
        if (done == 1) {
            pal_load_num("wasys1.pak", "n2pal%03d.c16", 0, 0);
            pal_load_num("wasys1.pak", "n2pal%03d.c16", 1, 0);
            if (g_scene_left == 0) game_loop();
            save_write(99, &g_system);
        }
        fade_to_black(10);
        screen_show_clear(0);
    }
}

// FUNCTION 0x423F30
void game_begin(void)
{
    g_play_first = 1;
    g_game.music = 21;
    g_game_went_on = 0;
}

// FUNCTION 0x423F50
void game_go_on(void)
{
    game_keep();
    g_play_first = 1;
    g_game_went_on = 1;
}

/* What a day's plan costs, or gives, in health. */
// FUNCTION 0x423F70
void day_cost(void)
{
    if (date_is(12, 29) == 1 && g_game.flag[600] == 15) return;
    switch (g_game.plan[g_game.date.today]) {
    case 1:
        hp_sub_slow(5);
        return;
    case 3:
        hp_sub_slow(5);
        return;
    case 4:
        hp_sub_slow(5);
        return;
    case 5:
        love_add(4, 1);
        hp_sub_slow(5);
        return;
    case 7:
        hp_sub_slow(10);
        return;
    case 6:
        hp_sub_slow(15);
        return;
    case 8:
        hp_sub_slow(10);
        return;
    case 2:
        hp_add_slow(100);
        return;
    }
}

/* 1 when there is health enough for the day's plan, 2 when not, 0 without a plan. */
// FUNCTION 0x424010
int day_state(void)
{
    if (date_is(12, 29) == 1 && g_game.flag[600] == 15) return 1;
    switch (g_game.plan[g_game.date.today]) {
    case 1:
        return g_game.hp - 5 > 0 ? 1 : 2;
    case 3:
        return g_game.hp - 5 > 0 ? 1 : 2;
    case 4:
        return g_game.hp - 5 > 0 ? 1 : 2;
    case 5:
        return g_game.hp - 5 > 0 ? 1 : 2;
    case 7:
        return g_game.hp - 10 > 0 ? 1 : 2;
    case 6:
        return g_game.hp - 15 > 0 ? 1 : 2;
    case 8:
        return g_game.hp - 10 > 0 ? 1 : 2;
    case 2:
        return 1;
    }
    return g_game.hp <= 0 ? 2 : 0;
}

// FUNCTION 0x4240F0
void game_loop(void)
{
    int over;
    int bg;
    int kind;
    int weather;
    int rate;
    int chara;
    int shown;
    int r;
    int i;

    over = 0;
    g_scene_left = 0;
    shown = g_game.status_on;
    chara = g_game.chara;
    weather = g_game.weather;
    rate = g_game.weather_rate;
    kind = g_game.view_kind;
    bg = g_game.view_id;
    state_slide(0, 1);
    window_free();
    state_reload();
    if (g_game.music != -1 && g_game_went_on == 1) {
        cd_play(g_hwnd, g_game.music, 0, 0, 1, 1);
    }
    view_change(g_game.view_id, 1, 0, 2, kind);
    switch (weather) {
    case 3:
        blow_start(1, rate);
        break;
    case 2:
        rain_start(1, rate);
        break;
    case 1:
        snow_start(1, rate);
        break;
    }
    chara_place(bg);
    chara_set(chara);
    view_change(bg, 0, 2, 2, kind);
    state_slide(shown, 0);
    g_line_shown = 1;
    g_page_shown = 1;
    g_end_on = 0;
    while (1) {
        if (g_scene_left || over) {
            break;
        }
        switch (g_game.step) {
        case 20:
            date_set(g_game.date.today + 1);
            g_game.step = 0;
            break;
        case 0:
            card_show(g_game.date.today - 1, g_game.date.today);
            g_game.today_plan = g_game.plan[g_game.date.today];
            g_game.scene_kind = -1;
            scene_16_20();
            scene_16_21();
            scene_16_41();
            scene_16_42();
            scene_16_43();
            scene_16_44();
            scene_16_45();
            scene_16_46();
            scene_16_47();
            scene_10_13();
            scene_11_11();
            scene_15_00();
            g_game.step = 1;
            break;
        case 1:
            if (g_game.scene_kind != -1 && g_game.scene_kind != 2) {
                state_slide(0, 0);
                g_game.outcome = 9;
                game_play(g_game.scene_kind, g_game.scene, g_game.mes_id);
                switch (g_game.outcome) {
                case 4:
                    g_game.step = 6;
                    break;
                case 6:
                    g_game.step = 16;
                    break;
                case 9:
                    g_game.step = 2;
                    break;
                case 5:
                case 7:
                case 8:
                default:
                    g_game.step = 18;
                    break;
                }
            } else {
                if (g_game.today_plan == 2 || g_game.today_plan == 3 || g_game.today_plan == 4 || g_game.today_plan == 5 || g_game.today_plan == 6 || g_game.today_plan == 7) {
                    game_play(2, g_game.today_plan, g_game.mes_id);
                }
                g_game.step = 2;
            }
            break;
        case 2:
            promises_find();
            scene_find_1();
            if (g_game.scene_kind == -1) {
                g_game.step = 4;
            } else {
                state_slide(0, 0);
                g_game.step = 3;
            }
            break;
        case 3:
            g_game.outcome = 1;
            game_play(g_game.scene_kind, g_game.scene, g_game.mes_id);
            switch (g_game.outcome) {
            case 1:
                g_game.step = 16;
                break;
            case 8:
                g_game.step = 2;
                break;
            case 9:
                g_game.step = 4;
                break;
            default:
                g_game.step = 18;
                break;
            }
            break;
        case 4:
            promises_find();
            scene_find_2();
            if (g_game.scene_kind == -1) {
                g_game.step = 7;
            } else {
                state_slide(0, 0);
                g_game.step = 5;
            }
            break;
        case 5:
            g_game.outcome = 2;
            game_play(g_game.scene_kind, g_game.scene, g_game.mes_id);
            switch (g_game.outcome) {
            case 2:
                g_game.step = 16;
                break;
            case 8:
                g_game.step = 4;
                break;
            case 9:
                g_game.step = 7;
                break;
            default:
                g_game.step = 18;
                break;
            }
            break;
        case 7:
            promises_find();
            scene_find_3();
            if (g_game.scene_kind == -1) {
                g_game.step = 6;
            } else {
                state_slide(0, 0);
                g_game.step = 8;
            }
            break;
        case 8:
            g_game.outcome = 3;
            game_play(g_game.scene_kind, g_game.scene, g_game.mes_id);
            switch (g_game.outcome) {
            case 3:
                g_game.step = 16;
                break;
            case 8:
                g_game.step = 7;
                break;
            case 9:
                g_game.step = 6;
                break;
            default:
                g_game.step = 18;
                break;
            }
            break;
        case 6:
            g_game.plan_days[g_game.plan[g_game.date.today]]++;
            promises_find();
            meet_today(0);
            g_game.step = 9;
            break;
        case 9:
            promises_find();
            scene_find_4();
            if (g_game.scene_kind == -1) {
                g_game.step = 11;
            } else {
                state_slide(0, 0);
                g_game.step = 10;
            }
            break;
        case 10:
            g_game.outcome = 4;
            game_play(g_game.scene_kind, g_game.scene, g_game.mes_id);
            switch (g_game.outcome) {
            case 4:
                g_game.step = 16;
                break;
            case 8:
                g_game.step = 9;
                break;
            case 9:
                g_game.step = 11;
                break;
            default:
                g_game.step = 18;
                break;
            }
            break;
        case 11:
            promises_find();
            meet_today(1);
            if (g_game.place != -1 && g_game.scene_kind != -1 && g_game.scene != -1) {
                if (g_game.who != -1) {
                    state_slide(1, 0);
                    g_game.step = 12;
                } else {
                    state_slide(1, 0);
                    g_game.step = 15;
                }
            } else {
                g_game.step = 16;
            }
            break;
        case 12:
            game_play(g_game.scene_kind, g_game.scene, g_game.mes_id);
            g_game.step = g_topics_on ? 13 : 16;
            break;
        case 13:
            game_keep();
            topic_choose();
            g_game.step = 14;
            break;
        case 14:
        case 15:
            game_play(g_game.scene_kind, g_game.scene, g_game.mes_id);
            g_game.step = 16;
            break;
        case 16:
            g_game.plan[g_game.date.today] = g_game.today_plan;
            promises_find();
            r = day_state();
            scene_find_5(r);
            if (g_game.scene_kind == -1) {
                if (r) {
                    stage_close(2003, 2, 6);
                    state_slide(1, 0);
                    day_cost();
                }
                g_game.step = 18;
            } else if (g_game.scene_kind == 16 && g_game.scene == 22) {
                stage_close(2003, 2, 6);
                state_slide(1, 0);
                day_cost();
                g_game.step = 17;
            } else if (g_game.scene_kind == 16 && g_game.scene == 40) {
                stage_close(2003, 2, 6);
                state_slide(1, 0);
                day_cost();
                g_game.step = 17;
            } else if (g_game.scene_kind == 16 && g_game.scene == 48) {
                stage_close(2003, 2, 6);
                state_slide(1, 0);
                day_cost();
                g_game.step = 17;
            } else {
                state_slide(0, 0);
                g_game.step = 17;
            }
            break;
        case 17:
            g_game.outcome = 6;
            game_play(g_game.scene_kind, g_game.scene, g_game.mes_id);
            if (g_game.outcome != 8) {
                if (g_scene_left == 0 && !(g_game.scene_kind == 16 && g_game.scene == 22 || g_game.scene_kind == 16 && g_game.scene == 40 || g_game.scene_kind == 16 && g_game.scene == 48)) {
                    r = day_state();
                    if (r) {
                        stage_close(2003, 2, 6);
                        state_slide(1, 0);
                        day_cost();
                    }
                }
                g_game.step = 18;
            } else {
                g_game.step = 16;
            }
            break;
        case 18:
            if (g_game.plan[g_game.date.today + 1]) {
                state_slide(0, 0);
            }
            if (g_game.date.today == 120) {
                over = 1;
            }
            g_game.step = 19;
            break;
        case 19:
            if (g_game.plan[g_game.date.today + 1] == 0) {
                stage_open(2003, 2, 2, 6);
                meet_again();
                game_keep();
                week_run();
                state_slide(0, 0);
            }
            g_game.step = 21;
            break;
        case 21:
            talk_close();
            state_slide(0, 0);
            if (g_game.view_id) {
                view_change(0, 2, 1, 2, 0);
            }
            if (g_game.music != -1) {
                cd_stop(g_hwnd, 1);
                g_game.music = -1;
            }
            g_game.step = 20;
            for (i = 0; i < 8; i++) {
                g_game.people[i].can_meet = 1;
            }
            g_game.who = -1;
            g_game.place = -1;
            g_game.tint = 0;
            break;
        }
    }
}
