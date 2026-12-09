#include "wa.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

uint8_t *wa_pak_load_raw(const char *game_dir, const char *pak_name,
                         const char *entry_name, size_t *out_size,
                         uint32_t *out_compressed) {
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s", game_dir, pak_name);
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;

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

    /* Binary search (mirrors 0x0042b240; fallback linear for case-insensitivity) */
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

/* Matches WhiteAlb.org 0x00434860:
 *   uint16_t count;
 *   count x { uint8_t idx, uint8_t b, uint8_t g, uint8_t r }
 */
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
