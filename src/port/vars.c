/* The variables of the original that many files use. The files of decomp/ only declare them, with the
 * address where each lies in WhiteAlb.exe; here they get their place, in the same order. */
#include "../../decomp/wa.h"
#include "../../decomp/game.h"
#include "../../decomp/gallery.h"
#include "../../decomp/state.h"
#include "../../decomp/effect.h"
#include "../../decomp/font.h"
#include "../../decomp/names.h"
#undef g_game
#undef g_system

typedef PALETTEENTRY Colour;

typedef struct {
    int list, pic;          /* its picture: file and number */
    int on;                 /* seen */
    int help;               /* line of help, 0: none */
    int pick;               /* can be pressed */
    int only;               /* only on that day of the week, -1: any, -2: any but Sunday */
    int type;               /* 0: from the file, 1: a loaded picture, 2: with another below */
    int col, row;
    int x, y;
    int what;               /* for a day: the place that was put there */
} Cell;

typedef struct {
    int call;               /* how this one calls the player; 0 at first */
    int other[69];
} Person;

typedef struct {
    BITMAPINFOHEADER head;
    WORD             index[256];    /* for DIB_PAL_COLORS */
} ScreenInfo;

int       g_cast_moved;
HGLOBAL   g_cast_mems[10];
ADDR      g_script[6];
HGLOBAL   g_script_mem[5];
int       *g_script_from, *g_script_at, t_shake_0_y[6], t_shake_1_y[6], t_shake_3_x[6];
int       t_shake_4_x[6], g_birth_at, g_birth_words_row[2];
Layer     g_talk_name_pic;
TextBox   g_line_box;
Layer     g_line_layer, g_choice_lit[3], g_choice_plain[3], g_choice_title;
TextBox   g_choice_title_box, g_choice_lit_box, g_choice_plain_box;
int       g_kana_rows[7], g_kana_cols[7], g_kana_grid_letters[8][24];
int       g_week_row, g_week_col, g_grid[2][7];
int       g_week_drawn, g_week_mark_at, g_week_at, g_week_first, g_week_promise[7];
int       g_week_day_kinds[7], g_week_order[40], g_week_today_cell, g_week_list_n, g_week_list[40];
int       g_week_days_left, g_week_mode, g_week_list_first;
int       g_tag_left;
DWORD     g_frame_last, g_idle_last;
HWND      g_hwnd;
BYTE      g_clear_colour, g_held, g_down, g_up;
int       g_467dac, g_page_shown, g_line_shown, g_clip_y1;
HANDLE    g_pal_lock;
int       g_clip_x1;
ScreenInfo *g_bmi;
BYTE      *g_log_p;
int       g_input_pad, g_cursor_on, g_show_cmd, g_cd_ready, g_topics_on, g_fast_palette, g_panels_on;
int       g_right_win_y, g_desk_w, g_right_win_x, g_win_style, g_desk_h, g_talk_named;
int       g_choice_shown, g_right_y, g_right_x, g_right_button_on;
HANDLE    g_input_lock;
int       g_log_max, g_wave_have;
Colour    g_pal[256];
int       g_clip_y0, g_clip_x0;
HWND      g_other_window;
HANDLE    g_cd_lock;
int       g_text_seen, g_left_held;
Pict      g_view_next;
int       g_bar_on, g_fast_chara;
HGLOBAL   g_screen_mem;
int       g_log_on_pic, g_pick_shown;
HGLOBAL   g_pak_res;
int       g_left_win_y, g_left_win_x, g_wave_state;
HGLOBAL   g_log_index_mem, g_log_mem;
int       g_pal_state, g_win_w, g_win_h, g_client_h;
ScreenInfo g_bmi_data;
int       g_client_w, g_window_was, g_wave_allowed, g_frame_whole, g_scene_left, g_font_new;
char      g_msg[1024];
int       g_window_kind, g_window_shown, g_mouse_y, g_fast_message, g_mouse_x;
Pict      g_chara[2];
int       g_frame_h;
BYTE      g_dither[10240];
int       g_frame_w, g_started, g_log_back_pic, g_top;
BYTE      *g_screen;
int       g_46b1b4, g_left_y;
HINSTANCE g_instance;
int       g_left_x;
System    g_system;
int       g_frame_ms, g_mouse_win_y, g_fast_back, g_mouse_win_x, g_part;
LPSTR     g_cmd_line;
int       g_cd_playing;
WNDENUMPROC g_find_proc;
int       g_46feb8, g_cd_tracks, g_stretch;
BYTE      g_light_tones[256], g_tones[8][256];
int       g_log_close_pic, g_4712e4, g_shift_x, g_shift_y, g_right_held, g_other_found;
DWORD     g_log_n;
int       g_skip_read;
Pict      g_view;
int       g_scroll_y, g_talk_name_who, g_view_x;
BYTE      *g_back;
int       g_font_size, g_dirty_y0, g_dirty_y1, g_dirty_x0, g_no_weather;
Game      g_game;
int       g_dirty_x1, g_screen_w, g_slot_answer, g_cd_open, g_screen_h, g_log_room;
RECT      g_pad_areas[8];
int       g_full_screen, g_cd_fades;
HANDLE    g_wave_lock;
int       g_frame_dirty, g_472b90, g_caption_h;
Game      g_game_kept;
int       *g_log_index;
HPALETTE  g_hpal;
int       g_pal_animate, g_474320, g_font_descent;
HGLOBAL   g_back_mem;
int       g_no_wait;
Data      g_mes[10];
BYTE      *g_log;
int       g_slot_chosen, g_desktop_h, g_desktop_w;
Colour    g_pal_base[256];
int       g_wave_opened, g_answer_shown, g_talk_mode, g_menu_id;
BYTE      g_pal_mask[256];
Colour    g_pal_next[256], g_pal_from[256];
int       g_syscolour_n[20];
COLORREF  g_syscolour[20];
DWORD     g_vol[32];
int       g_vol_right[32], g_vol_left[32], g_kept_n, g_kept_left[32];
DWORD     g_kept_vol[32];
int       g_vol_n, g_kept_dev[32], g_vol_dev[32], g_kept_right[32];
Pict      g_talk_pict;
int       g_end_can_skip, g_end_skip, g_end_timer, g_end_on;

/* two names for one place */
extern BYTE g_system_data[] __attribute__((alias("g_system")));

/* functions that some files know by their address only */
void script_run(void);
int  wave_play_n(int slot, int rank);
void f_409000(void)                         { script_run(); }
void f_437d20(int slot, int rank, int c)    { wave_play_n(slot, rank); }
void f_438be0(int a)                        { }
void nothing(void)                          { }

/* Members of the two that are saved to disk, which the original also reaches by a name of their own. */
#define SAME(name, whole, at) __asm__(".globl " #name "\n.set " #name ", " #whole "+" #at)
/* before the first place the exe reads the end of the table that lies in front: 65536 */
int place_hours_[18] = {65536, 12, 23, 24, 25, 26, 17, 18, 19, 10, 13, 10, 11, 0, 1, 3, 2, 4};
SAME(g_tag_view_hours, place_hours_, 4);
SAME(g_cg, g_system, 0x14a0);
SAME(g_cg_view, g_system, 0x4c24);
SAME(g_cg_by, g_system, 0x4c28);
SAME(g_cg_up, g_system, 0x4c2c);
SAME(g_cg_now, g_system, 0x4c30);
SAME(g_cg_count, g_system, 0x4c34);
SAME(g_cg_counts, g_system, 0x4c38);
SAME(g_cg_kept_n, g_system, 0x4c5c);
SAME(g_cg_saved, g_system, 0x4c60);
SAME(g_ends_n, g_system, 0x4c64);
SAME(g_ends_seen, g_system, 0x4c68);
SAME(g_view_id, g_game, 0x20);
SAME(g_view_kind, g_game, 0x24);
SAME(g_view_time, g_game, 0x28);
SAME(g_weather, g_game, 0x2c);
SAME(g_weather_rate, g_game, 0x30);
SAME(g_view_wipe_kind, g_game, 0x38);
SAME(g_view_wipe_n, g_game, 0x3c);
SAME(g_view_wipe_dir, g_game, 0x40);
SAME(g_view_wipe_4, g_game, 0x44);
SAME(g_view_wipe_5, g_game, 0x48);
SAME(g_view_wipe_6, g_game, 0x4c);
SAME(g_fade_wipe_kind, g_game, 0x64);
SAME(g_fade_wipe_colour, g_game, 0x68);
SAME(g_fade_wipe_n, g_game, 0x6c);
SAME(g_fade_wipe_dir, g_game, 0x70);
SAME(g_fade_wipe_4, g_game, 0x74);
SAME(g_fade_wipe_5, g_game, 0x78);
SAME(g_fade_wipe_6, g_game, 0x7c);
SAME(g_effect, g_game, 0x94);
SAME(g_effect_a, g_game, 0x98);
SAME(g_effect_b, g_game, 0x9c);
SAME(g_effect_c, g_game, 0xa0);
SAME(g_effect_d, g_game, 0xa4);
SAME(g_effect_e, g_game, 0xa8);
SAME(g_music, g_game, 0xc0);
SAME(g_sound, g_game, 0xc4);
SAME(g_tint_now, g_game, 0xc8);
SAME(g_names, g_game, 0x348);
SAME(g_hp, g_game, 0x3ec);
SAME(g_lies, g_game, 0x3f4);
SAME(g_place, g_game, 0x3fc);
SAME(g_today, g_game, 0x62c);
SAME(g_wday, g_game, 0x634);
SAME(g_day_from, g_game, 0x820);
SAME(g_days, g_game, 0x8e8);
SAME(g_person, g_game, 0xed4);
Game   *const g_game_at = &g_game;
System *const g_system_at = &g_system;
__attribute__((used)) static Cell cells_[78];     /* number -1 (none lit yet) is read as well */
SAME(g_cells, cells_, 48);
typedef char cell_size_[sizeof(Cell) == 48 ? 1 : -1], game_size_[sizeof(Game) == 0x1774 ? 1 : -1], system_size_[sizeof(System) == 0x4cb8 ? 1 : -1];


int WINAPI WinMain(HINSTANCE instance, HINSTANCE prev, LPSTR cmd, int show);
int wa_run(void)                            { static char cmd[1]; return WinMain((HINSTANCE)0x400000, 0, cmd, 1); }

/* The screen where a name is put in. Pressed at the very moment the mouse comes onto a letter, a
 * direction key makes the game look one place before the start of its tables, so what lies there in
 * the exe has to lie there here: these tables in one piece, and the state of the screen before the
 * others (decomp/kana.c has names for the parts). */
int kana_tables_[] = {
    40, 120, 200, 304, 440, 520, 440, 520, 430, 430, 430, 430, 430, 430, 25, 25,
    4, 4, 4, 4, 5, 5, 1, 1, 184, 212, 240, 268, 296, 324, 0, 1,
    2, 3, 6, 7, 4, 5, 0, 1, 2, 3, 0, 1, 0, 1, 8, 9,
    10, 11, 12, 13, 0, 1, 2, 3, 4, 5, 10017, 10018, 0, 1,
};
SAME(g_kana_words_x, kana_tables_, 0);
SAME(g_kana_words_y, kana_tables_, 32);
SAME(g_kana_words_part, kana_tables_, 64);
SAME(g_kana_name_x, kana_tables_, 96);
SAME(g_kana_grid_kinds, kana_tables_, 120);
SAME(g_kana_grid_pages, kana_tables_, 136);
SAME(g_kana_grid_done, kana_tables_, 144);
SAME(g_kana_words_col, kana_tables_, 152);
SAME(g_kana_grid_name, kana_tables_, 184);
SAME(g_kana_name_col, kana_tables_, 208);
SAME(g_kana_grid_lists, kana_tables_, 232);
SAME(g_kana_lists_row, kana_tables_, 240);
int kana_rows_[1100];           /* the readings' 100, the letters' 1000 */
SAME(g_kana_reading_rows, kana_rows_, 0);
SAME(g_kana_letter_rows, kana_rows_, 400);
int kana_cols_[18 + 1100];      /* [0]: g_kana_shown */
SAME(g_kana_letter_cols, kana_cols_, 72);
SAME(g_kana_reading_cols, kana_cols_, 4072);
int kana_words_[17];            /* [0]: g_kana_drawn, [1]: g_kana_words_row */
SAME(g_kana_name_row, kana_words_, 36);
SAME(g_kana_lists_col, kana_words_, 60);
