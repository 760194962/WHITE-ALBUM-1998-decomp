/* The window */
#include "wa.h"

// SYMBOL 0x467AD8 g_idle_last
// SYMBOL 0x42AFB0 cd_watch
// SYMBOL 0x432960 f_432960

extern DWORD g_idle_last;
void cd_watch(HWND w);
void f_432960(void);

/* Handles the waiting window messages; once a second looks after the CD. */
// FUNCTION 0x438880
void win_idle(void)
{
    MSG msg;

    while (1) {
        if (!PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
            break;
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    f_432960();
    if (!timer_wait(1000, g_idle_last)) {
        cd_watch(g_hwnd);
        timer_start(&g_idle_last);
    }
}
