#ifndef WA_H
#define WA_H

#include <stddef.h>
#include <stdint.h>

#define WA_SCREEN_W 640
#define WA_SCREEN_H 480

/* On-disk 28-byte PAK directory entry (verified from WhiteAlb.org 0x0042b240).
 * Header is uint32_t count followed by `count` sorted WaPakEntry records. */
typedef struct {
    char     name[16];     /* NUL-terminated ASCII filename */
    uint32_t size;         /* stored byte size in .pak */
    uint32_t compressed;   /* 0 = raw, 1 = compressed (LZSS) */
    uint32_t offset;       /* absolute byte offset in .pak */
} WaPakEntry;

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t flags;
} WaPalEntry;

/* Open and query a WA*.pak archive from the active game directory or disc. */
uint8_t *wa_pak_load_raw(const char *game_dir, const char *pak_name,
                         const char *entry_name, size_t *out_size,
                         uint32_t *out_compressed);

/* Parse a .c16 palette blob into a 256-entry palette (matches 0x00434860). */
int wa_c16_apply(const uint8_t *data, size_t size, WaPalEntry pal[256]);

#endif /* WA_H */
