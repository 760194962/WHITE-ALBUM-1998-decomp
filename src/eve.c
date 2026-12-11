#include "eve.h"
#include "scan.h"
#include "x86_logic.h"
#include "dayloop.h"
#include "ending.h"
#include "mapsel.h"
#include "schedule.h"
#include "sysui.h"
#include "effects.h"
#include "font.h"
#include "game_state.h"
#include "gfx.h"
#include "script.h"
#include "wa.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *g_eve_buf[2] = { NULL, NULL };
static size_t   g_eve_sz[2]  = { 0, 0 };
static int      g_eve_id[2]  = { -1, -1 };
static int      g_mes_slots[4] = { 0, -1, -1, -1 };
int g_wa_map_flag  = 0;   /* 0x467ddc: EVE 0x1fe/0x1ff, day loop opens the map */
int g_wa_game_busy = 0;   /* 0x4684f8: set by EVE 0x385, leaves the VM and the day loop */

/* Save/Load slot picker overlay state rendered via wa_eve_draw_overlay(). */
typedef struct {
    int  active;
    int  for_save;
    int  sel;
    int  valid[WA_SAVE_SLOTS];
    int  yr[WA_SAVE_SLOTS], mo[WA_SAVE_SLOTS], dy[WA_SAVE_SLOTS];
    int  hr[WA_SAVE_SLOTS], mn[WA_SAVE_SLOTS];
    int  eve_id[WA_SAVE_SLOTS], eve_blk[WA_SAVE_SLOTS], mes_id[WA_SAVE_SLOTS], hp[WA_SAVE_SLOTS];
} WaSlotPicker;

static WaSlotPicker g_picker;

static uint32_t rd_u32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int32_t rd_i32(const uint8_t *p) {
    return (int32_t)rd_u32(p);
}

static int load_eve_slot(int slot, int eve_id) {
    if (slot < 0 || slot >= 2 || eve_id < 0) return -1;
    if (g_eve_buf[slot] && g_eve_id[slot] == eve_id) return 0;

    free(g_eve_buf[slot]);
    g_eve_buf[slot] = NULL;
    g_eve_sz[slot]  = 0;
    g_eve_id[slot]  = -1;

    char name[32];
    snprintf(name, sizeof(name), "n2eve%03d.eve", eve_id);
    size_t sz = 0;
    uint8_t *buf = wa_pak_load("WAEVE.pak", name, &sz);
    if (!buf || sz < 8) {
        free(buf);
        return -1;
    }
    g_eve_buf[slot] = buf;
    g_eve_sz[slot]  = sz;
    g_eve_id[slot]  = eve_id;
    return 0;
}

/* Matches 0x408d40: block offset is 4 + num_blks*4 + (tbl[blk] & ~3). */
static int enter_eve_block(int slot, int blk, int resume,
                           size_t *out_blk_base, size_t *out_cur_ip) {
    if (slot < 0 || slot >= 2 || !g_eve_buf[slot] || blk < 0) return -1;
    const uint8_t *buf = g_eve_buf[slot];
    size_t sz = g_eve_sz[slot];
    uint32_t num_blks = rd_u32(buf);
    if ((uint32_t)blk >= num_blks) return -1;
    if (4u + (size_t)num_blks * 4u > sz) return -1;

    uint32_t raw_off = rd_u32(buf + 4u + (size_t)blk * 4u);
    size_t blk_base = 4u + (size_t)num_blks * 4u + (size_t)(raw_off & ~3u);
    if (blk_base >= sz) return -1;

    size_t cur_ip = blk_base;
    if (resume && g_wa_state.eve_ip > 0) {
        size_t resume_off = blk_base + (size_t)g_wa_state.eve_ip * 4u;
        if (resume_off < sz) cur_ip = resume_off;
    }

    g_wa_state.eve_slot = slot;
    g_wa_state.eve_blk  = blk;
    if (g_wa_scan && !g_wa_scan_skip_mes) {
        char k[32];
        snprintf(k, sizeof(k), "eve%03d blk%d", g_eve_id[slot], blk);
        wa_scan_note("path", k);
    }
    *out_blk_base = blk_base;
    *out_cur_ip   = cur_ip;
    return 0;
}

/* Matches 0x408dc0: pushes eve_id, eve_slot, eve_blk, file-relative dword IP, mes_id. */
static int push_call_stack(size_t cur_ip_byte) {
    if (g_wa_state.call_sp < 0 || g_wa_state.call_sp >= WA_SAV_CALL_MAX) {
        return -1;
    }
    int sp = g_wa_state.call_sp++;
    g_wa_state.call_eve_id[sp]   = g_wa_state.eve_id;
    g_wa_state.call_eve_slot[sp] = g_wa_state.eve_slot;
    g_wa_state.call_eve_blk[sp]  = g_wa_state.eve_blk;
    g_wa_state.call_eve_ip[sp]   = (int)(cur_ip_byte / 4u);
    g_wa_state.call_mes_id[sp]   = g_mes_slots[0];
    return 0;
}

/* Matches 0x408e50: pops call stack and restores EVE buffer/block/IP + mes_id. */
static int pop_call_stack(size_t *out_blk_base, size_t *out_cur_ip) {
    if (g_wa_state.call_sp <= 0) return -1;
    int sp = --g_wa_state.call_sp;
    int eid  = g_wa_state.call_eve_id[sp];
    int slot = g_wa_state.call_eve_slot[sp];
    int blk  = g_wa_state.call_eve_blk[sp];
    int ip_dw = g_wa_state.call_eve_ip[sp];

    if (load_eve_slot(slot, eid) != 0) return -1;
    g_wa_state.eve_id = eid;

    size_t blk_base = 0, tmp_ip = 0;
    if (enter_eve_block(slot, blk, 0, &blk_base, &tmp_ip) != 0) return -1;
    size_t restored = (size_t)ip_dw * 4u;
    if (restored > g_eve_sz[slot]) return -1;

    *out_blk_base = blk_base;
    *out_cur_ip   = restored;
    g_mes_slots[0] = g_wa_state.cur_mes = g_wa_state.call_mes_id[sp];
    return 0;
}

/* Matches 0x408ee0 jump modes:
 *  mode 0: same slot/eve, switch block
 *  mode 1: slot 0, new eve_id + blk
 *  mode 2: slot 0, new eve_id + blk + mes_id
 *  mode 3: given slot + blk */
static int eve_jump_mode(int mode, int eve_id, int slot, int blk, int mes_id,
                         size_t *out_blk_base, size_t *out_cur_ip) {
    int target_slot = g_wa_state.eve_slot;
    if (mode == 1 || mode == 2) {
        target_slot = 0;
        if (load_eve_slot(target_slot, eve_id) != 0) return -1;
        g_wa_state.eve_id = eve_id;
    } else if (mode == 3) {
        target_slot = slot;
    }
    if (enter_eve_block(target_slot, blk, 0, out_blk_base, out_cur_ip) != 0) return -1;
    if (mode == 2 && mes_id >= 0) {
        g_mes_slots[0] = g_wa_state.cur_mes = mes_id;
    }
    return 0;
}

static int fetch_i32(int slot, size_t *cur_ip, int32_t *out) {
    if (slot < 0 || slot >= 2 || !g_eve_buf[slot]) return -1;
    if (*cur_ip + 4u > g_eve_sz[slot]) return -1;
    *out = rd_i32(g_eve_buf[slot] + *cur_ip);
    *cur_ip += 4u;
    return 0;
}

static uint8_t flag_get(int32_t idx) {
    if (idx < 0 || idx >= WA_FLAG_COUNT) return 0;
    return g_wa_state.flags[idx];
}

static void flag_set(int32_t idx, uint8_t v) {
    if (idx < 0 || idx >= WA_FLAG_COUNT) return;
    g_wa_state.flags[idx] = v;
    g_wa_state.raw[WA_OFF_FLAGS + idx] = v;
}

static int cmp_u8_cond(int cond_type, uint8_t a, uint8_t b) {
    switch (cond_type) {
    case 0: return a == b;
    case 1: return a != b;
    case 2: return a >= b;
    case 3: return a <= b;
    case 4: return a > b;
    case 5: return a < b;
    case 6: return a != 0;
    case 7: return a == 0;
    default: return 0;
    }
}

int wa_eve_run(int stop_after_waits) {
    if (g_wa_state.eve_slot < 0 || g_wa_state.eve_slot >= 2)
        g_wa_state.eve_slot = 0;
    if (load_eve_slot(g_wa_state.eve_slot, g_wa_state.eve_id) != 0)
        return -1;

    if (g_wa_state.cur_mes >= 0)
        g_mes_slots[0] = g_wa_state.cur_mes;

    size_t blk_base = 0, cur_ip = 0;
    int resume = (g_wa_state.eve_ip > 0) ? 1 : 0;
    if (enter_eve_block(g_wa_state.eve_slot, g_wa_state.eve_blk, resume,
                        &blk_base, &cur_ip) != 0) {
        return -1;
    }

    int running = 1;
    while (running) {
        int slot = g_wa_state.eve_slot;
        if (slot < 0 || slot >= 2 || !g_eve_buf[slot] || cur_ip + 4u > g_eve_sz[slot])
            break;

        if (g_wa_game_busy) break;   /* 0x409018: busy flag ends the VM */
        uint32_t op = rd_u32(g_eve_buf[slot] + cur_ip);
        if (wa_scan_tick()) { wa_scan_note("scan", "step-budget"); break; }

        /* Record save IP before executing MES block opcode 0x15 (matches 0x409039). */
        if (op == 0x15u) {
            g_wa_state.eve_ip = (int)((cur_ip - blk_base) / 4u);
            wa_state_sync_to_raw();
        }
        cur_ip += 4u;

        int32_t a = 0, b = 0, c = 0, d = 0;
        switch (op) {
        case 0x00: /* halt / return to caller menu */
            wa_scan_note("eve-halt", "0x00");
            running = 0;
            break;

        case 0x01: /* day_idx += a */
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            g_wa_state.day_idx += a;
            wa_state_sync_to_raw();
            break;

        case 0x02: /* add HP (capped at 99) */
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            g_wa_state.hp += a;
            if (g_wa_state.hp > 99) g_wa_state.hp = 99;
            wa_state_sync_to_raw();
            break;

        case 0x03: /* sub HP (floor 0) */
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            g_wa_state.hp -= a;
            if (g_wa_state.hp < 0) g_wa_state.hp = 0;
            wa_state_sync_to_raw();
            break;

        case 0x04: /* set HP */
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            g_wa_state.hp = a;
            if (g_wa_state.hp < 0) g_wa_state.hp = 0;
            if (g_wa_state.hp > 99) g_wa_state.hp = 99;
            wa_state_sync_to_raw();
            break;

        case 0x05: /* set stamina / personality helper */
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            break;

        case 0x06:
        case 0x0e:
            break;

        case 0x07:
        case 0x0c:
        case 0x0d:
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            break;

        case 0x08:
        case 0x09:
            if (fetch_i32(slot, &cur_ip, &a) != 0 ||
                fetch_i32(slot, &cur_ip, &b) != 0) return -1;
            break;

        case 0x0a:
        case 0x0b:
            if (fetch_i32(slot, &cur_ip, &a) != 0 ||
                fetch_i32(slot, &cur_ip, &b) != 0 ||
                fetch_i32(slot, &cur_ip, &c) != 0 ||
                fetch_i32(slot, &cur_ip, &d) != 0) return -1;
            break;

        case 0x15: /* run_mes(slot=0, blk=a) - standard bottom message box */
        case 0x17: /* run_mes(slot=0, blk=a) - system/mini window */
        case 0x19: /* run_mes(slot=0, blk=a) - full-screen novel {a ...} mode */
        {
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            int wmode = (op == 0x19u) ? 2 : (op == 0x17u ? 1 : 0);
            int mes_id = g_mes_slots[0];
            g_wa_state.cur_mes = mes_id;
            g_wa_state.cur_block = a;
            int rc = g_wa_scan_skip_mes ? 0 : wa_script_run_mes_ex(mes_id, a, stop_after_waits, wmode);
            if (rc < 0) return -1;
            if (rc > 0) return 1;
            if (stop_after_waits > 0) return 0;
            break;
        }

        case 0x16: /* run_mes(blk=a, slot=b) */
        case 0x18:
        case 0x1a:
        {
            if (fetch_i32(slot, &cur_ip, &a) != 0 ||
                fetch_i32(slot, &cur_ip, &b) != 0) return -1;
            int wmode = (op == 0x1au) ? 2 : (op == 0x18u ? 1 : 0);
            int mslot = (b >= 0 && b < 4) ? b : 0;
            int mes_id = g_mes_slots[mslot];
            if (mslot == 0) {
                g_wa_state.cur_mes = mes_id;
                g_wa_state.cur_block = a;
            }
            int rc = g_wa_scan_skip_mes ? 0 : wa_script_run_mes_ex(mes_id, a, stop_after_waits, wmode);
            if (rc < 0) return -1;
            if (rc > 0) return 1;
            if (stop_after_waits > 0) return 0;
            break;
        }

        case 0x1b: /* select MES file: slot=a, mes_id=b */
            if (fetch_i32(slot, &cur_ip, &a) != 0 ||
                fetch_i32(slot, &cur_ip, &b) != 0) return -1;
            if (a >= 0 && a < 4) g_mes_slots[a] = b;
            if (a == 0) g_wa_state.cur_mes = b;
            break;

        case 0x1c: /* free MES slot a */
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            if (a >= 0 && a < 4) g_mes_slots[a] = -1;
            if (a == 0) g_wa_state.cur_mes = -1;
            break;

        case 0x32: /* choice jump table via script selection */
        case 0x33:
        case 0x3eb:
        {
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            int ch = wa_script_run_pending_choice();
            if (ch < 0) ch = wa_script_last_choice();
            if (ch < 0) ch = 0;
            cur_ip += (size_t)ch * 8u;
            break;
        }

        case 0x37: /* exe 0x409373: random test (0x40c940); on failure skips the next 2 dwords */
            wa_state_sync_to_raw();
            if (wa_x86_call(0x40c940, 0) == 0) cur_ip += 8u;
            break;
        case 0x38: /* exe 0x409392: i = [0x471e28]; if i != -1 and [0x471d88 + i*4] == 0, skip 2 dwords */
        {
            int32_t i = wa_sav_rd32(0x0ac8);
            if (i != -1 && wa_sav_rd32(0x0a28 + i * 4) == 0) cur_ip += 8u;
            break;
        }
        case 0x1fe: g_wa_map_flag = 1; break;   /* 0x40b1d9 */
        case 0x1ff: g_wa_map_flag = 0; break;   /* 0x40b1e8 */

        case 0x3d: /* rel jump: ip += a (dwords) */
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            cur_ip = (size_t)((ptrdiff_t)cur_ip + (ptrdiff_t)a * 4);
            break;

        case 0x3e: /* abs block jump: ip = blk_base + a*4 */
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            cur_ip = blk_base + (size_t)a * 4u;
            break;

        case 0x46: /* JMP_BLK(a); exe 0x4093d7 (0x43-0x45 are no-ops) */
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            if (eve_jump_mode(0, -1, -1, a, -1, &blk_base, &cur_ip) != 0) return -1;
            break;

        case 0x47: /* JMP_EVE_BLK(eve=a, blk=b) */
            if (fetch_i32(slot, &cur_ip, &a) != 0 ||
                fetch_i32(slot, &cur_ip, &b) != 0) return -1;
            if (eve_jump_mode(1, a, -1, b, -1, &blk_base, &cur_ip) != 0) return -1;
            break;

        case 0x48: /* JMP_EVE_BLK_MES(eve=a, blk=b, mes=c) */
            if (fetch_i32(slot, &cur_ip, &a) != 0 ||
                fetch_i32(slot, &cur_ip, &b) != 0 ||
                fetch_i32(slot, &cur_ip, &c) != 0) return -1;
            if (eve_jump_mode(2, a, -1, b, c, &blk_base, &cur_ip) != 0) return -1;
            break;

        case 0x49: /* JMP_SLOT_BLK(slot=a, blk=b) */
            if (fetch_i32(slot, &cur_ip, &a) != 0 ||
                fetch_i32(slot, &cur_ip, &b) != 0) return -1;
            if (eve_jump_mode(3, -1, a, b, -1, &blk_base, &cur_ip) != 0) return -1;
            break;

        case 0x50: /* CALL_BLK(a) */
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            push_call_stack(cur_ip);
            if (eve_jump_mode(0, -1, -1, a, -1, &blk_base, &cur_ip) != 0) return -1;
            break;

        case 0x51: /* CALL_EVE_BLK(eve=a, blk=b) */
            if (fetch_i32(slot, &cur_ip, &a) != 0 ||
                fetch_i32(slot, &cur_ip, &b) != 0) return -1;
            push_call_stack(cur_ip);
            if (eve_jump_mode(1, a, -1, b, -1, &blk_base, &cur_ip) != 0) return -1;
            break;

        case 0x52: /* CALL_EVE_BLK_MES(eve=a, blk=b, mes=c) */
            if (fetch_i32(slot, &cur_ip, &a) != 0 ||
                fetch_i32(slot, &cur_ip, &b) != 0 ||
                fetch_i32(slot, &cur_ip, &c) != 0) return -1;
            push_call_stack(cur_ip);
            if (eve_jump_mode(2, a, -1, b, c, &blk_base, &cur_ip) != 0) return -1;
            break;

        case 0x53: /* CALL_SLOT_BLK(slot=a, blk=b) */
            if (fetch_i32(slot, &cur_ip, &a) != 0 ||
                fetch_i32(slot, &cur_ip, &b) != 0) return -1;
            push_call_stack(cur_ip);
            if (eve_jump_mode(3, -1, a, b, -1, &blk_base, &cur_ip) != 0) return -1;
            break;

        case 0x54: /* RET */
            if (pop_call_stack(&blk_base, &cur_ip) != 0) {
                wa_scan_note("eve-halt", "0x54 ret-empty");
                running = 0;
            }
            break;

        case 0x64: /* screen clear + effect transition (a, b, c) */
            if (fetch_i32(slot, &cur_ip, &a) != 0 ||
                fetch_i32(slot, &cur_ip, &b) != 0 ||
                fetch_i32(slot, &cur_ip, &c) != 0) return -1;
            wa_script_clear_screen();
            break;

        case 0x96: /* checkpoint / save ip marker */
            g_wa_state.eve_ip = (int)((cur_ip - blk_base) / 4u);
            wa_state_sync_to_raw();
            break;

        case 0xc8: {
            /* outing map (0x408dc0 push, 0x41fbe0, 0x408e50 pop): the script carries on in
             * the same event afterwards; the pick is left in 0x471760..0x471768. */
            wa_state_sync_to_raw();
            uint32_t se = wa_x86_rd(WA_X86_SAVE_VA + 0xccu, 4), sb = wa_x86_rd(WA_X86_SAVE_VA + 0xd4u, 4);
            wa_map_select();
            wa_x86_wr(WA_X86_SAVE_VA + 0xccu, 4, se);
            wa_x86_wr(WA_X86_SAVE_VA + 0xd4u, 4, sb);
            wa_state_sync_from_raw();
            break;
        }

        /* Flags[0..999] manipulation & branches (0x12c..0x144, offsets +0xacc). */
        case 0x12c:
            if (fetch_i32(slot, &cur_ip, &a) != 0 || fetch_i32(slot, &cur_ip, &b) != 0) return -1;
            flag_set(a, (uint8_t)b);
            break;
        case 0x12d:
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            flag_set(a, 1);
            break;
        case 0x12e:
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            flag_set(a, 0);
            break;
        case 0x12f:
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            flag_set(a, (uint8_t)(flag_get(a) + 1));
            break;
        case 0x130:
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            flag_set(a, (uint8_t)(flag_get(a) - 1));
            break;
        case 0x131:
            if (fetch_i32(slot, &cur_ip, &a) != 0 || fetch_i32(slot, &cur_ip, &b) != 0) return -1;
            flag_set(a, (uint8_t)(flag_get(a) + (uint8_t)b));
            break;
        case 0x132:
            if (fetch_i32(slot, &cur_ip, &a) != 0 || fetch_i32(slot, &cur_ip, &b) != 0) return -1;
            flag_set(a, (uint8_t)(flag_get(a) - (uint8_t)b));
            break;

        case 0x133: case 0x134: case 0x135: case 0x136: case 0x137: case 0x138:
        {
            if (fetch_i32(slot, &cur_ip, &a) != 0 ||
                fetch_i32(slot, &cur_ip, &b) != 0 ||
                fetch_i32(slot, &cur_ip, &c) != 0) return -1;
            if (cmp_u8_cond((int)(op - 0x133u), flag_get(a), (uint8_t)b))
                cur_ip = (size_t)((ptrdiff_t)cur_ip + (ptrdiff_t)c * 4);
            break;
        }
        case 0x139: case 0x13a:
        {
            if (fetch_i32(slot, &cur_ip, &a) != 0 ||
                fetch_i32(slot, &cur_ip, &c) != 0) return -1;
            if (cmp_u8_cond((int)(op - 0x139u + 6u), flag_get(a), 0))
                cur_ip = (size_t)((ptrdiff_t)cur_ip + (ptrdiff_t)c * 4);
            break;
        }
        case 0x13b: case 0x13c: case 0x13d: case 0x13e: case 0x13f: case 0x140:
        {
            if (fetch_i32(slot, &cur_ip, &a) != 0 ||
                fetch_i32(slot, &cur_ip, &b) != 0 ||
                fetch_i32(slot, &cur_ip, &c) != 0) return -1;
            if (cmp_u8_cond((int)(op - 0x13bu), flag_get(a), (uint8_t)b))
                cur_ip = blk_base + (size_t)c * 4u;
            break;
        }
        case 0x141: case 0x142:
        {
            if (fetch_i32(slot, &cur_ip, &a) != 0 ||
                fetch_i32(slot, &cur_ip, &c) != 0) return -1;
            if (cmp_u8_cond((int)(op - 0x141u + 6u), flag_get(a), 0))
                cur_ip = blk_base + (size_t)c * 4u;
            break;
        }
        case 0x143: /* flag switch */
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            cur_ip += (size_t)flag_get(a) * 8u;
            break;
        case 0x144: /* byte +0xe53 switch */
            cur_ip += (size_t)wa_sav_rdu8(0x0e53) * 8u;
            break;

        case 0x15e: case 0x15f: case 0x160: case 0x161: case 0x162:
        case 0x163: case 0x164: case 0x165: case 0x166: case 0x167:
            g_wa_state.sub_state = (int)(op - 0x15eu);
            wa_sav_wr32(WA_OFF_SUB_STATE, g_wa_state.sub_state);
            break;

        case 0x190:
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            wa_sav_wr32(0x0ec0 + a * 280, 1);
            break;
        case 0x191:
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            wa_sav_wr32(0x0ec0 + a * 280, 0);
            break;
        case 0x192:
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            wa_sav_wr32(0x0ec4 + a * 280, 0);
            break;
        case 0x19a:
            if (fetch_i32(slot, &cur_ip, &a) != 0 || fetch_i32(slot, &cur_ip, &b) != 0) return -1;
            wa_sav_wru8(0x0ec8 + a * 280 + b, 1);
            break;
        case 0x19b:
            if (fetch_i32(slot, &cur_ip, &a) != 0 || fetch_i32(slot, &cur_ip, &b) != 0) return -1;
            wa_sav_wru8(0x0ec8 + a * 280 + b, 0);
            break;
        case 0x1a4:
            if (fetch_i32(slot, &cur_ip, &a) != 0 || fetch_i32(slot, &cur_ip, &b) != 0) return -1;
            wa_sav_wr32(0x0ed4 + a * 280, b);
            break;

        case 0x208: /* clear-count branch (+0xe51) */
        {
            uint8_t v = wa_sav_rdu8(0x0e51);
            if (v == 1) cur_ip += 8u;
            else if (v >= 2) cur_ip += 16u;
            break;
        }

        case 0x209: /* skip OP confirm unless game already cleared (0x40b225) */
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            if (!g_wa_state.has_cleared) {
                cur_ip = blk_base + (size_t)a * 4u;
            }
            break;

        case 0x384: /* OP Movie */
            if (stop_after_waits == 0 && !g_wa_scan) {
                wa_run_opening();
                wa_script_clear_screen();
            }
            break;

        case 0x385: /* ending / staff roll (0x406fb0); 0x40b336 then sets the busy flag */
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            {
                char k[32];
                snprintf(k, sizeof(k), "0x385 ending %d", (int)a);
                wa_scan_note("ui", k);
            }
            if (stop_after_waits == 0) wa_run_ending(g_wa_state.has_cleared);
            wa_global_record_ending(a);
            if (!g_wa_scan) wa_global_save();
            g_wa_game_busy = 1;
            running = 0;
            break;
        /* The demo blocks of EVE 0 (9..16, run from block 7's loop) use these;
         * nothing in the exe enters that loop. 0x3e9 / 0x3ea keep the EVE
         * position over the screen (0x408dc0 / 0x408e50). */
        case 0x3e9: /* map demo (0x41fe80) */
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            wa_map_demo((int)a);
            break;
        case 0x3ea: /* schedule demo (0x422390) */
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            wa_schedule_demo((int)a);
            break;
        case 0x3ec: /* end of a demo (0x406dd0): weather, music and screen off */
            if (fetch_i32(slot, &cur_ip, &a) != 0) return -1;
            wa_fx_stop_all(0);
            if (!g_wa_scan) wa_bgm_stop();
            wa_x86_wr(0x468904u, 4, 0);
            wa_x86_wr(0x471444u, 4, 0);
            wa_x86_wr(0x471420u, 4, 0xffffffffu);
            wa_script_clear_screen();
            break;

        case 0x386: /* back to logo/title (0x401020) */
            wa_scan_note("ui", "0x386 title");
            g_wa_game_busy = 1;
            running = 0;
            break;

        case 0x7d0: wa_sav_wru8(0x0e50, 1); break;
        case 0x7d1: wa_sav_wru8(0x0e50, 0); break;
        case 0x7d2: wa_sav_wru8(0x0e51, (uint8_t)(wa_sav_rdu8(0x0e51) + 1)); break;
        case 0x7d3: wa_sav_wru8(0x0e52, (uint8_t)(wa_sav_rdu8(0x0e52) + 1)); break;
        case 0x7d4: wa_sav_wru8(0x0e53, (uint8_t)(wa_sav_rdu8(0x0e53) + 1)); break;
        case 0x7d5: wa_sav_wru8(0x0e54, (uint8_t)(wa_sav_rdu8(0x0e54) + 1)); break;
        case 0x7d6: wa_sav_wru8(0x0e55, (uint8_t)g_wa_state.day_idx); break;
        case 0x7d7: wa_sav_wru8(0x0e56, (uint8_t)(wa_sav_rdu8(0x0e56) + 1)); break;
        case 0x7d8: wa_sav_wru8(0x0e57, 1); break;
        case 0x7d9: wa_sav_wru8(0x0e58, (uint8_t)g_wa_state.day_idx); break;
        case 0x7da: wa_sav_wru8(0x0e59, (uint8_t)g_wa_state.day_idx); break;

        default:
        {
            /* Schedule/appointment opcodes 0x1ae..0x26f run as lifted exe handlers. */
            int lx = wa_x86_eve_op(op, g_eve_buf[slot], g_eve_sz[slot], blk_base, &cur_ip);
            if (lx >= 0) {
                if (wa_x86_rd(0x4684f8u, 4)) { wa_x86_wr(0x4684f8u, 4, 0); g_wa_game_busy = 1; }
                if (lx > 0) running = 0;
                break;
            }
            /* Same as the exe: unlisted opcodes are no-ops; listed ones we have not
             * implemented yet are skipped with their operands so the script stays aligned. */
            int n = wa_eve_op_args(op);
            char k[24];
            snprintf(k, sizeof(k), "0x%x", (unsigned)op);
            wa_scan_note(n < 0 ? "eve-noop" : "eve-missing", k);
            if (!g_wa_scan && n >= 0)
                fprintf(stderr, "[eve] unimplemented opcode 0x%x at eve=%d blk=%d ip=%u (skipped)\n",
                        op, g_wa_state.eve_id, g_wa_state.eve_blk,
                        (unsigned)((cur_ip - 4u - blk_base) / 4u));
            if (n > 0) cur_ip += (size_t)n * 4u;
            break;
        }
        }
    }

    wa_state_sync_to_raw();
    return 0;
}

/* New game: 0x425cd0 initialiser + entered profile, then the day loop from
 * main_state 3 (eve000 blk0: questionnaire, prologue, opening). */
int wa_eve_run_new_game(void) {
    wa_game_new();
    return wa_game_loop();
}

/* 0x4249c0 run_eve(eve, blk, mes): load the event file into slot 0, enter the block
 * (at the saved IP when resuming a loaded game) and run the VM until it stops. */
int wa_eve_run_event(int eve, int blk, int mes, int resume) {
    g_wa_state.eve_id   = eve;
    g_wa_state.eve_slot = 0;
    g_wa_state.eve_blk  = blk;
    if (!resume) g_wa_state.eve_ip = 0;
    if (mes >= 0) g_mes_slots[0] = g_wa_state.cur_mes = mes;
    wa_state_sync_to_raw();
    int rc = wa_eve_run(0);
    wa_state_sync_to_raw();
    return rc;
}

/* Loaded game: re-enter the day loop at the saved main_state; the first event
 * resumes at the saved IP (0x459734). */
int wa_eve_resume_loaded(void) {
    g_mes_slots[0] = g_wa_state.cur_mes;
    wa_fx_restore();   /* 0x401860: the saved weather, already falling */
    wa_game_resume_next();
    return wa_game_loop();
}

void wa_eve_draw_overlay(uint32_t *argb) {
    if (!g_picker.active || !argb) return;

    const int bx = 70, by = 52, bw = 500, bh = 376;
    for (int y = by; y < by + bh; y++) {
        uint32_t *row = argb + y * WA_SCREEN_W;
        for (int x = bx; x < bx + bw; x++) {
            int border = (y < by + 2 || y >= by + bh - 2 || x < bx + 2 || x >= bx + bw - 2);
            if (border) {
                row[x] = 0xFFD0DCFFu;
            } else {
                uint32_t dst = row[x];
                uint32_t dr = (dst >> 16) & 0xFFu, dg = (dst >> 8) & 0xFFu, db = dst & 0xFFu;
                uint32_t r = (12u * 210u + dr * 45u) / 255u;
                uint32_t g = (24u * 210u + dg * 45u) / 255u;
                uint32_t b = (98u * 210u + db * 45u) / 255u;
                row[x] = 0xFF000000u | (r << 16) | (g << 8) | b;
            }
        }
    }

    const char *title = g_picker.for_save ? "SAVE DATA  [A/Click: Save  B: Back]"
                                          : "LOAD DATA  [A/Click: Load  B: Back]";
    wa_font_draw_sjis(argb, WA_SCREEN_W, WA_SCREEN_H,
                      bx + 20, by + 14, 18, 0xFFFFFF99u, 0xFF000000u, title, -1);

    for (int i = 0; i < WA_SAVE_SLOTS; i++) {
        int ry = by + 48 + i * 31;
        if (i == g_picker.sel) {
            for (int y = ry - 2; y < ry + 26; y++) {
                uint32_t *row = argb + y * WA_SCREEN_W;
                for (int x = bx + 14; x < bx + bw - 14; x++) {
                    row[x] = 0xFF2848B8u;
                }
            }
        }
        char line[96];
        if (g_picker.valid[i]) {
            snprintf(line, sizeof(line), "%d: %04d/%02d/%02d %02d:%02d  EVE%03d:%02d MES%03d HP:%2d",
                     i + 1, g_picker.yr[i], g_picker.mo[i], g_picker.dy[i],
                     g_picker.hr[i], g_picker.mn[i],
                     g_picker.eve_id[i], g_picker.eve_blk[i],
                     g_picker.mes_id[i], g_picker.hp[i]);
        } else {
            snprintf(line, sizeof(line), "%d: --- EMPTY ---", i + 1);
        }
        uint32_t col = (i == g_picker.sel) ? 0xFFFFFFFFu :
                       (g_picker.valid[i] ? 0xFFE0ECFFu : 0xFF8898C0u);
        wa_font_draw_sjis(argb, WA_SCREEN_W, WA_SCREEN_H,
                          bx + 22, ry + 3, 17, col, 0xFF000000u, line, -1);
    }
}

int wa_select_save_slot(const char *save_dir, int for_save) {
    memset(&g_picker, 0, sizeof(g_picker));
    g_picker.active   = 1;
    g_picker.for_save = for_save;
    g_picker.sel      = -1;

    int first_valid = -1;
    for (int i = 0; i < WA_SAVE_SLOTS; i++) {
        char path[512];
        if (save_dir && save_dir[0])
            snprintf(path, sizeof(path), "%s/WAsav%02d.sav", save_dir, i);
        else
            snprintf(path, sizeof(path), "WAsav%02d.sav", i);
        FILE *fp = fopen(path, "rb");
        if (!fp) continue;
        uint8_t buf[WA_SAV_SLOT_SIZE];
        size_t n = fread(buf, 1, sizeof(buf), fp);
        fclose(fp);
        if (n == sizeof(buf) && rd_i32(buf + WA_OFF_VALID) != 0) {
            g_picker.valid[i]   = 1;
            g_picker.yr[i]      = rd_i32(buf + WA_OFF_YEAR);
            g_picker.mo[i]      = rd_i32(buf + WA_OFF_MONTH);
            g_picker.dy[i]      = rd_i32(buf + WA_OFF_DAY);
            g_picker.hr[i]      = rd_i32(buf + WA_OFF_HOUR);
            g_picker.mn[i]      = rd_i32(buf + WA_OFF_MINUTE);
            g_picker.eve_id[i]  = rd_i32(buf + WA_OFF_EVE_ID);
            g_picker.eve_blk[i] = rd_i32(buf + WA_OFF_EVE_BLK);
            g_picker.mes_id[i]  = rd_i32(buf + WA_OFF_MES_ID);
            g_picker.hp[i]      = rd_i32(buf + WA_OFF_HP);
            if (first_valid < 0) first_valid = i;
        }
    }

    if (!for_save && first_valid < 0) {
        g_picker.active = 0;
        return -1;
    }
    g_picker.sel = (first_valid >= 0) ? first_valid : 0;

    int result = -1;
    for (;;) {
        wa_present();
        WaInput in;
        wa_poll_input(&in);
        if (in.quit || in.key_cancel || in.mouse_right_click) {
            result = -1;
            break;
        }
        if (in.key_up) {
            g_picker.sel = (g_picker.sel + WA_SAVE_SLOTS - 1) % WA_SAVE_SLOTS;
        } else if (in.key_down) {
            g_picker.sel = (g_picker.sel + 1) % WA_SAVE_SLOTS;
        }
        if (in.mouse_x >= 84 && in.mouse_x < 556 && in.mouse_y >= 98 && in.mouse_y < 410) {
            int row = (in.mouse_y - 100) / 31;
            if (row >= 0 && row < WA_SAVE_SLOTS) g_picker.sel = row;
            if (in.mouse_left_click) in.key_ok = 1;
        }
        if (in.key_ok) {
            if (for_save || g_picker.valid[g_picker.sel]) {
                result = g_picker.sel;
                break;
            }
        }
        wa_sleep_ms(16);
    }

    g_picker.active = 0;
    wa_present();
    return result;
}

/* Dev: run one synthetic block (dwords) on a memory snapshot and dump the result. */
int wa_eve_selftest(const char *in, const char *out, const uint32_t *code, int n) {
    if (wa_x86_load_mem(in) != 0) return -1;
    size_t sz = 8u + (size_t)n * 4u + 64u;
    uint8_t *buf = (uint8_t *)calloc(1, sz);
    if (!buf) return -1;
    buf[0] = 1;                               /* one block at offset 0 */
    for (int i = 0; i < n; i++)
        for (int k = 0; k < 4; k++) buf[8 + i * 4 + k] = (uint8_t)(code[i] >> (8 * k));
    free(g_eve_buf[0]);
    g_eve_buf[0] = buf;
    g_eve_sz[0]  = sz;
    g_eve_id[0]  = 999;
    g_wa_state.eve_id = 999;
    g_wa_state.eve_slot = 0;
    g_wa_state.eve_blk = 0;
    g_wa_state.eve_ip = 0;
    g_wa_state.cur_mes = -1;
    wa_state_sync_to_raw();
    int rc = wa_eve_run(0);
    printf("rc %d\n", rc);
    wa_state_sync_to_raw();
    return wa_x86_dump_mem(out);
}
