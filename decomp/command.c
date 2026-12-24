/* The commands of a scene's script, one after another until it ends. */
#include "wa.h"
#include "font.h"
#include "game.h"
#include "day.h"
#include "effect.h"
#include "frame.h"
#include "line.h"
#include "weather.h"
#include "gallery.h"

// SYMBOL 0x401020 logo
// SYMBOL 0x404DC0 view_change
// SYMBOL 0x406DD0 end_start
// SYMBOL 0x406FB0 end_run
// SYMBOL 0x408DC0 script_push
// SYMBOL 0x408E50 script_pop
// SYMBOL 0x408EE0 script_go
// SYMBOL 0x408F80 script_back
// SYMBOL 0x408F90 day_from
// SYMBOL 0x40C650 date_add
// SYMBOL 0x40C740 exp_add
// SYMBOL 0x40C7B0 lies_add
// SYMBOL 0x40C7D0 lies_sub
// SYMBOL 0x40C7F0 love_add
// SYMBOL 0x40C830 love_sub
// SYMBOL 0x40C860 love_add_type
// SYMBOL 0x40C8D0 love_sub_type
// SYMBOL 0x40C940 karma_chance
// SYMBOL 0x40CAA0 promise_make
// SYMBOL 0x40CB80 plan_set
// SYMBOL 0x4170B0 mes_free
// SYMBOL 0x417120 window_free
// SYMBOL 0x417140 mes_load
// SYMBOL 0x417D20 talk_item
// SYMBOL 0x417E40 talk_close
// SYMBOL 0x418580 line_item
// SYMBOL 0x4186A0 page_item
// SYMBOL 0x419150 choice_run_log
// SYMBOL 0x419350 choice_run
// SYMBOL 0x4198C0 pick_run
// SYMBOL 0x41EEE0 opening
// SYMBOL 0x41FBE0 topic_choose
// SYMBOL 0x41FE80 topic_demo
// SYMBOL 0x422390 week_demo
// SYMBOL 0x4235E0 state_show
// SYMBOL 0x4237E0 hp_add_slow
// SYMBOL 0x4238E0 hp_sub_slow
// SYMBOL 0x4239D0 karma_add
// SYMBOL 0x423A00 karma_sub
// SYMBOL 0x425F70 game_keep
// SYMBOL 0x451274 g_script_from
// SYMBOL 0x451278 g_script_at
// SYMBOL 0x467DDC g_topics_on
// SYMBOL 0x4684F8 g_scene_left
// SYMBOL 0x46FE44 g_ends_n
// SYMBOL 0x46FEA8 g_part

void mes_load(int, int);
extern int *g_script_from;
extern int *g_script_at;

#define NEXT (*g_script_at++)

void date_add(int days);
void hp_add_slow(int n);
void hp_sub_slow(int n);
void karma_add(int a1);
void karma_sub(int a1);
void exp_add(int kind);
void love_add(int a1, int a2);
void love_sub(int a1, int a2);
void love_add_type(int a1, int a2, int a3, int a4);
void love_sub_type(int a1, int a2, int a3, int a4);
void lies_add(int a1);
void lies_sub(int a1);
void talk_item(int a1, int a2);
void line_item(int a1, int a2);
void page_item(int a1, int a2);
void mes_free(int a1);
int choice_run_log(int a1);
int pick_run(int a1);
int karma_chance(void);
void talk_close(void);
void state_show(int a1);
void view_change(int, int, int, int, int);
void topic_choose(void);
int promise_make(int who, int n, int kind, int day, int days);
int plan_set(int a1, int a2, int a3, int a4);
void opening(void);
void window_free(void);
void logo(void);
void end_run(int a1);
void topic_demo(int n);
void end_start(int a1);
int choice_run(int n);
void week_demo(int *keys);
int day_from(int kind, int n);
extern int g_topics_on;
extern int g_ends_n;
extern int g_part;
extern int g_scene_left;
int script_push(void);
void script_pop(void);
void script_go(int a1, int a2, int a3, int a4, int a5);
void script_back(void);


// FUNCTION 0x409000
void script_run(void)
{
    int done = 0;
    ADDR n[10], i;

    while (1) {
        if (g_scene_left || g_script_at == 0 || done == 1) break;
        if (*g_script_at == 21) {
            g_game.script_pos = (DWORD)((ADDR)g_script_at - (ADDR)g_script_from) >> 2;
            game_keep();
        }
        n[9] = NEXT;
        switch (n[9]) {
        case 0:
            done = 1;
            break;
        case 1:
            n[0] = NEXT;
            date_add(n[0]);
            break;
        case 2:
            n[0] = NEXT;
            hp_add_slow(n[0]);
            break;
        case 3:
            n[0] = NEXT;
            hp_sub_slow(n[0]);
            break;
        case 4:
            n[0] = NEXT;
            karma_add(n[0]);
            break;
        case 5:
            n[0] = NEXT;
            karma_sub(n[0]);
            break;
        case 6:
            karma_add((g_game.lies + 3) * g_game.lies);
            break;
        case 7:
            n[0] = NEXT;
            exp_add(n[0]);
            break;
        case 8:
            n[0] = NEXT; n[1] = NEXT;
            love_add(n[0], n[1]);
            break;
        case 9:
            n[0] = NEXT; n[1] = NEXT;
            love_sub(n[0], n[1]);
            break;
        case 10:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT;
            love_add_type(n[0], n[1], n[2], n[3]);
            break;
        case 11:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT;
            love_sub_type(n[0], n[1], n[2], n[3]);
            break;
        case 12:
            n[0] = NEXT;
            lies_add(n[0]);
            break;
        case 13:
            n[0] = NEXT;
            lies_sub(n[0]);
            break;
        case 14:
            g_game.lies = 0;
            break;
        case 21:
            n[0] = NEXT;
            talk_item(0, n[0]);
            break;
        case 22:
            n[0] = NEXT; n[1] = NEXT;
            talk_item(n[0], n[1]);
            break;
        case 23:
            n[0] = NEXT;
            line_item(0, n[0]);
            break;
        case 24:
            n[0] = NEXT; n[1] = NEXT;
            line_item(n[0], n[1]);
            break;
        case 25:
            n[0] = NEXT;
            page_item(0, n[0]);
            break;
        case 26:
            n[0] = NEXT; n[1] = NEXT;
            page_item(n[0], n[1]);
            break;
        case 27:
            n[0] = NEXT; n[1] = NEXT;
            mes_load(n[0], n[1]);
            break;
        case 28:
            n[0] = NEXT;
            mes_free(n[0]);
            break;
        case 50:
            n[0] = NEXT;
            g_script_at += choice_run_log(n[0]) * 2;
            break;
        case 51:
            n[0] = NEXT;
            g_script_at += pick_run(n[0]) * 2;
            break;
        case 55:
            if (karma_chance() == 0) g_script_at += 2;
            break;
        case 56:
            if (g_game.promise_now != -1 && g_game.broken_how[g_game.promise_now] == 0) g_script_at += 2;
            break;
        case 61:
            n[0] = NEXT;
            g_script_at += n[0];
            break;
        case 62:
            g_script_at = g_script_from + *g_script_at;
            break;
        case 70:
            n[0] = NEXT;
            script_go(0, -1, -1, n[0], -1);
            break;
        case 71:
            n[0] = NEXT; n[1] = NEXT;
            script_go(1, n[0], -1, n[1], -1);
            break;
        case 72:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            script_go(2, n[0], -1, n[1], n[2]);
            break;
        case 73:
            n[0] = NEXT; n[1] = NEXT;
            script_go(3, -1, n[0], n[1], -1);
            break;
        case 80:
            n[0] = NEXT;
            if (script_push() == 0) script_go(0, -1, -1, n[0], -1);
            break;
        case 81:
            n[0] = NEXT; n[1] = NEXT;
            if (script_push() == 0) script_go(1, n[0], -1, n[1], -1);
            break;
        case 82:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (script_push() == 0) script_go(2, n[0], -1, n[1], n[2]);
            break;
        case 83:
            n[0] = NEXT; n[1] = NEXT;
            if (script_push() == 0) script_go(3, -1, n[0], n[1], -1);
            break;
        case 84:
            script_back();
            break;
        case 100:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            talk_close();
            state_show(0);
            view_change(n[0], n[1], n[2], 2, 0);
            state_show(1);
            break;
        case 150:
            g_game.script_pos = (DWORD)
            ((ADDR)g_script_at - (ADDR)g_script_from) >> 2;
            game_keep();
            break;
        case 200:
            if (script_push() == 0) {
                topic_choose();
                script_pop();
            }
            break;
        case 300:
            n[0] = NEXT; n[1] = NEXT;
            g_game.flag[n[0]] = n[1];
            break;
        case 301:
            n[0] = NEXT;
            g_game.flag[n[0]] = 1;
            break;
        case 302:
            n[0] = NEXT;
            g_game.flag[n[0]] = 0;
            break;
        case 303:
            n[0] = NEXT;
            g_game.flag[n[0]]++;
            break;
        case 304:
            n[0] = NEXT;
            g_game.flag[n[0]]--;
            break;
        case 305:
            n[0] = NEXT; n[1] = NEXT;
            g_game.flag[n[0]] += n[1];
            break;
        case 306:
            n[0] = NEXT; n[1] = NEXT;
            g_game.flag[n[0]] -= n[1];
            break;
        case 307:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.flag[n[0]] == (BYTE)n[1]) g_script_at += n[2];
            break;
        case 308:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.flag[n[0]] != (BYTE)n[1]) g_script_at += n[2];
            break;
        case 309:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.flag[n[0]] >= (BYTE)n[1]) g_script_at += n[2];
            break;
        case 310:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.flag[n[0]] <= (BYTE)n[1]) g_script_at += n[2];
            break;
        case 311:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.flag[n[0]] > (BYTE)n[1]) g_script_at += n[2];
            break;
        case 312:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.flag[n[0]] < (BYTE)n[1]) g_script_at += n[2];
            break;
        case 313:
            n[0] = NEXT; n[1] = NEXT;
            if (g_game.flag[n[0]]) g_script_at += n[1];
            break;
        case 314:
            n[0] = NEXT; n[1] = NEXT;
            if (g_game.flag[n[0]] == 0) g_script_at += n[1];
            break;
        case 315:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.flag[n[0]] == (BYTE)n[1]) g_script_at = g_script_from + n[2];
            break;
        case 316:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.flag[n[0]] != (BYTE)n[1]) g_script_at = g_script_from + n[2];
            break;
        case 317:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.flag[n[0]] >= (BYTE)n[1]) g_script_at = g_script_from + n[2];
            break;
        case 318:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.flag[n[0]] <= (BYTE)n[1]) g_script_at = g_script_from + n[2];
            break;
        case 319:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.flag[n[0]] > (BYTE)n[1]) g_script_at = g_script_from + n[2];
            break;
        case 320:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.flag[n[0]] < (BYTE)n[1]) g_script_at = g_script_from + n[2];
            break;
        case 321:
            n[0] = NEXT; n[1] = NEXT;
            if (g_game.flag[n[0]]) g_script_at = g_script_from + n[1];
            break;
        case 322:
            n[0] = NEXT; n[1] = NEXT;
            if (g_game.flag[n[0]] == 0) g_script_at = g_script_from + n[1];
            break;
        case 323:
            n[0] = NEXT;
            g_script_at += g_game.flag[n[0]] * 2;
            break;
        case 324:
            switch (g_game.flag[903]) {
            case 0:
                break;
            case 1:
                g_script_at += 2;
                break;
            default:
                g_script_at += 4;
                break;
            }
            break;
        case 350:
            g_game.outcome = 0;
            break;
        case 351:
            g_game.outcome = 1;
            break;
        case 352:
            g_game.outcome = 2;
            break;
        case 353:
            g_game.outcome = 3;
            break;
        case 354:
            g_game.outcome = 4;
            break;
        case 355:
            g_game.outcome = 5;
            break;
        case 356:
            g_game.outcome = 6;
            break;
        case 357:
            g_game.outcome = 7;
            break;
        case 358:
            g_game.outcome = 8;
            break;
        case 359:
            g_game.outcome = 9;
            break;
        case 400:
            n[0] = NEXT;
            g_game.people[n[0]].on = 1;
            break;
        case 401:
            n[0] = NEXT;
            g_game.people[n[0]].on = 0;
            break;
        case 402:
            n[0] = NEXT;
            g_game.people[n[0]].can_meet = 0;
            break;
        case 410:
            n[0] = NEXT; n[1] = NEXT;
            g_game.people[n[0]].open[n[1]] = 1;
            break;
        case 411:
            n[0] = NEXT; n[1] = NEXT;
            g_game.people[n[0]].open[n[1]] = 0;
            break;
        case 420:
            n[0] = NEXT; n[1] = NEXT;
            g_game.people[n[0]].call = n[1];
            break;
        case 600:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT;
            g_game.people[n[0]].seen[n[1]][n[2]][n[3]] = n[4];
            break;
        case 601:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT;
            g_game.people[n[0]].seen[n[1]][n[2]][n[3]] = 1;
            break;
        case 602:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT;
            g_game.people[n[0]].seen[n[1]][n[2]][n[3]] = 0;
            break;
        case 603:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT;
            g_game.people[n[0]].seen[n[1]][n[2]][n[3]]++;
            break;
        case 604:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT;
            g_game.people[n[0]].seen[n[1]][n[2]][n[3]]--;
            break;
        case 605:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT;
            g_game.people[n[0]].seen[n[1]][n[2]][n[3]] += n[4];
            break;
        case 606:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT;
            g_game.people[n[0]].seen[n[1]][n[2]][n[3]] -= n[4];
            break;
        case 607:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT; n[5] = NEXT;
            if ((BYTE)g_game.people[n[0]].seen[n[1]][n[2]][n[3]] == (BYTE)n[4]) g_script_at += n[5];
            break;
        case 608:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT; n[5] = NEXT;
            if ((BYTE)g_game.people[n[0]].seen[n[1]][n[2]][n[3]] != (BYTE)n[4]) g_script_at += n[5];
            break;
        case 609:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT; n[5] = NEXT;
            if ((BYTE)g_game.people[n[0]].seen[n[1]][n[2]][n[3]] >= (BYTE)n[4]) g_script_at += n[5];
            break;
        case 610:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT; n[5] = NEXT;
            if ((BYTE)g_game.people[n[0]].seen[n[1]][n[2]][n[3]] <= (BYTE)n[4]) g_script_at += n[5];
            break;
        case 611:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT; n[5] = NEXT;
            if ((BYTE)g_game.people[n[0]].seen[n[1]][n[2]][n[3]] > (BYTE)n[4]) g_script_at += n[5];
            break;
        case 612:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT; n[5] = NEXT;
            if ((BYTE)g_game.people[n[0]].seen[n[1]][n[2]][n[3]] < (BYTE)n[4]) g_script_at += n[5];
            break;
        case 613:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT;
            if ((BYTE)g_game.people[n[0]].seen[n[1]][n[2]][n[3]]) g_script_at += n[4];
            break;
        case 614:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT;
            if ((BYTE)g_game.people[n[0]].seen[n[1]][n[2]][n[3]] == 0) g_script_at += n[4];
            break;
        case 615:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT; n[5] = NEXT;
            if ((BYTE)g_game.people[n[0]].seen[n[1]][n[2]][n[3]] == (BYTE)n[4]) g_script_at = g_script_from + n[5];
            break;
        case 616:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT; n[5] = NEXT;
            if ((BYTE)g_game.people[n[0]].seen[n[1]][n[2]][n[3]] != (BYTE)n[4]) g_script_at = g_script_from + n[5];
            break;
        case 617:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT; n[5] = NEXT;
            if ((BYTE)g_game.people[n[0]].seen[n[1]][n[2]][n[3]] >= (BYTE)n[4]) g_script_at = g_script_from + n[5];
            break;
        case 618:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT; n[5] = NEXT;
            if ((BYTE)g_game.people[n[0]].seen[n[1]][n[2]][n[3]] <= (BYTE)n[4]) g_script_at = g_script_from + n[5];
            break;
        case 619:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT; n[5] = NEXT;
            if ((BYTE)g_game.people[n[0]].seen[n[1]][n[2]][n[3]] > (BYTE)n[4]) g_script_at = g_script_from + n[5];
            break;
        case 620:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT; n[5] = NEXT;
            if ((BYTE)g_game.people[n[0]].seen[n[1]][n[2]][n[3]] < (BYTE)n[4]) g_script_at = g_script_from + n[5];
            break;
        case 621:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT;
            if ((BYTE)g_game.people[n[0]].seen[n[1]][n[2]][n[3]]) g_script_at = g_script_from + n[4];
            break;
        case 622:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT;
            if ((BYTE)g_game.people[n[0]].seen[n[1]][n[2]][n[3]] == 0) g_script_at = g_script_from + n[4];
            break;
        case 623:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT;
            g_script_at += (BYTE)g_game.people[n[0]].seen[n[1]][n[2]][n[3]] * 2;
            break;
        case 430:
            g_game.type = type_of(g_game.type_value);
            break;
        case 431:
            g_game.type_value++;
            break;
        case 432:
            g_game.type_value--;
            break;
        case 435:
            n[0] = NEXT;
            g_game.promise_state[n[0]] = 1;
            break;
        case 436:
            n[0] = NEXT;
            g_game.promise_state[n[0]] = 2;
            break;
        case 437:
            n[0] = NEXT;
            g_game.promise_state[n[0]] = 3;
            break;
        case 438:
            n[0] = NEXT;
            g_game.promise_state[n[0]] = 4;
            break;
        case 439:
            n[0] = NEXT;
            g_game.promise_state[n[0]] = 5;
            break;
        case 440:
            n[0] = NEXT; n[1] = NEXT;
            g_game.promise_state[n[0]] = n[1];
            break;
        case 441:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT;
            if (promise_make(n[0], n[1], n[2], day_from(0, n[3]), n[4])) g_script_at += 2;
            break;
        case 442:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT;
            if (promise_make(n[0], n[1], n[2], day_from(1, n[3]), n[4])) g_script_at += 2;
            break;
        case 443:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT;
            if (promise_make(n[0], n[1], n[2], day_from(2, n[3]), n[4])) g_script_at += 2;
            break;
        case 444:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT; n[4] = NEXT;
            if (promise_make(n[0], n[1], n[2], day_from(3, n[3]), n[4])) g_script_at += 2;
            break;
        case 445:
            if (g_game.promise_now != -1) g_game.promise_state[g_game.promise_now] = 4;
            break;
        case 446:
            if (g_game.promise_now != -1) g_game.promise_state[g_game.promise_now] = 5;
            break;
        case 530:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT;
            if (plan_set(n[0], n[1], day_from(0, n[2]), n[3])) g_script_at += 2;
            break;
        case 531:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT;
            if (plan_set(n[0], n[1], day_from(1, n[2]), n[3])) g_script_at += 2;
            break;
        case 532:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT;
            if (plan_set(n[0], n[1], day_from(2, n[2]), n[3])) g_script_at += 2;
            break;
        case 533:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT; n[3] = NEXT;
            if (plan_set(n[0], n[1], day_from(3, n[2]), n[3])) g_script_at += 2;
            break;
        case 534:
            n[0] = NEXT;
            g_game.plan[g_game.date.today] = g_game.today_plan = n[0];
            break;
        case 539:
            n[0] = NEXT;
            g_game.plan[g_game.date.today + 1] = n[0];
            break;
        case 535:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.date.today >= n[0] && g_game.date.today <= n[1]) g_script_at = g_script_from + n[2];
            break;
        case 536:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.date.today < n[0] || g_game.date.today > n[1]) g_script_at = g_script_from + n[2];
            break;
        case 537:
            n[0] = NEXT; n[1] = NEXT;
            if (g_game.date.wday == n[0]) g_script_at = g_script_from + n[1];
            break;
        case 538:
            n[0] = NEXT; n[1] = NEXT;
            if (g_game.date.wday != n[0]) g_script_at = g_script_from + n[1];
            break;
        case 450:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.people[n[0]].love == n[1]) g_script_at += n[2];
            break;
        case 451:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.people[n[0]].love != n[1]) g_script_at += n[2];
            break;
        case 452:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.people[n[0]].love >= n[1]) g_script_at += n[2];
            break;
        case 453:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.people[n[0]].love <= n[1]) g_script_at += n[2];
            break;
        case 454:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.people[n[0]].love > n[1]) g_script_at += n[2];
            break;
        case 455:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.people[n[0]].love < n[1]) g_script_at += n[2];
            break;
        case 456:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.people[n[0]].love == n[1]) g_script_at = g_script_from + n[2];
            break;
        case 457:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.people[n[0]].love != n[1]) g_script_at = g_script_from + n[2];
            break;
        case 458:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.people[n[0]].love >= n[1]) g_script_at = g_script_from + n[2];
            break;
        case 459:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.people[n[0]].love <= n[1]) g_script_at = g_script_from + n[2];
            break;
        case 460:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.people[n[0]].love > n[1]) g_script_at = g_script_from + n[2];
            break;
        case 461:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.people[n[0]].love < n[1]) g_script_at = g_script_from + n[2];
            break;
        case 462:
            n[0] = NEXT; n[1] = NEXT;
            for (i = 0; i < 8; i++) {
                if (i != n[0] && g_game.people[n[0]].love < g_game.people[i].love) break;
            }
            if (i == 8) g_script_at = g_script_from + n[1];
            break;
        case 463:
            n[0] = NEXT; n[1] = NEXT;
            for (i = 0; i < 8; i++) {
                if (i != n[0] && g_game.people[n[0]].love < g_game.people[i].love) break;
            }
            if (i != 8) g_script_at = g_script_from + n[1];
            break;
        case 464:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.people[n[0]].love == g_game.people[n[1]].love) g_script_at = g_script_from + n[2];
            break;
        case 465:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.people[n[0]].love != g_game.people[n[1]].love) g_script_at = g_script_from + n[2];
            break;
        case 466:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.people[n[0]].love >= g_game.people[n[1]].love) g_script_at = g_script_from + n[2];
            break;
        case 467:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.people[n[0]].love <= g_game.people[n[1]].love) g_script_at = g_script_from + n[2];
            break;
        case 468:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.people[n[0]].love > g_game.people[n[1]].love) g_script_at = g_script_from + n[2];
            break;
        case 469:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.people[n[0]].love < g_game.people[n[1]].love) g_script_at = g_script_from + n[2];
            break;
        case 490:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.plan[day_from(0, n[1])] == n[0]) g_script_at = g_script_from + n[2];
            break;
        case 491:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.plan[day_from(0, n[1])] != n[0]) g_script_at = g_script_from + n[2];
            break;
        case 492:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.plan[day_from(1, n[1])] == n[0]) g_script_at = g_script_from + n[2];
            break;
        case 493:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.plan[day_from(1, n[1])] != n[0]) g_script_at = g_script_from + n[2];
            break;
        case 494:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.plan[day_from(2, n[1])] == n[0]) g_script_at = g_script_from + n[2];
            break;
        case 495:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.plan[day_from(2, n[1])] != n[0]) g_script_at = g_script_from + n[2];
            break;
        case 496:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.plan[day_from(3, n[1])] == n[0]) g_script_at = g_script_from + n[2];
            break;
        case 497:
            n[0] = NEXT; n[1] = NEXT; n[2] = NEXT;
            if (g_game.plan[day_from(3, n[1])] != n[0]) g_script_at = g_script_from + n[2];
            break;
        case 500:
            n[0] = NEXT; n[1] = NEXT;
            if (g_game.place == n[0]) g_script_at = g_script_from + n[2];
            break;
        case 501:
            n[0] = NEXT; n[1] = NEXT;
            if (g_game.place != n[0]) g_script_at = g_script_from + n[2];
            break;
        case 510:
            g_topics_on = 1;
            break;
        case 511:
            g_topics_on = 0;
            break;
        case 520:
            switch (g_game.flag[901]) {
            case 0:
                break;
            case 1:
                g_script_at += 2;
                break;
            default:
                g_script_at += 4;
                break;
            }
            break;
        case 521:
            n[0] = NEXT;
            if (g_ends_n == 0) g_script_at = g_script_from + n[0];
            break;
        case 900:
            opening();
            g_part = 4;
            pal_load_num("wasys1.pak", "n2pal%03d.c16", 0, 0);
            pal_load_num("wasys1.pak", "n2pal%03d.c16", 1, 0);
            window_free();
            break;
        case 902:
            logo();
            g_part = 4;
            pal_load_num("wasys1.pak", "n2pal%03d.c16", 0, 0);
            pal_load_num("wasys1.pak", "n2pal%03d.c16", 1, 0);
            break;
        case 901:
            n[0] = NEXT;
            end_run(n[0]);
            g_part = 4;
            pal_load_num("wasys1.pak", "n2pal%03d.c16", 0, 0);
            pal_load_num("wasys1.pak", "n2pal%03d.c16", 1, 0);
            g_scene_left = 1;
            break;
        case 1001:
            n[0] = NEXT;
            if (script_push() == 0) {
                topic_demo(n[0]);
                script_pop();
            }
            break;
        case 1004:
            n[0] = NEXT;
            end_start(n[0]);
            break;
        case 1003:
            n[0] = NEXT;
            g_script_at += choice_run(n[0]) * 2;
            break;
        case 1002:
            n[0] = NEXT;
            if (script_push() == 0) {
                week_demo((int *)n[0]);
                script_pop();
            }
            break;
        case 2000:
            g_game.flag[900] = 1;
            break;
        case 2001:
            g_game.flag[900] = 0;
            break;
        case 2002:
            g_game.flag[901]++;
            break;
        case 2003:
            g_game.flag[902]++;
            break;
        case 2004:
            g_game.flag[903]++;
            break;
        case 2005:
            g_game.flag[904]++;
            break;
        case 2006:
            g_game.flag[905] = g_game.date.today;
            break;
        case 2007:
            g_game.flag[906]++;
            break;
        case 2008:
            g_game.flag[907] = 1;
            break;
        case 2009:
            g_game.flag[908] = g_game.date.today;
            break;
        case 2010:
            g_game.flag[909] = g_game.date.today;
            break;
        }
    }
    g_game.script_pos = 0;
}
