#include "game_state.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

WaGameState g_wa_state;

static void wr_i32(uint8_t *p, int32_t v) {
    uint32_t u = (uint32_t)v;
    p[0] = (uint8_t)(u);
    p[1] = (uint8_t)(u >> 8);
    p[2] = (uint8_t)(u >> 16);
    p[3] = (uint8_t)(u >> 24);
}

static int32_t rd_i32(const uint8_t *p) {
    return (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) |
                     ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24));
}

void wa_state_reset(void) {
    memset(&g_wa_state, 0, sizeof(g_wa_state));
    g_wa_state.valid      = 1;
    g_wa_state.game_month = 10;
    g_wa_state.game_day   = 20;
    g_wa_state.time_slot  = 0;
    g_wa_state.hp         = 100;
    g_wa_state.cur_mes    = 10;
    g_wa_state.cur_block  = 0;
    /* Default Shift-JIS protagonist name: 冬弥 */
    memcpy(g_wa_state.protag_name, "\x93\x7e\x96\xed", 5);
}

int wa_save_slot(const char *save_dir, int slot) {
    if (slot < 0 || slot >= WA_SAVE_SLOTS) return -1;
    char path[1024];
    snprintf(path, sizeof(path), "%s/WAsav%02d.sav", save_dir, slot);

    uint8_t buf[WA_SAV_SLOT_SIZE];
    memset(buf, 0, sizeof(buf));

    time_t now = time(NULL);
    struct tm *lt = localtime(&now);
    if (lt) {
        g_wa_state.year   = lt->tm_year + 1900;
        g_wa_state.month  = lt->tm_mon + 1;
        g_wa_state.day    = lt->tm_mday;
        g_wa_state.hour   = lt->tm_hour;
        g_wa_state.minute = lt->tm_min;
    }

    /* Matches original WAsav00..04.sav 6,004-byte header layout */
    wr_i32(buf + 0x00, 1);
    wr_i32(buf + 0x04, g_wa_state.year);
    wr_i32(buf + 0x08, g_wa_state.month);
    wr_i32(buf + 0x0c, g_wa_state.day);
    wr_i32(buf + 0x10, g_wa_state.hour);
    wr_i32(buf + 0x14, g_wa_state.minute);
    wr_i32(buf + 0x18, g_wa_state.game_month);
    wr_i32(buf + 0x1c, g_wa_state.game_day);
    wr_i32(buf + 0x20, g_wa_state.time_slot);
    wr_i32(buf + 0x24, g_wa_state.hp);
    wr_i32(buf + 0x28, g_wa_state.karma);
    wr_i32(buf + 0x2c, g_wa_state.lie_count);
    wr_i32(buf + 0x30, g_wa_state.cur_mes);
    wr_i32(buf + 0x34, g_wa_state.cur_block);
    for (int i = 0; i < 8; i++) {
        wr_i32(buf + 0x40 + i * 4, g_wa_state.love[i]);
        wr_i32(buf + 0x60 + i * 4, g_wa_state.exp[i]);
    }
    memcpy(buf + 0x80, g_wa_state.protag_name, sizeof(g_wa_state.protag_name));

    FILE *fp = fopen(path, "wb");
    if (!fp) return -1;
    size_t w = fwrite(buf, 1, sizeof(buf), fp);
    fclose(fp);
    return (w == sizeof(buf)) ? 0 : -1;
}

int wa_load_slot(const char *save_dir, int slot) {
    if (slot < 0 || slot >= WA_SAVE_SLOTS) return -1;
    char path[1024];
    snprintf(path, sizeof(path), "%s/WAsav%02d.sav", save_dir, slot);

    FILE *fp = fopen(path, "rb");
    if (!fp) return -1;
    uint8_t buf[WA_SAV_SLOT_SIZE];
    size_t r = fread(buf, 1, sizeof(buf), fp);
    fclose(fp);
    if (r < 0xA0) return -1;
    if (rd_i32(buf + 0x00) == 0) return -1;

    g_wa_state.valid      = 1;
    g_wa_state.year       = rd_i32(buf + 0x04);
    g_wa_state.month      = rd_i32(buf + 0x08);
    g_wa_state.day        = rd_i32(buf + 0x0c);
    g_wa_state.hour       = rd_i32(buf + 0x10);
    g_wa_state.minute     = rd_i32(buf + 0x14);
    g_wa_state.game_month = rd_i32(buf + 0x18);
    g_wa_state.game_day   = rd_i32(buf + 0x1c);
    g_wa_state.time_slot  = rd_i32(buf + 0x20);
    g_wa_state.hp         = rd_i32(buf + 0x24);
    g_wa_state.karma      = rd_i32(buf + 0x28);
    g_wa_state.lie_count  = rd_i32(buf + 0x2c);
    g_wa_state.cur_mes    = rd_i32(buf + 0x30);
    g_wa_state.cur_block  = rd_i32(buf + 0x34);
    if (g_wa_state.cur_mes <= 0 || g_wa_state.cur_mes > 107) g_wa_state.cur_mes = 10;
    if (g_wa_state.cur_block < 0) g_wa_state.cur_block = 0;
    for (int i = 0; i < 8; i++) {
        g_wa_state.love[i] = rd_i32(buf + 0x40 + i * 4);
        g_wa_state.exp[i]  = rd_i32(buf + 0x60 + i * 4);
    }
    if (buf[0x80] != 0) {
        memcpy(g_wa_state.protag_name, buf + 0x80, sizeof(g_wa_state.protag_name));
        g_wa_state.protag_name[31] = '\0';
    }
    return 0;
}

int wa_save_exists(const char *save_dir, int slot, char *info_buf, int info_len) {
    if (slot < 0 || slot >= WA_SAVE_SLOTS) return 0;
    char path[1024];
    snprintf(path, sizeof(path), "%s/WAsav%02d.sav", save_dir, slot);
    FILE *fp = fopen(path, "rb");
    if (!fp) return 0;
    uint8_t hdr[24];
    size_t r = fread(hdr, 1, sizeof(hdr), fp);
    fclose(fp);
    if (r < sizeof(hdr) || rd_i32(hdr + 0) == 0) return 0;
    if (info_buf && info_len > 0) {
        snprintf(info_buf, (size_t)info_len, "%04d/%02d/%02d %02d:%02d",
                 rd_i32(hdr + 4), rd_i32(hdr + 8), rd_i32(hdr + 12),
                 rd_i32(hdr + 16), rd_i32(hdr + 20));
    }
    return 1;
}
