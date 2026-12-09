#ifndef WA_GAME_STATE_H
#define WA_GAME_STATE_H

#include <stdint.h>

#define WA_SAVE_SLOTS     5
#define WA_SAV_SLOT_SIZE  6004u
#define WA_SAV_SYS_SIZE   19640u

typedef struct {
    int32_t valid;
    int32_t year, month, day, hour, minute;
    int32_t game_month;      /* 10..12 (Oct..Dec 1986) */
    int32_t game_day;        /* 1..31 */
    int32_t time_slot;       /* 0=morning, 1=noon, 2=evening, 3=night */
    int32_t hp;              /* 0..100 */
    int32_t karma;
    int32_t lie_count;
    int32_t love[8];         /* heroine affection */
    int32_t exp[8];          /* heroine experience / flags */
    int32_t cur_mes;
    int32_t cur_block;
    char    protag_name[32]; /* Shift-JIS protagonist name */
} WaGameState;

extern WaGameState g_wa_state;

void wa_state_reset(void);
int  wa_save_slot(const char *save_dir, int slot);
int  wa_load_slot(const char *save_dir, int slot);
int  wa_save_exists(const char *save_dir, int slot, char *info_buf, int info_len);

#endif /* WA_GAME_STATE_H */
