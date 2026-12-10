#ifndef WA_GAME_STATE_H
#define WA_GAME_STATE_H

#include <stdint.h>

#define WA_SAVE_SLOTS      10
#define WA_SAV_SLOT_SIZE   6004  /* Exact WAsav%02d.sav file size (0x1774 bytes) */
#define WA_FLAG_COUNT      1000  /* 0x0acc..0x0eb3 */
#define WA_SAV_CALL_MAX    30
#define WA_PROTAG_NAME_MAX 14

/* Offsets inside WAsav%02d.sav (verified from WhiteAlb.exe v2.01 & WAsav00.sav):
 *   +0x000: valid (1 = occupied)
 *   +0x004..+0x014: timestamp (year, month, day, hour, minute)
 *   +0x018: main_state, +0x01c: sub_state, +0x020: bg_id, +0x034: bgm
 *   +0x0cc: eve_id, +0x0d0: eve_slot, +0x0d4: eve_blk, +0x0d8: eve_ip
 *   +0x0dc: cur_mes (mes_id), +0x0e0: cur_block (mes_blk), +0x0e4: unk_e4
 *   +0x0ec: call_sp (0..30)
 *   +0x0f0: call_eve_id[30], +0x168: call_eve_slot[30], +0x1e0: call_eve_blk[30]
 *   +0x258: call_eve_ip[30], +0x2d0: call_mes_id[30]
 *   +0x348: family_name[14], +0x356: given_name[14] (Shift-JIS, default 藤井 / 冬弥)
 *   +0x3e8: personality (default 3), +0x3ec: hp (default 99)
 *   +0x62c: day_idx (0 = start day)
 *   +0xac8: result/choice_reg, +0xacc: flags[1000]
 */
enum {
    WA_OFF_VALID         = 0x000,
    WA_OFF_YEAR          = 0x004,
    WA_OFF_MONTH         = 0x008,
    WA_OFF_DAY           = 0x00c,
    WA_OFF_HOUR          = 0x010,
    WA_OFF_MINUTE        = 0x014,
    WA_OFF_MAIN_STATE    = 0x018,
    WA_OFF_SUB_STATE     = 0x01c,
    WA_OFF_BG_ID         = 0x020,
    WA_OFF_BGM           = 0x034,
    WA_OFF_EVE_ID        = 0x0cc,
    WA_OFF_EVE_SLOT      = 0x0d0,
    WA_OFF_EVE_BLK       = 0x0d4,
    WA_OFF_EVE_IP        = 0x0d8,
    WA_OFF_MES_ID        = 0x0dc,
    WA_OFF_MES_BLK       = 0x0e0,
    WA_OFF_UNK_E4        = 0x0e4,
    WA_OFF_CALL_SP       = 0x0ec,
    WA_OFF_CALL_EVE_ID   = 0x0f0,
    WA_OFF_CALL_EVE_SLOT = 0x168,
    WA_OFF_CALL_EVE_BLK  = 0x1e0,
    WA_OFF_CALL_EVE_IP   = 0x258,
    WA_OFF_CALL_MES_ID   = 0x2d0,
    WA_OFF_SURNAME       = 0x348,
    WA_OFF_GIVEN_NAME    = 0x356,
    WA_OFF_SURNAME_YOMI  = 0x364, /* 苗字の読み (default ふじい) */
    WA_OFF_GIVEN_YOMI    = 0x372, /* 名前の読み (default とうや) */
    WA_OFF_BIRTH_MONTH   = 0x3dc, /* 星座 via birth date (標準 = 4/1, 牡羊座) */
    WA_OFF_BIRTH_DAY     = 0x3e0,
    WA_OFF_BLOOD         = 0x3e4, /* 1 = A, 2 = B, 3 = O, 4 = AB */
    WA_OFF_PERSONALITY   = 0x3e8,
    WA_OFF_HP            = 0x3ec,
    WA_OFF_DAY_IDX       = 0x62c,
    WA_OFF_CHOICE_REG    = 0xac8,
    WA_OFF_FLAGS         = 0xacc
};

typedef struct {
    uint8_t raw[WA_SAV_SLOT_SIZE];

    int     valid;
    int     year;
    int     month;
    int     day;
    int     hour;
    int     minute;

    int     main_state;
    int     sub_state;
    int     bg_id;
    int     bgm;

    int     eve_id;
    int     eve_slot;
    int     eve_blk;
    int     eve_ip;      /* dword index inside eve block */
    int     cur_mes;
    int     cur_block;

    int     call_sp;
    int     call_eve_id[WA_SAV_CALL_MAX];
    int     call_eve_slot[WA_SAV_CALL_MAX];
    int     call_eve_blk[WA_SAV_CALL_MAX];
    int     call_eve_ip[WA_SAV_CALL_MAX];
    int     call_mes_id[WA_SAV_CALL_MAX];

    int     game_month;
    int     game_day;
    int     time_slot;   /* 0=morning, 1=noon, 2=evening, 3=night */
    int     personality;
    int     hp;
    int     karma;
    int     lie_count;
    int     day_idx;
    int     has_cleared;
    int     love[8];
    int     exp[8];

    char    protag_surname[WA_PROTAG_NAME_MAX];
    char    protag_name[WA_PROTAG_NAME_MAX]; /* Given name (default 冬弥) */
    uint8_t flags[WA_FLAG_COUNT];
} WaGameState;

extern WaGameState g_wa_state;

void wa_state_reset(void);
void wa_state_sync_to_raw(void);
void wa_state_sync_from_raw(void);

int32_t wa_sav_rd32(int off);
void    wa_sav_wr32(int off, int32_t v);
uint8_t wa_sav_rdu8(int off);
void    wa_sav_wru8(int off, uint8_t v);

int  wa_save_slot(const char *save_dir, int slot);
int  wa_load_slot(const char *save_dir, int slot);
int  wa_save_exists(const char *save_dir, int slot);

/* WAsav99.sav global record (clear count, ending flags). */
int  wa_global_load(void);
int  wa_global_save(void);
void wa_global_record_ending(int ending);

#endif /* WA_GAME_STATE_H */
