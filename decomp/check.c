/* Runs the functions of this folder side by side with the machine code of the user's own
 * WhiteAlb.exe, loaded at its address, and compares results, memory and message boxes.
 * Built and started by check.py (32-bit; the exe itself is never run).
 *   check <WhiteAlb.exe> text|sys|files|draw|pict|effect|frame|light|font|message|day | check <WhiteAlb.exe> pak <file.pak> */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "wa.h"
#include "effect.h"
#include "game.h"
#include "day.h"
#include "state.h"
#include "font.h"
#include "frame.h"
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

int g_effect, g_effect_a, g_effect_b, g_effect_c, g_effect_d, g_effect_e, g_panels_on, g_text_seen, g_view_next[1], g_part, g_scroll_y;
int g_view_wipe_kind, g_view_wipe_n, g_view_wipe_dir, g_view_wipe_4, g_view_wipe_5, g_view_wipe_6, g_fade_wipe_kind, g_fade_wipe_n, g_fade_wipe_dir, g_fade_wipe_4, g_fade_wipe_5, g_fade_wipe_6;
int g_end_can_skip, g_end_skip, g_end_on, g_weather, g_weather_rate; BYTE g_fade_wipe_colour, g_held, g_down, g_up, g_46fee0[256], g_dither[256], g_tones[8][256];

/* The game's state, and what state.c and day.c read beside it */
Game g_game, g_game_kept; System g_system;
int g_window_was, g_scene_left, g_talk_mode, g_talks_left, g_who_out[8], g_place_out[8][12];
char g_first_day[8][120], g_first_open[8][12], g_place_open[4][8][12], *g_first_names[4]; BYTE g_first_on[8];
int g_days_11[31], g_days_12[33], g_days_1[33], g_days_2[33];      /* asked for days 1 to 31 */
int g_place_weight[8][12], g_who_weight[8], g_bit[8], g_talk_n[8][8][3];
void cg_reset(void) {}
static int g_answers;       /* what the unknown ones answer; the same in both versions */
int is_free(int who, int day, int n, int a) { return (g_answers >> ((who + day + n + a) & 15)) & 1; }
int love_over(int a, int b, int c) { return (g_answers >> ((a * 3 + b + c) & 15)) & 1; }
int star_sign(int a, int b) { return a * 7 + b; }

/* What a # in the text sets off: written down, for both versions */
static int g_calls[4000], g_calls_n;
static void called(int what, int n, void *args)
{
    if (g_calls_n > 3980) return;
    g_calls[g_calls_n++] = what;
    memcpy(g_calls + g_calls_n, args, n * 4);
    g_calls_n += n;
}
void view_change(int a, int b, int c, int d, int e) { called(0x404dc0, 5, &a); }
void view_over(int a, int b, int c) { called(0x405930, 3, &a); }
void view_scroll(int a, int b, int c) { called(0x405e50, 3, &a); }
void chara_set(int a) { called(0x4066f0, 1, &a); }
void chara_change(int a, int b, int c) { called(0x406720, 3, &a); }
void chara_leave(int a, int b) { called(0x406b30, 2, &a); }
void screen_shake(int a) { called(0x40b8f0, 1, &a); }
void tint_flash(int a) { called(0x40ba00, 1, &a); }
void tint_set(int a, int b, int c) { called(0x40baa0, 3, &a); }
void show_7_shake(int a) { called(0x40c520, 1, &a); }
void show_2_once(int a) { called(0x40c5c0, 1, &a); }
void date_add(int a) { called(0x40c650, 1, &a); }
void date_set(int a) { called(0x40c6a0, 1, &a); }
void talks_more(int a) { called(0x40c740, 1, &a); }
void at_754_add(int a) { called(0x40c7b0, 1, &a); }
void at_754_sub(int a) { called(0x40c7d0, 1, &a); }
void love_add(int a, int b) { called(0x40c7f0, 2, &a); }
void love_sub(int a, int b) { called(0x40c830, 2, &a); }
void love_add_by(int a, int b, int c, int d) { called(0x40c860, 4, &a); }
void love_sub_by(int a, int b, int c, int d) { called(0x40c8d0, 4, &a); }
void stage_open(int a, int b, int c, int d) { called(0x40ccd0, 4, &a); }
void talk_close(void) { called(0x417e40, 0, 0); }
void talk_name(int a, int b) { called(0x418000, 2, &a); }
void talk_redraw(void) { called(0x4183a0, 0, 0); }
int choice_add(int a, BYTE *s) { called(0x418870, 2, &a); return 3; }
int pick_add(int a, BYTE *s) { called(0x4194f0, 2, &a); return 5; }
void topic_test(int a) { called(0x41f840, 1, &a); }
void state_show(int a) { called(0x4235e0, 1, &a); }
void state_slide(int a, int b) { called(0x423600, 2, &a); }
void state_kind(int a) { called(0x4237b0, 1, &a); }
void hp_add_slow(int a) { called(0x4237e0, 1, &a); }
void hp_sub_slow(int a) { called(0x4238e0, 1, &a); }
void at_750_add(int a) { called(0x4239d0, 1, &a); }
void at_750_sub(int a) { called(0x423a00, 1, &a); }
void at_750_set(int a) { called(0x423a30, 1, &a); }
void chk_wait_wave(int a) { called(0x4250a0, 1, &a); }
int chk_sound_free(int a) { called(0x425820, 1, &a); return 0; }
void chk_sound_load(int a, int b) { called(0x4258b0, 2, &a); }
void chk_sound_play(int a, int b) { called(0x425980, 2, &a); }
void chk_snow_rate(int a) { called(0x428e20, 1, &a); }
void chk_snow_start(int a, int b) { called(0x428e60, 2, &a); }
void chk_snow_stop(int a) { called(0x428f90, 1, &a); }
void chk_rain_rate(int a) { called(0x429700, 1, &a); }
void chk_rain_start(int a, int b) { called(0x429740, 2, &a); }
void chk_rain_stop(int a) { called(0x429840, 1, &a); }
void chk_blow_rate(int a) { called(0x429fe0, 1, &a); }
void chk_blow_start(int a, int b) { called(0x42a020, 2, &a); }
void chk_blow_stop(int a) { called(0x42a150, 1, &a); }
void f_438be0(int a) { called(0x438be0, 1, &a); }
void chk_wait_ms(int ms, int a) { called(0x424e30, 2, &ms); }
static struct { DWORD at; void *f; } g_called[] = {
    { 0x404dc0, view_change }, { 0x405930, view_over }, { 0x405e50, view_scroll }, { 0x4066f0, chara_set },
    { 0x406720, chara_change }, { 0x406b30, chara_leave }, { 0x40b8f0, screen_shake }, { 0x40ba00, tint_flash },
    { 0x40baa0, tint_set }, { 0x40c520, show_7_shake }, { 0x40c5c0, show_2_once }, { 0x40c650, date_add },
    { 0x40c6a0, date_set }, { 0x40c740, talks_more }, { 0x40c7b0, at_754_add }, { 0x40c7d0, at_754_sub },
    { 0x40c7f0, love_add }, { 0x40c830, love_sub }, { 0x40c860, love_add_by }, { 0x40c8d0, love_sub_by },
    { 0x40ccd0, stage_open }, { 0x417e40, talk_close }, { 0x418000, talk_name }, { 0x4183a0, talk_redraw },
    { 0x418870, choice_add }, { 0x4194f0, pick_add }, { 0x41f840, topic_test }, { 0x4235e0, state_show },
    { 0x423600, state_slide }, { 0x4237b0, state_kind }, { 0x4237e0, hp_add_slow }, { 0x4238e0, hp_sub_slow },
    { 0x4239d0, at_750_add }, { 0x423a00, at_750_sub }, { 0x423a30, at_750_set }, { 0x4250a0, chk_wait_wave },
    { 0x425820, chk_sound_free }, { 0x4258b0, chk_sound_load }, { 0x425980, chk_sound_play }, { 0x428e20, chk_snow_rate },
    { 0x428e60, chk_snow_start }, { 0x428f90, chk_snow_stop }, { 0x429700, chk_rain_rate }, { 0x429740, chk_rain_start },
    { 0x429840, chk_rain_stop }, { 0x429fe0, chk_blow_rate }, { 0x42a020, chk_blow_start }, { 0x42a150, chk_blow_stop },
    { 0x438be0, f_438be0 },
    { 0x424e30, chk_wait_ms }
};

/* Pictures, screen, palette, sound and CD are only linked in; match.py checks them. */
void chk_pal_load_num(char *pak, char *fmt, int n, int now) {}
void chk_frame_show(int a, int b, int c, int d, int e, int f) {}
void state_clear(void) {}
void parts_init(void) {}
void parts_exit(void) {}
void main_run(void) {}
void gal_draw(void) {}
void view_draw(void) {}
void card_draw(void) {}
void chara_draw(void) {}
void end_step(int *x0, int *y0, int *x1, int *y1) {}
void end_draw(void) {}
void end_draw_over(void) {}
void script_load(int a, int b) {}
void script_at(int a, int b, int c) {}
void f_409000(void) {}
void slots_draw(void) {}
void reset_draw(void) {}
void player_draw(void) {}
void wipe_color(BYTE a, int b, int c, int d, int e, int f, int g) {}
void wipe_pict(int *a, int b, int c, int d, int e, int f, int g) {}
void mes_load(int a, int b) {}
void talk_draw(void) {}
void pages_draw(void) {}
void choice_draw(void) {}
void pick_draw(void) {}
void sys_draw(void) {}
void op_effects(void) {}
void op_draw(void) {}
void topic_draw(void) {}
void week_draw(void) {}
void week_redraw(int x0, int y0, int x1, int y1, int draw) {}
void answer_draw(void) {}
void state_draw(void) {}
void state_redraw(int x0, int y0, int x1, int y1, int draw) {}
void f_437d20(int slot, int rank, int c) {}
static int g_original;      /* which version runs */
void room_draw(void)         /* drawing of one part of the game: write down the effect */
{
    int v[2];

    v[0] = g_original ? *(int *)0x4713f8 : g_effect_a; v[1] = g_original ? *(int *)0x4713fc : g_effect_b;
    called(0x41a6f0, 2, v);
}
BOOL WINAPI WINNLSEnableIME(HWND w, BOOL on) { return FALSE; }
char *g_title = ""; HINSTANCE g_instance; LPSTR g_cmd_line; int g_show_cmd, g_started; HANDLE g_input_lock, g_pal_lock;
int g_client_w, g_client_h, g_desktop_w, g_desktop_h, g_desk_w, g_desk_h, g_frame_w, g_frame_h, g_caption_h, g_win_style, g_menu_id;
int g_frame_whole, g_mouse_x, g_mouse_y, g_mouse_win_x, g_mouse_win_y, g_no_weather, g_fast_palette, g_fast_back, g_fast_chara;
int g_fast_message, g_font_new, g_other_found, g_4712e4, g_46b1b4, g_467dac, g_472b90, g_frame_dirty, g_474320, g_46feb8;
HWND g_other_window; WNDENUMPROC g_find_proc; BYTE g_46b1e0[1];
char g_keys[256]; BYTE g_input, g_input_down, g_input_up; int g_input_off[8], g_input_step[8], g_input_pad; RECT g_pad_areas[8];
int g_left_held, g_left_x, g_left_y, g_left_win_x, g_left_win_y, g_right_held, g_right_x, g_right_y, g_right_win_x, g_right_win_y;
BYTE *g_light_pal; int g_light[256], g_light_sorted[256], g_light_order[256], g_hue_kind[256], g_hue_code8[256], g_hue_code4[256], g_hue_code2[256];
BYTE g_sine[91]; int g_full_screen, g_cursor_on, g_dirty_x0, g_cd_open, g_cd_playing; DWORD g_frame_ms, g_idle_last;
DWORD g_frame_last; int g_win_w, g_win_h, g_bar_on, g_top, g_stretch, g_shift_x, g_shift_y, g_dirty_y0, g_dirty_x1, g_dirty_y1;
MCIDEVICEID g_cd_dev; int g_cd_numbers[100]; char g_cd_text[1], g_cd_title[1]; int g_cd_track, g_cd_again, g_cd_loops; DWORD g_46239c;
int g_cd_was_out, g_vol_kept, g_cd_ready, g_cd_tracks, g_cd_fades; HGLOBAL g_cd_lens_mem; void *g_cd_lens; HANDLE g_cd_lock;
DWORD g_kept_vol[32]; int g_kept_right[32], g_kept_left[32], g_kept_dev[32], g_kept_n;
BYTE g_waves[4000], g_wave[40]; HWAVEOUT g_wave_out; HANDLE g_wave_lock;
int g_wave_sent, g_wave_rank, g_wave_have, g_wave_state, g_wave_allowed, g_wave_opened, g_skip_read;
DWORD g_vol[32]; int g_vol_right[32], g_vol_left[32], g_vol_dev[32], g_vol_n;
BYTE g_patterns[104][256];
BYTE g_clear_colour; HGLOBAL g_screen_mem; BYTE *g_screen, *g_back; HGLOBAL g_back_mem; int g_screen_w, g_screen_h;
int g_clip_x0, g_clip_y0, g_clip_x1, g_clip_y1; BYTE g_bmi_data[552]; void *g_bmi;
HPALETTE g_hpal; int g_pal_animate, g_pal_state, g_no_wait; int g_syscolour_n[20]; COLORREF g_syscolour[20]; PALETTEENTRY g_pal[256], g_pal_base[256], g_pal_next[256], g_pal_from[256]; BYTE g_pal_mask[256];

char g_font_name[32], *g_font_list; int g_font_n, g_font_on, g_font_size, g_font_descent; HGDIOBJ g_font_old;
HGLOBAL g_log_mem, g_log_index_mem; BYTE *g_log, *g_log_p; int *g_log_index; UINT g_log_n; int g_log_max, g_log_room;
int g_log_size, g_log_colour, g_log_shade, g_log_x, g_log_y, g_log_named, g_talk_named, g_talk_name_who;
MAT2 g_letter_matrix; BYTE g_letter_bits[5000], g_letter[5000]; GLYPHMETRICS g_letter_metrics;

int g_tag_left, g_window_shown, g_view_id, g_471384, g_471388, g_471420, g_471424, g_tint_now, g_hp, g_471754, g_47175c, g_today;
DWORD g_tag_now, g_tag_from; int g_tag_view_hours[12]; int g_day_month[120], g_day_wday[120], g_day_mday[120], g_day_from, g_days[50];
char *g_wday_name[7], g_names[2][14]; int g_person[8 * 70];

/* The original */
#define o_font_exists  ((int (*)(void))0x42c770)
#define o_font_size    ((void (*)(int))0x42c900)
#define o_font_free    ((void (*)(void))0x42ca20)
#define o_text_draw    ((void (*)(BYTE *, int, int, int, int, int, Layer *, int))0x42ca70)
#define o_log_clear    ((void (*)(void))0x42d850)
#define o_log_alloc    ((void (*)(int, int))0x42d880)
#define o_log_free     ((void (*)(void))0x42d950)
#define o_log_letter   ((void (*)(int, int, int, int, int))0x42d980)
#define o_log_number   ((void (*)(UINT))0x42db10)
#define o_log_page     ((void (*)(void))0x42dd90)
#define o_log_text     ((BYTE *(*)(int))0x42de40)
#define o_box_set      ((void (*)(TextBox *, int, int, int, int, int, int))0x42ec60)
#define o_box_reset    ((void (*)(TextBox *, int, int, int, int, int, int, int, int))0x42ecc0)
#define o_box_colour   ((void (*)(TextBox *, int))0x42edb0)
#define o_box_shade    ((void (*)(TextBox *, int))0x42ede0)
#define o_number_read  ((int (*)(BYTE *, int *))0x42ee10)
#define o_text_run     ((int (*)(TextBox *))0x42cb40)
#define o_text_run_log ((int (*)(TextBox *))0x42de70)
#define o_tag_run      ((int (*)(BYTE *))0x42f7b0)
#define o_insert_make  ((int (*)(BYTE *, BYTE *, int *))0x431ad0)
#define o_numbers_read ((int (*)(BYTE *, int *, int))0x431ef0)
#define o_letter_get   ((WORD *(*)(UINT, int *, int *))0x42f030)
#define o_sign_draw    ((void (*)(WORD *, int, int, int, int, int, int, int, Layer *, int))0x42f1a0)
#define o_layer_init_n ((void (*)(Layer *, int))0x42f450)
#define o_layer_alloc  ((void (*)(int, int, Layer *))0x42f470)
#define o_layer_free_n ((void (*)(Layer *, int))0x42f500)
#define o_layer_show_n ((void (*)(Layer *, int))0x42f5a0)
#define o_layer_show   ((void (*)(Layer *))0x42f550)
#define o_layer_clear  ((void (*)(Layer *))0x42f600)
#define o_layer_put    ((int (*)(int, int, int, int, WORD *, int, Layer *))0x42f660)
#define o_line_draw    ((void (*)(int, int, int, int, int))0x433050)
#define o_box_draw     ((void (*)(int, int, int, int, int))0x4331e0)
#define o_box_fill     ((void (*)(int, int, int, int, int))0x433240)
#define o_line_pattern ((void (*)(int, int, int, int, BYTE *))0x433280)
#define o_box_pattern  ((void (*)(int, int, int, int, int, BYTE *))0x433370)
#define o_line_tone    ((void (*)(int, int, int, int, BYTE *))0x4333c0)
#define o_line_dither  ((void (*)(int, int, int, int, BYTE *))0x433550)
#define o_box_dither   ((void (*)(int, int, int, int, BYTE *))0x4337b0)
#define o_line_point   ((int (*)(int, int, int, int, int *, int *, int))0x4337f0)
#define o_effect_run      ((void (*)(int, int, int, int, int, int))0x4252f0)
#define o_effect_run_wave ((void (*)(int, int, int, int, int, int))0x425510)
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
static DWORD g_tick_step;       /* not 0: the clock goes on by itself */
DWORD WINAPI chk_GetTickCount(void)
{
    if (g_tick_step) g_ticks += 1 + (g_ticks * 7 + g_ticks / 13) % g_tick_step;
    return g_ticks;
}
static DWORD g_cd_place;        /* what the CD player answers */
MCIERROR WINAPI chk_mciSendCommandA(MCIDEVICEID dev, UINT msg, DWORD how, DWORD p)
{
    if (msg == MCI_STATUS) ((MCI_STATUS_PARMS *)p)->dwReturn = g_cd_place;
    return 0;
}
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
            else if (!strcmp(name, "mciSendCommandA")) *slot = (DWORD)chk_mciSendCommandA;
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
        screen_effect(kind, n, x, y, 0, 0);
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

/* ---- the effects as they go on with the time */
static void jump_to(DWORD at, void *f)
{
    *(BYTE *)at = 0xe9;
    *(DWORD *)(at + 1) = (DWORD)f - at - 5;
}

static void check_frame(void)
{
    static int calls[sizeof g_calls / sizeof *g_calls];
    static int *both[][2] = {
        { &g_effect_a, (int *)0x4713f8 }, { &g_effect_b, (int *)0x4713fc }, { &g_end_skip, (int *)0x4755f8 }, { &g_no_wait, (int *)0x47432c },
        { &g_fast_back, (int *)0x46fea0 }, { &g_part, (int *)0x46fea8 }, { &g_frame_whole, (int *)0x4684f4 }, { &g_frame_dirty, (int *)0x472b8c }
    };
    void (*f[2][2])(int, int, int, int, int, int);
    char what[200];
    int  v[6], k, i, n, wave, start, from, to, frames = 0;
    DWORD end;

    jump_to(0x41a6f0, room_draw); jump_to(0x406ed0, end_step);
    f[0][0] = effect_run; f[0][1] = effect_run_wave; f[1][0] = o_effect_run; f[1][1] = o_effect_run_wave;
    g_part = IMG32(0x46fea8) = 9;
    for (k = 0; k < 2500; k++) {
        wave = rnd(4) != 0;
        v[0] = rnd(4) ? rnd(6) : 0;                             /* ms for a step of the palette */
        v[5] = rnd(2);                                          /* down */
        from = v[5] ? 5 + rnd(300) : rnd(5); to = v[5] ? rnd(5) : 5 + rnd(300);
        v[1] = from; v[2] = to; v[3] = rnd(6) ? 1 + rnd(rnd(2) ? 60 : 8) : 0;
        v[4] = rnd(3) ? (int)rnd(306) - 1 : -1;
        g_effect_b = IMG32(0x4713fc) = rnd(3) ? rnd(3000) : 0;
        g_fast_back = IMG32(0x46fea0) = rnd(20) == 0;
        g_end_skip = IMG32(0x4755f8) = rnd(40) == 0;
        g_tick_step = 1 + rnd(rnd(2) ? 5 : 30);
        start = g_ticks = rnd(5) ? 1000 + rnd(100000) : rnd(20);
        sprintf(what, "%d %d %d %d %d %d, step %d", v[0], v[1], v[2], v[3], v[4], v[5], g_tick_step);
        g_frame_last = IMG32(0x464ED4) = 0; g_idle_last = IMG32(0x467AD8) = 0;
        g_original = 0; g_calls_n = 0;
        f[0][wave](v[0], v[1], v[2], v[3], v[4], v[5]);
        end = g_ticks; n = g_calls_n; memcpy(calls, g_calls, n * 4);
        g_original = 1; g_calls_n = 0; g_ticks = start;
        f[1][wave](v[0], v[1], v[2], v[3], v[4], v[5]);
        for (i = 0; i < sizeof both / sizeof both[0] && *both[i][0] == *both[i][1]; i++) ;
        result(end == g_ticks && n == g_calls_n && !memcmp(calls, g_calls, n * 4) && i == sizeof both / sizeof both[0],
               wave ? "effect_run_wave" : "effect_run", what);
        frames += n / 3;
    }
    g_tick_step = 0;
    result(frames > 20000, "frames seen", "");
    printf("%d frames\n", frames);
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

/* ---- the font, the text already read, the text window */
static int same_layer(Layer *a, Layer *b)
{
    return a->on == b->on && a->x == b->x && a->y == b->y && a->w == b->w && a->h == b->h
           && !a->data == !b->data && (!a->data || !memcmp(a->data, b->data, a->w * a->h + 4));
}

static int CALLBACK first_font(ENUMLOGFONT *lf, NEWTEXTMETRIC *tm, int type, LPARAM lp)
{
    if (!(type & TRUETYPE_FONTTYPE) || lf->elfLogFont.lfCharSet != SHIFTJIS_CHARSET || lf->elfLogFont.lfFaceName[0] == '@')
        return 1;
    strcpy((char *)lp, lf->elfLogFont.lfFaceName);
    return 0;
}

static void both_fonts(char *name)
{
    memset(g_font_name, 0, 32); strcpy(g_font_name, name); memcpy(IMG(0x443fa0), g_font_name, 32);
}

static void check_font(void)
{
    static BYTE a[ROOM + 160 * 120 + ROOM], b[sizeof a], text[200], signs[4 + 24 * 24 * 10];
    WNDCLASS wc;
    TextBox  p, q;
    Layer    l[4], m[4];
    HDC      dc;
    char     name[64], what[200];
    BYTE    *s, *t;
    WORD    *u, *v;
    int      k, i, x, y, ox, oy, gx, gy, hx, hy, mode, size, colour, shade, letters = 0;

    memcpy(&g_letter_matrix, IMG(0x444000), sizeof g_letter_matrix);
    memset(&wc, 0, sizeof wc);
    wc.style = CS_OWNDC;            /* as the game's: the font stays in the DC */
    wc.lpfnWndProc = DefWindowProc; wc.hInstance = GetModuleHandle(NULL); wc.lpszClassName = "wa_check";
    RegisterClass(&wc);
    g_hwnd = *(HWND *)0x467da4 = CreateWindow("wa_check", "", WS_POPUP, 0, 0, 10, 10, NULL, NULL, wc.hInstance, NULL);

    /* the log */
    log_clear(); o_log_clear();
    result(log_text(0) == 0 && o_log_text(0) == 0, "log_text without a log", "");
    log_alloc(60000, 1000); o_log_alloc(60000, 1000);
    x = y = colour = shade = 0; size = 24;
    for (k = 0; k < 3000; k++) {
        if (rnd(3) == 0) x = rnd(640);
        if (rnd(5) == 0) y = rnd(480);
        if (rnd(8) == 0) colour = rnd(256);
        if (rnd(8) == 0) shade = rnd(256);
        if (rnd(20) == 0) size = rnd(60);
        g_talk_named = IMG32(0x467dfc) = rnd(2); g_talk_name_who = IMG32(0x471338) = rnd(200);
        switch (rnd(12)) {
        case 0: log_page(); o_log_page(); break;
        case 1:
            i = (rnd(1 << 20) << 12 | rnd(4096)) >> rnd(32);
            log_number(i); o_log_number(i); break;
        default: log_letter(size, colour, shade, x, y); o_log_letter(size, colour, shade, x, y);
        }
        i = rnd(g_log_n + 3);
        s = log_text(i); t = o_log_text(i);
        sprintf(what, "step %d", k);
        result(g_log_p - g_log == IMG32(0x467dc8) - IMG32(0x474390) && !memcmp(g_log, *(BYTE **)0x474390, g_log_p - g_log)
               && g_log_n == *(UINT *)0x4712f8 && !memcmp(g_log_index, *(int **)0x474314, 4 * (g_log_n + 1))
               && g_log_max == IMG32(0x467e14) && g_log_room == IMG32(0x472ae8)
               && g_log_size == IMG32(0x464b88) && g_log_colour == IMG32(0x464ba8) && g_log_shade == IMG32(0x464ba4)
               && g_log_x == IMG32(0x462468) && g_log_y == IMG32(0x46246c) && g_log_named == IMG32(0x462470)
               && (s ? s - g_log == t - *(BYTE **)0x474390 : !t), "log", what);
    }
    log_free(); o_log_free();
    result(!g_log && !IMG32(0x474390) && !g_log_index && !IMG32(0x474314), "log_free", "");

    /* a font this machine has, and one that it does not have */
    both_fonts("no such font");
    result(font_exists() == 0 && o_font_exists() == 0, "font_exists, without it", "");
    name[0] = 0;
    dc = GetDC(g_hwnd);
    EnumFontFamilies(dc, NULL, (FONTENUMPROC)first_font, (LPARAM)name);
    ReleaseDC(g_hwnd, dc);
    result(name[0] != 0, "a Japanese TrueType font on this machine", "");
    if (!name[0]) return;
    both_fonts(name);
    result(font_exists() == 1 && o_font_exists() == 1, "font_exists", name);

    /* numbers, windows */
    for (k = 0; k < 20000; k++) {
        for (i = rnd(12), x = 0; x < i; x++) text[x] = (BYTE)('0' + rnd(10));
        text[i] = (BYTE)rnd(256); text[i + 1] = 0;
        result(number_read(text, &x) == o_number_read(text, &y) && x == y, "number_read", (char *)text);
        i = (int)rnd(400) - 70;
        for (x = 0; x < sizeof p; x++) ((BYTE *)&p)[x] = (BYTE)rnd(256);
        q = p;
        if (k & 1) { box_colour(&p, i); o_box_colour(&q, i); } else { box_shade(&p, i); o_box_shade(&q, i); }
        result(!memcmp(&p, &q, sizeof p), "box_colour, box_shade", "");
    }
#define OR(n) (rnd(3) ? (int)rnd(n) : -1)
    for (k = 0; k < 60; k++) {
        int c[8];
        for (i = 0; i < 8; i++) c[i] = OR(640);
        for (x = 0; x < sizeof p; x++) ((BYTE *)&p)[x] = (BYTE)rnd(256);
        p.size0 = 10 + rnd(50);
        q = p;
        if (k & 1) { box_set(&p, (BYTE *)c[0], c[1], c[2], (Layer *)c[3], (WORD *)c[4], c[5]); o_box_set(&q, c[0], c[1], c[2], c[3], c[4], c[5]); }
        else {
            if (c[0] >= 0) c[0] = 10 + c[0] % 60;
            box_reset(&p, c[0], c[1], c[2], c[3], c[4], c[5], c[6], c[7]); o_box_reset(&q, c[0], c[1], c[2], c[3], c[4], c[5], c[6], c[7]);
        }
        result(!memcmp(&p, &q, sizeof p) && g_font_size == IMG32(0x471344) && g_font_descent == IMG32(0x474324)
               && g_font_new == IMG32(0x4684fc), "box_set, box_reset", "");
    }

    /* letters, signs, layers */
    for (i = 0; i < sizeof a; i++) a[i] = b[i] = (BYTE)rnd(256);
    g_screen = a + ROOM; *(BYTE **)0x46b1b0 = b + ROOM;
    g_screen_w = IMG32(0x472ad8) = 160; g_screen_h = IMG32(0x472ae4) = 120;
    g_clip_x0 = IMG32(0x468224) = 0; g_clip_x1 = IMG32(0x467dc0) = 159;
    g_clip_y0 = IMG32(0x468220) = 0; g_clip_y1 = IMG32(0x467db8) = 119;
    ((WORD *)signs)[0] = 24; ((WORD *)signs)[1] = 240;
    for (i = 4; i < sizeof signs; i++) signs[i] = (BYTE)rnd(2);
    memset(l, 0, sizeof l); memset(m, 0, sizeof m);
    layer_init_n(l, 4); o_layer_init_n(m, 4);
    for (k = 0; k < 6000; k++) {
        i = rnd(4);
        if (rnd(10) == 0 || !l[i].data) {
            x = 1 + rnd(150); y = 1 + rnd(100);
            layer_alloc(x, y, l + i); o_layer_alloc(x, y, m + i);
            l[i].on = m[i].on = rnd(3); l[i].x = m[i].x = (int)rnd(200) - 40; l[i].y = m[i].y = (int)rnd(160) - 40;
        }
        if (k % 200 == 0) { size = 8 + rnd(60); font_size(size); o_font_size(size); }
        x = (int)rnd(240) - 60; y = (int)rnd(200) - 60; ox = (int)rnd(60) - 20; oy = (int)rnd(60) - 20;
        mode = rnd(4); colour = rnd(256); shade = rnd(3) ? rnd(256) : 0;
        sprintf(what, "step %d, %d,%d %d,%d colour %d shade %d mode %d size %d", k, x, y, ox, oy, colour, shade, mode, g_font_size);
        switch (rnd(7)) {
        case 0:
            u = letter_get(gx = rnd(2) ? 0x8140 + rnd(0x1000) : 0x20 + rnd(0xc0), &gy, &hx);
            v = o_letter_get(gx, &hy, &ox);
            result(!u == !v && (!u || (gy == hy && hx == ox && !memcmp(u, v, 5000))), "letter_get", what);
            if (u && u[1] > 4) letters++;
            break;
        case 1:
            random_text(text, 12);
            text_draw(text, x, y, (BYTE)colour, (BYTE)shade, size, l + i, mode);
            o_text_draw(text, x, y, colour, shade, size, m + i, mode);
            break;
        case 2:
            gx = rnd(12);
            sign_draw((WORD *)signs, gx, x, y, ox, oy, (BYTE)colour, (BYTE)shade, l + i, mode);
            o_sign_draw((WORD *)signs, gx, x, y, ox, oy, colour, shade, m + i, mode);
            break;
        case 3: layer_show_n(l, 4); o_layer_show_n(m, 4); break;
        case 4: layer_show(l + i); o_layer_show(m + i); break;
        case 5: layer_clear(l + i); o_layer_clear(m + i); break;
        case 6:
            gx = layer_put(x, y, ox, oy, (WORD *)signs, (BYTE)colour, l + i);
            hx = o_layer_put(x, y, ox, oy, (WORD *)signs, colour, m + i);
            break;
        }
        for (i = 0; i < 4 && same_layer(l + i, m + i); i++) ;
        result(i == 4 && !memcmp(a, b, sizeof a), "text, signs, layers", what);
    }
    result(letters > 200, "letters seen", "");
    layer_free_n(l, 4); o_layer_free_n(m, 4);
    result(!l[0].data && !m[0].data && same_layer(l + 3, m + 3), "layer_free_n", "");
    font_free(); o_font_free();
    result(!g_font_on && !IMG32(0x46245c), "font_free", "");
}

/* ---- marks in the text, and the text window running through them */
static int *g_both[][2] = {      /* set and changed by the marks */
    { &g_tag_left, (int *)0x464bb4 }, { &g_window_shown, (int *)0x468904 }, { &g_view_id, (int *)0x471380 }, { &g_471384, (int *)0x471384 },
    { &g_471388, (int *)0x471388 }, { &g_471420, (int *)0x471420 }, { &g_471424, (int *)0x471424 }, { &g_tint_now, (int *)0x471428 },
    { &g_hp, (int *)0x47174c }, { &g_471754, (int *)0x471754 }, { &g_47175c, (int *)0x47175c }, { &g_today, (int *)0x47198c },
    { &g_day_from, (int *)0x471b80 }, { &g_cd_playing, (int *)0x46feb0 }, { &g_cd_track, (int *)0x462398 }, { &g_cd_again, (int *)0x4623a4 },
    { (int *)&g_tag_now, (int *)0x464bac }, { (int *)&g_tag_from, (int *)0x464bb0 }
};
#define BOTH (sizeof g_both / sizeof g_both[0])

static char *g_words[] = {
    "damy", "moff", "mon", "name", "setkg", "mkgc", "mkg", "kgc", "kg", "posbg", "movebg", "bgplace", "mbgex",
    "mbg", "bgex", "bgx", "bgy", "bg", "poseg", "moveeg", "megex", "meg", "egex", "eg", "poshg", "movehg",
    "mhgex", "mhg", "hgex", "hg", "selmessex", "selmess", "pon", "poff", "settime", "ton", "toff", "doki",
    "twait", "pwait", "kwait", "wait", "muss", "mus", "pmuss", "pmus", "pcms", "pcmf", "pcml", "pcm",
    "snow_start", "snow_stop", "snow_wait", "rain_start", "rain_stop", "rain_wait", "snowex_start",
    "snowex_stop", "snowex_wait", "snowex", "snow", "rain", "event", "ev_day_add_set", "ev_day_add",
    "ev_day_set", "ev_hp_add", "ev_hp_sub", "ev_hp_set", "ev_hp_half", "ev_krm_add", "ev_krm_sub", "ev_krm_set",
    "ev_krm_lie", "ev_exp_add", "ev_love_add_type", "ev_love_sub_type", "ev_love_add", "ev_love_sub",
    "ev_lie_add", "ev_lie_sub", "q", "setp", "p", "f", "m", "d", "STOP"
};

static int same_globals(void)
{
    int i;

    for (i = 0; i < BOTH && *g_both[i][0] == *g_both[i][1]; i++) ;
    return i == BOTH;
}

static void both_globals(void)
{
    int i;

    for (i = 0; i < 11; i++) *g_both[i][0] = *g_both[i][1] = (int)rnd(8) - 1;
    if (rnd(2)) g_hp = IMG32(0x47174c) = (int)rnd(120) - 5;
    g_47175c = IMG32(0x47175c) = rnd(12);
    g_today = IMG32(0x47198c) = rnd(60); g_day_from = IMG32(0x471b80) = rnd(60);
    g_tag_from = *(DWORD *)0x464bb0 = g_ticks - rnd(200);
    for (i = 0; i < 50; i++) g_days[i] = ((int *)0x471c48)[i] = rnd(120);
    for (i = 0; i < 8; i++) g_person[i * 70] = ((int *)0x472234)[i * 70] = rnd(3);
}

static int random_numbers(BYTE *s, int max)
{
    int n = 0, k = rnd(max + 1);

    s[0] = 0;
    while (k--) n += sprintf((char *)s + n, "%d%s", rnd(2) ? rnd(4) : rnd(100), k ? (rnd(2) ? " " : ", ") : "");
    return n;
}

static int random_letter(BYTE *s)
{
    static WORD no_begin[] = { 0x8142, 0x8141, 0x815b, 0x8163, 0x8176, 0x829f, 0x82a1, 0x82c1, 0x82e1, 0x8340, 0x8383, 0x8396, 0x8395 };
    WORD c;

    switch (rnd(8)) {
    case 0: s[0] = (BYTE)(0xa1 + rnd(0x3f)); return 1;
    case 1: s[0] = "ABCDEFG.,!?"[rnd(11)]; return 1;
    case 2: case 3: c = no_begin[rnd(13)]; break;
    default: c = (WORD)(rnd(2) ? 0x829f + rnd(0x50) : 0x889f + rnd(0x50));
    }
    s[0] = (BYTE)(c >> 8); s[1] = (BYTE)c;
    return 2;
}

/* text with every mark that text_run knows */
static void random_marks(BYTE *s, int max)
{
    static char marks[] = "zjrxycbfwtgisenuqohadvk #%{}", *names[] = { "PMDW", "MDW", "PRODAY", "DAY", "F", "N" };
    int n = 0, m, c, i;

    while (n < max) {
        if (rnd(4)) { n += random_letter(s + n); continue; }
        c = marks[m = rnd(sizeof marks - 1)];
        if (m == 28 && rnd(6)) continue;
        s[n++] = (BYTE)c;
        switch (c) {
        case '#':
            do i = rnd(sizeof g_words / sizeof g_words[0]); while (!strcmp(g_words[i], "muss"));  /* without music t reads what was on the stack */
            n += sprintf((char *)s + n, "%s", g_words[i]);
            n += random_numbers(s + n, 4); s[n++] = ' ';
            break;
        case '%':
            i = rnd(6);
            n += sprintf((char *)s + n, "%s", names[i]);
            if (rnd(9)) n += sprintf((char *)s + n, "%d", i < 2 ? rnd(70) : i == 2 ? rnd(50) : i == 3 ? rnd(60) : i == 4 ? rnd(20) : rnd(8) * 100 + (rnd(4) == 0));
            break;
        case 'c': case 'b': n += sprintf((char *)s + n, "%d", rnd(256)); break;     /* without a number: what was on the stack */
        case 'f': if (rnd(3)) n += sprintf((char *)s + n, "%d", 8 + rnd(30)); break;
        case 'z': if (rnd(3)) n += sprintf((char *)s + n, "%d", rnd(10)); break;
        case 'j': if (rnd(3)) n += sprintf((char *)s + n, "%d", rnd(5)); break;
        case 'r': case 'x': case 'y': case 'w': case 't': if (rnd(3)) n += sprintf((char *)s + n, "%d", rnd(130)); break;
        }
    }
    s[n] = 0;
}

static void check_message(void)
{
    static BYTE a[ROOM + 160 * 120 + ROOM], b[sizeof a], text[600], signs[4 + 24 * 24 * 10];
    WNDCLASS wc;
    TextBox  p, q, r;
    Layer    l, m;
    HDC      dc;
    char     name[64], what[700];
    int      u[8], v[8], k, i, n, x, y, log, step, letters = 0, ends = 0;

    g_ticks = 100000;
    for (i = 0; i < sizeof g_called / sizeof g_called[0]; i++) {      /* a jump to the one that writes it down */
        *(BYTE *)g_called[i].at = 0xe9;
        *(DWORD *)(g_called[i].at + 1) = (DWORD)g_called[i].f - g_called[i].at - 5;
    }
    memcpy(g_tag_view_hours, IMG(0x444010), sizeof g_tag_view_hours);  memcpy(g_cd_numbers, IMG(0x443bd0), sizeof g_cd_numbers);
    memcpy(g_day_month, IMG(0x44b6e0), sizeof g_day_month); memcpy(g_day_wday, IMG(0x44b8c0), sizeof g_day_wday);
    memcpy(g_day_mday, IMG(0x44baa0), sizeof g_day_mday); memcpy(g_wday_name, IMG(0x44bc80), sizeof g_wday_name);
    strcpy(g_names[0], "\223\241\210\344"); strcpy(g_names[1], "\223\176\226\347\202\240"); memcpy(IMG(0x4716a8), g_names, sizeof g_names);

    /* # and % alone */
    for (k = 0; k < 200000; k++) {
        both_globals();
        n = sprintf((char *)text, "%s", g_words[k % (sizeof g_words / sizeof g_words[0])]);
        if (rnd(200) == 0) text[rnd(n)] = (BYTE)rnd(256);
        random_numbers(text + n, 5);
        if (rnd(2)) strcat((char *)text, rnd(2) ? " a" : ",b");
        g_ticks += rnd(100);
        g_calls_n = 0; x = tag_run(text); n = g_calls_n; memcpy(what, g_calls, 4 * n);
        g_calls_n = 0; y = o_tag_run(text);
        result(x == y && n == g_calls_n && !memcmp(what, g_calls, 4 * n) && same_globals(), "tag_run", (char *)text);
        i = rnd(6);
        x = numbers_read(text, u, i); y = o_numbers_read(text, v, i);
        result(x == y, "numbers_read", (char *)text);
        random_numbers(text, 6); if (rnd(2)) strcat((char *)text, rnd(2) ? " , 9x" : ",,");
        memset(u, 0, sizeof u); memset(v, 0, sizeof v);
        x = numbers_read(text, u, i = 1 + rnd(5)); y = o_numbers_read(text, v, i);
        result(x == y && !memcmp(u, v, sizeof u), "numbers_read", (char *)text);
        i = rnd(6);
        sprintf((char *)text, "%s%d", i == 0 ? "PMDW" : i == 1 ? "MDW" : i == 2 ? "PRODAY" : i == 3 ? "DAY" : i == 4 ? "F" : "N",
                i < 2 ? rnd(130) : i == 2 ? rnd(50) : i == 3 ? rnd(60) : i == 4 ? rnd(20) : rnd(8) * 100 + (rnd(4) == 0));
        memset(a, 0x55, 64); memset(b, 0x55, 64);
        x = insert_make(text, a, &n); y = o_insert_make(text, b, &i);
        result(x == y && n == i && !memcmp(a, b, 64), "insert_make", (char *)text);
    }

    /* the window */
    memcpy(&g_letter_matrix, IMG(0x444000), sizeof g_letter_matrix);
    memset(&wc, 0, sizeof wc);
    wc.style = CS_OWNDC; wc.lpfnWndProc = DefWindowProc; wc.hInstance = GetModuleHandle(NULL); wc.lpszClassName = "wa_check";
    RegisterClass(&wc);
    /* one each: the font in use stays in the window's DC */
    g_hwnd = CreateWindow("wa_check", "", WS_POPUP, 0, 0, 10, 10, NULL, NULL, wc.hInstance, NULL);
    *(HWND *)0x467da4 = CreateWindow("wa_check", "", WS_POPUP, 0, 0, 10, 10, NULL, NULL, wc.hInstance, NULL);
    name[0] = 0;
    dc = GetDC(g_hwnd);
    EnumFontFamilies(dc, NULL, (FONTENUMPROC)first_font, (LPARAM)name);
    ReleaseDC(g_hwnd, dc);
    result(name[0] != 0, "a Japanese TrueType font on this machine", "");
    if (!name[0]) return;
    both_fonts(name);
    for (i = 0; i < sizeof a; i++) a[i] = b[i] = (BYTE)rnd(256);
    g_screen = a + ROOM; *(BYTE **)0x46b1b0 = b + ROOM;
    g_screen_w = IMG32(0x472ad8) = 160; g_screen_h = IMG32(0x472ae4) = 120;
    g_clip_x0 = IMG32(0x468224) = 0; g_clip_x1 = IMG32(0x467dc0) = 159;
    g_clip_y0 = IMG32(0x468220) = 0; g_clip_y1 = IMG32(0x467db8) = 119;
    ((WORD *)signs)[0] = 24; ((WORD *)signs)[1] = 240;
    for (i = 4; i < sizeof signs; i++) signs[i] = (BYTE)rnd(2);
    memset(&l, 0, sizeof l); memset(&m, 0, sizeof m);
    layer_alloc(150, 100, &l); o_layer_alloc(150, 100, &m);
    for (k = 0; k < 1000; k++) {
        both_globals();
        log = k & 1;
        if (log && k % 8 != 7) { log_alloc(60000, 1000); o_log_alloc(60000, 1000); } else { log_clear(); o_log_clear(); }
        random_marks(text, 1 + rnd(300));
        memset(&p, 0, sizeof p); memset(&q, 0, sizeof q);
        x = rnd(40); y = rnd(40); n = rnd(4);
        l.on = m.on = 1; i = rnd(8);
        box_set(&p, text, x, y, i ? &l : 0, rnd(5) ? (WORD *)signs : 0, i ? n : 0);
        q = p; if (i) q.layer = &m;
        if (rnd(3)) {
            for (i = 0; i < 8; i++) u[i] = rnd(4) ? (int)rnd(12) : -1;
            u[0] = 8 + rnd(24);
            box_reset(&p, u[0], u[1], u[2], u[3], u[4], u[5], u[6], u[7]);
            o_box_reset(&q, u[0], u[1], u[2], u[3], u[4], u[5], u[6], u[7]);
        }
        for (step = 0; step < 500; step++) {
            p.hurry = q.hurry = rnd(3) == 0;
            if (rnd(3) == 0) p.key = q.key = 0;
            if (p.full && rnd(2)) p.full = q.full = rnd(3);
            g_ticks += rnd(50);
            g_cd_playing = IMG32(0x46feb0) = 1;
            g_cd_place = rnd(5) << 24 | rnd(60) << 16 | rnd(3) << 8 | 1;
            sprintf(what, "%d, step %d, log %d, %s", k, step, log, text);
            g_calls_n = 0; x = log ? text_run_log(&p) : text_run(&p);
            n = g_calls_n; g_calls_n = 2000; y = log ? o_text_run_log(&q) : o_text_run(&q);
            r = q; r.layer = p.layer;
            if (r.p >= q.insert && r.p < q.insert + 40) r.p += p.insert - q.insert;
            result(x == y && !memcmp(&p, &r, sizeof p), "text_run", what);
            result(n < 1990 && n == g_calls_n - 2000 && !memcmp(g_calls, g_calls + 2000, 4 * n) && same_globals(), "text_run, the marks", what);
            result(same_layer(&l, &m) && !memcmp(a, b, sizeof a) && g_font_size == IMG32(0x471344), "text_run, the pictures", what);
            if (log && g_log)
                result(g_log_p - g_log == IMG32(0x467dc8) - IMG32(0x474390) && !memcmp(g_log, *(BYTE **)0x474390, g_log_p - g_log + 3)
                       && g_log_n == *(UINT *)0x4712f8, "text_run, the text kept", what);
            letters += x;
            if (g_bad > 5) return;
            if (p.end || !*p.p) { ends++; break; }
        }
        if (log && g_log) { log_free(); o_log_free(); }
    }
    result(letters > 20000 && ends > 900, "letters and ends seen", "");
    printf("%d letters, %d texts to their end\n", letters, ends);
}

/* ---- a new game, days, and who can be met */
static int same_day(void)
{
    return !memcmp(&g_game, IMG(0x471360), sizeof g_game) && !memcmp(g_who_out, IMG(0x459a68), sizeof g_who_out)
        && !memcmp(g_place_out, IMG(0x459a88), sizeof g_place_out) && g_talks_left == IMG32(0x459a60) && g_rand == IMG32(0x4662c0);
}

DWORD chk_rand_next(int mode) { g_rand = g_rand * 214013 + 2531011; return (DWORD)g_rand >> 8; }
static DWORD their_rand_next(int mode) { IMG32(0x4662c0) = IMG32(0x4662c0) * 214013 + 2531011; return IMG32(0x4662c0) >> 8 & 0xffffff; }

static void check_day(void)
{
    static const struct { void *to; DWORD at; int n; } tables[] = {
        { g_first_day, 0x443208, sizeof g_first_day }, { g_first_open, 0x4435c8, sizeof g_first_open }, { g_first_on, 0x443628, 8 },
        { g_first_names, 0x44bd38, sizeof g_first_names }, { g_days_11, 0x44362c, sizeof g_days_11 }, { g_days_12, 0x4436a8, sizeof g_days_12 },
        { g_days_1, 0x443724, sizeof g_days_1 }, { g_days_2, 0x4437a0, sizeof g_days_2 }, { g_place_open, 0x443830, sizeof g_place_open },
        { g_place_weight, 0x4439b0, sizeof g_place_weight }, { g_who_weight, 0x443b30, sizeof g_who_weight }, { g_bit, 0x44b020, sizeof g_bit },
        { g_talk_n, 0x44b1e0, sizeof g_talk_n } };
    static const int months[4] = { 11, 12, 1, 2 }, places[4][2] = { { 8, 4 }, { 1, 4 }, { 5, 3 }, { 0, 1 } };
    int i, k, who, x, y, met = 0, found = 0, scenes[80];
    char what[80];

    for (i = 0; i < sizeof tables / sizeof tables[0]; i++) memcpy(tables[i].to, IMG(tables[i].at), tables[i].n);
    jump_to(0x436f30, their_rand_next);
    jump_to(0x40c990, is_free); jump_to(0x40d260, love_over); jump_to(0x4137b0, star_sign); jump_to(0x40c6a0, date_set);
    memset(scenes, 0, sizeof scenes);
    for (k = 0; k < 20000; k++) {
        g_rand = IMG32(0x4662c0) = (1 + rnd(65535)) << 16 | rnd(65536);
        g_answers = rnd(65536);
        if (k % 50 == 0) {
            for (i = 0; i < sizeof g_game; i++) ((BYTE *)&g_game)[i] = IMG(0x471360)[i] = (BYTE)rnd(256);
            i = k % 100 == 0;
            if (i == 0) g_game.at_471734 = IMG32(0x471734) = 0, g_game.at_471738 = IMG32(0x471738) = 0;
            g_calls_n = 0;
            game_new(i); ((void (*)(int))0x425cd0)(i);
            result(same_day() && !memcmp(&g_game_kept, IMG(0x472ba0), sizeof g_game_kept), "game_new", i ? "all" : "keeping the names");
        }
        g_game.date.today = rnd(120); g_game.date.month = months[rnd(4)]; g_game.date.wday = rnd(7);
        for (i = 0; i < 120; i++) g_game.plan[i] = rnd(8);
        for (i = 0; i < 49; i++) g_game.at_471b84[i] = rnd(10);
        for (i = 0; i < 1000; i++) g_game.flag[i] = (BYTE)(rnd(2) ? 0 : rnd(3) ? 1 : rnd(18));
        for (i = 0; i < 8; i++) {
            g_game.talks[i] = rnd(4);
            g_game.people[i].love = rnd(100); g_game.people[i].on = rnd(4) != 0; g_game.people[i].at_10 = rnd(4) != 0;
            g_game.people[i].promise = rnd(3) ? -1 : 5;
            for (x = 0; x < 12; x++) g_game.people[i].open[x] = rnd(4) != 0;
            for (x = 0; x < 120; x++) ((char *)g_game.people[i].seen)[x] = rnd(3) == 0;
        }
        who = rnd(8); i = rnd(4);
        if (rnd(4) == 0) meet_again();
        memcpy(IMG(0x471360), &g_game, sizeof g_game);
        IMG32(0x4662c0) = g_rand;
        for (x = 0; x < 96; x++) g_place_out[0][x] = ((int *)0x459a88)[x] = rnd(2);
        sprintf(what, "someone %d, place %d", who, i);
        x = pick_place(who, places[i][0], places[i][1]);
        y = ((int (*)(int, int, int))0x426670)(who, places[i][0], places[i][1]);
        result(x == y && same_day(), "pick_place", what);
        found += x != -1;
        i = rnd(2);
        x = meet_today(i); y = ((int (*)(int))0x426890)(i);
        result(x == y && same_day(), "meet_today", i ? "to go" : "to look");
        met += x;
        if (i && x) scenes[g_game.scene % 80]++;
        meet_again(); ((void (*)(void))0x426570)();
        result(same_day(), "meet_again", "");
        if (g_bad > 5) return;
    }
    for (i = x = 0; i < 80; i++) x += scenes[i] != 0;
    result(found > 5000 && met > 2000 && x > 18, "places, meetings and scenes seen", "");
    printf("%d places found, %d meetings, %d scenes\n", found, met, x);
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
    else if (!strcmp(argv[2], "frame"))
        check_frame();
    else if (!strcmp(argv[2], "light"))
        check_light();
    else if (!strcmp(argv[2], "font"))
        check_font();
    else if (!strcmp(argv[2], "message"))
        check_message();
    else if (!strcmp(argv[2], "day"))
        check_day();
    else
        check_pak(argv[3]);
    printf("%d comparisons, %d different\n", g_done, g_bad);
    return g_bad != 0;
}
