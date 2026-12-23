/* Sound effects through waveOut, and the volume of all devices */
#include "wa.h"

// SYMBOL 0x464EE0 g_waves
// SYMBOL 0x465E80 g_wave
// SYMBOL 0x465EA8 g_wave_out
// SYMBOL 0x465EAC g_wave_sent
// SYMBOL 0x465EB0 g_wave_rank
// SYMBOL 0x467E18 g_wave_have
// SYMBOL 0x468294 g_wave_state
// SYMBOL 0x4684F0 g_wave_allowed
// SYMBOL 0x4712FC g_4712fc
// SYMBOL 0x472B88 g_wave_lock
// SYMBOL 0x4747A0 g_wave_opened
// SYMBOL 0x475180 g_vol
// SYMBOL 0x475200 g_vol_right
// SYMBOL 0x475280 g_vol_left
// SYMBOL 0x475420 g_vol_n
// SYMBOL 0x4754C0 g_vol_dev
// SYMBOL 0x47432C g_no_wait
// SYMBOL 0x424C20 f_424c20
// SYMBOL 0x424E30 f_424e30

typedef struct {
    HGLOBAL mem;
    BYTE   *data;
    WAVEHDR head;
} Wave;

extern Wave     g_waves[100];
extern Wave     g_wave;             /* the one being played */
extern HWAVEOUT g_wave_out;
extern int      g_wave_sent;
extern int      g_wave_rank;
extern int      g_wave_have;
extern int      g_wave_state;       /* 1 playing, 2 stopping, 3 done */
extern int      g_wave_allowed;
extern int      g_4712fc;
extern HANDLE   g_wave_lock;
extern int      g_wave_opened;
extern DWORD    g_vol[32];
extern int      g_vol_right[32], g_vol_left[32];
extern int      g_vol_n;
extern int      g_vol_dev[32];
extern int      g_no_wait;

// FUNCTION 0x436560
void wave_init(void)
{
    WaitForSingleObject(g_wave_lock, INFINITE);
    wave_reset();
    g_wave_opened = 0;
    g_wave_allowed = 1;
    g_wave_have = 1;
    ReleaseSemaphore(g_wave_lock, 1, NULL);
}

// FUNCTION 0x4365A0
void wave_exit(HWND w)
{
    wave_shut_device(g_hwnd);
    wave_free_all();
    g_wave_opened = 0;
}

// FUNCTION 0x4365C0
int wave_open(HWND w)
{
    WAVEFORMATEX f;
    int          r, i, n;

    WaitForSingleObject(g_wave_lock, INFINITE);
    r = 0;
    if (!g_wave_out && g_wave_allowed) {
        n = waveOutGetNumDevs();
        f.wFormatTag = WAVE_FORMAT_PCM;
        f.nChannels = 1;
        f.wBitsPerSample = 16;
        f.nSamplesPerSec = 22050;
        f.nBlockAlign = 2;
        f.nAvgBytesPerSec = 44100;
        f.cbSize = 0;
        r = waveOutOpen(&g_wave_out, WAVE_MAPPER, &f, (DWORD)g_hwnd, 0, CALLBACK_WINDOW);
        if (r) {
            for (i = 0; i < n; i++) {
                r = waveOutOpen(&g_wave_out, i, &f, (DWORD)g_hwnd, 0, CALLBACK_WINDOW);
                if (!r)
                    break;
            }
        }
        if (r) {
            r = 1;
            g_wave_out = 0;
        } else {
            r = 0;
            g_wave_opened = 1;
        }
    }
    ReleaseSemaphore(g_wave_lock, 1, NULL);
    return r;
}

// FUNCTION 0x4366C0
int wave_shut_device(HWND w)
{
    int r;

    WaitForSingleObject(g_wave_lock, INFINITE);
    if (g_wave_out) {
        r = waveOutReset(g_wave_out);
        r |= waveOutClose(g_wave_out);
        g_wave_out = 0;
        g_wave_opened = 0;
    }
    ReleaseSemaphore(g_wave_lock, 1, NULL);
    return r;
}

// FUNCTION 0x436730
void wave_reset(void)
{
    int i;

    for (i = 0; i < 100; i++) {
        g_waves[i].mem = 0;
        g_waves[i].data = 0;
    }
    g_wave.mem = 0;
    g_wave.data = 0;
}

/* The slot, or -1 when all are taken. loops 0: for ever. */
// FUNCTION 0x436760
int wave_load(char *pak, char *name, int loops)
{
    int   i, len, n;
    BYTE *data, *file;

    i = 0;
    while (1) {
        if (!g_waves[i].mem)
            break;
        i++;
        if (i >= 100)
            return -1;
    }
    len = pak_load(pak, name, 1, &g_waves[i].mem, 0);
    if (g_waves[i].mem) {
        file = GlobalLock(g_waves[i].mem);
        n = wave_find(file, &data);
        if (n)
            len = n;
        g_waves[i].data = data;
        g_waves[i].head.lpData = data;
        g_waves[i].head.dwBufferLength = len;
        g_waves[i].head.dwBytesRecorded = len;
        g_waves[i].head.dwUser = 0;
        g_waves[i].head.dwFlags = WHDR_BEGINLOOP | WHDR_ENDLOOP;
        g_waves[i].head.lpNext = 0;
        g_waves[i].head.reserved = 0;
        if (!loops)
            g_waves[i].head.dwLoops = -1;
        else
            g_waves[i].head.dwLoops = loops;
    }
    return i;
}

/* The samples of a RIFF file and their size; 0 and the file itself when it is none. */
// FUNCTION 0x436830
DWORD wave_find(BYTE *riff, BYTE **data)
{
    DWORD *p, id, size, type, n;
    BYTE  *end, *fmt, *d;

    if (!riff) {
        *data = 0;
        return 0;
    }
    p = (DWORD *)riff;
    id = *p++;
    size = *p++;
    type = *p++;
    if (id != mmioFOURCC('R', 'I', 'F', 'F')) {
        *data = riff;
        return 0;
    }
    if (type != mmioFOURCC('W', 'A', 'V', 'E')) {
        *data = riff;
        return 0;
    }
    end = (BYTE *)p + size - 4;
    fmt = 0;
    d = 0;
    n = 0;
    while ((BYTE *)p < end) {
        id = *p++;
        size = *p++;
        switch (id) {
        case mmioFOURCC('f', 'm', 't', ' '):
            if (!fmt && size >= 14)
                fmt = (BYTE *)p;
            break;
        case mmioFOURCC('d', 'a', 't', 'a'):
            if (!d && !n) {
                d = (BYTE *)p;
                n = size;
            }
            break;
        }
        if (d && n && fmt) {
            *data = d;
            return n;
        }
        p = (DWORD *)((BYTE *)p + ((size + 1) & ~1));
    }
    *data = riff;
    return 0;
}

// FUNCTION 0x436900
void wave_free(int slot)
{
    if (slot >= 0 && slot < 100) {
        if (g_waves[slot].mem) {
            if (g_waves[slot].mem == g_wave.mem)
                wave_shut(0);
            GlobalUnlock(g_waves[slot].mem);
            GlobalFree(g_waves[slot].mem);
            g_waves[slot].mem = 0;
            g_waves[slot].data = 0;
        }
    }
}

// FUNCTION 0x436960
void wave_free_all(void)
{
    int i;

    for (i = 0; i < 100; i++)
        wave_free(i);
}

// FUNCTION 0x436980
void wave_stop(int wait)
{
    if (g_wave.mem) {
        g_wave_sent = 0;
        waveOutReset(g_wave_out);
        waveOutUnprepareHeader(g_wave_out, &g_wave.head, sizeof(WAVEHDR));
        g_wave.mem = 0;
        g_wave.data = 0;
        if (g_wave_state) {
            if (wait == 1) {
                g_wave_state = 2;
                do {
                    win_idle();
                } while (g_wave_state);
            } else
                g_wave_state = 0;
        }
    }
}

/* Does nothing while a sound of a higher rank plays. 0: playing. */
// FUNCTION 0x4369F0
int wave_play(int slot, int rank)
{
    if (slot >= 0 && slot < 100 && g_wave_allowed) {
        if (g_wave_out || !wave_open(g_hwnd)) {
            if (rank >= g_wave_rank || !g_wave_state) {
                wave_stop(1);
                mem_copy(&g_wave, &g_waves[slot], sizeof(Wave));
                if (!waveOutPrepareHeader(g_wave_out, &g_wave.head, sizeof(WAVEHDR))) {
                    if (!waveOutWrite(g_wave_out, &g_wave.head, sizeof(WAVEHDR))) {
                        g_wave_sent = 1;
                        g_wave_state = 1;
                        g_wave_rank = rank;
                        return 0;
                    }
                }
            }
        }
    }
    return 1;
}

// FUNCTION 0x436AD0
void wave_shut(int fade)
{
    int faded;

    if (fade && g_wave_have && !g_4712fc)
        faded = 1;
    else
        faded = 0;
    if (faded)
        volume_fade_out();
    if (g_wave.data && g_wave_sent) {
        if (g_wave_state == 3)
            wave_stop(0);
        else
            wave_stop(1);
    }
    if (faded)
        volume_set(1);
    wave_shut_device(g_hwnd);
}

// FUNCTION 0x436B40
void volume_devices(void)
{
    WAVEOUTCAPS caps;
    int         i, n;

    g_vol_n = 0;
    n = waveOutGetNumDevs();
    for (i = 0; i < n; i++) {
        if (!waveOutGetDevCaps(i, &caps, sizeof caps)) {
            if (g_vol_n == 32)
                break;
            if (caps.dwSupport | WAVECAPS_VOLUME) {     /* sic: always true */
                g_vol_dev[g_vol_n] = i;
                g_vol_n++;
            }
        }
    }
}

// FUNCTION 0x436BA0
void volume_get(void)
{
    int i;

    volume_devices();
    if (g_vol_n) {
        for (i = 0; i < g_vol_n; i++) {
            waveOutGetVolume((HWAVEOUT)g_vol_dev[i], &g_vol[i]);
            g_vol_left[i] = g_vol[i] & 0xffff;
            g_vol_right[i] = g_vol[i] >> 16;
        }
    }
}

// FUNCTION 0x436C00
void volume_set(int back)
{
    int i;

    if (g_vol_n) {
        for (i = 0; i < g_vol_n; i++) {
            if (back)
                waveOutSetVolume((HWAVEOUT)g_vol_dev[i], g_vol[i]);
            else
                waveOutSetVolume((HWAVEOUT)g_vol_dev[i], 0);
        }
    }
}

// FUNCTION 0x436C50
void volume_fade_out(void)
{
    DWORD t;
    int   left[32], right[32], step_l[32], step_r[32], right0[32], left0[32];
    int   i;

    volume_get();
    if (g_vol_n) {
        for (i = 0; i < g_vol_n; i++) {
            left0[i] = g_vol[i] & 0xffff;
            right0[i] = g_vol[i] >> 16;
            left[i] = left0[i];
            right[i] = right0[i];
            step_l[i] = 0;
            step_r[i] = 0;
            if (left0[i])
                step_l[i] = left0[i] * 14 / 500;
            if (right0[i])
                step_r[i] = right0[i] * 14 / 500;
            step_l[i]++;
            step_r[i]++;
        }
        while (1) {
            timer_start(&t);
            for (i = 0; i < g_vol_n; i++) {
                left[i] -= step_l[i];
                right[i] -= step_r[i];
                if (left[i] < 0)
                    left[i] = 0;
                if (right[i] < 0)
                    right[i] = 0;
                waveOutSetVolume((HWAVEOUT)g_vol_dev[i], (right[i] << 16) | left[i]);
            }
            for (i = 0; i < g_vol_n; i++)
                if (left[i] || right[i])
                    break;
            if (i == g_vol_n)
                break;
            if (!g_no_wait) {
                f_424c20(0, 0, 0, 0, 0, 0);
                while (timer_wait(40, t))
                    f_424c20(0, 0, 0, 0, 0, 0);
            }
        }
        f_424e30(500, 0);
    }
}

// FUNCTION 0x436E40
void wave_on(void)
{
    g_wave_allowed = 1;
}

// FUNCTION 0x436E50
void wave_off(void)
{
    g_wave_allowed = 0;
    wave_shut_device(g_hwnd);
}
