#include "x86_logic.h"
#include "x86_rt.h"
#include "game_state.h"
#include "scan.h"
#include "exe_data.h"

#include <stdarg.h>
#include <string.h>

uint32_t eax, ecx, edx, ebx, esp, ebp, esi, edi;
int zf, sf, cf, of;

/* Emulated stack lives at a fake address range well away from real data. */
#define STK_TOP  0x00200000u
#define STK_SIZE 0x10000u
static uint8_t g_stack[STK_SIZE];

/* Sparse scratch RAM for globals outside the save block (temporary work arrays). */
#define SHADOW_MAX 4096
static uint32_t g_sh_addr[SHADOW_MAX];
static uint8_t  g_sh_val[SHADOW_MAX];
static int      g_sh_n = 0;

static uint32_t g_rand_seed = 1;

uint32_t msvc_rand(void) {
    g_rand_seed = g_rand_seed * 214013u + 2531011u;
    return (g_rand_seed >> 16) & 0x7fffu;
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

void x86_bad(uint32_t where) {
    fprintf(stderr, "[x86] unsupported path at 0x%x\n", (unsigned)where);
    wa_scan_note("x86-bad", "unsupported path");
}

static int shadow_find(uint32_t a) {
    for (int i = 0; i < g_sh_n; i++) if (g_sh_addr[i] == a) return i;
    return -1;
}

static uint8_t rd8(uint32_t a) {
    if (a >= STK_TOP - STK_SIZE && a < STK_TOP) return g_stack[a - (STK_TOP - STK_SIZE)];
    if (a >= WA_X86_SAVE_VA && a < WA_X86_SAVE_VA + WA_SAV_SLOT_SIZE)
        return g_wa_state.raw[a - WA_X86_SAVE_VA];
    int i = shadow_find(a);
    if (i >= 0) return g_sh_val[i];
    for (const X86Static *s = k_x86_static; s->size; s++)
        if (a >= s->va && a < s->va + s->size) return s->data[a - s->va];
    const uint8_t *p = exe_data_ptr(a, 1);   /* initialized .data of the user's exe */
    return p ? *p : 0;
}

static void wr8(uint32_t a, uint8_t v) {
    if (a >= STK_TOP - STK_SIZE && a < STK_TOP) { g_stack[a - (STK_TOP - STK_SIZE)] = v; return; }
    if (a >= WA_X86_SAVE_VA && a < WA_X86_SAVE_VA + WA_SAV_SLOT_SIZE) {
        g_wa_state.raw[a - WA_X86_SAVE_VA] = v;
        return;
    }
    int i = shadow_find(a);
    if (i < 0) {
        if (g_sh_n >= SHADOW_MAX) return;
        i = g_sh_n++;
        g_sh_addr[i] = a;
    }
    g_sh_val[i] = v;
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
    int32_t args[8] = {0};
    if (g_wa_exe_version != WA_VER_201) {   /* lifted addresses are Ver.2.01 only */
        wa_scan_note("x86-bad", "exe not Ver.2.01");
        return 0;
    }
    va_list ap;
    va_start(ap, nargs);
    for (int i = 0; i < nargs && i < 8; i++) args[i] = va_arg(ap, int32_t);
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
