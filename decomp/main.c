/* What comes after what: title, new game or a kept one, and a day from morning to night. */
#include "wa.h"
#include "font.h"
#include "line.h"
#include "game.h"
#include "effect.h"
#include "frame.h"

// SYMBOL 0x438BE0 nothing
// SYMBOL 0x401020 f_401020
// SYMBOL 0x4240F0 game_loop
// SYMBOL 0x459730 g_459730
// SYMBOL 0x459734 g_459734
// SYMBOL 0x467E0C g_467e0c
// SYMBOL 0x4684EC g_4684ec
// SYMBOL 0x4684F8 g_4684f8
// SYMBOL 0x46FEA8 g_part
// SYMBOL 0x472ADC g_472adc
// SYMBOL 0x474394 g_474394
// SYMBOL 0x475600 g_475600

void nothing(void);
void f_401020(void);
void game_loop(void);
extern int g_459730;
extern int g_459734;
extern int g_467e0c;
extern int g_4684ec;
extern int g_4684f8;
extern int g_part;
extern int g_472adc;
extern int g_474394;
extern int g_475600;
void game_keep(void);
void game_new(int full);
void menu_show(void);
void title_free(void);
void title_init(void);

void game_begin(void);
void game_go_on(void);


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
    g_game.at_471428 = 0;
    g_475600 = 0;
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
    if (g_game.at_471424 != -1) {
        sound_free(g_game.at_471424);
        g_game.at_471424 = -1;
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
    g_475600 = 0;
}

// FUNCTION 0x423C30
void main_run(void)
{
    int n, done;

    g_474394 = -1;
    system_load();
    g_part = 4;
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 0, 0);
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 1, 0);
    f_401020();
    g_part = 4;
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 0, 0);
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 1, 0);
    opening();
    while (1) {
        parts_exit();
        parts_init();
        done = 0;
        g_467e0c = 1;
        g_4684ec = 0;
        game_new(1);
        while (done == 0) {
            if (g_474394 != -1) {
                n = g_474394;
                g_474394 = -1;
                if (n == -2) {
                    cd_play(g_hwnd, 21, 0, 0, 1, 1);
                    if (player_run()) {
                        game_begin();
                        done = 1;
                    } else {
                        cd_stop(g_hwnd, 1);
                    }
                } else if (n != -1) {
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
                        if (g_472adc == 1) {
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
            if (g_4684f8 == 0) game_loop();
            save_write(99, &g_system);
        }
        fade_to_black(10);
        screen_show_clear(0);
    }
}

// FUNCTION 0x423F30
void game_begin(void)
{
    g_459734 = 1;
    g_game.at_471420 = 21;
    g_459730 = 0;
}

// FUNCTION 0x423F50
void game_go_on(void)
{
    game_keep();
    g_459734 = 1;
    g_459730 = 1;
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
