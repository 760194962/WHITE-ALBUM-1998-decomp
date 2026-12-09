#include "wa.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *g_wa_game_dir = ".";

static uint32_t rd_u32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint16_t rd_u16(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static int ascii_icmp(const char *a, const char *b) {
    while (*a && *b) {
        int ca = tolower((unsigned char)*a++);
        int cb = tolower((unsigned char)*b++);
        if (ca != cb) return ca - cb;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

/* Bit-exact LZSS decompressor matching WhiteAlb.exe v2.01 0x0042a9b0:
 *   Header: uint32_t comp_size (incl. 8B header), uint32_t orig_size
 *   2048-byte ring buffer, LSB-first flag bits (0x01..0x80),
 *   backref = uint16_t (off = code >> 4, len = (code & 0xf) < 15 ? +3 : *p++ + 18). */
uint8_t *wa_lzss_decompress(const uint8_t *src, size_t src_size, size_t *out_size) {
    if (!src || src_size < 8) return NULL;
    uint32_t comp_size = rd_u32(src + 0);
    uint32_t orig_size = rd_u32(src + 4);
    if (comp_size < 8 || comp_size > src_size || orig_size == 0 || orig_size > 32u * 1024u * 1024u)
        return NULL;

    uint8_t *dst = (uint8_t *)malloc(orig_size);
    if (!dst) return NULL;

    uint8_t ring[2048];
    uint32_t ring_pos = 0;
    uint32_t ring_len = 0;

    const uint8_t *p = src + 8;
    int rem = (int)(comp_size - 8);
    size_t out_pos = 0;
    int bit_idx = 8;
    uint8_t flags = 0;

    while (rem > 0 && out_pos < orig_size) {
        if (bit_idx == 8) {
            bit_idx = 0;
            flags = *p++;
            rem--;
            if (rem <= 0) break;
        }
        if (flags & (1u << bit_idx)) {
            uint8_t b = *p++;
            rem--;
            dst[out_pos++] = b;
            ring[ring_pos] = b;
            ring_pos = (ring_pos + 1u) & 0x7ffu;
            if (ring_len < 0x800u) ring_len++;
        } else {
            if (rem < 2) break;
            uint16_t code = rd_u16(p);
            p += 2;
            rem -= 2;
            uint32_t len = code & 0x0fu;
            uint32_t off = (uint32_t)(code >> 4);
            if (len < 0x0fu) {
                len += 3u;
            } else {
                if (rem < 1) break;
                len = (uint32_t)(*p++) + 0x12u;
                rem--;
            }
            size_t copy_start = out_pos;
            uint32_t r = off;
            for (uint32_t i = 0; i < len && out_pos < orig_size; i++) {
                uint8_t b = (ring_len > 0) ? ring[r % ring_len] : 0;
                dst[out_pos++] = b;
                r++;
                if (r >= ring_len) r = 0;
            }
            for (size_t i = copy_start; i < out_pos; i++) {
                ring[ring_pos] = dst[i];
                ring_pos = (ring_pos + 1u) & 0x7ffu;
                if (ring_len < 0x800u) ring_len++;
            }
        }
        bit_idx++;
    }

    if (out_size) *out_size = out_pos;
    return dst;
}

uint8_t *wa_pak_load_raw(const char *game_dir, const char *pak_name,
                         const char *entry_name, size_t *out_size,
                         uint32_t *out_compressed) {
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s", game_dir, pak_name);
    FILE *fp = fopen(path, "rb");
    if (!fp) {
        /* Try uppercase filename on case-sensitive filesystems (Linux/Switch) */
        char up[64];
        size_t n = strlen(pak_name);
        if (n < sizeof(up)) {
            for (size_t i = 0; i <= n; i++) up[i] = (char)toupper((unsigned char)pak_name[i]);
            snprintf(path, sizeof(path), "%s/%s", game_dir, up);
            fp = fopen(path, "rb");
        }
        if (!fp) return NULL;
    }

    uint8_t hdr[4];
    if (fread(hdr, 1, 4, fp) != 4) {
        fclose(fp);
        return NULL;
    }
    uint32_t count = rd_u32(hdr);
    if (count == 0 || count > 65536) {
        fclose(fp);
        return NULL;
    }

    size_t tbl_bytes = (size_t)count * 28u;
    uint8_t *tbl = (uint8_t *)malloc(tbl_bytes);
    if (!tbl) {
        fclose(fp);
        return NULL;
    }
    if (fread(tbl, 1, tbl_bytes, fp) != tbl_bytes) {
        free(tbl);
        fclose(fp);
        return NULL;
    }

    /* Binary search (mirrors 0x0042c360) */
    uint32_t lo = 0, hi = count;
    int found = -1;
    while (lo < hi) {
        uint32_t mid = lo + (hi - lo) / 2;
        const char *mname = (const char *)(tbl + mid * 28u);
        int cmp = ascii_icmp(entry_name, mname);
        if (cmp == 0) {
            found = (int)mid;
            break;
        } else if (cmp < 0) {
            hi = mid;
        } else {
            lo = mid + 1;
        }
    }

    if (found < 0) {
        free(tbl);
        fclose(fp);
        return NULL;
    }

    const uint8_t *e = tbl + (size_t)found * 28u;
    uint32_t size       = rd_u32(e + 16);
    uint32_t compressed = rd_u32(e + 20);
    uint32_t offset     = rd_u32(e + 24);
    free(tbl);

    if (size == 0 || fseek(fp, (long)offset, SEEK_SET) != 0) {
        fclose(fp);
        return NULL;
    }

    uint8_t *buf = (uint8_t *)malloc(size);
    if (!buf) {
        fclose(fp);
        return NULL;
    }
    if (fread(buf, 1, size, fp) != size) {
        free(buf);
        fclose(fp);
        return NULL;
    }
    fclose(fp);

    if (out_size) *out_size = size;
    if (out_compressed) *out_compressed = compressed;
    return buf;
}

uint8_t *wa_pak_load(const char *pak_name, const char *entry_name, size_t *out_size) {
    size_t raw_size = 0;
    uint32_t comp = 0;
    uint8_t *raw = wa_pak_load_raw(g_wa_game_dir, pak_name, entry_name, &raw_size, &comp);
    if (!raw) return NULL;
    if (comp == 1) {
        size_t dec_size = 0;
        uint8_t *dec = wa_lzss_decompress(raw, raw_size, &dec_size);
        free(raw);
        if (out_size) *out_size = dec_size;
        return dec;
    }
    if (out_size) *out_size = raw_size;
    return raw;
}

/* Matches WhiteAlb.exe v2.01 0x00435a30 (v1.00 0x00434860):
 *   uint16_t count;
 *   count x { uint8_t idx, uint8_t b, uint8_t g, uint8_t r } */
int wa_c16_apply(const uint8_t *data, size_t size, WaPalEntry pal[256]) {
    if (!data || size < 2) return -1;
    uint16_t count = rd_u16(data);
    if (size < 2u + (size_t)count * 4u) return -1;
    const uint8_t *p = data + 2;
    for (uint16_t i = 0; i < count; i++) {
        uint8_t idx = p[0];
        uint8_t b   = p[1];
        uint8_t g   = p[2];
        uint8_t r   = p[3];
        p += 4;
        pal[idx].r     = r;
        pal[idx].g     = g;
        pal[idx].b     = b;
        pal[idx].flags = 1;
    }
    return (int)count;
}

uint32_t wa_gad_frame_count(const uint8_t *gad, size_t gad_size) {
    if (!gad || gad_size < 4) return 0;
    return rd_u32(gad);
}

const uint8_t *wa_gad_get_frame(const uint8_t *gad, size_t gad_size,
                                uint32_t index, size_t *out_frame_size) {
    uint32_t count = wa_gad_frame_count(gad, gad_size);
    if (index >= count) return NULL;
    if (4u + (size_t)count * 4u > gad_size) return NULL;
    uint32_t off = rd_u32(gad + 4u + index * 4u);
    if (off + 4u > gad_size) return NULL;
    uint32_t end = (index + 1u < count) ? rd_u32(gad + 4u + (index + 1u) * 4u)
                                        : (uint32_t)gad_size;
    if (end < off || end > gad_size) end = (uint32_t)gad_size;
    if (out_frame_size) *out_frame_size = (size_t)(end - off);
    return gad + off;
}
