#include "x86_logic.h"
#include "x86_rt.h"
#include "game_state.h"
#include "scan.h"
#include "exe_data.h"
#include "script.h"
#include "wa.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

uint32_t eax, ecx, edx, ebx, esp, ebp, esi, edi;
uint32_t x86_exit;
int zf, sf, cf, of;

/* Emulated stack lives at a fake address range well away from real data. */
#define STK_TOP  0x00200000u
#define STK_SIZE 0x10000u
static uint8_t g_stack[STK_SIZE];

/* Scratch RAM for globals outside the save block (work arrays, UI tables):
 * 4 KiB pages made on first write, starting as the exe's initial contents. */
#define SH_PAGES 64
static uint32_t g_sh_page[SH_PAGES];
static uint8_t *g_sh_mem[SH_PAGES];
static int      g_sh_n = 0;


/* The running .eve file is mapped here while a lifted opcode handler runs. */
#define EVE_VA 0x30000000u
static const uint8_t *g_eve_map = NULL;
static size_t         g_eve_len = 0;

/* A 640x480 8-bit picture of the port mapped where the exe keeps a DIB surface
 * (bottom-up rows), so lifted drawing code (0x4156a0 wipes) draws into it. */
static uint8_t *g_surf[2];
static int g_surf_w, g_surf_h;
void wa_x86_map_surface(int i, uint8_t *buf, int w, int h) {
    if (i < 0 || i > 1) return;
    g_surf[i] = buf; g_surf_w = w; g_surf_h = h;
}
/* Read-only buffers of the port (pictures being drawn) mapped at WA_X86_BLOB_VA
 * + slot * WA_X86_BLOB_SLOT. */
#define BLOB_SLOTS 4
static const uint8_t *g_blob[BLOB_SLOTS];
static size_t g_blob_len[BLOB_SLOTS];
void wa_x86_map_blob_at(int slot, const uint8_t *buf, size_t len) {
    if (slot < 0 || slot >= BLOB_SLOTS) return;
    if (len > WA_X86_BLOB_SLOT) len = WA_X86_BLOB_SLOT;
    g_blob[slot] = buf;
    g_blob_len[slot] = buf ? len : 0;
}
void wa_x86_map_blob(const uint8_t *buf, size_t len) { wa_x86_map_blob_at(0, buf, len); }
static int blob_rd(uint32_t a, uint8_t *v) {
    if (a < WA_X86_BLOB_VA || a >= WA_X86_BLOB_VA + BLOB_SLOTS * WA_X86_BLOB_SLOT) return 0;
    uint32_t o = a - WA_X86_BLOB_VA, k = o / WA_X86_BLOB_SLOT;
    o %= WA_X86_BLOB_SLOT;
    *v = (g_blob[k] && o < g_blob_len[k]) ? g_blob[k][o] : 0;
    return 1;
}

static uint8_t *surf_at(uint32_t a) {
    for (int i = 0; i < 2; i++) {
        uint32_t base = WA_X86_SURF_VA + (uint32_t)i * 0x00100000u;
        if (g_surf[i] && a >= base && a < base + (uint32_t)(g_surf_w * g_surf_h)) {
            uint32_t o = a - base, y = o / (uint32_t)g_surf_w, x = o % (uint32_t)g_surf_w;
            return &g_surf[i][((uint32_t)g_surf_h - 1u - y) * (uint32_t)g_surf_w + x];
        }
    }
    return NULL;
}

/* The exe's own random numbers (0x436f30), not the C library's. The state is
 * [0x4662c0]; mode 2 (every call in the game) steps it: x >>= (x odd ? 1 : 2)
 * (arithmetic), x *= 33. Modes 0 and 1 (once each at start-up, 0x438364) seed
 * it from the local time (0x437e30 stores hour, minute, second and ms at
 * 0x467ad0, 0x465eb8, 0x467ad4, 0x4666c8). A zero state is reseeded. */
#define VA_RND   0x4662c0u
#define VA_HOUR  0x467ad0u
#define VA_MIN   0x465eb8u
#define VA_SEC   0x467ad4u
#define VA_MS    0x4666c8u

static int      g_rand_fake;       /* scans: a fixed "time" from the seed */
static uint32_t g_rand_fake_seed;

static void rand_time(void) {
    int32_t h, m, sec, ms;
    if (g_rand_fake) {
        uint32_t v = g_rand_fake_seed;
        ms = (int32_t)(v % 1000u); v /= 1000u;
        sec = (int32_t)(v % 60u); v /= 60u;
        m = (int32_t)(v % 60u); v /= 60u;
        h = (int32_t)(v % 24u);
    } else {
        time_t t = time(NULL);
        struct tm *lt = localtime(&t);
        h = lt ? lt->tm_hour : 0; m = lt ? lt->tm_min : 0; sec = lt ? lt->tm_sec : 0;
        ms = (int32_t)(wa_ticks_ms() % 1000u);
    }
    wa_x86_wr(VA_HOUR, 4, (uint32_t)h);
    wa_x86_wr(VA_MIN, 4, (uint32_t)m);
    wa_x86_wr(VA_SEC, 4, (uint32_t)sec);
    wa_x86_wr(VA_MS, 4, (uint32_t)ms);
}

uint32_t wa_exe_rand(uint32_t mode) {
    int32_t x = (int32_t)wa_x86_rd(VA_RND, 4);
    if (mode == 2) {
        x = (x & 1) ? (x >> 1) : (x >> 2);
        x = (int32_t)((uint32_t)x * 33u);
    } else {
        rand_time();
        uint32_t ms = wa_x86_rd(VA_MS, 4), sec = wa_x86_rd(VA_SEC, 4);
        uint32_t mi = wa_x86_rd(VA_MIN, 4), h = wa_x86_rd(VA_HOUR, 4);
        if (mode == 0) x = (int32_t)(ms % 33u + ms + sec + mi + h);
        if (mode == 1) {   /* 0x436fe2 */
            uint32_t c = sec + mi + h, d = ms % 33u, a;
            a = (c + (uint32_t)x) ^ c;
            c <<= 8; d += sec + mi;
            a += d; a += c;
            d <<= 8; a ^= c; a += d;
            c <<= 8; a += c;
            d <<= 8; a ^= c; a += d;
            c <<= 8; d <<= 8;
            x = (int32_t)(((c + a) ^ c) + d);
        }
    }
    if (x == 0)
        x = (int32_t)((wa_x86_rd(VA_SEC, 4) + wa_x86_rd(VA_MIN, 4) + wa_x86_rd(VA_HOUR, 4) + 0x186eu) * 33u);
    wa_x86_wr(VA_RND, 4, (uint32_t)x);
    return (uint32_t)x;
}

/* start-up (0x438364): rand(0), rand(1); a seed fixes the "time" (scans) */
void wa_x86_srand(uint32_t seed) {
    g_rand_fake = 1;
    g_rand_fake_seed = seed;
    wa_exe_rand(0);
    wa_exe_rand(1);
}

void wa_x86_srand_clock(void) {
    g_rand_fake = 0;
    wa_exe_rand(0);
    wa_exe_rand(1);
}

void x86_memcpy(void) {
    uint32_t dst = wa_x86_rd(esp + 4, 4), src = wa_x86_rd(esp + 8, 4), n = wa_x86_rd(esp + 12, 4);
    for (uint32_t i = 0; i < n; i++) wa_x86_wr(dst + i, 1, wa_x86_rd(src + i, 1));
    eax = dst;
}

void x86_strcpy(void) {
    uint32_t dst = wa_x86_rd(esp + 4, 4), src = wa_x86_rd(esp + 8, 4);
    for (uint32_t i = 0; i < 4096; i++) {
        uint32_t ch = wa_x86_rd(src + i, 1);
        wa_x86_wr(dst + i, 1, ch);
        if (!ch) break;
    }
    eax = dst;
}

void x86_bridge_choice_text(void) {
    int32_t  idx = (int32_t)wa_x86_rd(esp + 4, 4);
    uint32_t src = wa_x86_rd(esp + 8, 4);
    char buf[128];
    size_t n = 0;
    while (src && n + 1 < sizeof(buf)) {
        uint32_t ch = wa_x86_rd(src + (uint32_t)n, 1);
        if (!ch) break;
        buf[n++] = (char)ch;
    }
    buf[n] = '\0';
    wa_script_set_choice(idx, buf);
}

void x86_bridge_choice_run(void) {
    int r = wa_script_run_pending_choice();
    eax = (uint32_t)(r < 0 ? 0 : r);
}

void x86_tick_store(void) {
    wa_x86_wr(wa_x86_rd(esp + 4, 4), 4, wa_ticks_ms());
}

void x86_tick_wait(void) {
    uint32_t ms = wa_x86_rd(esp + 4, 4), t0 = wa_x86_rd(esp + 8, 4), now = wa_ticks_ms();
    uint32_t end = t0 + ms;
    if (!ms || now >= end) { eax = 0; return; }   /* unsigned, as 0x437ed0 compares */
    eax = (end - now) <= 1000000u ? 1u : 0u;
}

void x86_bad(uint32_t where) {
    fprintf(stderr, "[x86] unsupported path at 0x%x\n", (unsigned)where);
    wa_scan_note("x86-bad", "unsupported path");
}

static uint8_t *shadow_find(uint32_t a) {
    uint32_t pg = a >> 12;
    for (int i = 0; i < g_sh_n; i++) if (g_sh_page[i] == pg) return g_sh_mem[i] + (a & 0xfffu);
    return NULL;
}

static uint8_t rd8_init(uint32_t a) {
    for (const X86Static *s = k_x86_static; s->size; s++)
        if (a >= s->va && a < s->va + s->size) return s->data[a - s->va];
    const uint8_t *p = exe_data_ptr(a, 1);   /* initialized .data of the user's exe */
    return p ? *p : 0;
}

static uint8_t rd8(uint32_t a) {
    if (a >= STK_TOP - STK_SIZE && a < STK_TOP) return g_stack[a - (STK_TOP - STK_SIZE)];
    if (a >= WA_X86_SURF_VA && a < WA_X86_SURF_VA + 0x00200000u) { uint8_t *s = surf_at(a); return s ? *s : 0; }
    uint8_t bv;
    if (blob_rd(a, &bv)) return bv;
    if (g_eve_map && a >= EVE_VA && a < EVE_VA + g_eve_len) return g_eve_map[a - EVE_VA];
    if (a >= WA_X86_SAVE_VA && a < WA_X86_SAVE_VA + WA_SAV_SLOT_SIZE)
        return g_wa_state.raw[a - WA_X86_SAVE_VA];
    const uint8_t *m = shadow_find(a);
    return m ? *m : rd8_init(a);
}

static void wr8(uint32_t a, uint8_t v) {
    if (a >= STK_TOP - STK_SIZE && a < STK_TOP) { g_stack[a - (STK_TOP - STK_SIZE)] = v; return; }
    if (a >= WA_X86_SURF_VA && a < WA_X86_SURF_VA + 0x00200000u) { uint8_t *s = surf_at(a); if (s) *s = v; return; }
    if (a >= WA_X86_SAVE_VA && a < WA_X86_SAVE_VA + WA_SAV_SLOT_SIZE) {
        g_wa_state.raw[a - WA_X86_SAVE_VA] = v;
        return;
    }
    uint8_t *m = shadow_find(a);
    if (!m) {
        if (g_sh_n >= SH_PAGES) { x86_bad(a); return; }
        uint8_t *pg = (uint8_t *)malloc(4096);
        if (!pg) return;
        uint32_t base = a & ~0xfffu;
        for (uint32_t k = 0; k < 4096; k++) pg[k] = rd8_init(base + k);
        g_sh_page[g_sh_n] = a >> 12;
        g_sh_mem[g_sh_n++] = pg;
        m = pg + (a & 0xfffu);
    }
    *m = v;
}

uint32_t wa_x86_rd(uint32_t va, int size) {
    uint32_t v = 0;
    for (int i = 0; i < size; i++) v |= (uint32_t)rd8(va + (uint32_t)i) << (8 * i);
    return v;
}

void wa_x86_wr(uint32_t va, int size, uint32_t v) {
    for (int i = 0; i < size; i++) wr8(va + (uint32_t)i, (uint8_t)(v >> (8 * i)));
}

int32_t wa_x86_call(uint32_t fn, int nargs, ...) {
    int32_t args[16] = {0};
    if (g_wa_exe_version != WA_VER_201) {   /* lifted addresses are Ver.2.01 only */
        wa_scan_note("x86-bad", "exe not Ver.2.01");
        return 0;
    }
    va_list ap;
    va_start(ap, nargs);
    for (int i = 0; i < nargs && i < 16; i++) args[i] = va_arg(ap, int32_t);
    va_end(ap);

    wa_state_sync_to_raw();
    esp = STK_TOP - 16;
    for (int i = nargs - 1; i >= 0; i--) PUSH((uint32_t)args[i]);
    esp -= 4;                      /* return address slot */
    x86_dispatch(fn);              /* ret pops it */
    esp += (uint32_t)nargs * 4u;   /* cdecl: caller pops */
    wa_state_sync_from_raw();
    return (int32_t)eax;
}

/* Handler entry of each lifted opcode: byte table 0x40b804 -> jump table 0x40b6b4. */
extern const struct X86EveOp { uint16_t op; uint32_t entry; } k_x86_eve_ops[];

int wa_x86_eve_op(uint32_t op, const uint8_t *buf, size_t size, size_t blk_base, size_t *cur_ip) {
    uint32_t entry = 0;
    for (int i = 0; k_x86_eve_ops[i].entry; i++)
        if (k_x86_eve_ops[i].op == op) { entry = k_x86_eve_ops[i].entry; break; }
    if (!entry || g_wa_exe_version != WA_VER_201) return -1;

    wa_state_sync_to_raw();
    g_eve_map = buf;
    g_eve_len = size;
    /* registers as the dispatcher leaves them at 0x409c1e */
    eax = EVE_VA + (uint32_t)*cur_ip;
    wa_x86_wr(0x451278u, 4, eax);                              /* IP */
    wa_x86_wr(0x451274u, 4, EVE_VA + (uint32_t)blk_base);      /* block base */
    edx = wa_x86_rd(0x47198cu, 4);
    edi = wa_x86_rd(0x471e28u, 4);
    ebx = 4;
    ebp = op - 0x1aeu;
    ecx = 0;
    esi = 0;
    esp = STK_TOP - 0x200;
    for (uint32_t k = 0; k < 0x40; k += 4) wa_x86_wr(esp + k, 4, 0);  /* dispatcher locals */
    x86_exit = 0;
    x86_dispatch(entry);
    uint32_t ip = (x86_exit == 0x409018u) ? eax : wa_x86_rd(0x451278u, 4);
    int stop = (x86_exit == 0x40b498u) || wa_x86_rd(esp + 0x10, 4) != 0;
    g_eve_map = NULL;
    wa_state_sync_from_raw();
    if (ip >= EVE_VA && ip <= EVE_VA + size) *cur_ip = ip - EVE_VA;
    else { x86_bad(op); stop = 1; }
    return stop;
}

/* Dev: write the save block and every scratch page as (va, size, bytes) records. */
int wa_x86_dump_mem(const char *path) {
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    wa_state_sync_to_raw();
    uint32_t va = WA_X86_SAVE_VA, sz = WA_SAV_SLOT_SIZE;
    fwrite(&va, 4, 1, f); fwrite(&sz, 4, 1, f); fwrite(g_wa_state.raw, 1, sz, f);
    va = 0xffff0000u; sz = 4;   /* rand state [0x4662c0] */
    uint32_t rs = wa_x86_rd(VA_RND, 4);
    fwrite(&va, 4, 1, f); fwrite(&sz, 4, 1, f); fwrite(&rs, 4, 1, f);
    for (int i = 0; i < g_sh_n; i++) {
        va = g_sh_page[i] << 12; sz = 4096;
        fwrite(&va, 4, 1, f); fwrite(&sz, 4, 1, f); fwrite(g_sh_mem[i], 1, sz, f);
    }
    fclose(f);
    return 0;
}

/* Dev: load a wa_x86_dump_mem() file, run `fn`, dump the result (differential tests). */
int wa_x86_load_mem(const char *in) {
    FILE *f = fopen(in, "rb");
    if (!f) return -1;
    uint32_t va, sz;
    while (fread(&va, 4, 1, f) == 1 && fread(&sz, 4, 1, f) == 1) {
        uint8_t *b = (uint8_t *)malloc(sz);
        if (!b || fread(b, 1, sz, f) != sz) { free(b); break; }
        if (va == 0xffff0000u && sz == 4) { uint32_t rs; memcpy(&rs, b, 4); wa_x86_wr(VA_RND, 4, rs); }
        else if (va == WA_X86_SAVE_VA) { memcpy(g_wa_state.raw, b, sz); wa_state_sync_from_raw(); }
        else for (uint32_t k = 0; k < sz; k++) {
            uint32_t a = va + k;   /* the save block record is authoritative */
            if (a >= WA_X86_SAVE_VA && a < WA_X86_SAVE_VA + WA_SAV_SLOT_SIZE) continue;
            wr8(a, b[k]);
        }
        free(b);
    }
    fclose(f);
    return 0;
}

int wa_x86_selftest(const char *in, const char *out, uint32_t fn, int nargs, const int32_t *args) {
    if (wa_x86_load_mem(in) != 0) return -1;
    int32_t r = wa_x86_call(fn, nargs, nargs > 0 ? args[0] : 0, nargs > 1 ? args[1] : 0,
                            nargs > 2 ? args[2] : 0, nargs > 3 ? args[3] : 0, nargs > 4 ? args[4] : 0);
    printf("eax %d\n", (int)r);
    return wa_x86_dump_mem(out);
}
