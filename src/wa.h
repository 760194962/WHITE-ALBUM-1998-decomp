#ifndef WA_H
#define WA_H

#include <stddef.h>
#include <stdint.h>

#define WA_SCREEN_W 640
#define WA_SCREEN_H 480

/* On-disk 28-byte PAK directory entry (verified from WhiteAlb.exe v2.01 0x0042c360). */
typedef struct {
    char     name[16];     /* NUL-terminated ASCII filename */
    uint32_t size;         /* stored byte size in .pak */
    uint32_t compressed;   /* 0 = raw, 1 = LZSS compressed */
    uint32_t offset;       /* absolute byte offset in .pak */
} WaPakEntry;

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t flags;
} WaPalEntry;

/* Global game directory (or NULL when using BIN+CUE disc) */
extern const char *g_wa_game_dir;

/* LZSS decompressor (bit-exact match to WhiteAlb.exe v2.01 0x0042a9b0). */
uint8_t *wa_lzss_decompress(const uint8_t *src, size_t src_size, size_t *out_size);

/* Load raw (possibly compressed) entry from a WA*.pak archive. */
uint8_t *wa_pak_load_raw(const char *game_dir, const char *pak_name,
                         const char *entry_name, size_t *out_size,
                         uint32_t *out_compressed);

/* Load and automatically LZSS-decompress an entry from a WA*.pak archive. */
uint8_t *wa_pak_load(const char *pak_name, const char *entry_name, size_t *out_size);

/* Parse a .c16 palette blob into a 256-entry palette (matches 0x00435a30 / 0x00434860). */
int wa_c16_apply(const uint8_t *data, size_t size, WaPalEntry pal[256]);

/* Extract frame `index` from a decompressed .gad multi-frame container.
 * Returns pointer to standard GRP header { uint16_t w, h; uint8_t pixels[]; }. */
const uint8_t *wa_gad_get_frame(const uint8_t *gad, size_t gad_size,
                                uint32_t index, size_t *out_frame_size);
uint32_t wa_gad_frame_count(const uint8_t *gad, size_t gad_size);

/* Platform / input / timing hooks implemented in port/platform_sdl.c */
typedef struct {
    int mouse_x;
    int mouse_y;
    int mouse_left;
    int mouse_right;
    int mouse_left_click;
    int mouse_right_click;
    int key_up;
    int key_down;
    int key_left;
    int key_right;
    int key_ok;        /* A / Enter / Space / Z */
    int key_cancel;    /* B / X / Backspace (Hide UI in dialogue, Back in menus) */
    int key_backlog;   /* Switch X / PageUp / L (Text history) */
    int key_menu;      /* Switch Y / M / Tab (In-game menu: Save/Load/Title) */
    int key_skip;      /* Ctrl / Switch L/R force-skip */
    int quit;
} WaInput;

uint32_t wa_ticks_ms(void);
void     wa_poll_input(WaInput *in);
void     wa_present(void);
void     wa_sleep_ms(uint32_t ms);
int      wa_wait_ms_skippable(uint32_t ms);
int      wa_save_screenshot_bmp(const char *path);

/* Audio helpers */
void     wa_bgm_play(int track, int loop);
void     wa_bgm_stop(void);
void     wa_bgm_fadeout(int ms);
int      wa_bgm_pos_ms(void);
void     wa_se_play_id(int pcm_id);
void     wa_se_loop_id(int pcm_id);
void     wa_se_stop(void);
int      wa_se_remaining_ms(void);   /* -1 endless */

/* Phase 2 scenes (src/title_op.c) */
void     wa_run_leaf_logo(void);
int      wa_run_title(void);     /* returns 0..4 (menu item), 5 (secret logo), -1 (quit) */
void     wa_run_opening(void);

#endif /* WA_H */
