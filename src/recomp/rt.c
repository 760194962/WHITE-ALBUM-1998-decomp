/* Emulated address space and calls of the recompiled WhiteAlb.exe (see recomp_rt.h). */
#include "recomp_rt.h"
#include "recomp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint32_t eax, ecx, edx, ebx, esp, ebp, esi, edi;
int zf, sf, cf, of;
volatile uint32_t x86_fn;

uint8_t *rc_img, *rc_heap, *rc_stk;
uint32_t rc_img_sz;

static uint8_t g_junk[64];
static unsigned g_bad_n;

uint8_t *rc_ptr_slow(uint32_t a, uint32_t n, int write) {
    if (g_bad_n++ < 32)
    {
        fprintf(stderr, "[recomp] %s of %u bytes at unmapped 0x%08x in 0x%x (esp %08x, stack",
                write ? "write" : "read", n, a, (unsigned)x86_fn, esp);
        for (uint32_t s = esp, k = 0; s < RC_STK_TOP && k < 8; s += 4) {   /* return addresses */
            uint32_t v; memcpy(&v, rc_ptr(s, 4, 0), 4);
            if (v >= 0x401000u && v < 0x43e000u) { fprintf(stderr, " %x", v); k++; }
        }
        fprintf(stderr, ") eax %x ebx %x ecx %x edx %x esi %x edi %x ebp %x\n", eax, ebx, ecx, edx, esi, edi, ebp);
        if (g_bad_n == 1 && getenv("RC_DUMP")) {   /* the structure at esi */
            for (uint32_t o = 0; o < 0xd0; o += 4) { uint32_t v; memcpy(&v, rc_ptr(esi + o, 4, 0), 4); fprintf(stderr, "%s%08x", o % 32 ? " " : "\n  ", v); }
            fprintf(stderr, "\n");
        }
    }
    memset(g_junk, 0, sizeof(g_junk));
    return g_junk;
}

void x86_bad(uint32_t where) {
    fprintf(stderr, "[recomp] unsupported path at 0x%x\n", (unsigned)where);
}

/* Loads the PE image of WhiteAlb.exe (Ver.2.01, plain or _inmm: they differ only
 * in import names) at 0x400000 and points every import slot at its shim. */
int rc_load_image(const uint8_t *pe, size_t len, char *err, size_t errlen) {
    if (len < 0x400 || pe[0] != 'M' || pe[1] != 'Z') { snprintf(err, errlen, "not an exe"); return -1; }
    uint32_t h = (uint32_t)pe[0x3c] | (uint32_t)pe[0x3d] << 8;
    #define U16(o) ((uint32_t)pe[o] | (uint32_t)pe[(o) + 1] << 8)
    #define U32(o) (U16(o) | U16((o) + 2) << 16)
    if (h + 0xf8 > len || U32(h) != 0x4550u) { snprintf(err, errlen, "bad PE header"); return -1; }
    uint32_t nsec = U16(h + 6), optsz = U16(h + 20);
    uint32_t base = U32(h + 24 + 28), size = U32(h + 24 + 56), hdrsz = U32(h + 24 + 60);
    if (base != RC_IMG_VA || size > 0x200000u || U32(h + 24 + 16) != 0x39720u) {
        snprintf(err, errlen, "not WhiteAlb.exe Ver.2.01"); return -1;
    }
    rc_img_sz = size;
    rc_img = (uint8_t *)calloc(1, size);
    rc_heap = (uint8_t *)calloc(1, RC_HEAP_SZ);
    rc_stk = (uint8_t *)calloc(1, RC_STK_TOP - RC_STK_LO);
    if (!rc_img || !rc_heap || !rc_stk) { snprintf(err, errlen, "out of memory"); return -1; }
    memcpy(rc_img, pe, hdrsz < len ? hdrsz : len);
    for (uint32_t i = 0; i < nsec; i++) {
        uint32_t o = h + 24 + optsz + 40 * i;
        uint32_t va = U32(o + 12), rsz = U32(o + 16), roff = U32(o + 20);
        if (roff + rsz > len) rsz = roff < len ? (uint32_t)len - roff : 0;
        if (va + rsz > size) rsz = va < size ? size - va : 0;
        memcpy(rc_img + va, pe + roff, rsz);
    }
    for (uint32_t s = RC_IAT_LO; s < RC_IAT_HI; s += 4) {
        uint32_t v = RD(s, 4);
        if (v) WR(s, 4, RC_API_TAG | s);
    }
    #undef U16
    #undef U32
    return 0;
}

void x86_icall(uint32_t t) {
    if ((t & 0xff000000u) == RC_API_TAG) { x86_api(t & 0x00ffffffu); return; }
    if (!x86_dispatch_any(t)) {
        fprintf(stderr, "[recomp] call to unknown 0x%08x\n", (unsigned)t);
        esp += 4;
        eax = 0;
    }
}

/* Calls program code from a shim (a window procedure, an enumeration callback):
 * stdcall, the arguments pushed right to left. The caller's registers stay as
 * a Windows API leaves them (ebx, esi, edi, ebp kept by the callee). */
uint32_t rc_callback(uint32_t fn, int n, const uint32_t *args) {
    uint32_t sp0 = esp;
    for (int i = n - 1; i >= 0; i--) PUSH(args[i]);
    PUSH(0u);   /* return address */
    x86_icall(fn);
    esp = sp0;
    return eax;
}
