/* Runtime of src/recomp/wa_exe.c, the whole of WhiteAlb.exe Ver.2.01 lifted
 * instruction by instruction (tools/re/recomp.sh). The program runs on an
 * emulated 32-bit address space:
 *   0x00100000 .. 0x00200000  stack
 *   0x00400000 .. image end   the PE image, loaded at run time from the user's
 *                             own WhiteAlb.exe (nothing of it is in the repo)
 *   0x10000000 .. +HEAP       heap (VirtualAlloc / HeapAlloc / GlobalAlloc)
 * Calls through the import table go to src/recomp/win32.c. */
#ifndef WA_RECOMP_RT_H
#define WA_RECOMP_RT_H
#include <stdint.h>
#include <string.h>

extern uint32_t eax, ecx, edx, ebx, esp, ebp, esi, edi;
extern volatile uint32_t x86_fn;   /* the function last entered (for the watchdog) */

#define RC_STK_LO   0x00100000u
#define RC_STK_TOP  0x00200000u
#define RC_IMG_VA   0x00400000u
#define RC_HEAP_VA  0x10000000u
#define RC_HEAP_SZ  0x06000000u   /* 96 MiB */
/* An import slot holds RC_API_TAG | its own address: calling that value calls the shim. */
#define RC_API_TAG  0xf0000000u

extern uint8_t *rc_img, *rc_heap, *rc_stk;
extern uint32_t rc_img_sz;
uint8_t *rc_ptr_slow(uint32_t a, uint32_t n, int write);

static inline uint8_t *rc_ptr(uint32_t a, uint32_t n, int write) {
    if (a - RC_HEAP_VA <= RC_HEAP_SZ - n) return rc_heap + (a - RC_HEAP_VA);
    if (a - RC_IMG_VA <= rc_img_sz - n) return rc_img + (a - RC_IMG_VA);
    if (a - RC_STK_LO <= (RC_STK_TOP - RC_STK_LO) - n) return rc_stk + (a - RC_STK_LO);
    return rc_ptr_slow(a, n, write);
}
static inline uint32_t RD(uint32_t a, int n) {
    const uint8_t *p = rc_ptr(a, (uint32_t)n, 0);
    if (n == 4) { uint32_t v; memcpy(&v, p, 4); return v; }
    if (n == 2) { uint16_t v; memcpy(&v, p, 2); return v; }
    return *p;
}
static inline void WR(uint32_t a, int n, uint32_t v) {
    uint8_t *p = rc_ptr(a, (uint32_t)n, 1);
    if (n == 4) memcpy(p, &v, 4);
    else if (n == 2) { uint16_t w = (uint16_t)v; memcpy(p, &w, 2); }
    else *p = (uint8_t)v;
}
#define WR(a, n, v) WR((a), (n), (uint32_t)(v))
#define PUSH(v) do { uint32_t v_ = (uint32_t)(v); esp -= 4; WR(esp, 4, v_); } while (0)

typedef struct { uint32_t va, size; const uint8_t *data; } X86Static;   /* empty here */

void x86_bad(uint32_t where);
#define X86_BAD(a) x86_bad(a)
void x86_api(uint32_t slot);       /* esp points at the return slot; the shim pops it and its args */
void x86_icall(uint32_t target);   /* the same, for a call through a register or memory */
int  x86_dispatch_any(uint32_t fn);
void x86_dispatch(uint32_t fn);
static inline int x86_pf(void) { return 0; }

#include "x86_flags.h"
#endif
