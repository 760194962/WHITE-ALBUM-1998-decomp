#include "dayloop.h"
#include "eve.h"
#include "game_state.h"
#include "scan.h"
#include "schedule.h"
#include "mapsel.h"
#include "panel.h"
#include "script.h"
#include "sysui.h"
#include "x86_logic.h"
#include "wa.h"

#include <stdio.h>
#include <stdlib.h>

/* Save-block fields by their original RAM address (block base 0x471360). */
#define VA_MAIN_STATE 0x471378u   /* +0x18 */
#define VA_SUB_STATE  0x47137cu   /* +0x1c: event result code, set by EVE 0x15e..0x167 */
#define VA_EVE        0x47142cu   /* +0xcc */
#define VA_BLK        0x471434u   /* +0xd4 */
#define VA_MES        0x47143cu   /* +0xdc */
#define VA_HP         0x47174cu   /* +0x3ec */
#define VA_OUT_A      0x471758u   /* night outing (set by 0x426890(1)) */
#define VA_OUT_B      0x47175cu
#define VA_DAY        0x47198cu   /* +0x62c */
#define VA_DAYTYPE    0x47199cu   /* +0x63c: day type per day (1..8) */
#define VA_CUR_TYPE   0x471b7cu   /* +0x81c: today's type while the day runs */
#define VA_TYPE_COUNT 0x471b84u   /* +0x824: days spent per type */

extern int g_wa_map_flag;    /* 0x467ddc: EVE 0x1fe / 0x1ff */
extern int g_wa_game_busy;   /* 0x4684f8: EVE 0x385 (ending) leaves the loop */

static int g_resume = 0;

static int32_t R(uint32_t va) { return (int32_t)wa_x86_rd(va, 4); }
static void W(uint32_t va, int32_t v) { wa_x86_wr(va, 4, (uint32_t)v); wa_state_sync_from_raw(); }
static void state(int s) { W(VA_MAIN_STATE, s); }

void wa_game_resume_next(void) { g_resume = 1; }

void wa_game_new(void) {
    wa_state_reset();
    wa_x86_call(0x425cd0, 1, 1);       /* new-game initialiser; 1 = also write the default names */
    wa_sysui_apply_profile();
    g_wa_map_flag = 0;
    g_wa_game_busy = 0;
    g_resume = 0;
}

/* 0x4249c0 run_eve(eve, blk, mes) */
static int run_event(void) {
    int eve = R(VA_EVE), blk = R(VA_BLK), mes = R(VA_MES);
    if (eve == -1 || blk == -1) return 0;
    int rc = wa_eve_run_event(eve, blk, mes, g_resume);
    g_resume = 0;
    return rc;
}

/* 0x4237e0 (up) / 0x4238e0 (down): the gauge moves one point every 30 ms
 * until n points have gone or it is full (99) / empty, between two 600 ms
 * waits while the panel is up; a panel that was off goes again after. */
static void hp_anim(int n, int up) {
    int was_on = R(0x471444u) != 0;
    if (g_wa_scan) {
        int hp = R(VA_HP);
        while (n-- > 0 && (up ? hp != 99 : hp != 0)) hp += up ? 1 : -1;
        W(VA_HP, hp);
        return;
    }
    wa_panel_set(1, 0);
    wa_script_compose(); wa_present();
    if (R(0x471444u)) wa_wait_ms_skippable(600);
    uint32_t t0 = wa_ticks_ms();
    while (n > 0 && (up ? R(VA_HP) != 99 : R(VA_HP) != 0)) {
        if (wa_ticks_ms() - t0 >= 30) {
            t0 = wa_ticks_ms();
            W(VA_HP, R(VA_HP) + (up ? 1 : -1));
            n--;
        }
        wa_present();
        WaInput in;
        wa_poll_input(&in);
        if (in.quit) break;
        wa_sleep_ms(8);
    }
    wa_present();
    if (R(0x471444u)) wa_wait_ms_skippable(600);
    if (!was_on) wa_panel_set(0, 0);
}

/* 0x423f70: end-of-day fatigue by the day's type, with the gauge animation. */
static void day_fatigue(void) {
    if (wa_x86_call(0x426340, 2, 12, 29) == 1 && wa_x86_rd(0x472084u, 1) == 0x0f) return;
    int t = R(VA_DAYTYPE + 4u * (uint32_t)R(VA_DAY));
    switch (t) {
    case 1: case 3: case 4: hp_anim(5, 0); break;
    case 2: hp_anim(100, 1); break;
    case 5: wa_x86_call(0x40c7f0, 2, 4, 1); hp_anim(5, 0); break;
    case 6: hp_anim(15, 0); break;
    case 7: case 8: hp_anim(10, 0); break;
    default: break;
    }
}

/* 0x42480d: before the fatigue the scene goes out to black (0x40cd70(2003, 2, 6))
 * and the panel comes up (0x423600(1, 0)). */
static void day_end_out(void) {
    wa_script_day_end_out(6);
    wa_panel_set(1, 0);
}

static int special_event(void) {   /* the three day-end events that skip the fatigue screen */
    int e = R(VA_EVE), b = R(VA_BLK);
    return e == 0x10 && (b == 0x16 || b == 0x28 || b == 0x30);
}

/* Runs the slot event for `code` and maps its result like the original. */
static int slot_event(int code, int again, int next, int *out) {
    W(VA_SUB_STATE, code);
    int rc = run_event();
    if (rc != 0) return rc;
    int r = R(VA_SUB_STATE);
    if (r == code) *out = 16;
    else if (r == 8) *out = again;
    else if (r == 9) *out = next;
    else *out = 18;
    return 0;
}

/* States 2/4/7/9: no event in the slot → skip; else the panel goes
 * (0x423600(0, 0)) before the slot's event runs. */
static int slot_next(int none, int ev) {
    if (R(VA_EVE) == -1) return none;
    wa_panel_set(0, 0);
    return ev;
}

int wa_game_loop(void) {
    int finished = 0;
    while (!g_wa_game_busy && !finished) {
        int s = R(VA_MAIN_STATE), ns = -1, rc = 0;
        if (getenv("WA_TRACE")) fprintf(stderr, "[day] %d state %d eve %d blk %d\n", R(VA_DAY), s, R(VA_EVE), R(VA_BLK));
        if (getenv("WA_DUMP_DIR") && s == 0) {   /* dev: memory snapshot each morning */
            char path[512];
            snprintf(path, sizeof(path), "%s/day%03d.bin", getenv("WA_DUMP_DIR"), R(VA_DAY));
            wa_x86_dump_mem(path);
        }
        if (getenv("WA_SAVE_AT") && s == 0) {   /* dev: "day:slot" saves that morning and stops */
            int d = -1, sl = -1;
            if (sscanf(getenv("WA_SAVE_AT"), "%d:%d", &d, &sl) == 2 && d == R(VA_DAY)) {
                wa_state_sync_from_raw();
                wa_save_slot(g_wa_game_dir, sl);
                fprintf(stderr, "[save] day %d -> slot %d\n", d, sl);
                return 0;
            }
        }
        if (wa_scan_tick()) { wa_scan_note("scan", "step-budget"); return 0; }
        switch (s) {
        case 20:
            wa_x86_call(0x40c6a0, 1, R(VA_DAY) + 1);
            ns = 0;
            break;
        case 0: {
            int day = R(VA_DAY);
            wa_script_date_eyecatch(day);
            W(VA_EVE, -1);
            W(VA_CUR_TYPE, R(VA_DAYTYPE + 4u * (uint32_t)day));
            static const uint32_t k_morning[] = {
                0x411490, 0x4114e0, 0x411630, 0x411660, 0x411690, 0x4116c0, 0x4116f0,
                0x411720, 0x411750, 0x40da90, 0x40e720, 0x410c50 };
            for (unsigned i = 0; i < sizeof(k_morning) / sizeof(k_morning[0]); i++)
                wa_x86_call(k_morning[i], 0);
            ns = 1;
            break;
        }
        case 1: {
            int e = R(VA_EVE);
            if (e != -1 && e != 2) {
                wa_panel_set(0, 0);   /* 0x4242cf */
                W(VA_SUB_STATE, 9);
                rc = run_event();
                int r = R(VA_SUB_STATE);
                ns = (r == 4) ? 6 : (r == 6) ? 16 : (r == 9) ? 2 : 18;
            } else {
                int t = R(VA_CUR_TYPE);
                if (t >= 2 && t <= 7) {
                    W(VA_EVE, 2);
                    W(VA_BLK, t);
                    rc = run_event();
                }
                ns = 2;
            }
            break;
        }
        case 2:  wa_x86_call(0x40cdd0, 0); wa_x86_call(0x40cee0, 0); ns = slot_next(4, 3); break;
        case 3:  rc = slot_event(1, 2, 4, &ns); break;
        case 4:  wa_x86_call(0x40cdd0, 0); wa_x86_call(0x40cf00, 0); ns = slot_next(7, 5); break;
        case 5:  rc = slot_event(2, 4, 7, &ns); break;
        case 7:  wa_x86_call(0x40cdd0, 0); wa_x86_call(0x40cfa0, 0); ns = slot_next(6, 8); break;
        case 8:  rc = slot_event(3, 7, 6, &ns); break;
        case 6: {
            uint32_t t = (uint32_t)R(VA_DAYTYPE + 4u * (uint32_t)R(VA_DAY));
            W(VA_TYPE_COUNT + 4u * t, R(VA_TYPE_COUNT + 4u * t) + 1);
            wa_x86_call(0x40cdd0, 0);
            wa_x86_call(0x426890, 1, 0);
            ns = 9;
            break;
        }
        case 9:  wa_x86_call(0x40cdd0, 0); wa_x86_call(0x40cfe0, 0); ns = slot_next(11, 10); break;
        case 10: rc = slot_event(4, 9, 11, &ns); break;
        case 11:
            wa_x86_call(0x40cdd0, 0);
            wa_x86_call(0x426890, 1, 1);
            if (getenv("WA_TRACE"))
                fprintf(stderr, "[meet] day %d type %d meetday %d heroine %d kind %d outA %d outB %d\n", R(VA_DAY),
                        R(VA_DAYTYPE + 4u * (uint32_t)R(VA_DAY)), R(0x4717acu + 4u * (uint32_t)R(VA_DAY)),
                        R(0x471758u), R(0x47175cu), R(VA_OUT_A), R(VA_OUT_B));
            if (R(VA_OUT_B) == -1 || R(VA_EVE) == -1 || R(VA_BLK) == -1) ns = 16;
            else {
                wa_panel_set(1, 0);   /* 0x424634 / 0x42464b: 0x423600(1, 0) before the outing */
                ns = R(VA_OUT_A) != -1 ? 12 : 15;
            }
            break;
        case 12:
            rc = run_event();
            ns = g_wa_map_flag ? 13 : 16;
            break;
        case 13:
            wa_map_select();
            ns = 14;
            break;
        case 14: case 15:
            rc = run_event();
            ns = 16;
            break;
        case 16: {
            W(VA_DAYTYPE + 4u * (uint32_t)R(VA_DAY), R(VA_CUR_TYPE));
            wa_x86_call(0x40cdd0, 0);
            int r = wa_x86_call(0x424010, 0);
            wa_x86_call(0x40d120, 1, r);
            if (R(VA_EVE) == -1) {
                if (r) { day_end_out(); day_fatigue(); }
                ns = 18;
            } else {
                if (special_event()) { day_end_out(); day_fatigue(); }
                else wa_panel_set(0, 0);   /* 0x42478f */
                ns = 17;
            }
            break;
        }
        case 17:
            W(VA_SUB_STATE, 6);
            rc = run_event();
            if (R(VA_SUB_STATE) == 8) { ns = 16; break; }
            if (!g_wa_game_busy && !special_event() && wa_x86_call(0x424010, 0)) { day_end_out(); day_fatigue(); }
            ns = 18;
            break;
        case 18:
            /* 0x42484f: the panel slides out when the next day has a plan */
            if (R(VA_DAYTYPE + 4u * (uint32_t)(R(VA_DAY) + 1)) != 0) wa_panel_set(0, 0);
            if (R(VA_DAY) == 120) finished = 1;
            ns = 19;
            break;
        case 19:
            if (R(VA_DAYTYPE + 4u * (uint32_t)(R(VA_DAY) + 1)) == 0) {
                wa_script_scene_bg(2003);   /* 0x424892: 0x40ccd0(0x7d3, 2, 2, music) */
                wa_x86_call(0x426570, 0);
                wa_schedule_week();
                wa_panel_set(0, 0);   /* 0x4248b0 */
            }
            ns = 21;
            break;
        case 21:
            wa_script_night_out();
            for (uint32_t a = 0x472224u; a < 0x472ae4u; a += 0x118u) wa_x86_wr(a, 4, 1);
            wa_state_sync_from_raw();
            W(VA_OUT_A, -1);
            W(VA_OUT_B, -1);
            ns = 20;
            break;
        default:
            fprintf(stderr, "[day] bad main_state %d\n", s);
            wa_scan_note("day", "bad main_state");
            return 1;
        }
        if (rc < 0) return -1;
        if (rc > 0) return 1;
        if (ns >= 0) state(ns);
        if (g_wa_scan) {
            char k[32];
            snprintf(k, sizeof(k), "state %d", s);
            wa_scan_note("day", k);
        }
    }
    if (getenv("WA_TRACE")) {
        fprintf(stderr, "[end] day %d hp %d karma %d lie %d\n", R(VA_DAY), R(VA_HP), R(0x471750u), R(0x471754u));
        for (uint32_t h = 0; h < 8; h++)
            fprintf(stderr, "[end] heroine %u love %d exp %d ev_exp %d tiers %d\n", (unsigned)h,
                    R(0x47221cu + 0x118u * h), R(0x472220u + 0x118u * h),
                    R(0x47178cu + 4u * h), R(0x47176cu + 4u * h));
        for (int t = 0; t < 40; t++) if (R(VA_TYPE_COUNT + 4u * (uint32_t)t)) fprintf(stderr, "[end] type %d days %d\n", t, R(VA_TYPE_COUNT + 4u * (uint32_t)t));
    }
    return 0;
}
