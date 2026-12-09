/* Runtime .data loader from the user's original 1998 WhiteAlb.exe (Ver.2.01). */
#ifndef WA_PORT_EXE_DATA_H
#define WA_PORT_EXE_DATA_H

#include <stddef.h>
#include <stdint.h>

/* Official Ver.2.01 WhiteAlb.exe (wa_201pg.exe, 1998-05-26) PE .data layout:
 *   Size 318,976 B, VA 0x0043d000, RawOffset 0x03ac00, RawSize 0x011800 */
#define WA_V201_EXE_SIZE          318976u
#define WA_V201_DATA_VA           0x0043d000u
#define WA_V201_DATA_RAW_OFFSET   0x03ac00u
#define WA_V201_DATA_RAW_SIZE     0x011800u

/* Ver.1.00 WhiteAlb.org (1998-04-21) PE .data layout (fallback detection):
 *   Size 313,856 B, VA 0x0043c000, RawOffset 0x039a00, RawSize 0x011600 */
#define WA_V100_EXE_SIZE          313856u
#define WA_V100_DATA_VA           0x0043c000u
#define WA_V100_DATA_RAW_OFFSET   0x039a00u
#define WA_V100_DATA_RAW_SIZE     0x011600u

typedef enum {
    WA_VER_NONE = 0,
    WA_VER_100  = 100,
    WA_VER_201  = 201
} WaExeVersion;

/* Raw copy of the initialized .data section loaded at runtime (never committed). */
extern uint8_t      g_wa_exe_data[WA_V201_DATA_RAW_SIZE];
extern uint32_t     g_wa_exe_data_va;
extern uint32_t     g_wa_exe_data_size;
extern WaExeVersion g_wa_exe_version;

/* Verify SHA-1 (accepts Ver.2.01 original/_inmm, or Ver.1.00 original/_inmm)
 * and load .data into g_wa_exe_data. Returns 0 on success. */
int exe_data_load(const uint8_t *exe, size_t len, char *errbuf, size_t errlen);

/* Helper to read from initialized .data by original x86 virtual address. */
const uint8_t *exe_data_ptr(uint32_t va, size_t min_bytes);

#endif /* WA_PORT_EXE_DATA_H */
