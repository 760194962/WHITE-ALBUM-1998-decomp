/* The window: start, end, messages, menu and size */
#include "wa.h"
#include "sys.h"
#include "win.h"

// SYMBOL 0x4395A0 WINNLSEnableIME
// SYMBOL 0x439610 exit
// SYMBOL 0x44BDE8 g_title
// SYMBOL 0x4682A4 g_win_w
// SYMBOL 0x4682A8 g_win_h
// SYMBOL 0x467AD8 g_idle_last
// SYMBOL 0x467DA4 g_hwnd
// SYMBOL 0x467DAC g_467dac
// SYMBOL 0x467DBC g_pal_lock
// SYMBOL 0x467DD0 g_cursor_on
// SYMBOL 0x467DD4 g_show_cmd
// SYMBOL 0x467DD8 g_467dd8
// SYMBOL 0x467DE0 g_fast_palette
// SYMBOL 0x467DEC g_desk_w
// SYMBOL 0x467DF4 g_win_style
// SYMBOL 0x467DF8 g_desk_h
// SYMBOL 0x467E10 g_input_lock
// SYMBOL 0x467E18 g_wave_have
// SYMBOL 0x468228 g_other_window
// SYMBOL 0x46822C g_cd_lock
// SYMBOL 0x468274 g_468274
// SYMBOL 0x468278 g_fast_chara
// SYMBOL 0x468288 g_pak_res
// SYMBOL 0x468294 g_wave_state
// SYMBOL 0x4682AC g_client_h
// SYMBOL 0x4684E8 g_client_w
// SYMBOL 0x4684F0 g_wave_allowed
// SYMBOL 0x4684F4 g_4684f4
// SYMBOL 0x4684FC g_font_new
// SYMBOL 0x468908 g_mouse_y
// SYMBOL 0x46890C g_fast_message
// SYMBOL 0x468910 g_mouse_x
// SYMBOL 0x468988 g_frame_h
// SYMBOL 0x46B1A0 g_frame_w
// SYMBOL 0x46B1A4 g_started
// SYMBOL 0x46B1AC g_top
// SYMBOL 0x46B1B4 g_46b1b4
// SYMBOL 0x46B1BC g_instance
// SYMBOL 0x46B1E0 g_46b1e0
// SYMBOL 0x46FE98 g_frame_ms
// SYMBOL 0x46FE9C g_mouse_win_y
// SYMBOL 0x46FEA0 g_fast_back
// SYMBOL 0x46FEA4 g_mouse_win_x
// SYMBOL 0x46FEAC g_cmd_line
// SYMBOL 0x46FEB4 g_find_proc
// SYMBOL 0x46FEB8 g_46feb8
// SYMBOL 0x46FEC0 g_stretch
// SYMBOL 0x4712E4 g_4712e4
// SYMBOL 0x4712E8 g_shift_x
// SYMBOL 0x4712EC g_shift_y
// SYMBOL 0x4712F4 g_other_found
// SYMBOL 0x471354 g_no_weather
// SYMBOL 0x472AD8 g_screen_w
// SYMBOL 0x472AE4 g_screen_h
// SYMBOL 0x472B80 g_full_screen
// SYMBOL 0x472B84 g_cd_fades
// SYMBOL 0x472B88 g_wave_lock
// SYMBOL 0x472B8C g_472b8c
// SYMBOL 0x472B90 g_472b90
// SYMBOL 0x472B94 g_caption_h
// SYMBOL 0x47431C g_pal_animate
// SYMBOL 0x474320 g_474320
// SYMBOL 0x47432C g_no_wait
// SYMBOL 0x474398 g_desktop_h
// SYMBOL 0x47439C g_desktop_w
// SYMBOL 0x4747AC g_menu_id
// SYMBOL 0x422E10 f_422e10
// SYMBOL 0x423A90 f_423a90
// SYMBOL 0x423B40 f_423b40
// SYMBOL 0x423C30 f_423c30
// SYMBOL 0x426060 f_426060
// SYMBOL 0x42C540 font_set
// SYMBOL 0x42C560 font_get
// SYMBOL 0x42C580 font_ask
// SYMBOL 0x42C900 f_42c900
// SYMBOL 0x42CA20 f_42ca20
// SYMBOL 0x42D850 f_42d850
// SYMBOL 0x42D950 f_42d950
// SYMBOL 0x436560 wave_init

BOOL WINAPI WINNLSEnableIME(HWND w, BOOL on);
void exit(int code);

extern char  *g_title;
extern HINSTANCE g_instance;
extern LPSTR  g_cmd_line;
extern int    g_show_cmd;
extern int    g_started;                /* window_create is through */
extern HANDLE g_input_lock, g_pal_lock, g_wave_lock, g_cd_lock;
extern HGLOBAL g_pak_res;
extern int    g_screen_w, g_screen_h;   /* the picture, 640 x 480 */
extern int    g_win_w, g_win_h;         /* what is seen of it */
extern int    g_client_w, g_client_h;
extern int    g_desktop_w, g_desktop_h; /* now */
extern int    g_desk_w, g_desk_h;       /* at the start */
extern int    g_frame_w, g_frame_h, g_caption_h, g_top;
extern int    g_full_screen, g_stretch, g_shift_x, g_shift_y;
extern int    g_win_style, g_menu_id;
extern int    g_468274;                 /* the menu is shown */
extern int    g_4684f4;                 /* the window has changed its size */
extern int    g_cursor_on, g_no_wait, g_pal_animate;
extern DWORD  g_frame_ms, g_idle_last;
extern int    g_mouse_x, g_mouse_y, g_mouse_win_x, g_mouse_win_y;
extern int    g_wave_allowed, g_wave_have, g_wave_state, g_467dd8, g_cd_fades;
extern int    g_no_weather, g_fast_palette, g_fast_back, g_fast_chara, g_fast_message;
extern int    g_font_new;
extern HWND   g_other_window;           /* the game that runs already */
extern int    g_other_found;
extern WNDENUMPROC g_find_proc;
extern int    g_4712e4, g_46b1b4, g_467dac, g_472b90, g_472b8c, g_474320, g_46feb8;
extern BYTE   g_46b1e0[];

void f_422e10(void);
void f_423a90(void);
void f_423b40(void);
void f_423c30(void);
void f_426060(int a, void *b);
void font_set(char *name);
void font_get(char *name);
void font_ask(void);
void f_42c900(int size);
void f_42ca20(void);
void f_42d850(void);
void f_42d950(void);
void wave_init(void);

/* Names in the registry */
#define REG_KEY   "SoftWare\\Leaf\\WhiteAlbum"
/* Menu items */
#define ID_FONT     0x9c40
#define ID_CLOSE    0x9c41
#define ID_PCM      0x9c42
#define ID_CD       0x9c43
#define ID_ABOUT    0x9c44
#define ID_FADES    0x9c45
#define ID_WEATHER  0x9c46
#define ID_PALETTE  0x9c47
#define ID_BACK     0x9c48
#define ID_CHARA    0x9c49
#define ID_MESSAGE  0x9c4a
#define ID_4B       0x9c4b
#define ID_FULL     0x9c4c
#define ID_NORMAL   0x9c4d
#define ID_HALF     0x9c4e
#define ID_DOUBLE   0x9c4f
/* and their texts (Shift-JIS): what they show with a mark or without */
#define TXT_PCM     "\202o\202b\202l"
#define TXT_CD      "\202b\202c"
#define TXT_FADES   "\203{\203\212\203\205\201[\203\200\214\370\211\312"
#define TXT_WEATHER "\211J\202\306\220\341\202\314\214\370\211\312\202\310\202\265"
#define TXT_PALETTE "\203p\203\214\203b\203g\202\314\225\317\215X\202\360\221\254\202\255"
#define TXT_BACK    "\224w\214i\202\314\225\134\216\246\202\360\221\254\202\255"
#define TXT_CHARA   "\203L\203\203\203\211\203N\203^\202\314\225\134\216\246\202\360\221\254\202\255"
#define TXT_MESSAGE "\203\201\203b\203Z\201[\203W\202\314\225\134\216\246\202\360\221\254\202\255"

/* Half, towards 0 */
#define HALF(v) ((v) >= 0 ? (v) >> 1 : -(-(v) >> 1))

/* Runs the whole game, from the first window message on */
// FUNCTION 0x438010
void game_run(void)
{
    g_4712e4 = 8;
    g_4684f4 = 0;
    g_46b1b4 = 0;
    f_423c30();
    g_4712e4 = 9;
    PostMessage(g_hwnd, WM_CLOSE, 0, 0);
    win_idle();
}

// FUNCTION 0x438060
void settings_load(void)
{
    DWORD v, size;
    char  font[40];

    if (reg_get_str(REG_KEY, "font_name", font) == 0) {
        font_set(font);
        f_42c900(24);
    }
    if (reg_get_int(REG_KEY, "window_size", &size) == 0)
        win_set_size(size);
    if (reg_get_int(REG_KEY, "pcm", &v) == 0) {
        if (v)
            wave_on();
        else
            wave_off();
    }
    if (reg_get_int(REG_KEY, "cd", &v) == 0) {
        if (v)
            cd_on();
        else
            cd_off(g_hwnd);
    }
    if (reg_get_int(REG_KEY, "fade_flag", &v) == 0) {
        g_cd_fades = v;
        g_wave_have = v;
    }
    g_no_weather = 0;
    if (reg_get_int(REG_KEY, "weather", &v) == 0)
        g_no_weather = v;
    g_fast_palette = 0;
    if (reg_get_int(REG_KEY, "palette", &v) == 0)
        g_fast_palette = v;
    g_fast_back = 0;
    if (reg_get_int(REG_KEY, "bg", &v) == 0)
        g_fast_back = v;
    g_fast_chara = 0;
    if (reg_get_int(REG_KEY, "chara", &v) == 0)
        g_fast_chara = v;
    g_fast_message = 0;
    if (reg_get_int(REG_KEY, "message", &v) == 0)
        g_fast_message = v;
    f_422e10();
    f_423a90();
}

// FUNCTION 0x438230
void game_leave(void)
{
    f_426060(99, g_46b1e0);
    f_423b40();
}

/* WM_CREATE */
// FUNCTION 0x438250
void window_create(HWND w, WPARAM wp, LPARAM lp)
{
    HDC dc;

    g_hwnd = w;
    g_screen_w = 640;
    g_screen_h = 480;
    g_win_w = 640;
    g_win_h = 480;
    g_stretch = 0;
    g_full_screen = 0;
    WINNLSEnableIME(NULL, FALSE);
    g_468274 = 1;
    g_input_lock = CreateSemaphore(NULL, 1, 1, "key_semaho");
    g_pal_lock = CreateSemaphore(NULL, 1, 1, "palette_semaho");
    g_wave_lock = CreateSemaphore(NULL, 1, 1, "pcm_semaho");
    g_cd_lock = CreateSemaphore(NULL, 1, 1, "cd_semaho");
    g_474320 = 0;
    g_46feb8 = 0;
    wave_init();
    cd_init(g_hwnd);
    screen_reset();
    screen_alloc();
    back_alloc();
    screen_info();
    dc = GetDC(g_hwnd);
    pal_init(dc);
    ReleaseDC(g_hwnd, dc);
    g_font_new = 0;
    f_42d850();
    g_467dac = 0;
    g_472b90 = 0;
    display_start();
    win_set_size(1);
    rand_next(0);
    rand_next(1);
    g_frame_ms = 20;
    g_no_wait = 0;
    g_shift_x = 0;
    g_shift_y = 0;
    g_pak_res = 0;
    settings_load();
    g_started = 1;
}

/* WM_DESTROY */
// FUNCTION 0x4383B0
void window_destroy(WPARAM wp, LPARAM lp)
{
    if (g_started) {
        display_restore();
        game_leave();
        f_42ca20();
        f_42d950();
        screen_free();
        back_free();
        pak_close();
        wave_exit(g_hwnd);
        cd_exit(g_hwnd);
        PostQuitMessage(0);
        exit(0);
    }
}

/* Is it the window of a game that runs already? */
// FUNCTION 0x438410
BOOL CALLBACK window_find(HWND w, LPARAM lp)
{
    char  text[81];
    int   n;
    short i, same;

    GetWindowText(w, text, 80);
    n = GetWindowTextLength(w);
    if (n >= 80)
        n = 80;
    text[n] = 0;
    same = 1;
    for (i = 0; i < lstrlen(g_title); i++) {
        if (text[i] != g_title[i]) {
            same = 0;
            break;
        }
    }
    if (same == 1) {
        g_other_found = 1;
        g_other_window = w;
    }
    return g_other_found == 0;
}

// FUNCTION 0x4384B0
int WINAPI WinMain(HINSTANCE instance, HINSTANCE prev, LPSTR cmd, int show)
{
    MSG msg;

    g_other_found = 0;
    g_find_proc = window_find;
    EnumWindows(window_find, 0);
    if (g_other_found == 1) {
        SetForegroundWindow(g_other_window);
        return 0;
    }
    g_instance = instance;
    g_cursor_on = 1;
    g_started = 0;
    g_cmd_line = cmd;
    g_show_cmd = show;
    if (!window_open()) {
        MessageBox(NULL, "\203E\203B\203\223\203h\203E\202\314\215\354\220\254\202\311\216\270\224s\202\265\202\334\202\265\202\275\201B", "Error", MB_OK);
        return 0;
    }
    if (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return msg.wParam;
}

// FUNCTION 0x438580
int window_open(void)
{
    WNDCLASSEX c;

    c.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS | CS_OWNDC;
    c.lpfnWndProc = window_proc;
    c.cbClsExtra = 0;
    c.cbWndExtra = 4;
    c.hInstance = g_instance;
    c.hIcon = LoadIcon(g_instance, MAKEINTRESOURCE(0x68));
    c.hIconSm = LoadIcon(g_instance, MAKEINTRESOURCE(0x68));
    c.hCursor = LoadCursor(NULL, IDC_ARROW);
    c.hbrBackground = NULL;
    g_menu_id = 0x67;
    c.lpszMenuName = MAKEINTRESOURCE(g_menu_id);
    c.lpszClassName = "LEAF";
    c.cbSize = sizeof c;
    if (!RegisterClassEx(&c))
        return 0;
    g_win_style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    g_hwnd = CreateWindowEx(0, "LEAF", g_title, g_win_style, 0, 0, GetSystemMetrics(SM_CXSCREEN),
                            GetSystemMetrics(SM_CYSCREEN), NULL, NULL, g_instance, NULL);
    if (!g_hwnd)
        return 0;
    UpdateWindow(g_hwnd);
    return 1;
}

// FUNCTION 0x438680
LRESULT CALLBACK window_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_SIZE:
        if (LOWORD(lp))
            g_win_w = LOWORD(lp);
        if (HIWORD(lp))
            g_win_h = HIWORD(lp);
        g_4684f4 = 1;
        break;
    case WM_DESTROY:
        window_destroy(wp, lp);
        PostQuitMessage(0);
        break;
    case WM_CREATE:
        window_create(w, wp, lp);
        game_run();
        break;
    case WM_PAINT:
        screen_paint();
        break;
    case WM_CLOSE:
        if (MessageBox(g_hwnd, "\203z\203\217\203C\203g\203A\203\213\203o\203\200\202\360\217I\227\271\202\265\202\334\202\267\201B",
                       "\322\257\276\260\274\336", MB_OKCANCEL) == IDOK)
            PostMessage(g_hwnd, WM_DESTROY, 0, 0);
        break;
    case WM_CHAR:
        window_char(wp, lp);
        break;
    case WM_COMMAND:
        window_command(wp, lp);
        break;
    case WM_TIMER:
        break;
    case WM_MOUSEMOVE:
        g_mouse_win_x = LOWORD(lp);
        g_mouse_win_y = HIWORD(lp);
        g_mouse_x = g_mouse_win_x * g_screen_w / g_win_w;
        g_mouse_y = g_mouse_win_y * g_screen_h / g_win_h;
        menu_follow();
        break;
    default:
        return DefWindowProc(w, msg, wp, lp);
    case MM_WOM_DONE:
        if (g_wave_state == 2)
            g_wave_state = 0;
        else if (g_wave_state == 1) {
            g_wave_state = 3;
            wave_shut(0);
        }
        break;
    case WM_QUERYNEWPALETTE:
        pal_refresh();
        break;
    }
    return 0;
}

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
    input_read();
    if (!timer_wait(1000, g_idle_last)) {
        cd_watch(g_hwnd);
        timer_start(&g_idle_last);
    }
}

// FUNCTION 0x438900
void menu_show(void)
{
    HMENU m;

    m = GetMenu(g_hwnd);
    if (m)
        DestroyMenu(m);
    SetMenu(g_hwnd, LoadMenu(g_instance, (LPCSTR)g_menu_id));
    g_468274 = 1;
    m = GetMenu(g_hwnd);
    if (!g_wave_allowed)
        ModifyMenu(m, ID_PCM, MF_UNCHECKED, ID_PCM, TXT_PCM);
    if (!g_467dd8)
        ModifyMenu(m, ID_CD, MF_UNCHECKED, ID_CD, TXT_CD);
    if (!g_wave_have || !g_cd_fades)
        ModifyMenu(m, ID_FADES, MF_UNCHECKED, ID_FADES, TXT_FADES);
    if (g_no_weather == 1)
        ModifyMenu(m, ID_WEATHER, MF_CHECKED, ID_WEATHER, TXT_WEATHER);
    if (g_fast_palette == 1)
        ModifyMenu(m, ID_PALETTE, MF_CHECKED, ID_PALETTE, TXT_PALETTE);
    if (g_fast_back == 1)
        ModifyMenu(m, ID_BACK, MF_CHECKED, ID_BACK, TXT_BACK);
    if (g_fast_chara == 1)
        ModifyMenu(m, ID_CHARA, MF_CHECKED, ID_CHARA, TXT_CHARA);
    if (g_fast_message == 1)
        ModifyMenu(m, ID_MESSAGE, MF_CHECKED, ID_MESSAGE, TXT_MESSAGE);
}

// FUNCTION 0x438A50
void menu_hide(void)
{
    HMENU m;

    m = GetMenu(g_hwnd);
    if (m)
        DestroyMenu(m);
    SetMenu(g_hwnd, NULL);
    g_468274 = 0;
}

/* Puts the window where the picture stands in the middle of the desktop, title above it */
// FUNCTION 0x438A90
void win_place(int menu)
{
    RECT r;
    int  x, y, w, h;

    r.left = 0;
    r.top = 0;
    r.right = g_screen_w;
    r.bottom = g_screen_h;
    AdjustWindowRect(&r, g_win_style, menu);
    w = r.right - r.left;
    h = r.bottom - r.top;
    x = g_desktop_w - w;
    x = HALF(x);
    y = 1 - g_frame_h - g_caption_h;
    if (g_full_screen == 1)
        SetWindowPos(g_hwnd, HWND_TOPMOST, x, y, w, h, SWP_SHOWWINDOW);
    else
        SetWindowPos(g_hwnd, HWND_NOTOPMOST, x, y, w, h, SWP_SHOWWINDOW);
}

/* Full screen: the menu comes when the mouse is at the top and goes with it */
// FUNCTION 0x438B40
void menu_follow(void)
{
    if (g_full_screen && g_menu_id) {
        if (g_mouse_y < 16) {
            if (!g_468274) {
                menu_show();
                win_place(1);
                g_4684f4 = 1;
                if (!g_cursor_on)
                    while (1)
                        if (ShowCursor(TRUE) > 0)
                            break;
            }
        } else {
            if (g_468274 == 1) {
                menu_hide();
                win_place(0);
                g_4684f4 = 1;
                if (!g_cursor_on)
                    while (1)
                        if (ShowCursor(FALSE) < 0)
                            break;
            }
        }
    }
}

/* WM_CHAR */
// FUNCTION 0x438BE0
void window_char(WPARAM wp, LPARAM lp)
{
}

/* WM_COMMAND: the menu */
// FUNCTION 0x438BF0
void window_command(WPARAM wp, LPARAM lp)
{
    char  font[40];
    HMENU m;

    switch (LOWORD(wp)) {
    case ID_CLOSE:
        PostMessage(g_hwnd, WM_CLOSE, 0, 0);
        break;
    case ID_FONT:
        font_ask();
        g_4684f4 = 1;
        font_get(font);
        reg_set_str(REG_KEY, "font_name", font);
        break;
    case ID_FULL:
        win_set_size(0);
        reg_set_int(REG_KEY, "window_size", 0);
        break;
    case ID_NORMAL:
        win_set_size(1);
        reg_set_int(REG_KEY, "window_size", 1);
        break;
    case ID_HALF:
        win_set_size(2);
        reg_set_int(REG_KEY, "window_size", 2);
        break;
    case ID_DOUBLE:
        win_set_size(3);
        reg_set_int(REG_KEY, "window_size", 3);
        break;
    case ID_ABOUT:
        MessageBox(g_hwnd, "\203z\203\217\203C\203g\203A\203\213\203o\203\200\201@Version2.01",
                   "\203z\203\217\203C\203g\203A\203\213\203o\203\200\203o\201[\203W\203\207\203\223\217\356\225\361", MB_OK);
        break;
    case ID_PCM:
        m = GetMenu(g_hwnd);
        if (GetMenuState(m, ID_PCM, MF_BYCOMMAND) & MF_CHECKED) {
            ModifyMenu(m, ID_PCM, MF_UNCHECKED, ID_PCM, TXT_PCM);
            wave_off();
            reg_set_int(REG_KEY, "pcm", 0);
        } else {
            ModifyMenu(m, ID_PCM, MF_CHECKED, ID_PCM, TXT_PCM);
            wave_on();
            reg_set_int(REG_KEY, "pcm", 1);
        }
        break;
    case ID_CD:
        m = GetMenu(g_hwnd);
        if (GetMenuState(m, ID_CD, MF_BYCOMMAND) & MF_CHECKED) {
            ModifyMenu(m, ID_CD, MF_UNCHECKED, ID_CD, TXT_CD);
            cd_off(g_hwnd);
            reg_set_int(REG_KEY, "cd", 0);
        } else {
            ModifyMenu(m, ID_CD, MF_CHECKED, ID_CD, TXT_CD);
            cd_on();
            reg_set_int(REG_KEY, "cd", 1);
        }
        break;
    case ID_FADES:
        m = GetMenu(g_hwnd);
        if (GetMenuState(m, ID_FADES, MF_BYCOMMAND) & MF_CHECKED) {
            ModifyMenu(m, ID_FADES, MF_UNCHECKED, ID_FADES, TXT_FADES);
            reg_set_int(REG_KEY, "fade_flag", 0);
            g_cd_fades = 0;
            g_wave_have = 0;
        } else {
            ModifyMenu(m, ID_FADES, MF_CHECKED, ID_FADES, TXT_FADES);
            reg_set_int(REG_KEY, "fade_flag", 1);
            g_cd_fades = 1;
            g_wave_have = 1;
        }
        break;
    case ID_WEATHER:
        m = GetMenu(g_hwnd);
        if (GetMenuState(m, ID_WEATHER, MF_BYCOMMAND) & MF_CHECKED) {
            ModifyMenu(m, ID_WEATHER, MF_UNCHECKED, ID_WEATHER, TXT_WEATHER);
            reg_set_int(REG_KEY, "weather", 0);
            g_no_weather = 0;
        } else {
            ModifyMenu(m, ID_WEATHER, MF_CHECKED, ID_WEATHER, TXT_WEATHER);
            reg_set_int(REG_KEY, "weather", 1);
            g_no_weather = 1;
            g_472b8c = 1;
        }
        break;
#define SWITCH(id, text, name, flag) \
        m = GetMenu(g_hwnd); \
        if (GetMenuState(m, id, MF_BYCOMMAND) & MF_CHECKED) { \
            ModifyMenu(m, id, MF_UNCHECKED, id, text); \
            reg_set_int(REG_KEY, name, 0); \
            flag = 0; \
        } else { \
            ModifyMenu(m, id, MF_CHECKED, id, text); \
            reg_set_int(REG_KEY, name, 1); \
            flag = 1; \
        } \
        break
    case ID_PALETTE:
        SWITCH(ID_PALETTE, TXT_PALETTE, "palette", g_fast_palette);
    case ID_BACK:
        SWITCH(ID_BACK, TXT_BACK, "bg", g_fast_back);
    case ID_CHARA:
        SWITCH(ID_CHARA, TXT_CHARA, "chara", g_fast_chara);
    case ID_MESSAGE:
        SWITCH(ID_MESSAGE, TXT_MESSAGE, "message", g_fast_message);
    case ID_4B:
        break;
    }
}

// FUNCTION 0x439160
void display_info(void)
{
    RECT r;

    g_frame_w = GetSystemMetrics(SM_CXFRAME);
    g_frame_h = GetSystemMetrics(SM_CYFRAME);
    g_caption_h = GetSystemMetrics(SM_CYCAPTION);
    g_top = GetSystemMetrics(SM_CYMENU);
    g_desktop_w = GetSystemMetrics(SM_CXSCREEN);
    g_desktop_h = GetSystemMetrics(SM_CYSCREEN);
    GetClientRect(g_hwnd, &r);
    g_client_w = r.right;
    g_client_h = r.bottom;
}

/* 0 full screen, 1 as it is, 2 half, 3 double, 4 the whole desktop, 5 the desktop's size
 * without stretching */
// FUNCTION 0x4391D0
void win_set_size(int size)
{
    RECT    r;
    DEVMODE dm;
    int     x, y, w, h;

    if (size == 3 && (g_screen_w * 2 > g_desk_w || g_screen_h * 2 > g_desk_h))
        size = 1;
    switch (size) {
    case 0:
        dm.dmSize = sizeof dm;
        dm.dmDriverExtra = 0;
        dm.dmPelsWidth = 640;
        dm.dmPelsHeight = 480;
        dm.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT;
        while (1) {
            display_info();
            if (g_desktop_w == dm.dmPelsWidth && g_desktop_h == dm.dmPelsHeight)
                break;
            ChangeDisplaySettings(&dm, CDS_FULLSCREEN);
            Sleep(500);
        }
        r.left = 0;
        r.top = 0;
        r.right = g_screen_w;
        r.bottom = g_screen_h;
        AdjustWindowRect(&r, g_win_style, FALSE);
        w = r.right - r.left;
        h = r.bottom - r.top;
        x = g_desktop_w - w;
        x = HALF(x);
        y = 1 - g_frame_h - g_caption_h;
        SetWindowPos(g_hwnd, HWND_TOPMOST, x, y, w, h, SWP_SHOWWINDOW);
        g_stretch = 0;
        g_full_screen = 1;
        cursor_show(g_cursor_on);
        break;
    default:
    case 1:
        r.left = 0;
        r.top = 0;
        r.right = g_screen_w;
        r.bottom = g_screen_h;
        g_stretch = 0;
        break;
    case 2:
        r.left = 0;
        r.top = 0;
        r.right = g_screen_w / 2;
        r.bottom = g_screen_h / 2;
        g_stretch = 1;
        break;
    case 3:
        r.left = 0;
        r.top = 0;
        r.right = g_screen_w * 2;
        r.bottom = g_screen_h * 2;
        g_stretch = 1;
        break;
    case 4:
        r.left = 0;
        r.top = 0;
        r.right = g_desktop_w;
        r.bottom = g_desktop_h;
        g_stretch = 1;
        break;
    case 5:
        r.left = 0;
        r.top = 0;
        r.right = g_desktop_w;
        r.bottom = g_desktop_h;
        g_stretch = 0;
        break;
    }
    if (size != 0) {
        display_restore();
        if (g_menu_id)
            AdjustWindowRect(&r, g_win_style, TRUE);
        else
            AdjustWindowRect(&r, g_win_style, FALSE);
        w = r.right - r.left;
        h = r.bottom - r.top;
        x = g_desktop_w - w;
        y = g_desktop_h - h;
        x = HALF(x);
        y = HALF(y);
        SetWindowPos(g_hwnd, HWND_NOTOPMOST, x, y, w, h, SWP_SHOWWINDOW);
        g_full_screen = 0;
        menu_show();
    }
    screen_show(0);
}

// FUNCTION 0x4394B0
void display_start(void)
{
    HDC dc;

    dc = GetDC(g_hwnd);
    g_pal_animate = 0;
    if (GetDeviceCaps(dc, BITSPIXEL) == 8)
        g_pal_animate = 1;
    ReleaseDC(g_hwnd, dc);
    g_desk_w = GetSystemMetrics(SM_CXSCREEN);
    g_desk_h = GetSystemMetrics(SM_CYSCREEN);
    display_info();
}

/* Back from full screen to the size the desktop had */
// FUNCTION 0x439510
void display_restore(void)
{
    DEVMODE dm;

    if (g_full_screen) {
        dm.dmSize = sizeof dm;
        dm.dmDriverExtra = 0;
        dm.dmPelsWidth = g_desk_w;
        dm.dmPelsHeight = g_desk_h;
        dm.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT;
        while (1) {
            display_info();
            if (g_desktop_w == dm.dmPelsWidth && g_desktop_h == dm.dmPelsHeight)
                break;
            ChangeDisplaySettings(&dm, CDS_FULLSCREEN);
            Sleep(500);
        }
    }
}
