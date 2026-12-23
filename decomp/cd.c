/* Music from the CD, through MCI, and its volume */
#include "wa.h"

// SYMBOL 0x443BC8 g_cd_dev
// SYMBOL 0x443BD0 g_cd_numbers
// SYMBOL 0x443D60 g_cd_text
// SYMBOL 0x443E14 g_cd_title
// SYMBOL 0x462398 g_cd_track
// SYMBOL 0x46239C g_46239c
// SYMBOL 0x4623A0 g_4623a0
// SYMBOL 0x4623A4 g_cd_again
// SYMBOL 0x4623A8 g_cd_was_out
// SYMBOL 0x4623AC g_cd_lens_mem
// SYMBOL 0x4623B0 g_cd_lens
// SYMBOL 0x4623B4 g_vol_kept
// SYMBOL 0x467DD8 g_467dd8
// SYMBOL 0x46822C g_cd_lock
// SYMBOL 0x46FEB0 g_cd_playing
// SYMBOL 0x46FEBC g_cd_tracks
// SYMBOL 0x4712FC g_4712fc
// SYMBOL 0x472AE0 g_cd_open
// SYMBOL 0x472B84 g_cd_fades
// SYMBOL 0x475180 g_vol
// SYMBOL 0x475200 g_vol_right
// SYMBOL 0x475280 g_vol_left
// SYMBOL 0x475300 g_kept_n
// SYMBOL 0x475320 g_kept_left
// SYMBOL 0x4753A0 g_kept_vol
// SYMBOL 0x475420 g_vol_n
// SYMBOL 0x475440 g_kept_dev
// SYMBOL 0x4754C0 g_vol_dev
// SYMBOL 0x475540 g_kept_right
// SYMBOL 0x47432C g_no_wait
// SYMBOL 0x424C20 f_424c20
// SYMBOL 0x424E30 f_424e30

typedef struct {
    int min, sec;
} CdTime;

extern MCIDEVICEID g_cd_dev;        /* -1: not open */
extern int         g_cd_numbers[];  /* track of the disc for each tune */
extern char        g_cd_text[], g_cd_title[];
extern int         g_cd_track, g_cd_again, g_4623a0;
extern DWORD       g_46239c;
extern int         g_cd_was_out;    /* the drive was open */
extern HGLOBAL     g_cd_lens_mem;
extern CdTime     *g_cd_lens;       /* of each track */
extern int         g_vol_kept;
extern int         g_467dd8;
extern HANDLE      g_cd_lock;
extern int         g_cd_playing;    /* 0 no, 1 yes, 2 paused */
extern int         g_cd_tracks;
extern int         g_4712fc;
extern int         g_cd_open;
extern int         g_cd_fades;
extern DWORD       g_vol[32], g_kept_vol[32];
extern int         g_vol_right[32], g_vol_left[32], g_kept_right[32], g_kept_left[32];
extern int         g_vol_n, g_kept_n;
extern int         g_vol_dev[32], g_kept_dev[32];
extern int         g_no_wait;

// FUNCTION 0x42AB00
int cd_init(HWND w)
{
    MCI_OPEN_PARMS open;
    MCI_SET_PARMS  set;
    int            r;

    if (g_cd_dev != -1)
        return -1;
    g_cd_open = 1;
    g_467dd8 = 1;
    g_cd_fades = 1;
    g_cd_playing = 0;
    g_cd_tracks = 0;
    open.lpstrDeviceType = "cdaudio";
    r = mciSendCommand(0, MCI_OPEN, MCI_OPEN_TYPE, (DWORD)&open);
    if (!r) {
        g_cd_dev = open.wDeviceID;
        set.dwTimeFormat = MCI_FORMAT_TMSF;
        mciSendCommand(g_cd_dev, MCI_SET, MCI_SET_TIME_FORMAT, (DWORD)&set);
        cd_read_tracks(w);
    } else {
        g_cd_dev = -1;
        MessageBox(g_hwnd, g_cd_text, g_cd_title, MB_OK);
    }
    return r;
}

// FUNCTION 0x42ABD0
int cd_exit(HWND w)
{
    MCI_SET_PARMS p;

    if (g_cd_dev == -1)
        return -1;
    cd_vol_back();
    cd_stop(g_hwnd, 0);
    cd_free_tracks();
    p.dwCallback = (DWORD)w;
    mciSendCommand(g_cd_dev, MCI_CLOSE, MCI_NOTIFY, (DWORD)&p);
    g_cd_dev = -1;
    g_cd_open = 0;
}

// FUNCTION 0x42AC40
int cd_count_tracks(HWND w)
{
    MCI_STATUS_PARMS st;

    st.dwCallback = (DWORD)w;
    st.dwItem = MCI_STATUS_NUMBER_OF_TRACKS;
    st.dwReturn = 0;
    mciSendCommand(g_cd_dev, MCI_STATUS, MCI_STATUS_ITEM | MCI_NOTIFY, (DWORD)&st);
    return st.dwReturn;
}

// FUNCTION 0x42AC80
int cd_read_tracks(HWND w)
{
    int r, i;
    int *p;

    WaitForSingleObject(g_cd_lock, INFINITE);
    r = 1;
    if (g_cd_lens_mem) {
        GlobalUnlock(g_cd_lens_mem);
        GlobalFree(g_cd_lens_mem);
    }
    g_cd_lens_mem = 0;
    g_cd_lens = 0;
    g_cd_tracks = cd_count_tracks(w);
    if (g_cd_tracks) {
        g_cd_lens_mem = GlobalAlloc(GMEM_SHARED, g_cd_tracks * sizeof(CdTime) + 1);
        g_cd_lens = GlobalLock(g_cd_lens_mem);
        p = (int *)g_cd_lens;
        for (i = 1; i <= g_cd_tracks; i++) {
            cd_track_len(w, i, p, p + 1);
            p++;
            p++;
        }
        r = 0;
    }
    ReleaseSemaphore(g_cd_lock, 1, NULL);
    return r;
}

// FUNCTION 0x42AD50
void cd_free_tracks(void)
{
    WaitForSingleObject(g_cd_lock, INFINITE);
    if (g_cd_lens_mem) {
        GlobalUnlock(g_cd_lens_mem);
        GlobalFree(g_cd_lens_mem);
    }
    g_cd_lens_mem = 0;
    g_cd_lens = 0;
    ReleaseSemaphore(g_cd_lock, 1, NULL);
}

// FUNCTION 0x42ADB0
int cd_track_len(HWND w, int track, int *min, int *sec)
{
    MCI_SET_PARMS    set;
    MCI_STATUS_PARMS st;
    int              r;

    set.dwTimeFormat = MCI_FORMAT_MSF;
    mciSendCommand(g_cd_dev, MCI_SET, MCI_SET_TIME_FORMAT, (DWORD)&set);
    st.dwItem = MCI_STATUS_LENGTH;
    st.dwTrack = track;
    r = mciSendCommand(g_cd_dev, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK, (DWORD)&st);
    if (!r) {
        *min = MCI_MSF_MINUTE(st.dwReturn);
        *sec = MCI_MSF_SECOND(st.dwReturn);
    }
    set.dwTimeFormat = MCI_FORMAT_TMSF;
    mciSendCommand(g_cd_dev, MCI_SET, MCI_SET_TIME_FORMAT, (DWORD)&set);
    return r;
}

// FUNCTION 0x42AE60
int cd_position(HWND w, int *track, int *min, int *sec, int *frame)
{
    MCI_STATUS_PARMS st;
    int              r;
    DWORD            t;

    switch (g_cd_playing) {
    case 0:
        t = g_46239c;
        r = -1;
        break;
    case 1:
        st.dwItem = MCI_STATUS_POSITION;
        r = mciSendCommand(g_cd_dev, MCI_STATUS, MCI_STATUS_ITEM, (DWORD)&st);
        if (r)
            r = -1;
        t = st.dwReturn;
        break;
    case 2:
        r = 1;
        break;
    }
    if (r != -1) {
        *track = MCI_TMSF_TRACK(t);
        *min = MCI_TMSF_MINUTE(t);
        *sec = MCI_TMSF_SECOND(t);
        *frame = MCI_TMSF_FRAME(t);
    }
    return r;
}

// FUNCTION 0x42AF10
int cd_play(HWND w, int tune, int min, int sec, int again, int a6)
{
    MCI_PLAY_PARMS p;
    int            n;

    n = g_cd_numbers[tune];
    g_cd_again = again;
    g_cd_track = n;
    g_4623a0 = a6;
    g_cd_playing = 1;
    if (!g_cd_open)
        return 0;
    p.dwFrom = MCI_MAKE_TMSF(n, min, sec, 0);
    p.dwTo = MCI_MAKE_TMSF(n + 1, 0, 0, 0);
    p.dwCallback = (DWORD)w;
    return mciSendCommand(g_cd_dev, MCI_PLAY, MCI_NOTIFY | MCI_FROM | MCI_TO, (DWORD)&p);
}

/* Starts the track again when it has ended. */
// FUNCTION 0x42AFB0
int cd_watch(HWND w)
{
    MCI_STATUS_PARMS st;
    DWORD r;

    if (g_cd_dev == -1)
        return 9;
    st.dwCallback = (DWORD)w;
    st.dwItem = MCI_STATUS_MODE;
    r = mciSendCommand(g_cd_dev, MCI_STATUS, MCI_STATUS_ITEM | MCI_NOTIFY, (DWORD)&st);
    if (r)
        return 5;
    if (st.dwReturn == MCI_MODE_OPEN) {
        g_cd_playing = 0;
        g_cd_was_out = 1;
        g_cd_tracks = 0;
        return 8;
    }
    if (g_cd_was_out == 1) {
        cd_read_tracks(w);
        g_cd_was_out = 0;
    }
    if (g_cd_playing == 0)
        return 6;
    if (g_cd_playing == 2)
        return 7;
    if (!g_cd_open)
        return 4;
    if (g_cd_playing == 1) {
        if (st.dwReturn == MCI_MODE_STOP) {
            if (g_cd_again == 0) {
                g_cd_playing = 0;
                return 2;
            }
            if (g_4623a0 == 0)
                return 3;
            cd_play(w, g_cd_track, 0, 0, 1, 1);
            return 0;
        }
        return 1;
    }
    return 10;
}

// FUNCTION 0x42B0F0
int cd_stop(HWND w, int fade)
{
    MCI_SET_PARMS p;
    int           faded, r;

    if (fade && g_cd_fades && g_cd_playing && !g_4712fc)
        faded = 1;
    else
        faded = 0;
    if (faded)
        cd_vol_fade_out();
    if (g_cd_playing) {
        g_cd_playing = 0;
        p.dwCallback = (DWORD)w;
        r = mciSendCommand(g_cd_dev, MCI_STOP, MCI_NOTIFY, (DWORD)&p);
    }
    if (faded)
        cd_vol_set(1);
    return r;
}

// FUNCTION 0x42B180
void cd_vol_devices(void)
{
    AUXCAPS caps;
    int     i, n;

    g_vol_n = 0;
    n = auxGetNumDevs();
    for (i = 0; i < n; i++) {
        if (!auxGetDevCaps(i, &caps, sizeof caps)) {
            if (g_vol_n == 32)
                break;
            if (caps.wTechnology == AUXCAPS_CDAUDIO && (caps.wMid != 26 || caps.wPid != 16)) {
                if (caps.dwSupport | AUXCAPS_VOLUME) {      /* sic: always true */
                    g_vol_dev[g_vol_n] = i;
                    g_vol_n++;
                }
            }
        }
    }
    if (!g_vol_n) {
        for (i = 0; i < n; i++) {
            if (!auxGetDevCaps(i, &caps, sizeof caps)) {
                if (g_vol_n == 32)
                    break;
                if (caps.wTechnology == AUXCAPS_AUXIN && (caps.wMid != 26 || caps.wPid != 16)) {
                    if (caps.dwSupport | AUXCAPS_VOLUME) {      /* sic: always true */
                        g_vol_dev[g_vol_n] = i;
                        g_vol_n++;
                    }
                }
            }
        }
    }
}

// FUNCTION 0x42B260
void cd_vol_get(void)
{
    int i;

    cd_vol_devices();
    if (g_vol_n) {
        for (i = 0; i < g_vol_n; i++) {
            auxGetVolume(g_vol_dev[i], &g_vol[i]);
            g_vol_left[i] = g_vol[i] & 0xffff;
            g_vol_right[i] = g_vol[i] >> 16;
        }
    }
}

// FUNCTION 0x42B2C0
void cd_vol_set(int back)
{
    int i;

    if (g_vol_n) {
        for (i = 0; i < g_vol_n; i++) {
            if (back)
                auxSetVolume(g_vol_dev[i], g_vol[i]);
            else
                auxSetVolume(g_vol_dev[i], 0);
        }
    }
}

// FUNCTION 0x42B310
void cd_vol_fade_out(void)
{
    DWORD t;
    int   left[32], right[32], step_l[32], step_r[32], right0[32], left0[32];
    int   i;

    cd_vol_get();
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
                auxSetVolume(g_vol_dev[i], (right[i] << 16) | left[i]);
            }
            for (i = 0; i < g_vol_n; i++)
                if (left[i] || right[i])
                    break;
            if (i == g_vol_n)
                break;
            if (!g_no_wait) {
                f_424c20(0, 0, 0, 0, 0, 0);
                while (timer_wait(60, t))
                    f_424c20(0, 0, 0, 0, 0, 0);
            }
        }
        f_424e30(500, 0);
    }
}

/* Remembers the volumes the player had set before the game. */
// FUNCTION 0x42B500
void cd_vol_keep(void)
{
    if (g_cd_dev != -1 && !g_vol_kept) {
        cd_vol_get();
        g_kept_n = g_vol_n;
        memcpy(g_kept_right, g_vol_right, sizeof g_vol_right);
        memcpy(g_kept_left, g_vol_left, sizeof g_vol_left);
        memcpy(g_kept_vol, g_vol, sizeof g_vol);
        memcpy(g_kept_dev, g_vol_dev, sizeof g_vol_dev);
        g_vol_kept = 1;
    }
}

// FUNCTION 0x42B580
void cd_vol_back(void)
{
    if (g_cd_dev != -1 && g_vol_kept == 1) {
        g_vol_n = g_kept_n;
        memcpy(g_vol_right, g_kept_right, sizeof g_vol_right);
        memcpy(g_vol_left, g_kept_left, sizeof g_vol_left);
        memcpy(g_vol, g_kept_vol, sizeof g_vol);
        memcpy(g_vol_dev, g_kept_dev, sizeof g_vol_dev);
        cd_vol_set(1);
        g_vol_kept = 0;
    }
}

// FUNCTION 0x42B600
void cd_on(void)
{
    cd_vol_back();
    g_467dd8 = 1;
}

// FUNCTION 0x42B610
int cd_off(HWND w)
{
    cd_vol_keep();
    cd_vol_set(0);
    g_467dd8 = 0;
    return 0;
}
