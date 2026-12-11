/* Runtime for the generated src/x86_logic.c only (x86 registers, flags, stack). */
#ifndef WA_X86_RT_H
#define WA_X86_RT_H

#include <stdint.h>
#include <stdio.h>

extern uint32_t eax, ecx, edx, ebx, esp, ebp, esi, edi;
extern int zf, sf, cf, of;

uint32_t wa_exe_rand(uint32_t mode);   /* 0x436f30 */
void     x86_memcpy(void);   /* args on the emulated stack: (dst, src, n) */
void     x86_strcpy(void);   /* (dst, src) */
void     x86_bridge_choice_text(void);   /* 0x418870(idx, text): choice line (0 = prompt) */
void     x86_bridge_choice_run(void);    /* 0x419150(0): run the choice menu, eax = index */
void     x86_tick_store(void);   /* 0x437ec0(p): *p = GetTickCount() */
void     x86_tick_wait(void);    /* 0x437ed0(ms, t0): eax = 1 while ms have not passed since t0 */
extern uint32_t x86_exit;                /* EVE loop address an opcode handler jumped to */
void     x86_bad(uint32_t where);
#define X86_BAD(a) x86_bad(a)

#define RD(a, n)    wa_x86_rd((a), (n))
#define WR(a, n, v) wa_x86_wr((a), (n), (uint32_t)(v))
#define PUSH(v)     do { uint32_t v_ = (uint32_t)(v); esp -= 4; WR(esp, 4, v_); } while (0)

static inline uint32_t x86_mask(int n) { return n >= 4 ? 0xffffffffu : ((1u << (n * 8)) - 1u); }
static inline uint32_t x86_msb(int n)  { return 1u << (n * 8 - 1); }

static inline uint32_t SUB(uint32_t a, uint32_t b, int n) {
    uint32_t m = x86_mask(n); a &= m; b &= m;
    uint32_t r = (a - b) & m;
    zf = (r == 0); sf = (r & x86_msb(n)) != 0; cf = a < b;
    of = (((a ^ b) & (a ^ r)) & x86_msb(n)) != 0;
    return r;
}
static inline uint32_t ADD(uint32_t a, uint32_t b, int n) {
    uint32_t m = x86_mask(n); a &= m; b &= m;
    uint32_t r = (a + b) & m;
    zf = (r == 0); sf = (r & x86_msb(n)) != 0; cf = r < a;
    of = ((~(a ^ b) & (a ^ r)) & x86_msb(n)) != 0;
    return r;
}
static inline uint32_t SBB(uint32_t a, uint32_t b, int n) {
    uint32_t m = x86_mask(n), c = (uint32_t)cf; a &= m; b &= m;
    uint64_t wide = (uint64_t)a - (uint64_t)b - c;
    uint32_t r = (uint32_t)wide & m;
    zf = (r == 0); sf = (r & x86_msb(n)) != 0; cf = ((uint64_t)a < (uint64_t)b + c);
    of = (((a ^ b) & (a ^ r)) & x86_msb(n)) != 0;
    return r;
}
static inline uint32_t ADC(uint32_t a, uint32_t b, int n) {
    uint32_t m = x86_mask(n), c = (uint32_t)cf; a &= m; b &= m;
    uint64_t wide = (uint64_t)a + b + c;
    uint32_t r = (uint32_t)wide & m;
    zf = (r == 0); sf = (r & x86_msb(n)) != 0; cf = wide > m;
    of = ((~(a ^ b) & (a ^ r)) & x86_msb(n)) != 0;
    return r;
}
static inline uint32_t LOG(uint32_t r, int n) {
    r &= x86_mask(n);
    zf = (r == 0); sf = (r & x86_msb(n)) != 0; cf = 0; of = 0;
    return r;
}
static inline uint32_t INC(uint32_t a, int n) {
    int c = cf; uint32_t r = ADD(a, 1, n); cf = c; return r;
}
static inline uint32_t DEC(uint32_t a, int n) {
    int c = cf; uint32_t r = SUB(a, 1, n); cf = c; return r;
}
static inline uint32_t NEG(uint32_t a, int n) {
    uint32_t r = SUB(0, a, n); cf = (a & x86_mask(n)) != 0; return r;
}
static inline uint32_t SHL(uint32_t a, uint32_t c, int n) {
    c &= 31; if (!c) return a & x86_mask(n);
    uint32_t r = (a << c) & x86_mask(n);
    cf = ((a << (c - 1)) & x86_msb(n)) != 0; zf = r == 0; sf = (r & x86_msb(n)) != 0;
    return r;
}
static inline uint32_t SHR(uint32_t a, uint32_t c, int n) {
    c &= 31; a &= x86_mask(n); if (!c) return a;
    uint32_t r = a >> c;
    cf = (a >> (c - 1)) & 1u; zf = r == 0; sf = (r & x86_msb(n)) != 0;
    return r;
}
static inline uint32_t SAR(uint32_t a, uint32_t c, int n) {
    c &= 31; if (!c) return a & x86_mask(n);
    int32_t s = n == 4 ? (int32_t)a : n == 2 ? (int16_t)a : (int8_t)a;
    uint32_t r = (uint32_t)(s >> c) & x86_mask(n);
    cf = (uint32_t)(s >> (c - 1)) & 1u; zf = r == 0; sf = (r & x86_msb(n)) != 0;
    return r;
}

#endif
