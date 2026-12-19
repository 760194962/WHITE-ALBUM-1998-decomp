/* x86 arithmetic with flags, shared by the lifted code's two runtimes
 * (src/x86_rt.h for the game logic, src/recomp/recomp_rt.h for the whole program). */
#ifndef WA_X86_FLAGS_H
#define WA_X86_FLAGS_H
#include <stdint.h>
extern int zf, sf, cf, of;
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
