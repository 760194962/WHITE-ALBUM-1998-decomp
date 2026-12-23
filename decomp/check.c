/* Runs the functions of this folder side by side with the machine code of the user's own
 * WhiteAlb.exe, loaded at its address, and compares results, memory and message boxes.
 * Built and started by check.py (32-bit; the exe itself is never run).
 *   check <WhiteAlb.exe> text|sys|files|draw|pict|effect|light | check <WhiteAlb.exe> pak <file.pak> */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "wa.h"
#include "effect.h"
#include "line.h"
#include "sys.h"
#include "win.h"
#undef OpenFile
#undef GetLocalTime
#undef GetTickCount

#define IMG(a)    ((BYTE *)(a))
#define IMG32(a)  (*(int *)(a))

/* The globals of the C versions */
char g_fmt_digits[12]; int *g_fmt_arg; int g_fmt_len, g_fmt_pos, g_fmt_kana;
WORD g_kana_hira[64], g_kana_kata[64], g_digits_wide[18]; BYTE g_digits[18];
int g_rand, g_rand_hour, g_rand_minute, g_rand_second, g_rand_ms;
int g_lz_bits[8]; BYTE g_lz_ring[2048];
OFSTRUCT g_pak_of; HFILE g_pak_file; HGLOBAL g_pak_dir_mem; PakEntry *g_pak_dir;
DWORD g_pak_count, g_pak_dir_size; HGLOBAL g_pak_res; HWND g_hwnd; char g_msg[256];

/* Pictures, screen, palette, sound and CD are only linked in; match.py checks them. */
void f_424c20(int a, int b, int c, int d, int e, int f) {}
void f_424e30(int ms, int a) {}
void f_422e10(void) {}
void f_423a90(void) {}
void f_423b40(void) {}
void f_423c30(void) {}
void f_426060(int a, void *b) {}
void font_set(char *name) {}
void font_get(char *name) {}
void font_ask(void) {}
void f_42c900(int size) {}
void f_42ca20(void) {}
void f_42d850(void) {}
void f_42d950(void) {}
void wave_init(void) {}
BOOL WINAPI WINNLSEnableIME(HWND w, BOOL on) { return FALSE; }
char *g_title = ""; HINSTANCE g_instance; LPSTR g_cmd_line; int g_show_cmd, g_started; HANDLE g_input_lock, g_pal_lock;
int g_client_w, g_client_h, g_desktop_w, g_desktop_h, g_desk_w, g_desk_h, g_frame_w, g_frame_h, g_caption_h, g_win_style, g_menu_id;
int g_4684f4, g_mouse_x, g_mouse_y, g_mouse_win_x, g_mouse_win_y, g_no_weather, g_fast_palette, g_fast_back, g_fast_chara;
int g_fast_message, g_font_new, g_other_found, g_4712e4, g_46b1b4, g_467dac, g_472b90, g_472b8c, g_474320, g_46feb8;
HWND g_other_window; WNDENUMPROC g_find_proc; BYTE g_46b1e0[1];
char g_keys[256]; BYTE g_input, g_input_down, g_input_up; int g_input_off[8], g_input_step[8], g_input_pad; RECT g_pad_areas[8];
int g_left_held, g_left_x, g_left_y, g_left_win_x, g_left_win_y, g_right_held, g_right_x, g_right_y, g_right_win_x, g_right_win_y;
BYTE *g_light_pal; int g_light[256], g_light_sorted[256], g_light_order[256], g_hue_kind[256], g_hue_code8[256], g_hue_code4[256], g_hue_code2[256];
BYTE g_sine[91]; int g_full_screen, g_cursor_on, g_dirty_x0, g_cd_open, g_cd_playing; DWORD g_frame_ms, g_idle_last;
DWORD g_frame_last; int g_win_w, g_win_h, g_468274, g_top, g_stretch, g_shift_x, g_shift_y, g_dirty_y0, g_dirty_x1, g_dirty_y1;
MCIDEVICEID g_cd_dev; int g_cd_numbers[100]; char g_cd_text[1], g_cd_title[1]; int g_cd_track, g_cd_again, g_4623a0; DWORD g_46239c;
int g_cd_was_out, g_vol_kept, g_467dd8, g_cd_tracks, g_cd_fades; HGLOBAL g_cd_lens_mem; void *g_cd_lens; HANDLE g_cd_lock;
DWORD g_kept_vol[32]; int g_kept_right[32], g_kept_left[32], g_kept_dev[32], g_kept_n;
BYTE g_waves[4000], g_wave[40]; HWAVEOUT g_wave_out; HANDLE g_wave_lock;
int g_wave_sent, g_wave_rank, g_wave_have, g_wave_state, g_wave_allowed, g_wave_opened, g_4712fc;
DWORD g_vol[32]; int g_vol_right[32], g_vol_left[32], g_vol_dev[32], g_vol_n;
BYTE g_patterns[104][256];
BYTE g_clear_colour; HGLOBAL g_screen_mem; BYTE *g_screen, *g_back; HGLOBAL g_back_mem; int g_screen_w, g_screen_h;
int g_clip_x0, g_clip_y0, g_clip_x1, g_clip_y1; BYTE g_bmi_data[552]; void *g_bmi;
HPALETTE g_hpal; int g_pal_animate, g_pal_state, g_no_wait; int g_syscolour_n[20]; COLORREF g_syscolour[20]; PALETTEENTRY g_pal[256], g_pal_base[256], g_pal_next[256], g_pal_from[256]; BYTE g_pal_mask[256];

/* The original */
#define o_line_draw    ((void (*)(int, int, int, int, int))0x433050)
#define o_box_draw     ((void (*)(int, int, int, int, int))0x4331e0)
#define o_box_fill     ((void (*)(int, int, int, int, int))0x433240)
#define o_line_pattern ((void (*)(int, int, int, int, BYTE *))0x433280)
#define o_box_pattern  ((void (*)(int, int, int, int, int, BYTE *))0x433370)
#define o_line_tone    ((void (*)(int, int, int, int, BYTE *))0x4333c0)
#define o_line_dither  ((void (*)(int, int, int, int, BYTE *))0x433550)
#define o_box_dither   ((void (*)(int, int, int, int, BYTE *))0x4337b0)
#define o_line_point   ((int (*)(int, int, int, int, int *, int *, int))0x4337f0)
#define o_screen_effect ((void (*)(int, int, int, int))0x42a8c0)
#define o_pict_draw    ((int (*)(BYTE *, int, int, int, int, int, int, int, BYTE *, int, int, BYTE *, int))0x433ef0)
#define o_line_clip    ((int (*)(int *, int *, int *, int *))0x42b630)
#define o_light_init   ((void (*)(BYTE *))0x437990)
#define o_light_table  ((void (*)(BYTE *, int, int))0x437b00)
#define o_light_table_from   ((void (*)(BYTE *, int, int, int))0x437b50)
#define o_light_table_dither ((void (*)(BYTE *, int, int))0x437c00)
#define o_input_take   ((void (*)(BYTE *, BYTE *, BYTE *))0x432ed0)
#define o_str_size     ((int (*)(BYTE *))0x432560)
#define o_str_copy     ((int (*)(char *, char *))0x4325a0)
#define o_name_set_ext ((void (*)(char *, char *))0x42ba00)
#define o_str_format   ((void (*)(char *, BYTE *, ...))0x431f70)
#define o_fmt_width    ((int (*)(BYTE *))0x432360)
#define o_rand_next    ((int (*)(int))0x436f30)
#define o_mem_copy     ((void (*)(void *, void *, int))0x4370b0)
#define o_time_get     ((void (*)(int *, int *, int *, int *, int *, int *, int *, int *))0x437e30)
#define o_timer_start  ((void (*)(DWORD *))0x437ec0)
#define o_timer_wait   ((int (*)(DWORD, DWORD))0x437ed0)
#define o_file_load    ((int (*)(char *, HGLOBAL *, int))0x42bb70)
#define o_file_check   ((int (*)(char *, int, int))0x42ba30)
#define o_file_save    ((int (*)(char *, void *, UINT, int, int, int))0x42bc10)
#define o_pak_load     ((int (*)(char *, char *, int, HGLOBAL *, int))0x42be00)
#define o_pak_load_res ((int (*)(HGLOBAL, char *, int, HGLOBAL *, int))0x42c150)
#define o_pak_open     ((void (*)(char *))0x42bd80)
#define o_pak_close    ((void (*)(void))0x42bd30)

static int g_bad, g_done;

static void result(int ok, const char *what, const char *detail)
{
    g_done++;
    if (!ok && g_bad++ < 20)
        printf("DIFFERENT %s %s\n", what, detail);
}

static DWORD g_seed = 12345;
static DWORD rnd(DWORD n)
{
    g_seed = g_seed * 1103515245 + 12345;
    return ((g_seed >> 12) & 0xfffff) % n;
}

/* ---- what both versions see of Windows */
static SYSTEMTIME g_clock;
static DWORD g_ticks;
static int g_box_n, g_box_answer;
static char g_box[600];

HFILE WINAPI chk_OpenFile(LPCSTR name, LPOFSTRUCT of, UINT style)
{
    /* no search along the PATH for every entry of an archive */
    if (!(style & OF_CREATE) && GetFileAttributes(name) == 0xffffffff)
        return HFILE_ERROR;
    return OpenFile(name, of, style);
}
void WINAPI chk_GetLocalTime(LPSYSTEMTIME t) { *t = g_clock; }
DWORD WINAPI chk_GetTickCount(void) { return g_ticks; }
int WINAPI chk_MessageBoxA(HWND w, LPCSTR text, LPCSTR title, UINT type)
{
    g_box_n++;
    sprintf(g_box, "%d %s|%s|%u", (int)w, text, title, type);
    return g_box_answer;
}

/* Windows itself puts something at 0x400000 while a process starts. So this program starts
 * a second copy of itself, stopped, and takes the address there before it runs. */
#define IMAGE_ROOM 0x80000

static int run_child(void)
{
    typedef LPVOID (WINAPI *AllocEx)(HANDLE, LPVOID, DWORD, DWORD, DWORD);
    AllocEx alloc_ex = (AllocEx)GetProcAddress(GetModuleHandle("KERNEL32"), "VirtualAllocEx");
    STARTUPINFO si;
    PROCESS_INFORMATION pi;
    DWORD code = 3;

    memset(&si, 0, sizeof si);
    si.cb = sizeof si;
    SetEnvironmentVariable("WA_CHECK_CHILD", "1");
    if (!CreateProcess(NULL, GetCommandLine(), NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, &pi))
        return 3;
    if (!alloc_ex(pi.hProcess, (void *)0x400000, IMAGE_ROOM, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE)) {
        printf("0x400000 is not free\n");
        TerminateProcess(pi.hProcess, 3);
    }
    ResumeThread(pi.hThread);
    WaitForSingleObject(pi.hProcess, INFINITE);
    GetExitCodeProcess(pi.hProcess, &code);
    return code;
}

static int load_exe(const char *path)
{
    static BYTE file[400000];
    FILE *f = fopen(path, "rb");
    BYTE *img = (BYTE *)0x400000;
    IMAGE_NT_HEADERS *nt;
    IMAGE_SECTION_HEADER *s;
    IMAGE_IMPORT_DESCRIPTOR *imp;
    int i, n;

    if (!f) { printf("cannot open %s\n", path); return 0; }
    n = fread(file, 1, sizeof file, f);
    fclose(f);
    nt = (IMAGE_NT_HEADERS *)(file + ((IMAGE_DOS_HEADER *)file)->e_lfanew);
    if (nt->OptionalHeader.ImageBase != 0x400000 || nt->OptionalHeader.AddressOfEntryPoint != 0x39720) {
        printf("not WhiteAlb.exe Ver.2.01\n");
        return 0;
    }
    if (nt->OptionalHeader.SizeOfImage > IMAGE_ROOM)
        return 0;
    s = IMAGE_FIRST_SECTION(nt);
    for (i = 0; i < nt->FileHeader.NumberOfSections; i++)
        memcpy(img + s[i].VirtualAddress, file + s[i].PointerToRawData, s[i].SizeOfRawData);
    imp = (IMAGE_IMPORT_DESCRIPTOR *)(img + nt->OptionalHeader.DataDirectory[1].VirtualAddress);
    for (; imp->Name; imp++) {
        HMODULE dll = GetModuleHandle((char *)img + imp->Name);
        DWORD *slot = (DWORD *)(img + (DWORD)imp->FirstThunk);
        for (; *slot; slot++) {
            char *name = (char *)img + *slot + 2;
            if (!strcmp(name, "OpenFile")) *slot = (DWORD)chk_OpenFile;
            else if (!strcmp(name, "GetLocalTime")) *slot = (DWORD)chk_GetLocalTime;
            else if (!strcmp(name, "GetTickCount")) *slot = (DWORD)chk_GetTickCount;
            else if (!strcmp(name, "MessageBoxA")) *slot = (DWORD)chk_MessageBoxA;
            else *slot = dll ? (DWORD)GetProcAddress(dll, name) : 0;
        }
    }
    memcpy(g_kana_hira, IMG(0x444378), sizeof g_kana_hira);
    memcpy(g_kana_kata, IMG(0x444400), sizeof g_kana_kata);
    memcpy(g_digits, IMG(0x444488), sizeof g_digits);
    memcpy(g_digits_wide, IMG(0x4444a0), sizeof g_digits_wide);
    memcpy(g_lz_bits, IMG(0x443ba8), sizeof g_lz_bits);
    return 1;
}

/* ---- text */
static int random_text(BYTE *s, int max)
{
    int n = 0, len = rnd(max);

    while (n < len)
        switch (rnd(4)) {
        case 0: s[n++] = (BYTE)(0xa0 + rnd(0x40)); break;
        case 1: s[n++] = (BYTE)(rnd(2) ? 0x81 + rnd(0x1f) : 0xe0 + rnd(0x1d)); s[n++] = (BYTE)(0x40 + rnd(0xbd)); break;
        default: s[n++] = (BYTE)(0x20 + rnd(0x5f)); break;
        }
    s[n] = 0;
    return n;
}

static void same_format(char *a, char *b, char *fmt)
{
    result(!memcmp(a, b, 1024) && g_fmt_len == IMG32(0x464bc8) && g_fmt_pos == IMG32(0x464bcc)
           && g_fmt_kana == IMG32(0x464bd0) && !memcmp(g_fmt_digits, IMG(0x464bb8), 12), "str_format", fmt);
}

static void check_text(void)
{
    static char a[1024], b[1024], fmt[400];
    static BYTE s[4][64];
    int k, i, n, arg[4], used;

    for (k = 0; k < 200000; k++) {
        random_text(s[0], 40);
        result(str_size(s[0]) == o_str_size(s[0]), "str_size", (char *)s[0]);
        g_fmt_kana = IMG32(0x464bd0) = rnd(3);
        result(fmt_width(s[0]) == o_fmt_width(s[0]), "fmt_width", (char *)s[0]);
        memset(a, 0x55, 100); memset(b, 0x55, 100);
        result(str_copy(a, (char *)s[0]) == o_str_copy(b, (char *)s[0]) && !memcmp(a, b, 100), "str_copy", (char *)s[0]);
        name_set_ext(a, "c16"); o_name_set_ext(b, "c16");
        result(!memcmp(a, b, 100), "name_set_ext", (char *)s[0]);
    }
    for (k = 0; k < 400000; k++) {
        n = 0;
        used = 0;
        for (i = rnd(6); i >= 0; i--) {
            if (rnd(2) && used < 4) {
                fmt[n++] = '%';
                if (rnd(3) == 0) fmt[n++] = '!';
                if (rnd(3) == 0) fmt[n++] = '-';
                if (rnd(3) == 0) fmt[n++] = '0';
                if (rnd(2)) n += sprintf(fmt + n, "%d", rnd(14));
                if (rnd(9) == 0) fmt[n++] = 'l';        /* a letter it skips */
                fmt[n] = "sSdDxXcCs"[rnd(9)];
                if (fmt[n] == 's' || fmt[n] == 'S') {
                    random_text(s[used], 24);
                    arg[used] = (int)s[used];
                } else
                    arg[used] = fmt[n] == 'c' || fmt[n] == 'C' ? rnd(255) + 1 : rnd(2) ? rnd(1000) : (rnd(65536) << 16) + rnd(65536);
                used++;
                n++;
            } else if (rnd(3) == 0)
                fmt[n++] = "&@#"[rnd(3)];
            else {
                if (rnd(4) == 0) { fmt[n++] = '^'; fmt[n++] = "%&@#^"[rnd(5)]; }
                random_text((BYTE *)fmt + n, 12);
                for (; fmt[n]; n++)     /* no accidental % or ^: at the end they read past it */
                    if (fmt[n] == '%' || fmt[n] == '^') fmt[n] = '.';
            }
        }
        fmt[n] = 0;
        for (i = used; i < 4; i++) arg[i] = 0;
        memset(a, 0x55, sizeof a); memset(b, 0x55, sizeof b);
        str_format(a, (BYTE *)fmt, arg[0], arg[1], arg[2], arg[3]);
        o_str_format(b, (BYTE *)fmt, arg[0], arg[1], arg[2], arg[3]);
        same_format(a, b, fmt);
    }
}

/* ---- clock, random numbers, copying */
static void check_sys(void)
{
    static BYTE src[300], a[300], b[300];
    int k, i, x[8], y[8], mode;
    DWORD t, u;

    for (k = 0; k < 1000000; k++) {
        g_clock.wYear = (WORD)(1998 + rnd(40)); g_clock.wMonth = (WORD)(1 + rnd(12)); g_clock.wDay = (WORD)(1 + rnd(31));
        g_clock.wDayOfWeek = (WORD)rnd(7); g_clock.wHour = (WORD)rnd(24); g_clock.wMinute = (WORD)rnd(60);
        g_clock.wSecond = (WORD)rnd(60); g_clock.wMilliseconds = (WORD)rnd(1000);
        if (rnd(50) == 0)
            g_rand = IMG32(0x4662c0) = rnd(3) ? (rnd(65536) << 16) + rnd(65536) : rnd(3);
        mode = rnd(20) ? 2 : rnd(5);
        i = rand_next(mode);
        result(i == o_rand_next(mode) && g_rand == IMG32(0x4662c0) && g_rand_hour == IMG32(0x467ad0)
               && g_rand_minute == IMG32(0x465eb8) && g_rand_second == IMG32(0x467ad4) && g_rand_ms == IMG32(0x4666c8),
               "rand_next", "");
        time_get(x, x + 1, x + 2, x + 3, x + 4, x + 5, x + 6, x + 7);
        o_time_get(y, y + 1, y + 2, y + 3, y + 4, y + 5, y + 6, y + 7);
        result(!memcmp(x, y, sizeof x), "time_get", "");
        g_ticks = (rnd(65536) << 16) + rnd(65536);
        timer_start(&t); o_timer_start(&u);
        result(t == u, "timer_start", "");
        i = rnd(4) ? rnd(2000) : rnd(4) ? 999000 + rnd(2000) : (rnd(65536) << 16);
        t -= rnd(2) ? rnd(3000) : rnd(65536) << 16;
        result(timer_wait(i, t) == o_timer_wait(i, t), "timer_wait", "");
    }
    for (i = 0; i < 300; i++) src[i] = (BYTE)rnd(256);
    for (k = 0; k < 280; k++)
        for (i = 0; i < 8; i++) {
            memset(a, 0x55, sizeof a); memset(b, 0x55, sizeof b);
            mem_copy(a + i, src + i, k); o_mem_copy(b + i, src + i, k);
            result(!memcmp(a, b, sizeof a), "mem_copy", "");
        }
}

/* ---- lines and rectangles, into two screens with room around them */
#define ROOM (160 * 130)       /* a slanting line_dither leaves the screen: it goes up in place of down */

static void check_draw(void)
{
    static BYTE a[ROOM + 160 * 120 + ROOM], b[sizeof a], pattern[256], tone[256], dither[1024], *pat;
    int k, i, p[4], q[4], x, y, u, v, colour, kind;
    char what[100];

    for (i = 0; i < sizeof a; i++) a[i] = b[i] = (BYTE)rnd(256);
    g_screen = a + ROOM; *(BYTE **)0x46b1b0 = b + ROOM;
    g_screen_w = IMG32(0x472ad8) = 160; g_screen_h = IMG32(0x472ae4) = 120;
    for (k = 0; k < 200000; k++) {
        if (k % 100 == 0) {
            g_clip_x0 = IMG32(0x468224) = rnd(80); g_clip_x1 = IMG32(0x467dc0) = g_clip_x0 + rnd(160 - g_clip_x0);
            g_clip_y0 = IMG32(0x468220) = rnd(60); g_clip_y1 = IMG32(0x467db8) = g_clip_y0 + rnd(120 - g_clip_y0);
            for (i = 0; i < 256; i++) { pattern[i] = (BYTE)rnd(2); tone[i] = (BYTE)rnd(256); }
            for (i = 0; i < 1024; i++) dither[i] = (BYTE)rnd(256);
        }
        for (i = 0; i < 4; i++)
            q[i] = p[i] = rnd(50) ? (int)rnd(300) - 80 : (int)rnd(200000) - 100000;
        if (rnd(4) == 0) q[2] = p[2] = p[0];
        if (rnd(4) == 0) q[3] = p[3] = p[1];
        colour = rnd(256);
        kind = rnd(10);
        if (kind != 8 && kind != 9 && kind & 1)     /* the filled ones go line by line */
            for (i = 0; i < 4; i++) q[i] = p[i] = (short)p[i] % 400;
        if ((kind == 3 || kind == 7) && p[0] > p[2]) {      /* from right to left both write until they crash */
            i = p[0]; q[0] = p[0] = p[2]; q[2] = p[2] = i;
        }
        sprintf(what, "%d,%d-%d,%d", p[0], p[1], p[2], p[3]);
        pat = rnd(8) ? pattern : 0;
        switch (kind) {
        case 0: line_draw(p[0], p[1], p[2], p[3], (BYTE)colour); o_line_draw(p[0], p[1], p[2], p[3], colour); break;
        case 1: box_fill(p[0], p[1], p[2], p[3], (BYTE)colour); o_box_fill(p[0], p[1], p[2], p[3], colour); break;
        case 2: box_draw(p[0], p[1], p[2], p[3], colour); o_box_draw(p[0], p[1], p[2], p[3], colour); break;
        case 3: box_pattern(p[0], p[1], p[2], p[3], (BYTE)colour, pat); o_box_pattern(p[0], p[1], p[2], p[3], colour, pat); break;
        case 4: line_tone(p[0], p[1], p[2], p[3], tone); o_line_tone(p[0], p[1], p[2], p[3], tone); break;
        case 5: box_dither(p[0], p[1], p[2], p[3], dither); o_box_dither(p[0], p[1], p[2], p[3], dither); break;
        case 6: line_dither(p[0], p[1], p[2], p[3], dither); o_line_dither(p[0], p[1], p[2], p[3], dither); break;
        case 7: line_pattern(p[0], p[1], p[2], (BYTE)colour, pat); o_line_pattern(p[0], p[1], p[2], colour, pat); break;
        case 8:
            i = rnd(400);
            result(line_point(p[0], p[1], p[2], p[3], &x, &y, i) == o_line_point(p[0], p[1], p[2], p[3], &u, &v, i)
                   && x == u && y == v, "line_point", what);
            break;
        default:
            result(line_clip(p, p + 1, p + 2, p + 3) == o_line_clip(q, q + 1, q + 2, q + 3)
                   && !memcmp(p, q, sizeof p), "line_clip", what);
        }
        if (kind < 8) {
            static const char *name[] = {"line_draw", "box_fill", "box_draw", "box_pattern", "line_tone", "box_dither", "line_dither", "line_pattern"};
            result(!memcmp(a, b, sizeof a), name[kind], what);
        }
    }
}

/* ---- pictures, in all their ways of drawing */
static void check_pict(void)
{
    static BYTE a[ROOM + 160 * 120 + ROOM], b[sizeof a], src[64 * 64], pattern[256], table[256 * 1024];
    static int  ways[2][2][2][5];
    int  k, i, w, h, ox, oy, x, y, mode, under, fill, kind, n = 0;
    BYTE *pat, *tab;
    char what[200];

    for (i = 0; i < sizeof a; i++) a[i] = b[i] = (BYTE)rnd(256);
    for (i = 0; i < sizeof table; i++) table[i] = (BYTE)rnd(256);
    g_screen = a + ROOM; *(BYTE **)0x46b1b0 = b + ROOM;
    g_screen_w = IMG32(0x472ad8) = 160; g_screen_h = IMG32(0x472ae4) = 120;
    for (k = 0; k < 200000; k++) {
        if (k % 100 == 0) {
            g_clip_x0 = IMG32(0x468224) = rnd(3) ? 0 : rnd(80);
            g_clip_x1 = IMG32(0x467dc0) = rnd(3) ? 159 : g_clip_x0 + rnd(160 - g_clip_x0);
            g_clip_y0 = IMG32(0x468220) = rnd(3) ? 0 : rnd(60);
            g_clip_y1 = IMG32(0x467db8) = rnd(3) ? 119 : g_clip_y0 + rnd(120 - g_clip_y0);
            for (i = 0; i < 256; i++) pattern[i] = (BYTE)rnd(2);
            for (i = 0; i < sizeof src; i++) src[i] = (BYTE)(rnd(3) ? rnd(256) : 0);
        }
        w = rnd(65); h = rnd(65); ox = rnd(5) ? 0 : (int)rnd(60) - 20; oy = rnd(5) ? 0 : (int)rnd(60) - 20;
        x = (int)rnd(260) - 70; y = (int)rnd(220) - 70;
        mode = rnd(2);
        pat = rnd(2) ? pattern : 0;
        under = rnd(4) ? rnd(3) ? rnd(256) : 0 : -1;
        fill = rnd(2) ? (int)rnd(256) : -1;
        tab = rnd(3) ? table : 0;
        kind = rnd(4);
        if (!mode && pat && under != -1 && tab && kind == 1)    /* case 13: both crash */
            continue;
        sprintf(what, "%dx%d %d,%d at %d,%d mode %d pattern %d under %d fill %d table %d kind %d", w, h, ox, oy, x, y, mode, pat != 0, under, fill, tab != 0, kind);
        i = pict_draw(src, w, h, ox, oy, x, y, mode, pat, under, fill, tab, kind);
        result(i == o_pict_draw(src, w, h, ox, oy, x, y, mode, pat, under, fill, tab, kind) && !memcmp(a, b, sizeof a), "pict_draw", what);
        if (!i && !ways[mode][pat && under != -1][fill != -1][tab ? kind : 4]++) n++;
    }
    result(n == 38, "ways of drawing seen", "");        /* 2 x 2 x 2 x 5, less case 13 twice */
}

/* ---- changes of the whole picture */
#define FULL (640 * 480)

static void check_effect(void)
{
    static BYTE a[2][ROOM + FULL + ROOM], b[2][ROOM + FULL + ROOM], noise[sizeof a[0] + 1000];
    static const char *name[] = {"nothing", "screen_mosaic", "screen_zoom_in", "screen_shift", "screen_shift", "screen_zoom_out", "screen_wave", "screen_split"};
    int  k, i, kind, n, x, y;
    char what[100];

    for (i = 0; i < sizeof noise; i++) noise[i] = (BYTE)rnd(256);
    for (i = 0; i < 2; i++) { memcpy(a[i], noise, sizeof a[i]); memcpy(b[i], noise, sizeof b[i]); }
    memcpy(g_sine, IMG(0x4446e0), sizeof g_sine);
    g_screen = a[0] + ROOM; g_back = a[1] + ROOM;
    *(BYTE **)0x46b1b0 = b[0] + ROOM; *(BYTE **)0x471340 = b[1] + ROOM;
    g_screen_w = IMG32(0x472ad8) = 640; g_screen_h = IMG32(0x472ae4) = 480;
    g_clip_x0 = IMG32(0x468224) = 0; g_clip_x1 = IMG32(0x467dc0) = 639;
    g_clip_y0 = IMG32(0x468220) = 0; g_clip_y1 = IMG32(0x467db8) = 479;
    for (k = 0; k < 4000; k++) {
        g_clear_colour = *IMG(0x467da8) = (BYTE)(rnd(4) ? 0 : rnd(256));
        kind = rnd(8);
        n = rnd(300); x = rnd(8) ? rnd(640) : rnd(700); y = rnd(8) ? rnd(480) : rnd(500);
        if (kind == 3 || kind == 4) { n = (int)rnd(1400) - 700; x = (int)rnd(1400) - 700; }
        if (kind == 6) { x = rnd(20000); y = rnd(45); }
        if (kind == 7) n = rnd(700);
        sprintf(what, "%d, %d, %d", n, x, y);
        screen_effect(kind, n, x, y);
        o_screen_effect(kind, n, x, y);
        result(!memcmp(a, b, sizeof a) && (g_screen == a[0] + ROOM) == (*(BYTE **)0x46b1b0 == b[0] + ROOM), name[kind], what);
        if (k % 5 == 0)                     /* fresh pictures, or all ends in one colour */
            for (i = 0; i < 2; i++) {
                n = rnd(1000);
                memcpy(a[i], noise + n, sizeof a[i]);
                memcpy(b[i], noise + n, sizeof b[i]);
            }
    }
}

/* ---- tables of light, keys */
static void check_light(void)
{
    static BYTE pal[1024], a[1100], b[1100];
    BYTE x[3], y[3];
    int k, i, j, first, n, from;

    for (k = 0; k < 3000; k++) {
        for (i = 0; i < 1024; i++) pal[i] = (BYTE)(k & 1 ? rnd(256) : rnd(4) * 85);
        light_init(pal); o_light_init(pal);
        result(!memcmp(g_light, IMG(0x4662c8), 236 * 4) && !memcmp(g_light_sorted, IMG(0x465ec0), 236 * 4)
               && !memcmp(g_light_order, IMG(0x4676d0), 236 * 4) && !memcmp(g_hue_kind, IMG(0x466ad0), 236 * 4)
               && !memcmp(g_hue_code8, IMG(0x466ed0), 236 * 4) && !memcmp(g_hue_code4, IMG(0x4672d0), 236 * 4)
               && !memcmp(g_hue_code2, IMG(0x4666d0), 236 * 4), "light_init", "");
        for (i = 0; i < 20; i++) {
            n = rnd(65); first = rnd(236 - n); from = rnd(300);
            memset(a, 0x55, sizeof a); memset(b, 0x55, sizeof b);
            switch (i % 3) {
            case 0: light_table(a, (BYTE)first, n); o_light_table(b, first, n); break;
            case 1: light_table_from(a, first, n, from); o_light_table_from(b, first, n, from); break;
            case 2: light_table_dither(a, (BYTE)first, n); o_light_table_dither(b, first, n); break;
            }
            result(!memcmp(a, b, sizeof a), i % 3 == 0 ? "light_table" : i % 3 == 1 ? "light_table_from" : "light_table_dither", "");
        }
        g_input_lock = *(HANDLE *)0x467e10 = CreateSemaphore(NULL, 1, 1, NULL);
        g_input = *IMG(0x464cd8) = (BYTE)rnd(256);
        g_input_down = *IMG(0x464cdc) = (BYTE)rnd(256);
        g_input_up = *IMG(0x464ce0) = (BYTE)rnd(256);
        for (j = 0; j < 8; j++) {
            g_input_off[j] = ((int *)0x464ce8)[j] = rnd(2);
            g_input_step[j] = ((int *)0x464d08)[j] = rnd(3);
        }
        input_take(x, x + 1, x + 2); o_input_take(y, y + 1, y + 2);
        result(!memcmp(x, y, 3) && g_input_down == *IMG(0x464cdc) && g_input_up == *IMG(0x464ce0)
               && !memcmp(g_input_off, IMG(0x464ce8), 32) && !memcmp(g_input_step, IMG(0x464d08), 32), "input_take", "");
        CloseHandle(g_input_lock);
    }
}

/* ---- files */
static void same_block(int na, HGLOBAL a, int nb, HGLOBAL b, const char *what, const char *name)
{
    int ok = na == nb && !a == !b;

    if (ok && a) {
        DWORD n = GlobalSize(a);
        ok = n == GlobalSize(b) && !memcmp(GlobalLock(a), GlobalLock(b), n);
        GlobalUnlock(a); GlobalUnlock(b);
    }
    result(ok && !memcmp(g_lz_ring, IMG(0x461b98), sizeof g_lz_ring), what, name);
    if (a) GlobalFree(a);
    if (b) GlobalFree(b);
}

/* Each version works in a folder of its own, with a new name each time: file_check never
 * closes a file it creates, so that name cannot be used again. */
static void check_files(void)
{
    static char data[5000], box[2][600];
    char name[32], file[32];
    int k, i, n, v, r[2], boxes[2], exists, saving, confirm, append, check;
    HGLOBAL m[2];

    g_hwnd = (HWND)(IMG32(0x467da4) = 77);
    CreateDirectory("c", NULL); CreateDirectory("exe", NULL);
    for (i = 0; i < sizeof data; i++) data[i] = (char)rnd(256);
    for (k = 0; k < 300; k++) {
        exists = rnd(2); saving = rnd(2); confirm = rnd(3); append = rnd(2); check = rnd(2); n = rnd(5000);
        g_box_answer = 1 + rnd(2);
        sprintf(file, "f%d.tmp", k);
        sprintf(name, rnd(8) ? "%s" : "no\\%s", file);          /* no such folder: cannot be created */
        for (v = 0; v < 2; v++) {
            SetCurrentDirectory(v ? "exe" : "c");
            if (exists) {
                FILE *f = fopen(file, "wb");
                fwrite(data, 1, 100, f);
                fclose(f);
            }
            g_box_n = 0; g_box[0] = 0;
            if (k & 1)
                r[v] = v ? o_file_check(name, saving, confirm) : file_check(name, saving, confirm);
            else
                r[v] = v ? o_file_save(name, data, n, check, append, confirm) : file_save(name, data, n, check, append, confirm);
            boxes[v] = g_box_n; strcpy(box[v], g_box);
            SetCurrentDirectory("..");
        }
        result(r[0] == r[1] && boxes[0] == boxes[1] && !strcmp(box[0], box[1]), k & 1 ? "file_check" : "file_save", name);
        for (v = 0; v < 2; v++) {
            SetCurrentDirectory(v ? "exe" : "c");
            m[v] = 0; g_box_n = 0; g_box[0] = 0;
            r[v] = v ? o_file_load(name, &m[1], 1) : file_load(name, &m[0], 1);
            boxes[v] = g_box_n; strcpy(box[v], g_box);
            SetCurrentDirectory("..");
        }
        result(boxes[0] == boxes[1] && !strcmp(box[0], box[1]), "file_load message", name);
        same_block(r[0], m[0], r[1], m[1], "file_load", name);
    }
}

static void one_entry(char *pak, char *name, HGLOBAL res)
{
    int unpack, a, b;
    HGLOBAL ma, mb;

    for (unpack = 0; unpack < 2; unpack++) {
        ma = mb = 0;
        a = pak_load(pak, name, unpack, &ma, 0);
        b = o_pak_load(pak, name, unpack, &mb, 0);
        same_block(a, ma, b, mb, "pak_load", name);
        if (res) {
            ma = mb = 0;
            a = pak_load_res(res, name, unpack, &ma, 0);
            b = o_pak_load_res(res, name, unpack, &mb, 0);
            same_block(a, ma, b, mb, "pak_load_res", name);
        }
    }
}

static void check_pak(char *pak)
{
    FILE *f = fopen(pak, "rb");
    long size;
    HGLOBAL res;
    BYTE *p;
    PakEntry *dir;
    DWORD i, n;
    char name[20];
    int k;

    if (!f) { printf("cannot open %s\n", pak); g_bad++; return; }
    fseek(f, 0, SEEK_END); size = ftell(f); fseek(f, 0, SEEK_SET);
    res = GlobalAlloc(GMEM_FIXED, size);
    p = (BYTE *)res;
    fread(p, 1, size, f);
    fclose(f);
    n = *(DWORD *)p;
    dir = (PakEntry *)(p + 4);
    for (k = 0; k < 2; k++) {               /* from the archive, then with pak_open */
        for (i = 0; i < n; i++) {
            memset(name, 0, sizeof name);
            memcpy(name, dir[i].name, 16);
            one_entry(pak, name, k ? 0 : res);
            name[rnd(6)] ^= 1 + rnd(31);    /* mostly a name that is not there */
            if (name[0]) one_entry(pak, name, k ? 0 : res);
        }
        if (k == 0) {
            pak_open(pak); o_pak_open(pak);
            result(g_pak_count == (DWORD)IMG32(0x46244c) && g_pak_dir_size == (DWORD)IMG32(0x462450)
                   && !memcmp(g_pak_dir, *(void **)0x462448, g_pak_dir_size), "pak_open", pak);
        }
    }
    pak_close(); o_pak_close();
    result(!g_pak_dir_mem && !g_pak_dir && !g_pak_count && !g_pak_dir_size && !IMG32(0x462444) && !IMG32(0x462448)
           && !IMG32(0x46244c) && !IMG32(0x462450), "pak_close", pak);
    result(pak_load(0, "none", 1, &res, 0) == o_pak_load(0, "none", 1, &res, 0), "pak_load without an archive", "");
    printf("%4d entries, ", n);
}

int main(int argc, char **argv)
{
    if (!GetEnvironmentVariable("WA_CHECK_CHILD", NULL, 0))
        return run_child();
    if (argc < 3 || !load_exe(argv[1]))
        return 2;
    if (!strcmp(argv[2], "text"))
        check_text();
    else if (!strcmp(argv[2], "sys"))
        check_sys();
    else if (!strcmp(argv[2], "files"))
        check_files();
    else if (!strcmp(argv[2], "draw"))
        check_draw();
    else if (!strcmp(argv[2], "pict"))
        check_pict();
    else if (!strcmp(argv[2], "effect"))
        check_effect();
    else if (!strcmp(argv[2], "light"))
        check_light();
    else
        check_pak(argv[3]);
    printf("%d comparisons, %d different\n", g_done, g_bad);
    return g_bad != 0;
}
