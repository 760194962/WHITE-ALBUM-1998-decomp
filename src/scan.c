#include "scan.h"
#include "game_state.h"

#include <stdlib.h>
#include <string.h>

int g_wa_scan = 0;
int g_wa_scan_policy = 0;
int g_wa_scan_skip_mes = 0;

typedef struct {
    char kind[24];
    char key[40];
    int  count;
    int  eve_id, eve_blk, mes_id, mes_blk;   /* first place it was hit */
} ScanHit;

#define SCAN_MAX 4096
static ScanHit  g_hits[SCAN_MAX];
static int      g_nhits = 0;
static uint32_t g_rng = 0x1998u;
static int      g_budget = 0;

void wa_scan_note(const char *kind, const char *key) {
    if (!g_wa_scan) return;
    for (int i = 0; i < g_nhits; i++) {
        if (strcmp(g_hits[i].kind, kind) == 0 && strcmp(g_hits[i].key, key) == 0) {
            g_hits[i].count++;
            return;
        }
    }
    if (g_nhits >= SCAN_MAX) return;
    ScanHit *h = &g_hits[g_nhits++];
    snprintf(h->kind, sizeof(h->kind), "%s", kind);
    snprintf(h->key, sizeof(h->key), "%s", key);
    h->count   = 1;
    h->eve_id  = g_wa_state.eve_id;
    h->eve_blk = g_wa_state.eve_blk;
    h->mes_id  = g_wa_state.cur_mes;
    h->mes_blk = g_wa_state.cur_block;
}

int wa_scan_pick_choice(int count) {
    if (count <= 0) return 0;
    if (g_wa_scan_policy >= 0) return g_wa_scan_policy < count ? g_wa_scan_policy : count - 1;
    g_rng = g_rng * 1103515245u + 12345u;
    return (int)((g_rng >> 16) % (uint32_t)count);
}

void wa_scan_reset(void) {
    g_nhits = 0;
    g_rng = 0x1998u;
    const char *seed = getenv("WA_SCAN_SEED");   /* random policy (-1): vary the walk */
    if (seed) g_rng ^= (uint32_t)strtoul(seed, NULL, 0) * 2654435761u;
}

void wa_scan_begin_entry(int budget) { g_budget = budget; }

int wa_scan_tick(void) {
    if (!g_wa_scan) return 0;
    if (g_budget <= 0) return 1;
    g_budget--;
    return 0;
}

static int cmp_hit(const void *a, const void *b) {
    const ScanHit *x = (const ScanHit *)a, *y = (const ScanHit *)b;
    int k = strcmp(x->kind, y->kind);
    if (k) return k;
    return y->count - x->count;
}

void wa_scan_report(FILE *fp) {
    qsort(g_hits, (size_t)g_nhits, sizeof(g_hits[0]), cmp_hit);
    fprintf(fp, "kind\tkey\tcount\tfirst_eve\tfirst_blk\tfirst_mes\tfirst_mes_blk\n");
    for (int i = 0; i < g_nhits; i++) {
        const ScanHit *h = &g_hits[i];
        fprintf(fp, "%s\t%s\t%d\t%d\t%d\t%d\t%d\n", h->kind, h->key, h->count,
                h->eve_id, h->eve_blk, h->mes_id, h->mes_blk);
    }
}

/* {opcode, operand dwords}, derived by emulating the WhiteAlb.exe v2.01 dispatcher
 * (tools/re/opemu.py -> tools/re/eve_ops.json). Opcodes not listed are no-ops there. */
static const struct { unsigned short op; unsigned char n; } k_ops[] = {
    {0x0, 0}, {0x1, 1}, {0x2, 1}, {0x3, 1}, {0x4, 1}, {0x5, 1}, {0x6, 0}, {0x7, 1},
    {0x8, 2}, {0x9, 2}, {0xa, 4}, {0xb, 4}, {0xc, 1}, {0xd, 1}, {0xe, 0}, {0x15, 1},
    {0x16, 2}, {0x17, 1}, {0x18, 2}, {0x19, 1}, {0x1a, 2}, {0x1b, 2}, {0x1c, 1}, {0x32, 1},
    {0x33, 1}, {0x37, 0}, {0x38, 0}, {0x3d, 1}, {0x3e, 1}, {0x46, 1}, {0x47, 2}, {0x48, 3},
    {0x49, 2}, {0x50, 1}, {0x51, 2}, {0x52, 3}, {0x53, 2}, {0x54, 0}, {0x64, 3}, {0x96, 0},
    {0xc8, 0}, {0x12c, 2}, {0x12d, 1}, {0x12e, 1}, {0x12f, 1}, {0x130, 1}, {0x131, 2}, {0x132, 2},
    {0x133, 3}, {0x134, 3}, {0x135, 3}, {0x136, 3}, {0x137, 3}, {0x138, 3}, {0x139, 2}, {0x13a, 2},
    {0x13b, 3}, {0x13c, 3}, {0x13d, 3}, {0x13e, 3}, {0x13f, 3}, {0x140, 3}, {0x141, 2}, {0x142, 2},
    {0x143, 1}, {0x144, 0}, {0x15e, 0}, {0x15f, 0}, {0x160, 0}, {0x161, 0}, {0x162, 0}, {0x163, 0},
    {0x164, 0}, {0x165, 0}, {0x166, 0}, {0x167, 0}, {0x190, 1}, {0x191, 1}, {0x192, 1}, {0x19a, 2},
    {0x19b, 2}, {0x1a4, 2}, {0x1ae, 0}, {0x1af, 0}, {0x1b0, 0}, {0x1b3, 1}, {0x1b4, 1}, {0x1b5, 1},
    {0x1b6, 1}, {0x1b7, 1}, {0x1b8, 2}, {0x1b9, 5}, {0x1ba, 5}, {0x1bb, 5}, {0x1bc, 5}, {0x1bd, 0},
    {0x1be, 0}, {0x1c2, 3}, {0x1c3, 3}, {0x1c4, 3}, {0x1c5, 3}, {0x1c6, 3}, {0x1c7, 3}, {0x1c8, 3},
    {0x1c9, 3}, {0x1ca, 3}, {0x1cb, 3}, {0x1cc, 3}, {0x1cd, 3}, {0x1ce, 2}, {0x1cf, 2}, {0x1d0, 2},
    {0x1d1, 3}, {0x1d2, 2}, {0x1d3, 2}, {0x1d4, 3}, {0x1d5, 3}, {0x1ea, 3}, {0x1eb, 3}, {0x1ec, 3},
    {0x1ed, 3}, {0x1ee, 3}, {0x1ef, 3}, {0x1f0, 3}, {0x1f1, 3}, {0x1f4, 2}, {0x1f5, -1}, {0x1fe, 0},
    {0x1ff, 0}, {0x208, 0}, {0x209, 1}, {0x212, 4}, {0x213, 4}, {0x214, 4}, {0x215, 4}, {0x216, 1},
    {0x217, 3}, {0x218, 3}, {0x219, 2}, {0x21a, 2}, {0x21b, 1}, {0x258, 5}, {0x259, 4}, {0x25a, 4},
    {0x25b, 4}, {0x25c, 4}, {0x25d, 5}, {0x25e, 5}, {0x25f, 6}, {0x260, 6}, {0x261, 6}, {0x262, 6},
    {0x263, 6}, {0x264, 6}, {0x265, 5}, {0x266, 5}, {0x267, 6}, {0x268, 6}, {0x269, 6}, {0x26a, 6},
    {0x26b, 6}, {0x26c, 6}, {0x26d, 5}, {0x26e, 5}, {0x26f, 4}, {0x384, 0}, {0x385, 1}, {0x386, 0},
    {0x3e9, 1}, {0x3ea, 1}, {0x3eb, 1}, {0x3ec, 1}, {0x7d0, 0}, {0x7d1, 0}, {0x7d2, 0}, {0x7d3, 0},
    {0x7d4, 0}, {0x7d5, 0}, {0x7d6, 0}, {0x7d7, 0}, {0x7d8, 0}, {0x7d9, 0}, {0x7da, 0},
};

int wa_eve_op_args(unsigned op) {
    for (size_t i = 0; i < sizeof(k_ops) / sizeof(k_ops[0]); i++)
        if (k_ops[i].op == op) return k_ops[i].n;
    return -1;
}

/* ---- Route file (WA_SCAN_ROUTE=<file>, Shift-JIS text) to follow a walkthrough:
 *   heroine <n>          map: go where heroine n is (0 由綺 1 理奈 2 はるか 3 美咲 4 マナ 5 弥生)
 *   week <t0> .. <t6>    schedule day type per weekday slot (Mon..Sun), -1 = any
 *   day <n> <t>          day type for game day n (day 1 = 11/1)
 *   choice <text>        prefer the choice whose text is (or contains) this
 */
#define ROUTE_MAX_CHOICES 128
static int  g_route_loaded = 0;
static int  g_route_heroine = -1;
static int  g_route_week[7] = { -1, -1, -1, -1, -1, -1, -1 };
static int  g_route_day[200];
static char g_route_choice[ROUTE_MAX_CHOICES][64];
static int  g_route_nchoice = 0;
static unsigned char g_route_used[ROUTE_MAX_CHOICES];   /* a used line yields to unused ones */
static int  g_route_topic[8][9];      /* per heroine: preferred topics, -1 ends; [7] any */

static void route_load(void) {
    if (g_route_loaded) return;
    g_route_loaded = 1;
    for (int i = 0; i < 200; i++) g_route_day[i] = -1;
    for (int i = 0; i < 8; i++) g_route_topic[i][0] = -1;
    const char *path = getenv("WA_SCAN_ROUTE");
    if (!path) return;
    FILE *fp = fopen(path, "rb");
    if (!fp) return;
    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\r\n")] = '\0';
        int a, b, w[7];
        if (sscanf(line, "heroine %d", &a) == 1) g_route_heroine = a;
        else if (sscanf(line, "week %d %d %d %d %d %d %d", &w[0], &w[1], &w[2], &w[3], &w[4], &w[5], &w[6]) == 7)
            memcpy(g_route_week, w, sizeof(w));
        else if (sscanf(line, "day %d %d", &a, &b) == 2 && a >= 0 && a < 200) g_route_day[a] = b;
        else if (!strncmp(line, "topic ", 6)) {
            int t[9], k = sscanf(line + 6, "%d %d %d %d %d %d %d %d %d",
                                 &t[0], &t[1], &t[2], &t[3], &t[4], &t[5], &t[6], &t[7], &t[8]);
            if (k >= 2) {
                int h = t[0] < 0 || t[0] > 6 ? 7 : t[0];
                for (int j = 1; j < k; j++) g_route_topic[h][j - 1] = t[j];
                g_route_topic[h][k - 1] = -1;
            }
        }
        else if (!strncmp(line, "choice ", 7) && g_route_nchoice < ROUTE_MAX_CHOICES)
            snprintf(g_route_choice[g_route_nchoice++], 64, "%s", line + 7);
    }
    fclose(fp);
}

int wa_scan_route_heroine(void) { route_load(); return g_route_heroine; }

int wa_scan_route_topic(int heroine, unsigned open_mask) {
    route_load();
    const int *lists[2] = { heroine >= 0 && heroine < 7 ? g_route_topic[heroine] : NULL, g_route_topic[7] };
    for (int l = 0; l < 2; l++) {
        if (!lists[l]) continue;
        for (int j = 0; j < 8 && lists[l][j] >= 0; j++)
            if (lists[l][j] < 8 && (open_mask >> lists[l][j] & 1u)) return lists[l][j];
    }
    return -1;
}

int wa_scan_route_day_type(int day, int pos) {
    route_load();
    if (day >= 0 && day < 200 && g_route_day[day] >= 0) return g_route_day[day];
    return pos >= 0 && pos < 7 ? g_route_week[pos] : -1;
}

/* Strip the menu number, the 「」 brackets and the spaces a choice text carries. */
static void choice_core(const char *s, char *out, size_t n) {
    size_t k = 0;
    const unsigned char *p = (const unsigned char *)s;
    while (*p == ' ') p++;
    /* the menu number: a full-width digit and "．" */
    if (p[0] == 0x82 && p[1] >= 0x4f && p[1] <= 0x58 && p[2] == 0x81 && p[3] == 0x44) p += 4;
    for (; *p && k + 2 < n;) {
        if (p[0] == 0x81 && (p[1] == 0x75 || p[1] == 0x76 || p[1] == 0x40)) { p += 2; continue; }
        if (*p == ' ' || *p < 0x20) { p++; continue; }
        if ((*p >= 0x81 && *p <= 0x9f) || (*p >= 0xe0 && *p <= 0xfc)) {
            if (!p[1]) break;
            out[k++] = (char)p[0]; out[k++] = (char)p[1]; p += 2;
        } else out[k++] = (char)*p++;
    }
    out[k] = '\0';
}

int wa_scan_pick_choice_text(int count, const char *const *texts) {
    route_load();
    int best = -1, best_r = -1, best_score = 1 << 30;
    for (int i = 0; i < count; i++) {
        char core[160];
        choice_core(texts[i], core, sizeof(core));
        for (int r = 0; r < g_route_nchoice; r++) {
            int score;
            if (!strcmp(core, g_route_choice[r])) score = r;
            else if (strlen(g_route_choice[r]) >= 6 && strstr(core, g_route_choice[r])) score = 1000 + r;
            else continue;
            if (g_route_used[r]) score += 2000;
            if (score < best_score) { best_score = score; best = i; best_r = r; }
        }
    }
    if (best >= 0) { g_route_used[best_r] = 1; return best; }
    return wa_scan_pick_choice(count);
}
