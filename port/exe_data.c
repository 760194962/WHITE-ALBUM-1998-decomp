#include "exe_data.h"

#include <stdio.h>
#include <string.h>

uint8_t      g_wa_exe_data[WA_V201_DATA_RAW_SIZE];
uint32_t     g_wa_exe_data_va   = 0;
uint32_t     g_wa_exe_data_size = 0;
WaExeVersion g_wa_exe_version   = WA_VER_NONE;

/* Minimal standalone SHA-1 (FIPS 180-4) */
static uint32_t rol32(uint32_t v, int bits) {
    return (v << bits) | (v >> (32 - bits));
}

static void sha1_compute(const uint8_t *msg, size_t len, uint8_t out[20]) {
    uint32_t h0 = 0x67452301u, h1 = 0xEFCDAB89u, h2 = 0x98BADCFEu,
             h3 = 0x10325476u, h4 = 0xC3D2E1F0u;
    uint64_t bit_len = (uint64_t)len * 8u;
    size_t total_blocks = ((len + 9u) + 63u) / 64u;

    for (size_t blk = 0; blk < total_blocks; blk++) {
        uint8_t chunk[64];
        memset(chunk, 0, sizeof(chunk));
        size_t base = blk * 64u;
        for (size_t i = 0; i < 64u; i++) {
            size_t pos = base + i;
            if (pos < len) chunk[i] = msg[pos];
            else if (pos == len) chunk[i] = 0x80u;
        }
        if (blk == total_blocks - 1u) {
            for (int i = 0; i < 8; i++)
                chunk[56 + i] = (uint8_t)(bit_len >> (56 - i * 8));
        }
        uint32_t w[80];
        for (int i = 0; i < 16; i++) {
            w[i] = ((uint32_t)chunk[i * 4] << 24) |
                   ((uint32_t)chunk[i * 4 + 1] << 16) |
                   ((uint32_t)chunk[i * 4 + 2] << 8) |
                   (uint32_t)chunk[i * 4 + 3];
        }
        for (int i = 16; i < 80; i++)
            w[i] = rol32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);

        uint32_t a = h0, b = h1, c = h2, d = h3, e = h4;
        for (int i = 0; i < 80; i++) {
            uint32_t f, k;
            if (i < 20)      { f = (b & c) | ((~b) & d); k = 0x5A827999u; }
            else if (i < 40) { f = b ^ c ^ d;            k = 0x6ED9EBA1u; }
            else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8F1BBCDCu; }
            else             { f = b ^ c ^ d;            k = 0xCA62C1D6u; }
            uint32_t temp = rol32(a, 5) + f + e + k + w[i];
            e = d; d = c; c = rol32(b, 30); b = a; a = temp;
        }
        h0 += a; h1 += b; h2 += c; h3 += d; h4 += e;
    }

    uint32_t h[5] = { h0, h1, h2, h3, h4 };
    for (int i = 0; i < 5; i++) {
        out[i * 4 + 0] = (uint8_t)(h[i] >> 24);
        out[i * 4 + 1] = (uint8_t)(h[i] >> 16);
        out[i * 4 + 2] = (uint8_t)(h[i] >> 8);
        out[i * 4 + 3] = (uint8_t)(h[i]);
    }
}

/* Primary target: Official Ver.2.01 WhiteAlb.exe (wa_201pg.exe, 1998-05-26):
 *   Full file SHA-1 = 4041676dc83a9ce40d57c11a57126617e6540b38
 *   .data raw SHA-1 = 2aa4d659211c1ff993e9475dc2ed01716c451d05 (also validates _inmm-patched v2.01) */
static const uint8_t k_sha1_v201[20] = {
    0x40, 0x41, 0x67, 0x6d, 0xc8, 0x3a, 0x9c, 0xe4, 0x0d, 0x57,
    0xc1, 0x1a, 0x57, 0x12, 0x66, 0x17, 0xe6, 0x54, 0x0b, 0x38
};

static const uint8_t k_sha1_v201_data[20] = {
    0x2a, 0xa4, 0xd6, 0x59, 0x21, 0x1c, 0x1f, 0xf9, 0x93, 0xe9,
    0x47, 0x5d, 0xc2, 0xed, 0x01, 0x71, 0x6c, 0x45, 0x1d, 0x05
};

/* Ver.1.00 WhiteAlb.org (1998-04-21): 1690172b327b7a60644fb5fcb6f51147f6294020 */
static const uint8_t k_sha1_v100_org[20] = {
    0x16, 0x90, 0x17, 0x2b, 0x32, 0x7b, 0x7a, 0x60, 0x64, 0x4f,
    0xb5, 0xfc, 0xb6, 0xf5, 0x11, 0x47, 0xf6, 0x29, 0x40, 0x20
};

/* Ver.1.00 _inmm-patched WhiteAlb.exe: cf6f6493c4d6cff56e55a4139aae39d686bb9888 */
static const uint8_t k_sha1_v100_inmm[20] = {
    0xcf, 0x6f, 0x64, 0x93, 0xc4, 0xd6, 0xcf, 0xf5, 0x6e, 0x55,
    0xa4, 0x13, 0x9a, 0xae, 0x39, 0xd6, 0x86, 0xbb, 0x98, 0x88
};

int exe_data_load(const uint8_t *exe, size_t len, char *errbuf, size_t errlen) {
    if (!exe) {
        snprintf(errbuf, errlen, "NULL executable buffer");
        return -1;
    }

    uint8_t digest[20];
    sha1_compute(exe, len, digest);

    if (len == WA_V201_EXE_SIZE) {
        uint8_t data_digest[20];
        sha1_compute(exe + WA_V201_DATA_RAW_OFFSET, WA_V201_DATA_RAW_SIZE, data_digest);
        if (memcmp(digest, k_sha1_v201, 20) == 0 ||
            memcmp(data_digest, k_sha1_v201_data, 20) == 0) {
            memcpy(g_wa_exe_data, exe + WA_V201_DATA_RAW_OFFSET, WA_V201_DATA_RAW_SIZE);
            g_wa_exe_data_va   = WA_V201_DATA_VA;
            g_wa_exe_data_size = WA_V201_DATA_RAW_SIZE;
            g_wa_exe_version   = WA_VER_201;
            return 0;
        }
    } else if (len == WA_V100_EXE_SIZE) {
        if (memcmp(digest, k_sha1_v100_org, 20) == 0 ||
            memcmp(digest, k_sha1_v100_inmm, 20) == 0) {
            memset(g_wa_exe_data, 0, sizeof(g_wa_exe_data));
            memcpy(g_wa_exe_data, exe + WA_V100_DATA_RAW_OFFSET, WA_V100_DATA_RAW_SIZE);
            g_wa_exe_data_va   = WA_V100_DATA_VA;
            g_wa_exe_data_size = WA_V100_DATA_RAW_SIZE;
            g_wa_exe_version   = WA_VER_100;
            return 0;
        }
    }

    snprintf(errbuf, errlen,
             "Unrecognized WhiteAlb.exe (size=%zu, sha1=%02x%02x%02x%02x...)",
             len, digest[0], digest[1], digest[2], digest[3]);
    return -2;
}

const uint8_t *exe_data_ptr(uint32_t va, size_t min_bytes) {
    if (g_wa_exe_version == WA_VER_NONE) return NULL;
    if (va < g_wa_exe_data_va) return NULL;
    uint32_t off = va - g_wa_exe_data_va;
    if ((uint64_t)off + min_bytes > g_wa_exe_data_size) return NULL;
    return g_wa_exe_data + off;
}
