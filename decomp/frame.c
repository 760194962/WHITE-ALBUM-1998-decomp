/* One frame of the game: what is drawn in which part, waiting, changes of the picture;
 * then sound effects by number, palettes and single pictures */
#include "wa.h"
#include "sys.h"
#include "font.h"
#include "effect.h"
#include "win.h"
#include "title.h"
#include "weather.h"
#include "frame.h"

// SYMBOL 0x444820 g_patterns
// SYMBOL 0x459734 g_play_first
// SYMBOL 0x459738 g_skipping
// SYMBOL 0x459740 g_sounds
// SYMBOL 0x467DA4 g_hwnd
// SYMBOL 0x467DA9 g_held
// SYMBOL 0x467DAA g_down
// SYMBOL 0x467DAB g_up
// SYMBOL 0x467DE0 g_fast_palette
// SYMBOL 0x467DE4 g_panels_on
// SYMBOL 0x468230 g_text_seen
// SYMBOL 0x468240 g_view_next
// SYMBOL 0x468294 g_wave_state
// SYMBOL 0x4682A0 g_pal_state
// SYMBOL 0x4684F4 g_frame_whole
// SYMBOL 0x4689A0 g_dither
// SYMBOL 0x46FE98 g_frame_ms
// SYMBOL 0x46FEA0 g_fast_back
// SYMBOL 0x46FEA8 g_part
// SYMBOL 0x46FEE0 g_light_tones
// SYMBOL 0x46FFE0 g_tones
// SYMBOL 0x4712FC g_skip_read
// SYMBOL 0x471348 g_dirty_y0
// SYMBOL 0x47134C g_dirty_y1
// SYMBOL 0x471350 g_dirty_x0
// SYMBOL 0x471398 g_view_wipe_kind
// SYMBOL 0x47139C g_view_wipe_n
// SYMBOL 0x4713A0 g_view_wipe_dir
// SYMBOL 0x4713A4 g_view_wipe_4
// SYMBOL 0x4713A8 g_view_wipe_5
// SYMBOL 0x4713AC g_view_wipe_6
// SYMBOL 0x4713C4 g_fade_wipe_kind
// SYMBOL 0x4713C8 g_fade_wipe_colour
// SYMBOL 0x4713CC g_fade_wipe_n
// SYMBOL 0x4713D0 g_fade_wipe_dir
// SYMBOL 0x4713D4 g_fade_wipe_4
// SYMBOL 0x4713D8 g_fade_wipe_5
// SYMBOL 0x4713DC g_fade_wipe_6
// SYMBOL 0x4713F4 g_effect
// SYMBOL 0x4713F8 g_effect_a
// SYMBOL 0x4713FC g_effect_b
// SYMBOL 0x471400 g_effect_c
// SYMBOL 0x471404 g_effect_d
// SYMBOL 0x471408 g_effect_e
// SYMBOL 0x471428 g_tint_now
// SYMBOL 0x472AD4 g_dirty_x1
// SYMBOL 0x472B8C g_frame_dirty
// SYMBOL 0x47432C g_no_wait
// SYMBOL 0x4743A0 g_pal_base
// SYMBOL 0x4755F4 g_end_can_skip
// SYMBOL 0x4755F8 g_end_skip
// SYMBOL 0x475600 g_end_on
// SYMBOL 0x401A90 gal_draw
// SYMBOL 0x405FC0 view_draw
// SYMBOL 0x406320 card_draw
// SYMBOL 0x406C50 chara_draw
// SYMBOL 0x406ED0 end_step
// SYMBOL 0x406F40 end_draw
// SYMBOL 0x406F60 end_draw_over
// SYMBOL 0x408C80 script_load
// SYMBOL 0x408D40 script_at
// SYMBOL 0x409000 f_409000
// SYMBOL 0x40BAA0 tint_set
// SYMBOL 0x412020 slots_draw
// SYMBOL 0x412F80 reset_draw
// SYMBOL 0x413770 player_draw
// SYMBOL 0x4156A0 wipe_color
// SYMBOL 0x416200 wipe_pict
// SYMBOL 0x417140 mes_load
// SYMBOL 0x418160 talk_draw
// SYMBOL 0x418480 pages_draw
// SYMBOL 0x418830 choice_draw
// SYMBOL 0x4194B0 pick_draw
// SYMBOL 0x419A50 sys_draw
// SYMBOL 0x41A6F0 room_draw
// SYMBOL 0x41F040 op_effects
// SYMBOL 0x41F0B0 op_draw
// SYMBOL 0x41F2A0 topic_draw
// SYMBOL 0x420870 week_draw
// SYMBOL 0x420E20 week_redraw
// SYMBOL 0x422910 answer_draw
// SYMBOL 0x4231A0 state_draw
// SYMBOL 0x423410 state_redraw
// SYMBOL 0x425F70 game_keep
// SYMBOL 0x437D20 f_437d20
// SYMBOL 0x438BE0 f_438be0

typedef struct {
    int slot;           /* of the loaded sound, -1: none */
    int keep;           /* 1: one of the program's own, stays loaded */
} Sound;

extern BYTE g_patterns[104][256], g_dither[], g_light_tones[], g_tones[8][256], g_pal_base[], g_held, g_down, g_up, g_fade_wipe_colour;
extern int  g_panels_on, g_fast_palette, g_text_seen, g_view_next[], g_wave_state, g_pal_state, g_frame_whole, g_frame_ms, g_fast_back, g_part;
extern int  g_skip_read, g_dirty_x0, g_dirty_y0, g_dirty_x1, g_dirty_y1;
#ifdef WA_PORT
extern int  g_menu_quiet, g_skip_unread;     /* src/port/overlay.c */
#endif
extern int  g_view_wipe_kind, g_view_wipe_n, g_view_wipe_dir, g_view_wipe_4, g_view_wipe_5, g_view_wipe_6;
extern int  g_fade_wipe_kind, g_fade_wipe_n, g_fade_wipe_dir, g_fade_wipe_4, g_fade_wipe_5, g_fade_wipe_6;
extern int  g_effect, g_effect_a, g_effect_b, g_effect_c, g_effect_d, g_effect_e, g_tint_now;
extern int  g_frame_dirty, g_no_wait;
extern int  g_end_can_skip, g_end_skip, g_end_on;       /* the last: the player may cut waits short, */
                                                /* the one before: did so; the first: allowed here */
int   g_play_first;
int   g_skipping;
Sound g_sounds[100];

void gal_draw(void);
void view_draw(void);
void card_draw(void);
void chara_draw(void);
void end_step(int *x0, int *y0, int *x1, int *y1);
void end_draw(void);
void end_draw_over(void);
void script_load(int a, int b);
void script_at(int a, int b, int c);
void f_409000(void);
void tint_set(int a, int b, int c);
void slots_draw(void);
void reset_draw(void);
void player_draw(void);
void wipe_color(BYTE a, int b, int c, int d, int e, int f, int g);
void wipe_pict(int *a, int b, int c, int d, int e, int f, int g);
void mes_load(int a, int b);
void talk_draw(void);
void pages_draw(void);
void choice_draw(void);
void pick_draw(void);
void sys_draw(void);
void room_draw(void);
void op_effects(void);
void op_draw(void);
void topic_draw(void);
void week_draw(void);
void week_redraw(int x0, int y0, int x1, int y1, int draw);
void answer_draw(void);
void state_draw(void);
void state_redraw(int x0, int y0, int x1, int y1, int draw);
void game_keep(void);
void f_437d20(int slot, int rank, int c);
void f_438be0(void);

// FUNCTION 0x4249C0
void game_play(int a, int b, int c)
{
    if (a != -1 && b != -1) {
        script_load(0, a);
        script_at(0, b, g_play_first);
        mes_load(0, c);
        game_keep();
        log_alloc(300000, 4000);
        f_409000();
        log_free();
        g_play_first = 0;
        g_tint_now = 0;
    }
}

// FUNCTION 0x424A40
void frame_draw(void)
{
    switch (g_part) {
    case 0:
        break;
    case 4:
        view_draw();
        wipe_pict(g_view_next, g_view_wipe_kind, g_view_wipe_n, g_view_wipe_dir, g_view_wipe_4, g_view_wipe_5, g_view_wipe_6);
        snow_draw(0);
        rain_draw(0);
        blow_draw(0);
        card_draw();
        end_draw();
        chara_draw();
        f_438be0();
        snow_draw(1);
        rain_draw(1);
        blow_draw(1);
        screen_effect(g_effect, g_effect_a, g_effect_b, g_effect_c, g_effect_d, g_effect_e);
        talk_draw();
        pages_draw();
        choice_draw();
        pick_draw();
        wipe_color(g_fade_wipe_colour, g_fade_wipe_kind, g_fade_wipe_n, g_fade_wipe_dir, g_fade_wipe_4, g_fade_wipe_5, g_fade_wipe_6);
        topic_draw();
        week_draw();
        state_draw();
        sys_draw();
        slots_draw();
        answer_draw();
        end_draw_over();
        break;
    case 6:
        title_draw();
        slots_draw();
        break;
    case 10:
        op_draw();
        snow_draw(0);
        rain_draw(0);
        blow_draw(0);
        snow_draw(1);
        rain_draw(1);
        blow_draw(1);
        op_effects();
        break;
    case 7:
        player_draw();
        break;
    case 8:
        gal_draw();
        break;
    case 9:
        room_draw();
        break;
    case 12:
        reset_draw();
        break;
    }
}

/* A step of everything that moves, and the picture when something changed.
 * The rectangle is what to draw, x0 -1 for all; draw 1: in any case */
// FUNCTION 0x424C20
void frame_show(int x0, int y0, int x1, int y1, int draw, int ms)
{
#ifdef WA_PORT      /* set to skip unread text too, the port's skipping does */
    if ((g_text_seen || g_skip_unread) && g_skip_read) {
#else
    if (g_text_seen && g_skip_read) {
#endif
        if (!g_skipping)
            g_frame_dirty = 1;
        g_skipping = 1;
        g_no_wait = 1;
    } else {
        g_skipping = 0;
        g_no_wait = 0;
    }
    if (g_part == 4 || g_part == 10 || g_part == 8) {
        snow_run();
        rain_run();
        blow_run();
    }
    if (g_frame_dirty) {
        x0 = -1;
        g_frame_whole = 1;
        g_frame_dirty = 0;
    }
    if (draw)
        g_frame_whole = 1;
    if (g_part == 4) {
        state_redraw(x0, y0, x1, y1, g_frame_whole);
        week_redraw(x0, y0, x1, y1, g_frame_whole);
    }
    end_step(&x0, &y0, &x1, &y1);
    if (g_frame_whole) {
        if (ms != -1)
            g_frame_ms = ms;
        if (x0 == -1)
            clip_reset();
        else
            clip_set(x0, y0, x1, y1);
        frame_draw();
        g_dirty_x0 = x0;
        g_dirty_y0 = y0;
        g_dirty_x1 = x1;
        g_dirty_y1 = y1;
        screen_blit();
        g_frame_whole = 0;
        clip_reset();
    }
    win_idle();
}

/* Draws a part at once */
// FUNCTION 0x424DA0
void frame_part(int x0, int y0, int x1, int y1)
{
    int cx0, cy0, cx1, cy1;

    clip_get(&cx0, &cy0, &cx1, &cy1);
    clip_set(x0, y0, x1, y1);
    frame_draw();
    g_dirty_x0 = x0;
    g_dirty_y0 = y0;
    g_dirty_x1 = x1;
    g_dirty_y1 = y1;
    screen_blit();
    clip_set(cx0, cy0, cx1, cy1);
    win_idle();
}

/* Waits some ms (-1: for a key); with key 1 a second press ends it, and a press before it counts */
// FUNCTION 0x424E30
void wait_ms(int ms, int key)
{
    int k, start;

    if (!g_end_skip && ms) {
        if (ms != -1) {
            timer_start((DWORD *)&start);
            input_reset(0);
            k = 0;
            while (1) {
                if (g_end_skip)
                    break;
                if (g_no_wait)
                    break;
                input_take(&g_held, &g_down, &g_up);
                frame_show(0, 0, 0, 0, 0, 0);
                win_idle();
                if (g_end_on && g_end_can_skip) {
                    if ((g_up & 0x20) && k) {
                        g_end_skip = 1;
                        break;
                    }
                    k = 1;
                }
                if (!timer_wait(ms, start))
                    break;
                if ((g_up & 0x20) && k && key)
                    break;
                k = 1;
            }
        } else {
            input_reset(0);
            k = 0;
            while (1) {
                if (g_end_skip)
                    break;
                if (g_no_wait)
                    break;
                input_take(&g_held, &g_down, &g_up);
                frame_show(0, 0, 0, 0, 0, 0);
                win_idle();
                if ((g_up & 0x20) && k) {
                    if (g_end_on && g_end_can_skip)
                        g_end_skip = 1;
                    break;
                }
                k = 1;
            }
        }
    }
}

/* The picture without the text window, until a key */
// FUNCTION 0x424FA0
void wait_bare(void)
{
    int k;

    g_panels_on = 0;
    frame_show(-1, 0, 0, 0, 1, 0);
    input_reset(0);
    k = 0;
    while (1) {
        input_take(&g_held, &g_down, &g_up);
        frame_show(0, 0, 0, 0, 0, 0);
        win_idle();
        if ((g_up & 0x70) && k)
            break;
        k = 1;
    }
    g_panels_on = 1;
    frame_show(-1, 0, 0, 0, 1, 0);
}

// FUNCTION 0x425040
void wait_key(void)
{
    int k;

    if (!g_end_skip) {
        input_reset(0);
        k = 0;
        while (1) {
            input_take(&g_held, &g_down, &g_up);
            frame_show(0, 0, 0, 0, 0, 0);
            win_idle();
            if ((g_up & 0x70) && k)
                break;
            k = 1;
        }
    }
}

/* Waits for the sound to end: key 0: or the third press, 1: or any press */
// FUNCTION 0x4250A0
void wait_wave(int key)
{
    int k;

    if (!g_end_skip) {
        if (!key) {
            input_reset(0);
            k = 0;
            while (g_wave_state) {
                if (g_no_wait)
                    break;
                input_take(&g_held, &g_down, &g_up);
                frame_show(0, 0, 0, 0, 0, 0);
                win_idle();
                if (g_up & 0x20) {
                    k++;
                    if (k == 3)
                        break;
                }
            }
        } else {
            input_reset(0);
            k = 0;
            while (g_wave_state) {
                if (g_no_wait)
                    break;
                input_take(&g_held, &g_down, &g_up);
                frame_show(0, 0, 0, 0, 0, 0);
                win_idle();
                if ((g_up & 0x20) && k)
                    break;
                k = 1;
            }
        }
    }
}

/* To the next palette, one of 255 steps every so many ms */
// FUNCTION 0x4251A0
void fade_next(int ms)
{
    int now, last, level, rest, k;
    HDC dc;

    if (!g_end_skip) {
        rest = 0;
        input_reset(0);
        dc = GetDC(g_hwnd);
        if (ms) {
            level = 0;
            timer_start((DWORD *)&last);
            k = 0;
            while (1) {
                input_take(&g_held, &g_down, &g_up);
                if (g_no_wait)
                    goto all;
                if (g_fast_palette)
                    goto all;
                if (g_end_on && g_end_can_skip) {
                    if ((g_up & 0x20) && k) {
                        g_end_skip = 1;
                        break;
                    }
                    k = 1;
                }
                timer_start((DWORD *)&now);
                if (now < last)
                    now = last;
                rest += now - last;
                level += rest / ms;
                rest %= ms;
                pal_fade(dc, level);
                frame_show(0, 0, 0, 0, 0, 0);
                win_idle();
                if (level >= 255)
                    break;
                last = now;
            }
        } else {
all:
            pal_fade(dc, 255);
        }
        ReleaseDC(g_hwnd, dc);
    }
}

/* Moves the effect from one value to another, a step every ms; the palette changes too once
 * it has come to fade_at (-1: not at all) */
// FUNCTION 0x4252F0
void effect_run(int fade_ms, int from, int to, int ms, int fade_at, int down)
{
    int now, last, rest, level, fade, done;
    HDC dc;

    fade = 0;
    if (!g_end_skip) {
        rest = 0;
        done = 0;
        g_effect_a = from;
        level = 0;
        timer_start((DWORD *)&last);
        while (1) {
            if (g_no_wait || g_fast_back) {
                if (fade_at != -1) {
                    dc = GetDC(g_hwnd);
                    pal_fade(dc, 255);
                    ReleaseDC(g_hwnd, dc);
                }
                g_effect_a = to;
                frame_show(-1, 0, 0, 0, 1, 0);
                break;
            }
            timer_start((DWORD *)&now);
            if (now < last)
                now = last;
            if (!done) {
                if (!ms)
                    g_effect_a = to;
                else if (!down)
                    g_effect_a += (now - last) / ms + 1;
                else
                    g_effect_a += -1 - (now - last) / ms;
                if (!down) {
                    if (g_effect_a >= to) {
                        g_effect_a = to;
                        done = 1;
                        if (!fade)
                            fade = 1;
                    }
                    if (g_effect_a >= fade_at && !fade)
                        fade = 1;
                } else {
                    if (g_effect_a <= to) {
                        g_effect_a = to;
                        done = 1;
                        if (!fade)
                            fade = 1;
                    }
                    if (g_effect_a <= fade_at && !fade)
                        fade = 1;
                }
            }
            frame_show(-1, 0, 0, 0, 1, 0);
            win_idle();
            if (fade == 1 && fade_at != -1) {
                if (!fade_ms)
                    level = 255;
                else {
                    rest += now - last;
                    level += rest / fade_ms;
                    rest %= fade_ms;
                }
                dc = GetDC(g_hwnd);
                pal_fade(dc, level);
                ReleaseDC(g_hwnd, dc);
                if (level >= 255)
                    fade = 2;
            }
            last = now;
            if ((fade == 2 || fade_at == -1) && done == 1)
                break;
        }
    }
}

/* The same for the waves, which also go on with the time (g_effect_b) */
// FUNCTION 0x425510
void effect_run_wave(int fade_ms, int from, int to, int ms, int fade_at, int down)
{
    int now, last, rest, level, fade, done, part, start, n;
    HDC dc;

    fade = 0;
    if (!g_end_skip) {
        rest = 0;
        done = 0;
        g_effect_a = from;
        part = 0;
        level = 0;
        timer_start((DWORD *)&last);
        while (1) {
            if (g_no_wait || g_fast_back) {
                if (fade_at != -1) {
                    dc = GetDC(g_hwnd);
                    pal_fade(dc, 255);
                    ReleaseDC(g_hwnd, dc);
                }
                g_effect_a = to;
                frame_show(-1, 0, 0, 0, 1, 0);
                break;
            }
            timer_start((DWORD *)&now);
            n = g_effect_b;
            if (n > now)
                n = 0;
            start = n;
            g_effect_b = now - start;
            if (now < last)
                now = last;
            if (!done) {
                if (!ms) {
                    g_effect_a = to;
                } else {
                    part += now - last;
                    while (1) {
                        n = part / ms;
                        switch (n) {
                        case 0:
                            goto out;
                        default:
                            if (!down)
                                g_effect_a += n;
                            else
                                g_effect_a -= n;
                            part %= ms;
                        }
                    }
                    out:;
                }
                if (!down) {
                    if (g_effect_a >= to) {
                        g_effect_a = to;
                        done = 1;
                        if (!fade)
                            fade = 1;
                    }
                    if (g_effect_a >= fade_at && !fade)
                        fade = 1;
                } else {
                    if (g_effect_a <= to) {
                        g_effect_a = to;
                        done = 1;
                        if (!fade)
                            fade = 1;
                    }
                    if (g_effect_a <= fade_at && !fade)
                        fade = 1;
                }
            }
            frame_show(-1, 0, 0, 0, 1, 0);
            win_idle();
            if (fade == 1 && fade_at != -1) {
                if (!fade_ms)
                    level = 255;
                else {
                    rest += now - last;
                    level += rest / fade_ms;
                    rest %= fade_ms;
                }
                dc = GetDC(g_hwnd);
                pal_fade(dc, level);
                ReleaseDC(g_hwnd, dc);
                if (level >= 255)
                    fade = 2;
            }
            last = now;
            g_effect_b = start;
            if ((fade == 2 || fade_at == -1) && done == 1)
                break;
        }
    }
}

// FUNCTION 0x425770
void sound_init(void)
{
    int i;

    for (i = 0; i < 100; i++) {
        g_sounds[i].slot = -1;
        g_sounds[i].keep = 0;
    }
    sound_load_own(0, 0);
    sound_load_own(1, 0);
    sound_load_own(2, 0);
    sound_load_own(3, 0);
    sound_load_own(1, 0);       /* sic: a second time */
    sound_load_own(6, 0);
    sound_load_own(5, 0);
}

// FUNCTION 0x4257E0
void sound_exit(void)
{
    int i;

    for (i = 0; i < 100; i++) {
        if (g_sounds[i].slot != -1) {
            wave_free_n(g_sounds[i].slot);
            g_sounds[i].slot = -1;
            g_sounds[i].keep = 0;
        }
    }
    wave_exit(g_hwnd);
}

/* Forgets a sound, -1: all but the program's own. 1: it is one of those */
// FUNCTION 0x425820
int sound_free(int n)
{
    int i;

    if (n == -1) {
        for (i = 0; i < 100; i++) {
            if (g_sounds[i].slot != -1 && g_sounds[i].keep == 0) {
                wave_free_n(g_sounds[i].slot);
                g_sounds[i].slot = -1;
                g_sounds[i].keep = 0;
            }
        }
        return 0;
    }
    if (n < 100 && g_sounds[n].slot != -1) {
        if (g_sounds[n].keep == 0) {
            wave_free_n(g_sounds[n].slot);
            g_sounds[n].slot = -1;
            g_sounds[n].keep = 0;
            return 0;
        }
        return 1;
    }
    return 0;
}

// FUNCTION 0x4258B0
void sound_load(int n, int forever)
{
    if (n < 100 && g_sounds[n].slot == -1) {
        if (forever)
            g_sounds[n].slot = wave_load_n("wapcm.pak", "n2pcm%03d.wav", n, 1, 1, 1);
        else
            g_sounds[n].slot = wave_load_n("wapcm.pak", "n2pcm%03d.wav", n, 1, 1, 0);
    }
}

// FUNCTION 0x425900
void sound_load_own(int n, int forever)
{
    if (n < 100 && g_sounds[n].slot == -1) {
        if (forever) {
            g_sounds[n].slot = wave_load_n("wapcm.pak", "n2pcm%03d.wav", n, 1, 1, 1);
            if (g_sounds[n].slot != -1)
                g_sounds[n].keep = 1;
        } else {
            g_sounds[n].slot = wave_load_n("wapcm.pak", "n2pcm%03d.wav", n, 1, 1, 0);
            if (g_sounds[n].slot != -1)
                g_sounds[n].keep = 1;
        }
    }
}

// FUNCTION 0x425980
void sound_play(int n, int rank)
{
#ifdef WA_PORT      /* the first item of a menu lights up by itself, without the sound of a key */
    if (n == 3 && g_menu_quiet)
        return;
#endif
    if (n < 100 && g_sounds[n].slot != -1)
        f_437d20(g_sounds[n].slot, rank, 0);
}

// FUNCTION 0x4259B0
void pal_load_num(char *pak, char *fmt, int n, int now)
{
    char name[20];

    str_format(name, (BYTE *)fmt, n);
    pal_load(pak, name);
    if (now)
        pal_changed(0);
}

/* The tables of light that belong to the palette */
// FUNCTION 0x425A00
void tones_make(int unused)
{
    light_init(g_pal_base);
    light_table_dither(g_dither, 228, 8);
    light_table_from(g_tones[0], 220, 8, 185);
    light_table_from(g_tones[1], 220, 8, 195);
    light_table_from(g_tones[2], 220, 8, 205);
    light_table_from(g_tones[3], 220, 8, 215);
    light_table_from(g_tones[4], 220, 8, 225);
    light_table_from(g_tones[5], 220, 8, 235);
    light_table_from(g_tones[6], 220, 8, 245);
    light_table_from(g_tones[7], 220, 8, 255);
    if (g_end_on)
        light_table(g_light_tones, 228, 8);
}

// FUNCTION 0x425B10
void pal_changed(int now)
{
    HDC dc;

    if (!now && (g_part == 4 || g_part == 10)) {
        g_pal_state = 1;
        pal_restore();
        tint_set(g_tint_now, 0, 1);
        dc = GetDC(g_hwnd);
        pal_select(dc);
        ReleaseDC(g_hwnd, dc);
        tones_make(0);
    } else
        pal_refresh();
}

/* Picture n of a file; pattern: see Pict */
// FUNCTION 0x425B90
void item_draw(Data *d, UINT n, int x, int y, int mode, int pattern, int under)
{
    WORD *p;
    BYTE *t;
    int   w, h;

    if (d->data) {
        p = (WORD *)data_item(d, n);
        if (p) {
            if (pattern != -1 && pattern < 104)
                t = g_patterns[pattern];
            else
                t = 0;
            w = *p++;
            h = *p++;
            pict_draw((BYTE *)p, w, h, 0, 0, x, y, mode, t, under, -1, 0, 0);
        }
    }
}

/* the same as a shadow */
// FUNCTION 0x425C10
void item_shadow(Data *d, int n, int x, int y)
{
    WORD *p;
    int   w, h;

    if (d->data) {
        p = (WORD *)data_item(d, n);
        if (p) {
            w = *p++;
            h = *p++;
            pict_draw((BYTE *)p, w, h, 0, 0, x, y, 1, 0, -1, -1, g_dither, 1);
        }
    }
}

/* and in one colour */
// FUNCTION 0x425C70
void item_fill(Data *d, int n, int x, int y, int unused, int colour)
{
    WORD *p;
    int   w, h;

    if (d->data) {
        p = (WORD *)data_item(d, n);
        if (p) {
            w = *p++;
            h = *p++;
            pict_draw((BYTE *)p, w, h, 0, 0, x, y, 1, 0, -1, colour, 0, 0);
        }
    }
}
