#include "game_state.h"
extern const char *g_wa_game_dir;
#include "x86_logic.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

WaGameState g_wa_state;

static int32_t rd_i32_le(const uint8_t *p) {
    uint32_t u = (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
                 ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
    return (int32_t)u;
}

static void wr_i32_le(uint8_t *p, int32_t v) {
    uint32_t u = (uint32_t)v;
    p[0] = (uint8_t)(u & 0xFFu);
    p[1] = (uint8_t)((u >> 8) & 0xFFu);
    p[2] = (uint8_t)((u >> 16) & 0xFFu);
    p[3] = (uint8_t)((u >> 24) & 0xFFu);
}

int32_t wa_sav_rd32(int off) {
    if (off < 0 || off + 4 > WA_SAV_SLOT_SIZE) return 0;
    return rd_i32_le(g_wa_state.raw + off);
}

/* Raw writes keep the struct in step: wa_state_sync_to_raw() copies the struct's
 * fields (flags included) back over the raw block before lifted exe code runs. */
void wa_sav_wr32(int off, int32_t v) {
    if (off < 0 || off + 4 > WA_SAV_SLOT_SIZE) return;
    wa_state_sync_to_raw();            /* keep pending struct changes */
    wr_i32_le(g_wa_state.raw + off, v);
    wa_state_sync_from_raw();
}

uint8_t wa_sav_rdu8(int off) {
    if (off < 0 || off >= WA_SAV_SLOT_SIZE) return 0;
    return g_wa_state.raw[off];
}

void wa_sav_wru8(int off, uint8_t v) {
    if (off < 0 || off >= WA_SAV_SLOT_SIZE) return;
    g_wa_state.raw[off] = v;
    if (off >= WA_OFF_FLAGS && off < WA_OFF_FLAGS + WA_FLAG_COUNT)
        g_wa_state.flags[off - WA_OFF_FLAGS] = v;
}

void wa_state_sync_to_raw(void) {
    wr_i32_le(g_wa_state.raw + WA_OFF_VALID,       g_wa_state.valid);
    wr_i32_le(g_wa_state.raw + WA_OFF_YEAR,        g_wa_state.year);
    wr_i32_le(g_wa_state.raw + WA_OFF_MONTH,       g_wa_state.month);
    wr_i32_le(g_wa_state.raw + WA_OFF_DAY,         g_wa_state.day);
    wr_i32_le(g_wa_state.raw + WA_OFF_HOUR,        g_wa_state.hour);
    wr_i32_le(g_wa_state.raw + WA_OFF_MINUTE,      g_wa_state.minute);
    wr_i32_le(g_wa_state.raw + WA_OFF_MAIN_STATE,  g_wa_state.main_state);
    wr_i32_le(g_wa_state.raw + WA_OFF_SUB_STATE,   g_wa_state.sub_state);
    wr_i32_le(g_wa_state.raw + WA_OFF_BG_ID,       g_wa_state.bg_id);
    wr_i32_le(g_wa_state.raw + WA_OFF_BGM,         g_wa_state.bgm);
    wr_i32_le(g_wa_state.raw + WA_OFF_EVE_ID,      g_wa_state.eve_id);
    wr_i32_le(g_wa_state.raw + WA_OFF_EVE_SLOT,    g_wa_state.eve_slot);
    wr_i32_le(g_wa_state.raw + WA_OFF_EVE_BLK,     g_wa_state.eve_blk);
    wr_i32_le(g_wa_state.raw + WA_OFF_EVE_IP,      g_wa_state.eve_ip);
    wr_i32_le(g_wa_state.raw + WA_OFF_MES_ID,      g_wa_state.cur_mes);
    wr_i32_le(g_wa_state.raw + WA_OFF_MES_BLK,     g_wa_state.cur_block);
    wr_i32_le(g_wa_state.raw + WA_OFF_CALL_SP,     g_wa_state.call_sp);
    for (int i = 0; i < WA_SAV_CALL_MAX; i++) {
        wr_i32_le(g_wa_state.raw + WA_OFF_CALL_EVE_ID   + i * 4, g_wa_state.call_eve_id[i]);
        wr_i32_le(g_wa_state.raw + WA_OFF_CALL_EVE_SLOT + i * 4, g_wa_state.call_eve_slot[i]);
        wr_i32_le(g_wa_state.raw + WA_OFF_CALL_EVE_BLK  + i * 4, g_wa_state.call_eve_blk[i]);
        wr_i32_le(g_wa_state.raw + WA_OFF_CALL_EVE_IP   + i * 4, g_wa_state.call_eve_ip[i]);
        wr_i32_le(g_wa_state.raw + WA_OFF_CALL_MES_ID   + i * 4, g_wa_state.call_mes_id[i]);
    }
    memcpy(g_wa_state.raw + WA_OFF_SURNAME,    g_wa_state.protag_surname, WA_PROTAG_NAME_MAX);
    memcpy(g_wa_state.raw + WA_OFF_GIVEN_NAME, g_wa_state.protag_name,    WA_PROTAG_NAME_MAX);
    wr_i32_le(g_wa_state.raw + WA_OFF_PERSONALITY, g_wa_state.personality);
    wr_i32_le(g_wa_state.raw + WA_OFF_HP,          g_wa_state.hp);
    wr_i32_le(g_wa_state.raw + WA_OFF_DAY_IDX,     g_wa_state.day_idx);
    memcpy(g_wa_state.raw + WA_OFF_FLAGS, g_wa_state.flags, WA_FLAG_COUNT);
}

void wa_state_sync_from_raw(void) {
    g_wa_state.valid       = rd_i32_le(g_wa_state.raw + WA_OFF_VALID);
    g_wa_state.year        = rd_i32_le(g_wa_state.raw + WA_OFF_YEAR);
    g_wa_state.month       = rd_i32_le(g_wa_state.raw + WA_OFF_MONTH);
    g_wa_state.day         = rd_i32_le(g_wa_state.raw + WA_OFF_DAY);
    g_wa_state.hour        = rd_i32_le(g_wa_state.raw + WA_OFF_HOUR);
    g_wa_state.minute      = rd_i32_le(g_wa_state.raw + WA_OFF_MINUTE);
    g_wa_state.main_state  = rd_i32_le(g_wa_state.raw + WA_OFF_MAIN_STATE);
    g_wa_state.sub_state   = rd_i32_le(g_wa_state.raw + WA_OFF_SUB_STATE);
    g_wa_state.bg_id       = rd_i32_le(g_wa_state.raw + WA_OFF_BG_ID);
    g_wa_state.bgm         = rd_i32_le(g_wa_state.raw + WA_OFF_BGM);
    g_wa_state.eve_id      = rd_i32_le(g_wa_state.raw + WA_OFF_EVE_ID);
    g_wa_state.eve_slot    = rd_i32_le(g_wa_state.raw + WA_OFF_EVE_SLOT);
    g_wa_state.eve_blk     = rd_i32_le(g_wa_state.raw + WA_OFF_EVE_BLK);
    g_wa_state.eve_ip      = rd_i32_le(g_wa_state.raw + WA_OFF_EVE_IP);
    g_wa_state.cur_mes     = rd_i32_le(g_wa_state.raw + WA_OFF_MES_ID);
    g_wa_state.cur_block   = rd_i32_le(g_wa_state.raw + WA_OFF_MES_BLK);
    g_wa_state.call_sp     = rd_i32_le(g_wa_state.raw + WA_OFF_CALL_SP);
    if (g_wa_state.call_sp < 0) g_wa_state.call_sp = 0;
    if (g_wa_state.call_sp > WA_SAV_CALL_MAX) g_wa_state.call_sp = WA_SAV_CALL_MAX;
    for (int i = 0; i < WA_SAV_CALL_MAX; i++) {
        g_wa_state.call_eve_id[i]   = rd_i32_le(g_wa_state.raw + WA_OFF_CALL_EVE_ID   + i * 4);
        g_wa_state.call_eve_slot[i] = rd_i32_le(g_wa_state.raw + WA_OFF_CALL_EVE_SLOT + i * 4);
        g_wa_state.call_eve_blk[i]  = rd_i32_le(g_wa_state.raw + WA_OFF_CALL_EVE_BLK  + i * 4);
        g_wa_state.call_eve_ip[i]   = rd_i32_le(g_wa_state.raw + WA_OFF_CALL_EVE_IP   + i * 4);
        g_wa_state.call_mes_id[i]   = rd_i32_le(g_wa_state.raw + WA_OFF_CALL_MES_ID   + i * 4);
    }
    memcpy(g_wa_state.protag_surname, g_wa_state.raw + WA_OFF_SURNAME,    WA_PROTAG_NAME_MAX);
    memcpy(g_wa_state.protag_name,    g_wa_state.raw + WA_OFF_GIVEN_NAME, WA_PROTAG_NAME_MAX);
    g_wa_state.protag_surname[WA_PROTAG_NAME_MAX - 1] = '\0';
    g_wa_state.protag_name[WA_PROTAG_NAME_MAX - 1] = '\0';
    if (g_wa_state.protag_surname[0] == '\0') memcpy(g_wa_state.protag_surname, "\x93\xa1\x88\xe4", 5);
    if (g_wa_state.protag_name[0]    == '\0') memcpy(g_wa_state.protag_name,    "\x93\x7e\x96\xed", 5);

    g_wa_state.personality = rd_i32_le(g_wa_state.raw + WA_OFF_PERSONALITY);
    g_wa_state.hp          = rd_i32_le(g_wa_state.raw + WA_OFF_HP);
    g_wa_state.day_idx     = rd_i32_le(g_wa_state.raw + WA_OFF_DAY_IDX);
    memcpy(g_wa_state.flags, g_wa_state.raw + WA_OFF_FLAGS, WA_FLAG_COUNT);
}

void wa_state_reset(void) {
    memset(&g_wa_state, 0, sizeof(g_wa_state));
    g_wa_state.valid       = 1;
    g_wa_state.main_state  = 3;
    g_wa_state.sub_state   = 0;
    g_wa_state.bg_id       = -1;
    g_wa_state.bgm         = -1;
    g_wa_state.eve_id      = 0;
    g_wa_state.eve_slot    = 0;
    g_wa_state.eve_blk     = 0;
    g_wa_state.eve_ip      = 0;
    g_wa_state.cur_mes     = 0;
    g_wa_state.cur_block   = 0;
    g_wa_state.game_month  = 10;
    g_wa_state.game_day    = 20;
    g_wa_state.time_slot   = 0;
    g_wa_state.personality = 3;
    g_wa_state.hp          = 99;
    /* Default Shift-JIS protagonist name: 藤井 冬弥 */
    memcpy(g_wa_state.protag_surname, "\x93\xa1\x88\xe4", 5);
    memcpy(g_wa_state.protag_name,    "\x93\x7e\x96\xed", 5);
    wa_state_sync_to_raw();
    /* 標準 profile as written by the original: ふじい / とうや, born 4/1 (牡羊座), blood A */
    memcpy(g_wa_state.raw + WA_OFF_SURNAME_YOMI, "\x82\xd3\x82\xb6\x82\xa2", 6);
    memcpy(g_wa_state.raw + WA_OFF_GIVEN_YOMI,   "\x82\xc6\x82\xa4\x82\xe2", 6);
    wa_sav_wr32(WA_OFF_BIRTH_MONTH, 4);
    wa_sav_wr32(WA_OFF_BIRTH_DAY, 1);
    wa_sav_wr32(WA_OFF_BLOOD, 1);
}

int wa_save_slot(const char *save_dir, int slot) {
    if (slot < 0 || slot >= WA_SAVE_SLOTS) return -1;
    char path[512];
    if (save_dir && save_dir[0])
        snprintf(path, sizeof(path), "%s/WAsav%02d.sav", save_dir, slot);
    else
        snprintf(path, sizeof(path), "WAsav%02d.sav", slot);

    time_t now = time(NULL);
    struct tm *lt = localtime(&now);
    if (lt) {
        g_wa_state.year   = lt->tm_year + 1900;
        g_wa_state.month  = lt->tm_mon + 1;
        g_wa_state.day    = lt->tm_mday;
        g_wa_state.hour   = lt->tm_hour;
        g_wa_state.minute = lt->tm_min;
    }
    g_wa_state.valid = 1;
    wa_state_sync_to_raw();

    FILE *fp = fopen(path, "wb");
    if (!fp) return -1;
    size_t n = fwrite(g_wa_state.raw, 1, sizeof(g_wa_state.raw), fp);
    fclose(fp);
    return (n == sizeof(g_wa_state.raw)) ? 0 : -1;
}

int wa_load_slot(const char *save_dir, int slot) {
    if (slot < 0 || slot >= WA_SAVE_SLOTS) return -1;
    char path[512];
    if (save_dir && save_dir[0])
        snprintf(path, sizeof(path), "%s/WAsav%02d.sav", save_dir, slot);
    else
        snprintf(path, sizeof(path), "WAsav%02d.sav", slot);

    FILE *fp = fopen(path, "rb");
    if (!fp) return -1;
    uint8_t buf[WA_SAV_SLOT_SIZE];
    size_t n = fread(buf, 1, sizeof(buf), fp);
    fclose(fp);
    if (n != sizeof(buf)) return -1;
    if (rd_i32_le(buf + WA_OFF_VALID) == 0) return -1;

    int keep_cleared = g_wa_state.has_cleared;
    memcpy(g_wa_state.raw, buf, sizeof(g_wa_state.raw));
    g_wa_state.has_cleared = keep_cleared;
    wa_state_sync_from_raw();
    return 0;
}

int wa_save_exists(const char *save_dir, int slot) {
    if (slot < 0 || slot >= WA_SAVE_SLOTS) return 0;
    char path[512];
    if (save_dir && save_dir[0])
        snprintf(path, sizeof(path), "%s/WAsav%02d.sav", save_dir, slot);
    else
        snprintf(path, sizeof(path), "WAsav%02d.sav", slot);

    FILE *fp = fopen(path, "rb");
    if (!fp) return 0;
    uint8_t hdr[4] = {0};
    size_t n = fread(hdr, 1, 4, fp);
    fclose(fp);
    return (n == 4 && rd_i32_le(hdr) != 0);
}

/* WAsav99.sav: the exe's global record (0x4cb8 bytes at 0x46b1e0; 0x425fd0 / 0x426060
 * with slot 99): clear count at 0x46fe44, ending flags at 0x46fe48[]. */
#define WA_GLOBAL_VA   0x46b1e0u
#define WA_GLOBAL_SIZE 0x4cb8u

static void global_path(char *out, size_t n) {
    if (g_wa_game_dir && g_wa_game_dir[0]) snprintf(out, n, "%s/WAsav99.sav", g_wa_game_dir);
    else snprintf(out, n, "WAsav99.sav");
}

int wa_global_load(void) {
    char path[512];
    global_path(path, sizeof(path));
    FILE *fp = fopen(path, "rb");
    if (!fp) return -1;
    static uint8_t buf[WA_GLOBAL_SIZE];
    size_t n = fread(buf, 1, sizeof(buf), fp);
    fclose(fp);
    if (n != sizeof(buf)) return -1;
    for (uint32_t i = 0; i < WA_GLOBAL_SIZE; i++) wa_x86_wr(WA_GLOBAL_VA + i, 1, buf[i]);
    g_wa_state.has_cleared = wa_x86_rd(0x46fe44u, 4) != 0;
    return 0;
}

int wa_global_save(void) {
    char path[512];
    global_path(path, sizeof(path));
    static uint8_t buf[WA_GLOBAL_SIZE];
    for (uint32_t i = 0; i < WA_GLOBAL_SIZE; i++) buf[i] = (uint8_t)wa_x86_rd(WA_GLOBAL_VA + i, 1);
    FILE *fp = fopen(path, "wb");
    if (!fp) return -1;
    size_t n = fwrite(buf, 1, sizeof(buf), fp);
    fclose(fp);
    return n == sizeof(buf) ? 0 : -1;
}

/* 0x406fb0 prologue: one more clear, and this ending's flag. */
void wa_global_record_ending(int ending) {
    wa_x86_wr(0x46fe44u, 4, wa_x86_rd(0x46fe44u, 4) + 1u);
    if (ending >= 0 && ending < 20) wa_x86_wr(0x46fe48u + 4u * (uint32_t)ending, 4, 1);
    g_wa_state.has_cleared = 1;
}
