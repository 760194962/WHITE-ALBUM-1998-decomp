/* Weather: snow, rain, and flakes that the wind blows. Three times the same machine; the marks
 * #snow, #rain and #snowex start and stop it (tag.c). */
#include "wa.h"
#include "line.h"
#include "weather.h"

// SYMBOL 0x444820 g_patterns
// SYMBOL 0x459D90 g_snow_dy
// SYMBOL 0x459D98 g_snow_data
// SYMBOL 0x459DA0 g_snow_rate
// SYMBOL 0x459DA4 g_snow_last
// SYMBOL 0x459DA8 g_snow_last_rate
// SYMBOL 0x459DAC g_snow_on
// SYMBOL 0x459DB0 g_snow_rate_to
// SYMBOL 0x459DB8 g_snow_picts
// SYMBOL 0x459F90 g_snow
// SYMBOL 0x45C830 g_snow_n
// SYMBOL 0x45C834 g_snow_scroll
// SYMBOL 0x45C838 g_rain_rate_to
// SYMBOL 0x45C83C g_rain_on
// SYMBOL 0x45C840 g_rain
// SYMBOL 0x45F400 g_rain_last
// SYMBOL 0x45F404 g_rain_rate
// SYMBOL 0x45F408 g_rain_last_rate
// SYMBOL 0x45F40C g_rain_n
// SYMBOL 0x45F410 g_blow_dy
// SYMBOL 0x45F418 g_blow_data
// SYMBOL 0x45F420 g_blow_rate
// SYMBOL 0x45F424 g_blow_last
// SYMBOL 0x45F428 g_blow_last_rate
// SYMBOL 0x45F42C g_blow_on
// SYMBOL 0x45F430 g_blow_rate_to
// SYMBOL 0x45F438 g_blow_picts
// SYMBOL 0x45F610 g_blow
// SYMBOL 0x461B90 g_blow_n
// SYMBOL 0x461B94 g_blow_scroll
// SYMBOL 0x46FFE0 g_tones
// SYMBOL 0x471334 g_scroll_y
// SYMBOL 0x471354 g_no_weather
// SYMBOL 0x47138C g_weather
// SYMBOL 0x471390 g_weather_rate
// SYMBOL 0x472B8C g_frame_dirty
// SYMBOL 0x47432C g_no_wait

typedef struct {        /* a flake of snow (0x34 bytes) */
    int layer;          /* 0: behind, 1, 2: in front, and lighter */
    int x0, y;
    int turn;           /* ms to the next shape */
    int angle, rest;    /* swings from side to side */
    int on;
    int speed;          /* ms for each step */
    int last;
    int shape;          /* 0..8 */
    int x;
    int ground;         /* lies down there, */
    int melt;           /* and fades away: 0..7, -1: still falling */
} Snow;

typedef struct {        /* a drop of rain (0x38 bytes) */
    int layer;
    int x, y;           /* where it is, */
    int x2, y2;         /* and its other end (not drawn) */
    int x0, y0, x1, y1; /* its way */
    int len, t;
    int on, speed, last;
} Rain;

typedef struct {        /* a flake in the wind (0x40 bytes) */
    int layer;
    int x0, y0, x1, y1; /* its way, away from the middle */
    int t, scroll;
    int angle, rest;
    int turn;
    int x, y;
    int shape;
    int on, speed, last;
} Blow;

extern BYTE g_patterns[104][256], g_tones[8][256];
extern int  g_scroll_y, g_no_weather, g_weather, g_weather_rate, g_frame_dirty, g_no_wait;
LOCAL int  g_rain_rate_to, g_rain_on;

int  g_snow_dy;
Data g_snow_data;
int  g_snow_rate, g_snow_last, g_snow_last_rate, g_snow_on, g_snow_rate_to;
Pict g_snow_picts[9];
Snow g_snow[200];
int  g_snow_n, g_snow_scroll;
int  g_rain_rate_to, g_rain_on;
Rain g_rain[200];
int  g_rain_last, g_rain_rate, g_rain_last_rate, g_rain_n;
int  g_blow_dy;
Data g_blow_data;
int  g_blow_rate, g_blow_last, g_blow_last_rate, g_blow_on, g_blow_rate_to;
Pict g_blow_picts[9];
Blow g_blow[150];
int  g_blow_n, g_blow_scroll;

void pal_load_num(char *pak, char *fmt, int n, int now);

// FUNCTION 0x428D70
void snow_init(void)
{
    data_clear_n(&g_snow_data, 1);
    g_snow_rate = g_snow_rate_to = 80;
    pict_clear_n(g_snow_picts, 9);
    g_snow_on = 0;
}

// FUNCTION 0x428DB0
void snow_free(void)
{
    data_free_n(&g_snow_data, 1);
    pict_free_n(g_snow_picts, 9);
}

// FUNCTION 0x428DD0
void snow_load(void)
{
    int i;

    data_load_n(&g_snow_data, "wasys1.pak", "n2sno%03d.gad", 0, 0);
    for (i = 0; i < 9; i++)
        g_snow_picts[i].data = (WORD *)data_item(&g_snow_data, i);
}

/* A new flake every so many ms. 3001: no more, and off when the last one is gone */
// FUNCTION 0x428E20
void snow_rate(int ms)
{
    if (!ms)
        ms = 80;
    if (ms < 50)
        ms = 50;
    else if (ms > 3001)
        ms = 3000;
    if (!g_snow_on)
        g_snow_rate = ms;
    g_snow_rate_to = ms;
    g_weather_rate = ms;
}

// FUNCTION 0x428E60
void snow_start(int mode, int ms)
{
    int i, n;

    g_snow_on = 0;
    snow_rate(ms);
    g_snow_n = 0;
    timer_start((DWORD *)&g_snow_last);
    g_snow_last_rate = g_snow_last;
    for (i = 0; i < 200; i++)
        g_snow[i].on = 0;
    switch (mode) {
    case 0:
        break;
    case 1:
        n = 10000 / g_snow_rate;
        for (i = 0; i < n; i++) {
            snow_make(g_snow_n, 0);
            if (n - i - 1 > 0)
                snow_step(g_snow_n, (n - i - 1) * g_snow_rate / g_snow[g_snow_n].speed);
            g_snow_n++;
            if (g_snow_n >= 200)
                g_snow_n = 0;
        }
        break;
    case 2:
        g_snow_n = 1;
        snow_make(1, 1);
        g_snow_n++;
        break;
    }
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 2, 1);
    g_weather = 1;
    g_snow_on = 1;
}

// FUNCTION 0x428F90
void snow_stop(int slowly)
{
    switch (slowly) {
    case 0:
        g_snow_on = 0;
        g_frame_dirty = 1;
        break;
    case 1:
        snow_rate(3001);
        break;
    }
    g_weather = 0;
}

// FUNCTION 0x428FE0
void snow_make(int i, int mode)
{
    switch (mode) {
    case 0:
        g_snow[i].x0 = g_snow[i].x = rand_next(2) % 672 - 16;
        g_snow[i].y = -16;
        break;
    case 1:
        g_snow[i].x0 = 320;
        g_snow[i].y = -16;
        break;
    }
    g_snow[i].angle = rand_next(2) % 360;
    g_snow[i].rest = 0;
    switch (i & 15) {
    case 0:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 8:
    case 9:
    case 10:
    case 12:
    case 13:
    case 14:
    case 15:
        g_snow[i].layer = 0;
        g_snow[i].shape = 0;
        g_snow[i].speed = rand_next(2) % 10 + 18;
        g_snow[i].ground = rand_next(2) % 160 + 360;
        break;
    case 1:
    case 11:
        g_snow[i].layer = 1;
        g_snow[i].shape = 3;
        g_snow[i].speed = rand_next(2) % 6 + 14;
        g_snow[i].ground = rand_next(2) % 160 + 360;
        break;
    case 7:
        g_snow[i].layer = 2;
        g_snow[i].shape = 5;
        g_snow[i].speed = rand_next(2) % 4 + 10;
        break;
    }
    g_snow[i].on = 1;
    timer_start((DWORD *)&g_snow[i].last);
    g_snow[i].turn = 0;
    g_snow[i].melt = -1;
}

// FUNCTION 0x429180
void snow_step(int i, int n)
{
    g_snow[i].turn += n;
    if (g_snow[i].turn >= 40) {
        g_snow[i].turn -= 40;
        if (rand_next(2) % 100 < 30) {
            if (rand_next(2) % 100 < 50)
                g_snow[i].shape--;
            else
                g_snow[i].shape++;
            switch (g_snow[i].layer) {
            case 2:
                if (g_snow[i].shape < 5)
                    g_snow[i].shape = 5;
                else if (g_snow[i].shape > 8)
                    g_snow[i].shape = 8;
                break;
            case 1:
                if (g_snow[i].shape < 3)
                    g_snow[i].shape = 3;
                else if (g_snow[i].shape > 5)
                    g_snow[i].shape = 5;
                break;
            case 0:
                if (g_snow[i].shape < 0)
                    g_snow[i].shape = 0;
                else if (g_snow[i].shape > 2)
                    g_snow[i].shape = 2;
                break;
            }
        }
    }
    n += g_snow[i].rest;
    g_snow[i].angle += n >> 1;
    g_snow[i].rest = n & 1;
    if (g_snow[i].angle >= 360)
        g_snow[i].angle -= 360;
    g_snow[i].x = (sine(g_snow[i].angle) >> 10) + g_snow[i].x0;
    g_snow[i].y += n;
    if (g_snow[i].y >= 496)
        g_snow[i].on = 0;
    if (g_snow[i].layer != 2 && g_snow[i].y >= g_snow[i].ground) {
        g_snow[i].melt += (n + 1) >> 1;
        if (g_snow[i].melt >= 8)
            g_snow[i].on = 0;
    }
}

// FUNCTION 0x429340
void snow_run(void)
{
    int now, any, i, n, t;

    if (g_snow_on) {
        if (!g_no_wait)
            g_frame_dirty = 1;
        any = 0;
        timer_start((DWORD *)&now);
        for (i = 0; i < 200; i++) {
            if (g_snow[i].speed <= 0)
                g_snow[i].on = 0;
            if (g_snow[i].on) {
                any = 1;
                t = now - g_snow[i].last;
                if (t >= g_snow[i].speed) {
                    g_snow[i].last = now - t % g_snow[i].speed;
                    snow_step(i, t / g_snow[i].speed);
                } else if (now < g_snow[i].last)
                    g_snow[i].last = now;
            }
        }
        if (g_snow_rate != 3001) {
            t = now - g_snow_last;
            if (t >= g_snow_rate) {
                n = t / g_snow_rate;
                g_snow_last = now - t % g_snow_rate;
                for (i = 0; i < n; i++) {
                    snow_make(g_snow_n, 0);
                    if (g_snow[g_snow_n].speed > 0 && n - i - 1 > 0)
                        snow_step(g_snow_n, (n - i - 1) * g_snow_rate / g_snow[g_snow_n].speed);
                    g_snow_n++;
                    if (g_snow_n >= 200)
                        g_snow_n = 0;
                }
            } else if (now < g_snow_last)
                g_snow_last = now;
            t = now - g_snow_last_rate;
            if (t >= 1000) {
                g_snow_last_rate = now - t % 1000;
                if (g_snow_rate_to != g_snow_rate) {
                    if (g_snow_rate_to < g_snow_rate) {
                        n = (g_snow_rate - g_snow_rate_to) / 10;
                        if (!n)
                            n = 1;
                        g_snow_rate -= n;
                        if (g_snow_rate_to > g_snow_rate)
                            g_snow_rate = g_snow_rate_to;
                    } else {
                        n = (g_snow_rate_to - g_snow_rate) / 10;
                        if (!n)
                            n = 1;
                        g_snow_rate += n;
                        if (g_snow_rate_to < g_snow_rate)
                            g_snow_rate = g_snow_rate_to;
                    }
                }
            } else if (now < g_snow_last_rate)
                g_snow_last_rate = now;
        }
        if (g_snow_rate == 3001 && !any)
            g_snow_on = 0;
    }
}

// FUNCTION 0x429560
void snow_draw(int front)
{
    WORD *data[9], *s;
    int   w[9], h[9], i, k;
    BYTE *tone;

    if (!g_no_wait && !g_no_weather && g_snow_on) {
        if (!front) {
            g_snow_dy = g_scroll_y - g_snow_scroll;
            g_snow_scroll = g_scroll_y;
            if (g_snow_dy < -50 || g_snow_dy > 50)
                g_snow_dy = 0;
        }
        for (i = 0; i < 9; i++) {
            s = g_snow_picts[i].data;
            w[i] = s[0];
            h[i] = s[1];
            data[i] = s + 2;
        }
        for (i = 0; i < 200; i++) {
            if (g_snow[i].on && ((front == 1 && g_snow[i].layer != 0) || (front == 0 && g_snow[i].layer == 0))) {
                g_snow[i].y += g_snow_dy;
                k = g_snow[i].shape;
                switch (g_snow[i].layer) {
                case 2:
                    tone = g_tones[0];
                    break;
                case 1:
                    tone = g_tones[3];
                    break;
                case 0:
                    tone = g_tones[5];
                    break;
                }
                if (g_snow[i].melt == -1)
                    pict_draw((BYTE *)data[k], w[k], h[k], 0, 0, g_snow[i].x, g_snow[i].y, 1, 0, -1, -1, tone, 0);
                else
                    pict_draw((BYTE *)data[k], w[k], h[k], 0, 0, g_snow[i].x, g_snow[i].y, 1, g_patterns[g_snow[i].melt], 0, -1, tone, 0);
            }
        }
    }
}

// FUNCTION 0x4296E0
void rain_init(void)
{
    g_rain_rate = g_rain_rate_to = 20;
    g_rain_on = 0;
}

// FUNCTION 0x429700
void rain_rate(int ms)
{
    if (!ms)
        ms = 20;
    if (ms < 10)
        ms = 10;
    else if (ms > 301)
        ms = 300;
    if (!g_rain_on)
        g_rain_rate = ms;
    g_rain_rate_to = ms;
    g_weather_rate = ms;
}

// FUNCTION 0x429740
void rain_start(int mode, int ms)
{
    int i, n;

    g_rain_on = 0;
    rain_rate(ms);
    timer_start((DWORD *)&g_rain_last);
    g_rain_last_rate = g_rain_last;
    for (i = 0; i < 200; i++)
        g_rain[i].on = 0;
    switch (mode) {
    case 0:
        break;
    case 1:
        n = 1000 / g_rain_rate;
        for (i = 0; i < n; i++) {
            rain_make(g_rain_n, 0);
            if (n - i - 1 > 0)
                rain_step(g_rain_n, (n - i - 1) * g_rain_rate / g_rain[g_rain_n].speed);
            g_rain_n++;
            if (g_rain_n >= 200)
                g_rain_n = 0;
        }
        break;
    }
    pal_load_num("wasys1.pak", "n2rap%03d.c16", 0, 1);
    g_weather = 2;
    g_rain_on = 1;
}

// FUNCTION 0x429840
void rain_stop(int slowly)
{
    switch (slowly) {
    case 0:
        g_rain_on = 0;
        g_frame_dirty = 1;
        break;
    case 1:
        rain_rate(301);
        break;
    }
    g_weather = 0;
}

// FUNCTION 0x429890
void rain_make(int i, int mode)
{
    g_rain[i].x = g_rain[i].x2 = g_rain[i].x0 = rand_next(2) % 672 - 16;
    g_rain[i].y = g_rain[i].y2 = g_rain[i].y0 = -(rand_next(2) % 120);
    if (i & 1)
        g_rain[i].x1 = g_rain[i].x0 + rand_next(2) % 12 + 4;
    else
        g_rain[i].x1 = g_rain[i].x0 - rand_next(2) % 12 - 4;
    g_rain[i].y1 = 800;
    g_rain[i].t = 0;
    switch (i & 15) {
    case 0:
    case 2:
    case 4:
    case 6:
    case 8:
    case 10:
    case 12:
    case 14:
        g_rain[i].layer = 2;
        g_rain[i].speed = 5;
        g_rain[i].len = rand_next(2) % 10 + 20;
        break;
    case 1:
    case 5:
    case 9:
    case 13:
        g_rain[i].layer = 1;
        g_rain[i].speed = 4;
        g_rain[i].len = rand_next(2) % 10 + 20;
        break;
    case 3:
    case 7:
    case 11:
    case 15:
        g_rain[i].layer = 0;
        g_rain[i].speed = 3;
        g_rain[i].len = rand_next(2) % 10 + 20;
        break;
    }
    g_rain[i].on = 1;
    timer_start((DWORD *)&g_rain[i].last);
}

// FUNCTION 0x429A10
void rain_step(int i, int n)
{
    int t;

    g_rain[i].t += n * 4;
    if (line_point(g_rain[i].x0, g_rain[i].y0, g_rain[i].x1, g_rain[i].y1, &g_rain[i].x, &g_rain[i].y, g_rain[i].t))
        g_rain[i].on = 0;
    else if (g_rain[i].x > 0) {
        t = g_rain[i].t - g_rain[i].len;
        if (t < 0)
            t = 0;
        line_point(g_rain[i].x0, g_rain[i].y0, g_rain[i].x1, g_rain[i].y1, &g_rain[i].x2, &g_rain[i].y2, t);
    } else {
        g_rain[i].x2 = g_rain[i].x;
        g_rain[i].y2 = g_rain[i].y;
    }
}

// FUNCTION 0x429AF0
void rain_run(void)
{
    int now, any, i, n, t;

    if (g_rain_on) {
        if (!g_no_wait)
            g_frame_dirty = 1;
        any = 0;
        timer_start((DWORD *)&now);
        for (i = 0; i < 200; i++) {
            if (g_rain[i].speed <= 0)
                g_rain[i].on = 0;
            if (g_rain[i].on) {
                any = 1;
                t = now - g_rain[i].last;
                if (t >= g_rain[i].speed) {
                    g_rain[i].last = now - t % g_rain[i].speed;
                    rain_step(i, t / g_rain[i].speed);
                } else if (now < g_rain[i].last)
                    g_rain[i].last = now;
            }
        }
        if (g_rain_rate != 301) {
            t = now - g_rain_last;
            if (t >= g_rain_rate) {
                if (t > 1000)
                    t = 1000;
                n = t / g_rain_rate;
                g_rain_last = now - t % g_rain_rate;
                for (i = 0; i < n; i++) {
                    rain_make(g_rain_n, 0);
                    if (g_rain[g_rain_n].speed > 0 && n - i - 1 > 0)
                        rain_step(g_rain_n, (n - i - 1) * g_rain_rate / g_rain[g_rain_n].speed);
                    g_rain_n++;
                    if (g_rain_n >= 200)
                        g_rain_n = 0;
                }
            } else if (now < g_rain_last)
                g_rain_last = now;
            t = now - g_rain_last_rate;
            if (t >= 300) {
                g_rain_last_rate = now - t % 300;
                if (g_rain_rate_to != g_rain_rate) {
                    if (g_rain_rate_to < g_rain_rate) {
                        n = (g_rain_rate - g_rain_rate_to) / 10;
                        if (!n)
                            n = 1;
                        g_rain_rate -= n;
                        if (g_rain_rate_to > g_rain_rate)
                            g_rain_rate = g_rain_rate_to;
                    } else {
                        n = (g_rain_rate_to - g_rain_rate) / 10;
                        if (!n)
                            n = 1;
                        g_rain_rate += n;
                        if (g_rain_rate_to < g_rain_rate)
                            g_rain_rate = g_rain_rate_to;
                    }
                }
            } else if (now < g_rain_last_rate)
                g_rain_last_rate = now;
        }
        if (g_rain_rate == 301 && !any)
            g_rain_on = 0;
    }
}

// FUNCTION 0x429D20
void rain_draw(int front)
{
    int i;

    if (!g_no_wait && !g_no_weather && g_rain_on) {
        for (i = 0; i < 200; i++) {
            if (g_rain[i].on && g_rain[i].x > 0 &&
                ((front == 1 && g_rain[i].layer != 2) || (front == 0 && g_rain[i].layer == 2))) {
                switch (g_rain[i].layer) {
                case 2:
                    line_tone(g_rain[i].x, g_rain[i].y, g_rain[i].x, g_rain[i].y - 4, g_tones[5]);
                    line_tone(g_rain[i].x, g_rain[i].y - 5, g_rain[i].x, g_rain[i].y - 14, g_tones[6]);
                    line_tone(g_rain[i].x, g_rain[i].y - 15, g_rain[i].x, g_rain[i].y - 21, g_tones[6]);
                    line_tone(g_rain[i].x, g_rain[i].y - 22, g_rain[i].x, g_rain[i].y - 28, g_tones[7]);
                    line_tone(g_rain[i].x, g_rain[i].y - 29, g_rain[i].x, g_rain[i].y - 35, g_tones[7]);
                    line_tone(g_rain[i].x, g_rain[i].y - 36, g_rain[i].x, g_rain[i].y - 42, g_tones[7]);
                    break;
                case 0:
                    line_tone(g_rain[i].x, g_rain[i].y, g_rain[i].x, g_rain[i].y - 4, g_tones[0]);
                    line_tone(g_rain[i].x, g_rain[i].y - 5, g_rain[i].x, g_rain[i].y - 14, g_tones[1]);
                    line_tone(g_rain[i].x, g_rain[i].y - 15, g_rain[i].x, g_rain[i].y - 21, g_tones[2]);
                    line_tone(g_rain[i].x, g_rain[i].y - 22, g_rain[i].x, g_rain[i].y - 28, g_tones[3]);
                    line_tone(g_rain[i].x, g_rain[i].y - 29, g_rain[i].x, g_rain[i].y - 35, g_tones[4]);
                    line_tone(g_rain[i].x, g_rain[i].y - 36, g_rain[i].x, g_rain[i].y - 42, g_tones[5]);
                    line_tone(g_rain[i].x, g_rain[i].y - 43, g_rain[i].x, g_rain[i].y - 49, g_tones[6]);
                    line_tone(g_rain[i].x, g_rain[i].y - 50, g_rain[i].x, g_rain[i].y - 56, g_tones[7]);
                    break;
                case 1:
                    line_tone(g_rain[i].x, g_rain[i].y, g_rain[i].x, g_rain[i].y - 4, g_tones[0]);
                    line_tone(g_rain[i].x, g_rain[i].y - 5, g_rain[i].x, g_rain[i].y - 14, g_tones[1]);
                    line_tone(g_rain[i].x, g_rain[i].y - 15, g_rain[i].x, g_rain[i].y - 21, g_tones[2]);
                    line_tone(g_rain[i].x, g_rain[i].y - 22, g_rain[i].x, g_rain[i].y - 28, g_tones[3]);
                    line_tone(g_rain[i].x, g_rain[i].y - 29, g_rain[i].x, g_rain[i].y - 35, g_tones[4]);
                    line_tone(g_rain[i].x, g_rain[i].y - 36, g_rain[i].x, g_rain[i].y - 42, g_tones[5]);
                    line_tone(g_rain[i].x, g_rain[i].y - 43, g_rain[i].x, g_rain[i].y - 49, g_tones[6]);
                    line_tone(g_rain[i].x, g_rain[i].y - 50, g_rain[i].x, g_rain[i].y - 56, g_tones[7]);
                    break;
                }
            }
        }
    }
}

// FUNCTION 0x429F30
void blow_init(void)
{
    data_clear_n(&g_blow_data, 1);
    g_blow_rate = g_blow_rate_to = 80;
    pict_clear_n(g_blow_picts, 9);
    g_blow_on = 0;
}

// FUNCTION 0x429F70
void blow_free(void)
{
    data_free_n(&g_blow_data, 1);
    pict_free_n(g_blow_picts, 9);
}

// FUNCTION 0x429F90
void blow_load(void)
{
    int i;

    data_load_n(&g_blow_data, "wasys1.pak", "n2sno%03d.gad", 0, 0);
    for (i = 0; i < 9; i++)
        g_blow_picts[i].data = (WORD *)data_item(&g_blow_data, i);
}

// FUNCTION 0x429FE0
void blow_rate(int ms)
{
    if (!ms)
        ms = 80;
    if (ms < 50)
        ms = 50;
    else if (ms > 3001)
        ms = 3000;
    if (!g_blow_on)
        g_blow_rate = ms;
    g_blow_rate_to = ms;
    g_weather_rate = ms;
}

// FUNCTION 0x42A020
void blow_start(int mode, int ms)
{
    int i, n;

    g_blow_on = 0;
    blow_rate(ms);
    g_blow_n = 0;
    timer_start((DWORD *)&g_blow_last);
    g_blow_last_rate = g_blow_last;
    for (i = 0; i < 150; i++)
        g_blow[i].on = 0;
    switch (mode) {
    case 0:
        break;
    case 1:
        n = 10000 / g_blow_rate;
        for (i = 0; i < n; i++) {
            blow_make(g_blow_n, 0);
            if (n - i - 1 > 0)
                blow_step(g_blow_n, (n - i - 1) * g_blow_rate / g_blow[g_blow_n].speed);
            g_blow_n++;
            if (g_blow_n >= 150)
                g_blow_n = 0;
        }
        break;
    case 2:
        g_blow_n = 1;
        blow_make(1, 1);
        g_blow_n++;
        break;
    }
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 2, 1);
    g_weather = 3;
    g_blow_on = 1;
}

// FUNCTION 0x42A150
void blow_stop(int slowly)
{
    switch (slowly) {
    case 0:
        g_blow_on = 0;
        g_frame_dirty = 1;
        break;
    case 1:
        blow_rate(3001);
        break;
    }
    g_weather = 0;
}

// FUNCTION 0x42A1A0
void blow_make(int i, int mode)
{
    switch (mode) {
    case 0:
        g_blow[i].x0 = g_blow[i].x = rand_next(2) % 640;
        break;
    case 1:
        g_blow[i].x0 = g_blow[i].x = 320;
        break;
    }
    if (g_blow[i].x0 >= 320)
        g_blow[i].x1 = g_blow[i].x0 + (g_blow[i].x0 - 360);
    else
        g_blow[i].x1 = g_blow[i].x0 - (360 - g_blow[i].x0);
    g_blow[i].y0 = g_blow[i].y = -16;
    g_blow[i].y1 = 496;
    g_blow[i].t = 0;
    g_blow[i].scroll = 0;
    g_blow[i].angle = rand_next(2) % 360;
    g_blow[i].rest = 0;
    switch (i & 15) {
    case 0:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 8:
    case 9:
    case 10:
    case 12:
    case 13:
    case 14:
    case 15:
        g_blow[i].layer = 0;
        g_blow[i].shape = 0;
        g_blow[i].speed = rand_next(2) % 10 + 18;
        break;
    case 1:
    case 11:
        g_blow[i].layer = 1;
        g_blow[i].shape = rand_next(2) % 2 + 1;
        g_blow[i].speed = rand_next(2) % 6 + 14;
        break;
    case 7:
        g_blow[i].layer = 2;
        g_blow[i].shape = rand_next(2) % 2 + 2;
        g_blow[i].speed = rand_next(2) % 4 + 10;
        break;
    }
    g_blow[i].on = 1;
    timer_start((DWORD *)&g_blow[i].last);
    g_blow[i].turn = 0;
}

// FUNCTION 0x42A370
void blow_step(int i, int n)
{
    g_blow[i].turn += n;
    switch (g_blow[i].layer) {
    case 2:
        if (g_blow[i].turn >= 20) {
            g_blow[i].turn -= 20;
            if (rand_next(2) % 100 < 50)
                g_blow[i].shape++;
        }
        if (g_blow[i].shape > 8)
            g_blow[i].shape = 8;
        break;
    case 1:
        if (g_blow[i].turn >= 30) {
            g_blow[i].turn -= 30;
            if (rand_next(2) % 100 < 40)
                g_blow[i].shape++;
        }
        if (g_blow[i].shape > 6)
            g_blow[i].shape = 6;
        break;
    case 0:
        if (g_blow[i].turn >= 40) {
            g_blow[i].turn -= 40;
            if (rand_next(2) % 100 < 30)
                g_blow[i].shape++;
        }
        if (g_blow[i].shape > 4)
            g_blow[i].shape = 4;
        break;
    }
    g_blow[i].t += n;
    if (line_point(g_blow[i].x0, g_blow[i].y0, g_blow[i].x1, g_blow[i].y1, &g_blow[i].x, &g_blow[i].y, g_blow[i].t))
        g_blow[i].on = 0;
    if (g_blow[i].x < -16 || g_blow[i].x > 656)
        g_blow[i].on = 0;
    n += g_blow[i].rest;
    g_blow[i].angle += n >> 2;
    g_blow[i].rest = n & 3;
    if (g_blow[i].angle >= 360)
        g_blow[i].angle -= 360;
    g_blow[i].x += sine(g_blow[i].angle) >> 10;
}

// FUNCTION 0x42A530
void blow_run(void)
{
    int now, any, i, n, t;

    if (g_blow_on) {
        if (!g_no_wait)
            g_frame_dirty = 1;
        any = 0;
        timer_start((DWORD *)&now);
        for (i = 0; i < 150; i++) {
            if (g_blow[i].speed <= 0)
                g_blow[i].on = 0;
            if (g_blow[i].on) {
                any = 1;
                t = now - g_blow[i].last;
                if (t >= g_blow[i].speed) {
                    g_blow[i].last = now - t % g_blow[i].speed;
                    blow_step(i, t / g_blow[i].speed);
                } else if (now < g_blow[i].last)
                    g_blow[i].last = now;
            }
        }
        if (g_blow_rate != 3001) {
            t = now - g_blow_last;
            if (t >= g_blow_rate) {
                n = t / g_blow_rate;
                g_blow_last = now - t % g_blow_rate;
                for (i = 0; i < n; i++) {
                    blow_make(g_blow_n, 0);
                    if (g_blow[g_blow_n].speed > 0 && n - i - 1 > 0)
                        blow_step(g_blow_n, (n - i - 1) * g_blow_rate / g_blow[g_blow_n].speed);
                    g_blow_n++;
                    if (g_blow_n >= 150)
                        g_blow_n = 0;
                }
            } else if (now < g_blow_last)
                g_blow_last = now;
            t = now - g_blow_last_rate;
            if (t >= 1000) {
                g_blow_last_rate = now - t % 1000;
                if (g_blow_rate_to != g_blow_rate) {
                    if (g_blow_rate_to < g_blow_rate) {
                        n = (g_blow_rate - g_blow_rate_to) / 10;
                        if (!n)
                            n = 1;
                        g_blow_rate -= n;
                        if (g_blow_rate_to > g_blow_rate)
                            g_blow_rate = g_blow_rate_to;
                    } else {
                        n = (g_blow_rate_to - g_blow_rate) / 10;
                        if (!n)
                            n = 1;
                        g_blow_rate += n;
                        if (g_blow_rate_to < g_blow_rate)
                            g_blow_rate = g_blow_rate_to;
                    }
                }
            } else if (now < g_blow_last_rate)
                g_blow_last_rate = now;
        }
        if (g_blow_rate == 3001 && !any)
            g_blow_on = 0;
    }
}

// FUNCTION 0x42A750
void blow_draw(int front)
{
    WORD *data[9], *s;
    int   w[9], h[9], i, k;
    BYTE *tone;

    if (!g_no_wait && !g_no_weather && g_blow_on) {
        if (!front) {
            g_blow_dy = g_scroll_y - g_blow_scroll;
            g_blow_scroll = g_scroll_y;
            if (g_blow_dy < -50 || g_blow_dy > 50)
                g_blow_dy = 0;
        }
        for (i = 0; i < 9; i++) {
            s = g_blow_picts[i].data;
            w[i] = s[0];
            h[i] = s[1];
            data[i] = s + 2;
        }
        for (i = 0; i < 150; i++) {
            if (g_blow[i].on && ((front == 1 && g_blow[i].layer != 0) || (front == 0 && g_blow[i].layer == 0))) {
                g_blow[i].scroll += g_blow_dy;
                if (g_blow[i].scroll + g_blow[i].y < -32 || g_blow[i].scroll + g_blow[i].y > 496)
                    g_blow[i].on = 0;
                k = g_blow[i].shape;
                switch (g_blow[i].layer) {
                case 2:
                    tone = g_tones[0];
                    break;
                case 1:
                    tone = g_tones[3];
                    break;
                case 0:
                    tone = g_tones[5];
                    break;
                }
                pict_draw((BYTE *)data[k], w[k], h[k], 0, 0, g_blow[i].x, g_blow[i].scroll + g_blow[i].y, 1, 0, -1, -1, tone, 0);
            }
        }
    }
}
