/* The debug menu, after the one the makers left in the game's resources (MENU_DEBUG in
 * decomp/game.rc): an item for the choice of an event and a "debug window" of 19 pages. The code
 * behind it was taken out before the release, so only the names of the pages are theirs. What is on
 * them here is the state of the game that fits the name:
 *   - the scripts keep their flags by hundreds in the very order of the menu: 0 to 99 for Yuki, 100
 *     Rina, 200 Haruka, 300 Misaki, 400 Mana, 500 Yayoi, then the 600s, then the rest;
 *   - their dialog for an event asked for a scenario or a conversation panel, a file and a number:
 *     the files 0 to 17 are the scenarios (10 to 15 the heroines'), 100 to 107 the panels of the eight.
 * Numbers can be changed; the game takes them up when it next looks at them. */
#include "overlay.h"
#include "port.h"
#include "font.h"
#include "debug.h"
#include "../../decomp/wa.h"
#include "../../decomp/game.h"

#include <stdio.h>
#include <string.h>

extern int  g_talk_wait_at, g_text_seen, g_scene_left, g_slot_chosen;
extern int  g_day_month[], g_day_mday[], g_day_wday[];
extern void main_run();
void snow_start(int mode, int ms), rain_start(int mode, int ms), blow_start(int mode, int ms);
void snow_stop(int slowly), rain_stop(int slowly), blow_stop(int slowly);
void pal_load_num(char *pak, char *fmt, int n, int now);
int  pak_load(char *pak, char *name, int unpack, HGLOBAL *out, int check);

int dbg_force_skip;

/* ---- the pages ---- */
enum { P_EVENT, P_FRAM, P_PAGE, P_SYSTEM, P_DATE, P_HERO, P_TOPIC, P_LOVE, P_COMMAND, P_COMMAND2,
       P_YUKI, P_RINA, P_HARUKA, P_MISAKI, P_MANA, P_YAYOI, P_600, P_OTHERS, P_MEET, P_DEBUG, P_COUNT };
static const char *const k_pages[P_COUNT] = {
    "ｲﾍﾞﾝﾄ", "FRAM", "PAGE", "ｼｽﾃﾑ", "日付", "主人公", "ﾄﾋﾟｯｸ", "好感度", "ｺﾏﾝﾄﾞ", "ｺﾏﾝﾄﾞ2",
    "由綺", "理奈", "はるか", "美咲", "マナ", "弥生", "６００", "その他", "出会い", "デバッグ" };
static const char *const k_who[8] = { "由綺", "理奈", "はるか", "美咲", "マナ", "弥生", "彰", "英二" };
static const char *const k_wday[7] = { "日", "月", "火", "水", "木", "金", "土" };
static const char *const k_kinds[8] = { "世間話", "芸能", "文芸", "恋愛", "アート", "スポーツ", "おしゃれ", "自然" };
static const char *const k_weather[4] = { "なし", "雪", "雨", "吹雪" };

enum { R_SHOW, R_INT, R_BYTE, R_GO };       /* a line to read, a number in the game, something to do */
typedef struct {
    char  label[72];
    int   kind;
    void *at;
    int   lo, hi;
    const char *const *names;               /* words for the numbers */
    void (*go)(void);
} Row;
#define ROWS 160
static Row s_row[ROWS];
static int s_n;

static int s_page = -1;                     /* -1: the list of pages */
static int s_list = P_DEBUG;                /* the cursor in the list */
static int s_cur, s_top;
static char s_note[72];

static Row *row(int kind, void *at, int lo, int hi) {
    static Row over;
    Row *r = s_n < ROWS ? &s_row[s_n++] : &over;
    memset(r, 0, sizeof *r);
    r->kind = kind; r->at = at; r->lo = lo; r->hi = hi;
    return r;
}
#define SAY(...)              snprintf(row(R_SHOW, 0, 0, 0)->label, 72, __VA_ARGS__)
#define NUM(at, lo, hi, ...)  snprintf(row(R_INT, at, lo, hi)->label, 72, __VA_ARGS__)
#define BYTES(at, lo, hi, ...) snprintf(row(R_BYTE, at, lo, hi)->label, 72, __VA_ARGS__)

/* ---- starting over from a state made up here: main_run() in decomp/main.c waits for it ---- */
static Game s_start;
static int  s_ready;                        /* 1: go at the next poll of the keyboard */

void dbg_state(void *game) { memcpy(game, &s_start, sizeof s_start); }

static void start_from(void) {              /* a fresh stage, but dates, people and flags as they are */
    s_start = g_game;
    s_start.view_id = s_start.view_kind = s_start.view_time = 0;
    s_start.weather = s_start.weather_rate = 0;
    s_start.chara = -1;
    s_start.view_wipe_kind = s_start.fade_wipe_kind = -1;
    s_start.effect = 0;
    s_start.music = s_start.sound = -1;
    s_start.tint = 0;
    s_start.script_slot = s_start.script_pos = s_start.stack_n = 0;
    s_start.status_on = s_start.doki = 0;
}

/* ---- event: a scene of a script ---- */
static const int k_files[] = { 0, 1, 2, 3, 10, 11, 12, 13, 14, 15, 16 };
static const char *const k_event_kinds[2] = { "シナリオ", "会話パネル" };
static int s_ev_kind, s_ev_file, s_ev_scene;    /* file: the place in k_files, or who */
static int s_ev_read = -1, s_ev_count;
static BYTE s_ev_used[200];                 /* the scene has more than its end mark */

static int ev_number(void) { return s_ev_kind ? 100 + s_ev_file : k_files[s_ev_file]; }

static void ev_look(void) {
    int n, i, k, size, files = s_ev_kind ? 8 : (int)(sizeof k_files / sizeof k_files[0]);
    HGLOBAL mem = 0;
    char name[20];
    if (s_ev_file >= files) s_ev_file = 0;
    n = ev_number();
    if (n == s_ev_read) return;
    s_ev_read = n; s_ev_count = 0;
    memset(s_ev_used, 0, sizeof s_ev_used);
    snprintf(name, sizeof name, "n2eve%03d.eve", n);
    size = pak_load("waeve.pak", name, 1, &mem, 0);
    if (size > 4 && mem) {
        const DWORD *p = GlobalLock(mem);
        DWORD words = (DWORD)size / 4;
        if (p[0] < 200 && p[0] + 1 < words) {
            s_ev_count = (int)p[0];
            for (i = 0; i < s_ev_count; i++) {
                DWORD to = words - 1 - p[0];                 /* its end: the next scene that starts, or the file's */
                for (k = 0; k < s_ev_count; k++) if (p[k + 1] / 4 > p[i + 1] / 4 && p[k + 1] / 4 < to) to = p[k + 1] / 4;
                s_ev_used[i] = to > p[i + 1] / 4 + 1;
            }
        }
        GlobalUnlock(mem); GlobalFree(mem);
    }
    for (s_ev_scene = 0; s_ev_scene < s_ev_count - 1 && !s_ev_used[s_ev_scene]; ) s_ev_scene++;
}

static void ev_step(int step) {             /* the next scene that has something in it */
    int d = step < 0 ? -1 : 1, left = step < 0 ? -step : step, n = s_ev_scene;
    while (left) {
        n += d;
        if (n < 0 || n >= s_ev_count) return;
        if (s_ev_used[n]) { s_ev_scene = n; left--; }
    }
}

static void ev_go(void) {
    if (!s_ev_count) return;
    start_from();
    s_start.scene_kind = ev_number();
    s_start.scene = s_ev_scene;
    s_start.step = 14;                      /* game_loop: plays any scene, then the evening follows */
    if (s_ev_kind) s_start.who = s_ev_file;
    s_ready = 1;
}

/* ---- date ---- */
static int s_day = -1;                      /* the day to go to */
static void day_go(void) {
    start_from();
    s_start.scene_kind = -1;
    s_start.who = s_start.place = -1;
    s_start.date.today = s_day - 1;
    s_start.today_plan = s_start.plan[s_day];
    s_start.step = 20;                      /* game_loop: the next day begins */
    s_ready = 1;
}
static void plan_go(void) {                 /* the week's plan, on the evening of the day */
    start_from();
    s_start.scene_kind = -1;
    s_start.who = s_start.place = -1;
    s_start.step = 19;
    for (int i = 1; i <= 7 && s_start.date.today + i < 120; i++) s_start.plan[s_start.date.today + i] = 0;
    s_ready = 1;
}

/* ---- weather ---- */
static int s_weather, s_weather_go;
static void weather_go(void) { s_weather_go = 1; }
static void set_weather(int kind) {         /* as the scripts' #snow, #rain and #snowex, at once */
    snow_stop(0); rain_stop(0); blow_stop(0);
    g_game.weather = kind;
    g_game.weather_rate = 0;
    if (kind < 1 || kind > 3) return;
    (kind == 1 ? snow_start : kind == 2 ? rain_start : blow_start)(1, 0);
    pal_load_num("wasys1.pak", "n2pal%03d.c16", 2, 1);   /* the colours of the flakes */
}

/* ---- numbers of the port ---- */
static uint32_t s_rate[3];                  /* pictures drawn, shown, polls of the keyboard, each second */
static void rates(void) {
    static uint32_t t0, last[3];
    uint32_t now = SDL_GetTicks();
    if (now - t0 < 1000) return;
    for (int i = 0; i < 3; i++) { s_rate[i] = (uint32_t)((uint64_t)(rc_count[i] - last[i]) * 1000 / (now - t0)); last[i] = rc_count[i]; }
    t0 = now;
}

static const char *const k_off_on[2] = { "OFF", "ON" };

static void flags(int from, int to) { for (int i = from; i < to; i++) BYTES(&g_game.flag[i], 0, 255, "フラグ %03d", i); }

static void person(int n) {
    Someone *p = &g_game.people[n];
    int i, k, seen;
    NUM(&p->love, 0, 99, "好感度");
    row(R_INT, &p->on, 0, 1)->names = k_off_on;       snprintf(s_row[s_n - 1].label, 72, "登場している");
    row(R_INT, &p->can_meet, 0, 1)->names = k_off_on; snprintf(s_row[s_n - 1].label, 72, "今日会える");
    NUM(&p->call, 0, 9, "主人公の呼び方");
    if (p->promise >= 0 && p->promise < 40) {
        int d = g_game.days[p->promise];
        SAY("約束 %d番 (%d月%d日)", p->promise, d >= 0 && d < 120 ? g_day_month[d] : 0, d >= 0 && d < 120 ? g_day_mday[d] : 0);
    } else SAY("約束 なし");
    for (i = seen = 0; i < 8 * 3 * 5; i++) seen += ((char *)p->seen)[i] != 0;
    SAY("済んだ会話 %d", seen);
    for (i = k = 0; i < 12; i++) k += p->open[i] != 0;
    for (i = 0; i < 12; i++) BYTES(&p->open[i], 0, 1, "会える場所 %d", i);
}

static void fill(void) {
    char pos[16];
    int i;
    s_n = 0;
    switch (s_page) {
    case P_EVENT:
        ev_look();
        row(R_INT, &s_ev_kind, 0, 1)->names = k_event_kinds; snprintf(s_row[0].label, 72, "種類");
        i = ev_number();
        NUM(&s_ev_file, 0, s_ev_kind ? 7 : (int)(sizeof k_files / sizeof k_files[0]) - 1, "ファイル %s",
            s_ev_kind ? k_who[s_ev_file] : i >= 10 && i <= 15 ? k_who[i - 10] : "");
        NUM(&s_ev_scene, 0, s_ev_count - 1, "場面");
        row(R_GO, 0, 0, 0)->go = ev_go; snprintf(s_row[s_n - 1].label, 72, "この場面へ");
        break;
    case P_FRAM:
        SAY("描画 毎秒 %u", s_rate[0]);
        SAY("表示 毎秒 %u", s_rate[1]);
        SAY("入力 毎秒 %u", s_rate[2]);
        SAY("起動から %u秒", SDL_GetTicks() / 1000);
        SAY("関数の深さ %d", rc_depth);
        break;
    case P_PAGE:
        SAY("文章ファイル %d", g_game.mes_id);
        SAY("文章番号 %d", g_game.mes_item);
        SAY("既読 %s", k_off_on[g_text_seen != 0]);
        SAY("クリック待ち %s", k_off_on[g_talk_wait_at != 0]);
        SAY("背景 %d (種類 %d、時刻 %d)", g_game.view_id, g_game.view_kind, g_game.view_time);
        SAY("キャラクタ %d", g_game.chara);
        SAY("効果 %d", g_game.effect);
        SAY("色 %d", g_game.tint);
        break;
    case P_SYSTEM:
        SAY("進行 %d  結果 %d", g_game.step, g_game.outcome);
        SAY("シナリオ %d  場面 %d", g_game.scene_kind, g_game.scene);
        SAY("位置 %d  スロット %d", g_game.script_pos, g_game.script_slot);
        SAY("呼び出し %d", g_game.stack_n);
        for (i = 0; i < g_game.stack_n && i < 30; i++) SAY("  %d: シナリオ %d  場面 %d  位置 %d", i, g_game.stack_kind[i], g_game.stack_scene[i], g_game.stack_pos[i]);
        SAY("曲 %d  効果音 %d", g_game.music, g_game.sound);
        for (i = 0; i < 20; i++) row(R_INT, &g_system.ends_seen[i], 0, 1)->names = k_off_on, snprintf(s_row[s_n - 1].label, 72, "エンディング %d を見た", i);
        break;
    case P_DATE:
        if (s_day < 0) s_day = g_game.date.today;
        i = g_game.date.today; if (i < 0 || i > 119) i = 0;
        SAY("今日 %d日目 %d月%d日(%s)", i, g_day_month[i], g_day_mday[i], k_wday[g_day_wday[i] % 7]);
        NUM(&s_day, 0, 119, "行き先 %d月%d日(%s)", g_day_month[s_day], g_day_mday[s_day], k_wday[g_day_wday[s_day] % 7]);
        row(R_GO, 0, 0, 0)->go = day_go;  snprintf(s_row[s_n - 1].label, 72, "その日の朝へ");
        row(R_GO, 0, 0, 0)->go = plan_go; snprintf(s_row[s_n - 1].label, 72, "今日の夜、予定を立てなおす");
        break;
    case P_HERO:
        NUM(&g_game.hp, 0, 99, "体力");
        NUM(&g_game.karma, 0, 99, "カルマ");
        NUM(&g_game.lies, 0, 99, "うそ");
        NUM(&g_game.type, 0, 2, "タイプ");
        SAY("星座 %d  血液型 %d", g_game.sign, g_game.blood);
        break;
    case P_TOPIC:
        SAY("選んだ場所 %d (シナリオ %d、場面 %d)", g_game.topic, g_game.topic_kind, g_game.topic_scene);
        for (i = 0; i < 8; i++) NUM(&g_game.exp[i], 0, 99, "%s 経験", k_kinds[i]);
        for (i = 0; i < 8; i++) NUM(&g_game.talks[i], 0, 3, "%s 段階", k_kinds[i]);
        break;
    case P_LOVE:
        for (i = 0; i < 8; i++) NUM(&g_game.people[i].love, 0, 99, "%s", k_who[i]);
        break;
    case P_COMMAND:                         /* what the player told the week's plan */
        for (i = 0; i < 120; i++) {
            snprintf(pos, sizeof pos, "%s", i == g_game.date.today ? "今日" : "");
            NUM(&g_game.plan[i], 0, 48, "%3d日目 %2d月%2d日(%s) %s", i, g_day_month[i], g_day_mday[i], k_wday[g_day_wday[i] % 7], pos);
        }
        break;
    case P_COMMAND2:
        SAY("今日の予定 %d", g_game.today_plan);
        for (i = 1; i < 9; i++) NUM(&g_game.plan_days[i], 0, 120, "予定 %d をした日数", i);
        break;
    case P_YUKI: case P_RINA: case P_HARUKA: case P_MISAKI: case P_MANA: case P_YAYOI:
        person(s_page - P_YUKI);
        flags((s_page - P_YUKI) * 100, (s_page - P_YUKI) * 100 + 100);
        break;
    case P_600: flags(600, 700); break;
    case P_OTHERS:                          /* the last two of the eight, and the flags of the whole game */
        for (i = 6; i < 8; i++) {
            NUM(&g_game.people[i].love, 0, 99, "%s 好感度", k_who[i]);
            row(R_INT, &g_game.people[i].on, 0, 1)->names = k_off_on; snprintf(s_row[s_n - 1].label, 72, "%s 登場している", k_who[i]);
        }
        flags(900, 1000);
        break;
    case P_MEET:
        SAY("今日の相手 %s  場所 %d", g_game.who >= 0 && g_game.who < 8 ? k_who[g_game.who] : "なし", g_game.place);
        for (i = 0; i < 120; i++) {
            row(R_INT, &g_game.meet_day[i], 0, 1)->names = k_off_on;
            snprintf(s_row[s_n - 1].label, 72, "%3d日目 %2d月%2d日(%s) %s", i, g_day_month[i], g_day_mday[i], k_wday[g_day_wday[i] % 7], i == g_game.date.today ? "今日" : "");
        }
        break;
    case P_DEBUG:
        row(R_INT, &dbg_force_skip, 0, 1)->names = k_off_on; snprintf(s_row[s_n - 1].label, 72, "未読も早送り");
        row(R_INT, &s_weather, 0, 3)->names = k_weather;     snprintf(s_row[s_n - 1].label, 72, "天気");
        row(R_GO, 0, 0, 0)->go = weather_go;                 snprintf(s_row[s_n - 1].label, 72, "その天気にする");
        SAY("いまの天気 %s", g_game.weather >= 0 && g_game.weather < 4 ? k_weather[g_game.weather] : "?");
        break;
    }
}

/* ---- input ---- */
void dbg_open(void) {
    s_page = -1; s_note[0] = 0; s_day = -1;
    s_weather = g_game.weather >= 0 && g_game.weather < 4 ? g_game.weather : 0;
}

static void page(int n) { s_page = n; s_cur = s_top = 0; s_note[0] = 0; fill(); while (s_cur < s_n - 1 && s_row[s_cur].kind == R_SHOW) s_cur++; if (s_row[s_cur].kind == R_SHOW) s_cur = 0; }

static void change(int step) {
    Row *r = &s_row[s_cur];
    int v;
    if (s_cur >= s_n || !r->at) return;
    if (r->at == &s_ev_scene) { ev_step(step); return; }
    v = r->kind == R_BYTE ? *(BYTE *)r->at : *(int *)r->at;
    if (r->hi == 1) v = !v;
    else v += step;
    if (v < r->lo) v = r->lo;
    if (v > r->hi) v = r->hi;
    if (r->kind == R_BYTE) *(BYTE *)r->at = (BYTE)v; else *(int *)r->at = v;
}

int dbg_input(int a) {                      /* 0: close */
    if (s_page < 0) {
        int half = P_COUNT / 2;
        switch (a) {
        case DBG_UP: s_list = (s_list + P_COUNT - 1) % P_COUNT; break;
        case DBG_DOWN: s_list = (s_list + 1) % P_COUNT; break;
        case DBG_LEFT: case DBG_RIGHT: s_list = (s_list + half) % P_COUNT; break;
        case DBG_OK: page(s_list); break;
        case DBG_BACK: return 0;
        }
        return 1;
    }
    fill();
    switch (a) {
    case DBG_UP: s_cur = (s_cur + s_n - 1) % s_n; break;
    case DBG_DOWN: s_cur = (s_cur + 1) % s_n; break;
    case DBG_LEFT: change(-1); break;
    case DBG_RIGHT: change(1); break;
    case DBG_LESS: change(-10); break;
    case DBG_MORE: change(10); break;
    case DBG_PREV: s_list = (s_page + P_COUNT - 1) % P_COUNT; page(s_list); break;
    case DBG_NEXT: s_list = (s_page + 1) % P_COUNT; page(s_list); break;
    case DBG_OK:
        if (s_row[s_cur].kind == R_GO) { s_row[s_cur].go(); return 0; }
        if (s_row[s_cur].hi == 1) change(1);
        break;
    case DBG_BACK: s_page = -1; break;
    }
    return 1;
}

/* At the game's poll of the keyboard, where it can be interrupted. */
void dbg_poll(void) {
    rates();
    if (s_weather_go) { s_weather_go = 0; set_weather(s_weather); }
    if (s_ready) {
        int i;
        s_ready = 0;
        for (i = rc_depth < RC_DEPTH ? rc_depth : RC_DEPTH; i-- > 0; ) if (rc_stack[i] == (void *)main_run) break;
        if (i < 0) return;
        rc_depth = i + 1;
        longjmp(w32_restart, 1);
    }
}

/* ---- drawing ---- */
#define SHOWN 17
static int put(uint32_t *p, int x, int y, const char *s, uint32_t col) {
    char t[160];
    wa_text_from_utf8(t, sizeof t, s);
    return wa_text_draw(p, 640, 480, x, y, t, -1, 16, 16, col, 0);
}

void dbg_draw(uint32_t *p, void (*rect)(uint32_t *, int, int, int, int, uint32_t, int)) {
    char t[80];
    int i;
    if (s_page < 0) {
        put(p, 40, 36, "ﾃﾞﾊﾞｯｸﾞｳｨﾝﾄﾞｳ", 0xff66ddffu);
        for (i = 0; i < P_COUNT; i++) {
            int x = 60 + i / (P_COUNT / 2) * 280, y = 76 + i % (P_COUNT / 2) * 32;
            if (i == s_list) rect(p, x - 14, y - 5, x + 236, y + 21, 0x225588, 220);
            put(p, x, y, k_pages[i], i == s_list ? 0xffffffffu : 0xffaaaaaau);
        }
        put(p, 40, 428, "決定: 開く   取消: 閉じる", 0xff88aabbu);
        return;
    }
    fill();
    if (s_cur >= s_n) s_cur = s_n ? s_n - 1 : 0;
    if (s_cur < s_top) s_top = s_cur;
    if (s_cur >= s_top + SHOWN) s_top = s_cur - SHOWN + 1;
    if (s_top > 0 && s_n - s_top < SHOWN) s_top = s_n > SHOWN ? s_n - SHOWN : 0;
    snprintf(t, sizeof t, "%s  (%d/%d)", k_pages[s_page], s_page + 1, P_COUNT);
    put(p, 40, 36, t, 0xff66ddffu);
    for (i = s_top; i < s_n && i < s_top + SHOWN; i++) {
        Row *r = &s_row[i];
        int y = 66 + (i - s_top) * 21, on = i == s_cur, v;
        uint32_t col = on ? 0xffffffffu : r->kind == R_SHOW ? 0xff99ccaau : 0xffaaaaaau;
        if (on) rect(p, 34, y - 2, 606, y + 19, 0x225588, 220);
        put(p, 44, y, r->label, col);
        if (r->kind == R_GO) put(p, 440, y, "[実行]", col);
        if (r->kind == R_INT || r->kind == R_BYTE) {
            v = r->kind == R_BYTE ? *(BYTE *)r->at : *(int *)r->at;
            if (r->names && v >= r->lo && v <= r->hi) snprintf(t, sizeof t, "< %s >", r->names[v]);
            else snprintf(t, sizeof t, "< %d >", r->at == &s_ev_file ? ev_number() : v);
            put(p, 440, y, t, col);
        }
    }
#ifdef __SWITCH__
    put(p, 40, 430, "左右: ±1  X/Y: ±10  L/R: ページ  A: 決定  B: 戻る", 0xff88aabbu);
#else
    put(p, 40, 430, "左右: ±1  -/=: ±10  PgUp/PgDn: ページ  Esc: 戻る", 0xff88aabbu);
#endif
}
