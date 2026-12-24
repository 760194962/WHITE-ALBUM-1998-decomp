/* Marks in the text: dates and names that the game puts in */
#include "wa.h"
#include "font.h"

// SYMBOL 0x47174C g_hp
// SYMBOL 0x404DC0 view_change
// SYMBOL 0x405930 view_over
// SYMBOL 0x405E50 view_scroll
// SYMBOL 0x4066F0 chara_set
// SYMBOL 0x406720 chara_change
// SYMBOL 0x406B30 chara_leave
// SYMBOL 0x40B8F0 screen_shake
// SYMBOL 0x40BA00 tint_flash
// SYMBOL 0x40BAA0 tint_set
// SYMBOL 0x40C520 show_7_shake
// SYMBOL 0x40C5C0 show_2_once
// SYMBOL 0x40C650 date_add
// SYMBOL 0x40C6A0 date_set
// SYMBOL 0x40C740 exp_add
// SYMBOL 0x40C7B0 lies_add
// SYMBOL 0x40C7D0 lies_sub
// SYMBOL 0x40C7F0 love_add
// SYMBOL 0x40C830 love_sub
// SYMBOL 0x40C860 love_add_type
// SYMBOL 0x40C8D0 love_sub_type
// SYMBOL 0x40CCD0 stage_open
// SYMBOL 0x417E40 talk_close
// SYMBOL 0x418000 talk_name
// SYMBOL 0x4183A0 talk_redraw
// SYMBOL 0x418870 choice_add
// SYMBOL 0x4194F0 pick_add
// SYMBOL 0x41F840 topic_test
// SYMBOL 0x4235E0 state_show
// SYMBOL 0x423600 state_slide
// SYMBOL 0x4237B0 state_doki
// SYMBOL 0x4237E0 hp_add_slow
// SYMBOL 0x4238E0 hp_sub_slow
// SYMBOL 0x4239D0 karma_add
// SYMBOL 0x423A00 karma_sub
// SYMBOL 0x423A30 karma_set
// SYMBOL 0x438BE0 f_438be0
// SYMBOL 0x444010 g_tag_view_hours
// SYMBOL 0x464BAC g_tag_now
// SYMBOL 0x464BB0 g_tag_from
// SYMBOL 0x464BB4 g_tag_left
// SYMBOL 0x468904 g_window_shown
// SYMBOL 0x471380 g_view_id
// SYMBOL 0x471384 g_view_kind
// SYMBOL 0x471388 g_view_time
// SYMBOL 0x471420 g_music
// SYMBOL 0x471424 g_sound
// SYMBOL 0x471428 g_tint_now
// SYMBOL 0x471754 g_lies
// SYMBOL 0x47175C g_place
// SYMBOL 0x44B6E0 g_day_month
// SYMBOL 0x44B8C0 g_day_wday
// SYMBOL 0x44BAA0 g_day_mday
// SYMBOL 0x44BC80 g_wday_name
// SYMBOL 0x4716A8 g_names
// SYMBOL 0x47198C g_today
// SYMBOL 0x471B80 g_day_from
// SYMBOL 0x471C48 g_days
// SYMBOL 0x472234 g_person

typedef struct {
    int call;               /* how this one calls the player; 0 at first */
    int other[69];
} Person;

extern int    g_day_month[120], g_day_wday[120], g_day_mday[120];
extern char  *g_wday_name[];
extern char   g_names[][14];        /* the player's: 0 family name, 1 first name */
extern int    g_today, g_day_from, g_days[];
extern Person g_person[8];






/* tag_run */
extern int   g_tag_left, g_window_shown, g_view_id, g_view_kind, g_view_time, g_music, g_sound, g_tint_now, g_lies, g_place;
extern int   g_hp;              /* 0..99 */
LOCAL DWORD g_tag_now, g_tag_from;
extern int   g_tag_view_hours[];

void view_change(int a, int b, int c, int d, int e);
void view_over(int a, int b, int c);
void view_scroll(int a, int b, int c);
void chara_set(int a);
void chara_change(int a, int b, int c);
void chara_leave(int a, int b);
void screen_shake(int a);
void tint_flash(int a);
void tint_set(int a, int b, int c);
void show_7_shake(int a);
void show_2_once(int a);
void date_add(int a);
void date_set(int a);
void exp_add(int a);
void lies_add(int a);
void lies_sub(int a);
void love_add(int a, int b);
void love_sub(int a, int b);
void love_add_type(int a, int b, int c, int d);
void love_sub_type(int a, int b, int c, int d);
void stage_open(int a, int b, int c, int d);
void talk_close(void);
void talk_name(int a, int b);
void talk_redraw(void);
int  choice_add(int a, BYTE *s);
int  pick_add(int a, BYTE *s);
void topic_test(int a);
void state_show(int a);
void state_slide(int a, int b);
void state_doki(int a);
void hp_add_slow(int a);
void hp_sub_slow(int a);
void karma_add(int a);
void karma_sub(int a);
void karma_set(int a);
void wait_wave(int a);
int sound_free(int a);
void sound_load(int a, int b);
void sound_play(int a, int b);
void snow_rate(int a);
void snow_start(int a, int b);
void snow_stop(int a);
void rain_rate(int a);
void rain_start(int a, int b);
void rain_stop(int a);
void blow_rate(int a);
void blow_start(int a, int b);
void blow_stop(int a);
void f_438be0(int a);          /* empty */

#define IS(w, n) text_same((BYTE *)w, s, n)
/* end */

/* # in the text: a word with numbers after it. How many bytes of s it took */
// FUNCTION 0x42F7B0
int tag_run(BYTE *s)
{
    int a[20];
    int n, k;
    DWORD t;

    n = 0;
    if (IS("damy", 4)) {
        n = 4;
    } else if (IS("moff", 4)) {
        n = 4;
        talk_close();
        wait_ms(300, 0);
    } else if (IS("mon", 3)) {
        n = 3;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            chara_change(a[0], 80, 0);
            wait_ms(300, 0);
        }
        g_window_shown = 1;
        talk_redraw();
        wait_ms(300, 0);
    } else if (IS("name", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            talk_name(a[0], 1);
        } else {
            talk_name(0, 0);
        }
    } else if (IS("setkg", 5)) {
        n = 5;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            chara_set(a[0]);
        }
    } else if (IS("mkgc", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            switch (a[0]) {
            case 0:
                chara_leave(40, 0);
                break;
            case 1:
                chara_leave(120, 0);
                break;
            default:
                chara_leave(80, 0);
                break;
            }
        } else {
            chara_leave(80, 0);
        }
        wait_ms(300, 0);
    } else if (IS("mkg", 3)) {
        s += 3;
        n = 3;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            switch (a[1]) {
            case 0:
                chara_change(a[0], 40, 0);
                break;
            case 1:
                chara_change(a[0], 120, 0);
                break;
            default:
                chara_change(a[0], 80, 0);
                break;
            }
        } else {
            k = numbers_read(s, a, 1);
            if (k) {
                n += k;
                chara_change(a[0], 80, 0);
            } else {
                chara_leave(80, 0);
            }
        }
        wait_ms(300, 0);
    } else if (IS("kgc", 3)) {
        n = 3;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            switch (a[0]) {
            case 0:
                chara_leave(40, 1);
                break;
            case 1:
                chara_leave(120, 1);
                break;
            default:
                chara_leave(80, 1);
                break;
            }
        } else {
            chara_leave(80, 1);
        }
        wait_ms(300, 0);
    } else if (IS("kg", 2)) {
        s += 2;
        n = 2;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            switch (a[1]) {
            case 0:
                chara_change(a[0], 40, 1);
                break;
            case 1:
                chara_change(a[0], 120, 1);
                break;
            default:
                chara_change(a[0], 80, 1);
                break;
            }
        } else {
            k = numbers_read(s, a, 1);
            if (k) {
                n += k;
                chara_change(a[0], 80, 1);
            } else {
                chara_leave(80, 1);
            }
        }
        wait_ms(300, 0);
    } else if (IS("posbg", 5)) {
        n = 5;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            view_scroll(-a[0], -a[1], 0);
        }
    } else if (IS("movebg", 6)) {
        n = 6;
        s += n;
        k = numbers_read(s, a, 3);
        if (k) {
            n += k;
            view_scroll(-a[0], -a[1], a[2]);
        }
    } else if (IS("bgplace", 7)) {
        n = 7;
        s += n;
        k = numbers_read(s, a, 3);
        if (k) {
            n += k;
            if (g_view_kind || g_view_id != a[0] * 1000 + g_tag_view_hours[g_place] || a[1] == 0 || a[2] == 0) {
                talk_close();
                view_change(a[0] * 1000 + g_tag_view_hours[g_place], a[1], a[2], 2, 0);
                state_show(1);
            }
        }
    } else if (IS("mbgex", 5)) {
        n = 5;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            if (g_view_kind || g_view_id != a[0]) {
                view_over(a[0], a[1], 0);
                state_show(1);
            }
        }
    } else if (IS("mbg", 3)) {
        s += 3;
        n = 3;
        k = numbers_read(s, a, 4);
        if (k) {
            n += k;
            if (g_view_kind || g_view_id != a[0] || a[1] == 0 || a[2] == 0) {
                view_change(a[0], a[1], a[2], a[3], 0);
                state_show(1);
            }
        } else {
            k = numbers_read(s, a, 3);
            if (k) {
                n += k;
                if (g_view_kind || g_view_id != a[0] || a[1] == 0 || a[2] == 0) {
                    view_change(a[0], a[1], a[2], 2, 0);
                    state_show(1);
                }
            }
        }
    } else if (IS("bgex", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            if (g_view_kind || g_view_id != a[0]) {
                talk_close();
                view_over(a[0], a[1], 0);
                state_show(1);
            }
        }
    } else if (IS("bgx", 3)) {
        s += 3;
        n = 3;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            if (g_view_kind || g_view_id != a[0])
                talk_close();
            stage_open(a[0], 2, 2, a[1]);
        } else {
            k = numbers_read(s, a, 1);
            if (k) {
                n += k;
                if (g_view_kind || g_view_id != a[0])
                    talk_close();
                stage_open(a[0], 2, 2, -1);
            }
        }
    } else if (IS("bgy", 3)) {
        s += 3;
        n = 3;
        k = numbers_read(s, a, 4);
        if (k) {
            n += k;
            if (g_view_kind || g_view_id != a[0])
                talk_close();
            stage_open(a[0], a[1], a[2], a[3]);
        } else {
            k = numbers_read(s, a, 3);
            if (k) {
                n += k;
                if (g_view_kind || g_view_id != a[0])
                    talk_close();
                stage_open(a[0], a[1], a[2], -1);
            }
        }
    } else if (IS("bg", 2)) {
        s += 2;
        n = 2;
        k = numbers_read(s, a, 4);
        if (k) {
            n += k;
            if (g_view_kind || g_view_id != a[0] || a[1] == 0 || a[2] == 0) {
                talk_close();
                view_change(a[0], a[1], a[2], a[3], 0);
                state_show(1);
            }
        } else {
            k = numbers_read(s, a, 3);
            if (k) {
                n += k;
                if (g_view_kind || g_view_id != a[0] || a[1] == 0 || a[2] == 0) {
                    talk_close();
                    view_change(a[0], a[1], a[2], 2, 0);
                    state_show(1);
                }
            }
        }
    } else if (IS("poseg", 5)) {
        n = 5;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            view_scroll(a[0], a[1], 0);
        }
    } else if (IS("moveeg", 6)) {
        n = 6;
        s += n;
        k = numbers_read(s, a, 3);
        if (k) {
            n += k;
            view_scroll(a[0], a[1], a[2]);
        }
    } else if (IS("megex", 5)) {
        n = 5;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            if (g_view_kind != 1 || g_view_id != a[0]) {
                state_show(0);
                view_over(a[0], a[1], 1);
            }
        }
    } else if (IS("meg", 3)) {
        s += 3;
        n = 3;
        k = numbers_read(s, a, 4);
        if (k) {
            n += k;
            if (g_view_kind != 1 || g_view_id != a[0]) {
                state_show(0);
                view_change(a[0], a[1], a[2], a[3], 1);
            }
        } else {
            k = numbers_read(s, a, 3);
            if (k) {
                n += k;
                if (g_view_kind != 1 || g_view_id != a[0]) {
                    state_show(0);
                    view_change(a[0], a[1], a[2], 2, 1);
                }
            }
        }
    } else if (IS("egex", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            if (g_view_kind != 1 || g_view_id != a[0]) {
                talk_close();
                state_show(0);
                view_over(a[0], a[1], 1);
            }
        }
    } else if (IS("eg", 2)) {
        s += 2;
        n = 2;
        k = numbers_read(s, a, 4);
        if (k) {
            n += k;
            if (g_view_kind != 1 || g_view_id != a[0]) {
                talk_close();
                state_show(0);
                view_change(a[0], a[1], a[2], a[3], 1);
            }
        } else {
            k = numbers_read(s, a, 3);
            if (k) {
                n += k;
                if (g_view_kind != 1 || g_view_id != a[0]) {
                    talk_close();
                    state_show(0);
                    view_change(a[0], a[1], a[2], 2, 1);
                }
            }
        }
    } else if (IS("poshg", 5)) {
        n = 5;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            view_scroll(a[0], a[1], 0);
        }
    } else if (IS("movehg", 6)) {
        n = 6;
        s += n;
        k = numbers_read(s, a, 3);
        if (k) {
            n += k;
            view_scroll(a[0], a[1], a[2]);
        }
    } else if (IS("mhgex", 5)) {
        n = 5;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            if (g_view_kind != 2 || g_view_id != a[0]) {
                state_show(0);
                view_over(a[0], a[1], 2);
            }
        }
    } else if (IS("mhg", 3)) {
        s += 3;
        n = 3;
        k = numbers_read(s, a, 4);
        if (k) {
            n += k;
            if (g_view_kind != 2 || g_view_id != a[0]) {
                state_show(0);
                view_change(a[0], a[1], a[2], a[3], 2);
            }
        } else {
            k = numbers_read(s, a, 3);
            if (k) {
                n += k;
                if (g_view_kind != 2 || g_view_id != a[0]) {
                    state_show(0);
                    view_change(a[0], a[1], a[2], 2, 2);
                }
            }
        }
    } else if (IS("hgex", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            if (g_view_kind != 2 || g_view_id != a[0]) {
                talk_close();
                state_show(0);
                view_over(a[0], a[1], 2);
            }
        }
    } else if (IS("hg", 2)) {
        s += 2;
        n = 2;
        k = numbers_read(s, a, 4);
        if (k) {
            n += k;
            if (g_view_kind != 2 || g_view_id != a[0]) {
                talk_close();
                state_show(0);
                view_change(a[0], a[1], a[2], a[3], 2);
            }
        } else {
            k = numbers_read(s, a, 3);
            if (k) {
                n += k;
                if (g_view_kind != 2 || g_view_id != a[0]) {
                    talk_close();
                    state_show(0);
                    view_change(a[0], a[1], a[2], 2, 2);
                }
            }
        }
    } else if (IS("selmessex", 9)) {
        s += 9;
        n = 9;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            n += pick_add(a[0], s + k);
        }
    } else if (IS("selmess", 7)) {
        s += 7;
        n = 7;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            n += choice_add(a[0], s + k);
        }
    } else if (IS("pon", 3)) {
        n = 3;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            state_slide(1, a[0]);
        } else {
            state_slide(1, 0);
        }
    } else if (IS("poff", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            state_slide(0, a[0]);
        } else {
            state_slide(0, 0);
        }
    } else if (IS("settime", 7)) {
        n = 7;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            g_view_time = a[0];
        }
    } else if (IS("ton", 3)) {
        n = 3;
        topic_test(1);
    } else if (IS("toff", 4)) {
        n = 4;
        topic_test(0);
    } else if (IS("doki", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            state_doki(a[0]);
        } else {
            state_doki(0);
        }
    } else if (IS("twait", 5)) {
        n = 5;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            timer_start(&g_tag_now);
            t = g_tag_now - g_tag_from;
            if (t < (DWORD)a[0]) {
                g_tag_left = a[0] - t;
                wait_ms(g_tag_left, 0);
            }
        } else {
            timer_start(&g_tag_from);
        }
    } else if (IS("pwait", 5)) {
        n = 5;
        wait_wave(0);
    } else if (IS("kwait", 5)) {
        n = 5;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            wait_ms(a[0], 1);
        }
    } else if (IS("wait", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            wait_ms(a[0], 0);
        }
    } else if (IS("muss", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            if (g_music != -1) {
                cd_stop(g_hwnd, a[0]);
                g_music = -1;
            }
        } else {
            if (g_music != -1) {
                cd_stop(g_hwnd, 0);
                g_music = -1;
            }
        }
    } else if (IS("mus", 3)) {
        s += 3;
        n = 3;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            if (g_music != a[0]) {
                cd_play(g_hwnd, a[0], 0, 0, a[1], 1);
                g_music = a[0];
            }
        } else {
            k = numbers_read(s, a, 1);
            if (k) {
                n += k;
                if (g_music != a[0]) {
                    cd_play(g_hwnd, a[0], 0, 0, 1, 1);
                    g_music = a[0];
                }
            }
        }
    } else if (IS("pmuss", 5)) {
        n = 5;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            if (g_sound != -1) {
                wave_close(a[0], 0, 0);
                sound_free(g_sound);
                g_sound = -1;
            }
        } else {
            if (g_sound != -1) {
                wave_close(0, 0, 0);
                sound_free(g_sound);
                g_sound = -1;
            }
        }
    } else if (IS("pmus", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            if (g_sound != a[0]) {
                sound_load(a[0], 1);
                sound_play(a[0], 1);
                g_sound = a[0];
            }
        }
    } else if (IS("pcms", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            wave_close(a[0], 0, 0);
        } else {
            wave_close(0, 0, 0);
        }
        if (g_sound != -1) {
            sound_free(g_sound);
            g_sound = -1;
        }
    } else if (IS("pcmf", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            sound_free(a[0]);
        } else {
            sound_free(-1);
        }
    } else if (IS("pcml", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            sound_load(a[0], 0);
        }
    } else if (IS("pcm", 3)) {
        n = 3;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            sound_play(a[0], 0);
        }
    } else if (IS("snow_start", 10)) {
        n = 10;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            snow_start(a[0], a[1]);
        }
    } else if (IS("snow_stop", 9)) {
        n = 9;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            snow_stop(a[0]);
        }
    } else if (IS("snow_wait", 9)) {
        n = 9;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            snow_rate(a[0]);
        }
    } else if (IS("rain_start", 10)) {
        n = 10;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            rain_start(a[0], a[1]);
        }
    } else if (IS("rain_stop", 9)) {
        n = 9;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            rain_stop(a[0]);
        }
    } else if (IS("rain_wait", 9)) {
        n = 9;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            rain_rate(a[0]);
        }
    } else if (IS("snowex_start", 12)) {
        n = 12;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            blow_start(a[0], a[1]);
        }
    } else if (IS("snowex_stop", 11)) {
        n = 11;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            blow_stop(a[0]);
        }
    } else if (IS("snowex_wait", 11)) {
        n = 11;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            blow_rate(a[0]);
        }
    } else if (IS("snowex", 6)) {
        n = 6;
        blow_start(1, 0);
    } else if (IS("snow", 4)) {
        n = 4;
        snow_start(1, 0);
    } else if (IS("rain", 4)) {
        n = 4;
        rain_start(1, 0);
    } else if (IS("event", 5)) {
        n = 5;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_438be0(a[0]);
        }
    } else if (IS("ev_day_add_set", 14)) {
        n = 14;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            date_set(a[0] + g_today);
        }
    } else if (IS("ev_day_add", 10)) {
        n = 10;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            date_add(a[0]);
        }
    } else if (IS("ev_day_set", 10)) {
        n = 10;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            date_set(a[0]);
        }
    } else if (IS("ev_hp_add", 9)) {
        n = 9;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            if (g_hp <= 99)
                hp_add_slow(a[0]);
        }
    } else if (IS("ev_hp_sub", 9)) {
        n = 9;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            if (g_hp >= 0)
                hp_sub_slow(a[0]);
        }
    } else if (IS("ev_hp_set", 9)) {
        n = 9;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            if (a[0] > 99)
                a[0] = 99;
            if (g_hp > a[0])
                hp_sub_slow(g_hp - a[0]);
            else if (g_hp < a[0])
                hp_add_slow(a[0] - g_hp);
        }
    } else if (IS("ev_hp_half", 10)) {
        n = 10;
        k = g_hp / 2;
        if (k)
            hp_sub_slow(k);
    } else if (IS("ev_krm_add", 10)) {
        n = 10;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            karma_add(a[0]);
        }
    } else if (IS("ev_krm_sub", 10)) {
        n = 10;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            karma_sub(a[0]);
        }
    } else if (IS("ev_krm_set", 10)) {
        n = 10;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            karma_set(a[0]);
        }
    } else if (IS("ev_krm_lie", 10)) {
        n = 10;
        karma_add((g_lies + 3) * g_lies);
    } else if (IS("ev_exp_add", 10)) {
        n = 10;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            exp_add(a[0]);
        }
    } else if (IS("ev_love_add_type", 16)) {
        n = 16;
        s += n;
        k = numbers_read(s, a, 4);
        if (k) {
            n += k;
            love_add_type(a[0], a[1], a[2], a[3]);
        }
    } else if (IS("ev_love_sub_type", 16)) {
        n = 16;
        s += n;
        k = numbers_read(s, a, 4);
        if (k) {
            n += k;
            love_sub_type(a[0], a[1], a[2], a[3]);
        }
    } else if (IS("ev_love_add", 11)) {
        n = 11;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            love_add(a[0], a[1]);
        }
    } else if (IS("ev_love_sub", 11)) {
        n = 11;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            love_sub(a[0], a[1]);
        }
    } else if (IS("ev_lie_add", 10)) {
        n = 10;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            lies_add(a[0]);
        }
    } else if (IS("ev_lie_sub", 10)) {
        n = 10;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            lies_sub(a[0]);
        }
    } else if (IS("q", 1)) {
        n = 1;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            screen_shake(a[0]);
        }
    } else if (IS("setp", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            g_tint_now = a[0];
        }
    } else if (IS("p", 1)) {
        s += 1;
        n = 1;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            tint_set(a[0], a[1], 0);
        }
    } else if (IS("f", 1)) {
        n = 1;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            tint_flash(a[0]);
        }
    } else if (IS("m", 1)) {
        n = 1;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            show_7_shake(a[0]);
        }
    } else if (IS("d", 1)) {
        n = 1;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            show_2_once(a[0]);
        }
    } else if (IS("STOP", 4)) {
        n = 4;
    }
    return n;
}

/* % in the text: writes what stands for it to out, and how many letters that is to len.
 * How many bytes of s it took. */
// FUNCTION 0x431AD0
int insert_make(BYTE *s, BYTE *out, int *len)
{
    int   n[20], k, c, day;
    BYTE *p, *q;

    k = 0;
    *len = 0;
    if (text_same((BYTE *)"PMDW", s, 4)) {
        k = 4;
        c = numbers_read(s + k, n, 1);
        if (c) {
            k += c;
            day = n[0] + g_day_from;
            if (day < 120) {
                str_format(out, (BYTE *)"%!d\214\216%!d\223\372%s\227j\223\372", g_day_month[day], g_day_mday[day], g_wday_name[g_day_wday[day]]);
                *len = str_size(out) >> 1;
            }
        }
    } else if (text_same((BYTE *)"MDW", s, 3)) {
        k = 3;
        c = numbers_read(s + k, n, 1);
        if (c) {
            k += c;
            day = n[0] + g_today;
            if (day < 120) {
                str_format(out, (BYTE *)"%!d\214\216%!d\223\372%s\227j\223\372", g_day_month[day], g_day_mday[day], g_wday_name[g_day_wday[day]]);
                *len = str_size(out) >> 1;
            }
        }
    } else if (text_same((BYTE *)"PRODAY", s, 6)) {
        k = 6;
        c = numbers_read(s + k, n, 1);
        if (c) {
            k += c;
            str_format(out, (BYTE *)"%!d\214\216%!d\223\372%s\227j\223\372", g_day_month[g_days[n[0]]], g_day_mday[g_days[n[0]]], g_wday_name[g_day_wday[g_days[n[0]]]]);
            *len = str_size(out) >> 1;
        }
    } else if (text_same((BYTE *)"DAY", s, 3)) {
        k = 3;
        c = numbers_read(s + k, n, 1);
        if (c) {
            k += c;
            str_format(out, (BYTE *)"%!d", g_day_mday[n[0] + g_today]);
            *len = str_size(out) >> 1;
        }
    } else if (text_same((BYTE *)"F", s, 1)) {
        k = 1;
        c = numbers_read(s + k, n, 1);
        if (c) {
            k += c;
            n[1] = n[0] / 10;
            n[2] = n[0] % 10;
            if (n[2] == 0) {
                str_format(out, (BYTE *)"%s", g_names[n[1]]);
                *len = str_size(out) >> 1;
            } else {
                n[3] = str_size((BYTE *)g_names[n[1]]) >> 1;
                if (n[2] <= n[3]) {
                    q = out;
                    p = (BYTE *)&g_names[n[1]][(n[2] - 1) * 2];
                    *q++ = *p++;
                    *q++ = *p++;
                    *q = 0;
                    *len = str_size(out) >> 1;
                }
            }
        }
    } else if (text_same((BYTE *)"N", s, 1)) {
        k = 1;
        c = numbers_read(s + k, n, 1);
        if (c) {
            k += c;
            n[1] = n[0] / 100;
            n[2] = n[0] % 100;
            switch (n[1]) {
            case 0:
                if (n[2] == 0 && g_person[0].call == 0) {
                    str_format(out, (BYTE *)"%s\214N", g_names[1]);
                    *len = str_size(out) >> 1;
                }
                break;
            case 1:
                if (n[2] == 0) {
                    switch (g_person[1].call) {
                    case 0:
                        str_format(out, (BYTE *)"\203o\203C\203g\214N");
                        *len = str_size(out) >> 1;
                        break;
                    case 1:
                        str_format(out, (BYTE *)"%s\214N", g_names[1]);
                        *len = str_size(out) >> 1;
                        break;
                    }
                }
                break;
            case 2:
                if (n[2] == 0 && g_person[2].call == 0) {
                    str_format(out, (BYTE *)"%s", g_names[1]);
                    *len = str_size(out) >> 1;
                }
                break;
            case 3:
                if (n[2] == 0 && g_person[3].call == 0) {
                    str_format(out, (BYTE *)"%s\214N", g_names[0]);
                    *len = str_size(out) >> 1;
                }
                break;
            case 4:
                if (n[2] == 0 && g_person[4].call == 0) {
                    str_format(out, (BYTE *)"%s\202\263\202\361", g_names[0]);
                    *len = str_size(out) >> 1;
                }
                break;
            case 5:
                if (n[2] == 0 && g_person[5].call == 0) {
                    str_format(out, (BYTE *)"%s\202\263\202\361", g_names[0]);
                    *len = str_size(out) >> 1;
                }
                break;
            case 6:
                if (n[2] == 0 && g_person[6].call == 0) {
                    str_format(out, (BYTE *)"%s", g_names[1]);
                    *len = str_size(out) >> 1;
                }
                break;
            case 7:
                if (n[2] == 0 && g_person[7].call == 0) {
                    str_format(out, (BYTE *)"%s\214N", g_names[0]);
                    *len = str_size(out) >> 1;
                }
                break;
            }
        }
    }
    return k;
}

/* 1 when the first n bytes are the same */
// FUNCTION 0x431EB0
int text_same(BYTE *a, BYTE *b, int n)
{
    int i;

    for (i = 0; i < n; i++)
        if (*a++ != *b++)
            return 0;
    return 1;
}

/* Up to max numbers with spaces or commas between them. How many bytes that took, 0 when
 * there are too few. */
// FUNCTION 0x431EF0
int numbers_read(BYTE *s, int *out, int max)
{
    int  n = 0, i = 0, in;
    BYTE c;

    n = 0;
    *out = 0;
    i = 0;
    in = 0;
    while (1) {
        c = *s++;
        if (c >= '0' && c <= '9') {
            if (i >= max)
                goto bad;
            n++;
            in = 1;
            *out = *out * 10 + c - '0';
        } else if (c == ' ' || c == ',') {
            if (in) {
                out++;
                in = 0;
                i++;
                *out = 0;
            }
            n++;
        } else
            break;
    }
    if (in)
        i++;
    if (i < max) {
bad:
        n = 0;
    }
    return n;
}
