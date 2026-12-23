/* Loose files, .pak archives and their LZSS */
#include "wa.h"

// SYMBOL 0x443BA8 g_lz_bits
// SYMBOL 0x461B98 g_lz_ring
// SYMBOL 0x4623B8 g_pak_of
// SYMBOL 0x462440 g_pak_file
// SYMBOL 0x462444 g_pak_dir_mem
// SYMBOL 0x462448 g_pak_dir
// SYMBOL 0x46244C g_pak_count
// SYMBOL 0x462450 g_pak_dir_size
// SYMBOL 0x467DA4 g_hwnd
// SYMBOL 0x468288 g_pak_res
// SYMBOL 0x468500 g_msg

extern int  g_lz_bits[8];       /* 1, 2, 4 .. 128 */
extern BYTE g_lz_ring[2048];
extern OFSTRUCT  g_pak_of;
extern HFILE     g_pak_file;    /* the archive pak_open left open, with its directory */
extern HGLOBAL   g_pak_dir_mem;
extern PakEntry *g_pak_dir;
extern DWORD     g_pak_count;
extern DWORD     g_pak_dir_size;
extern HGLOBAL   g_pak_res;     /* an archive in the exe's resources: Ver.2.01 has none */

#define MSG_TITLE     "\314\247\262\331\322\257\276\260\274\336"                       /* ファイルメッセージ, half-width */
#define MSG_CREATE    "[%s]\n\203t\203@\203C\203\213\202\252\215\354\220\254\202\305\202\253\202\334\202\271\202\361\201B"   /* ファイルが作成できません。 */
#define MSG_OVERWRITE "[%s]\n\217\343\217\221\202\253\202\265\202\334\202\267\202\252\202\346\202\353\202\265\202\242\202\305\202\267\202\251\201H" /* 上書きしますがよろしいですか？ */
#define MSG_MISSING   "[%s]\n\203t\203@\203C\203\213\202\252\221\266\215\335\202\265\202\334\202\271\202\361"                /* ファイルが存在しません */
#define MSG_NO_APPEND "[%s]\n\222\307\213L\203t\203@\203C\203\213\202\252\221\266\215\335\202\265\202\334\202\271\202\361\201B" /* 追記ファイルが存在しません。 */

/* A packed entry: its packed size (these 8 bytes included), its full size, then groups
 * of a flag byte and 8 items, lowest bit first. Bit 1: one byte. Bit 0: a copy from the
 * 2048-byte ring, a WORD with the length - 3 in the low 4 bits and the ring position
 * above; length bits 15 mean that a byte with the length - 18 follows.
 * A copy is read out before any of it enters the ring, and where the ring is not full
 * yet the reading wraps at what is filled, not at 2048. Returns the full size. */
// FUNCTION 0x42A9B0
int lz_unpack(BYTE *src, HGLOBAL *out)
{
    int     pos, left, bit;
    BYTE   *dst, *p;
    int     flags;
    HGLOBAL mem;
    int     size, filled;

    p = src + 4;
    size = *(int *)p;
    p += 4;
    left = *(int *)src - 8;
    bit = 8;
    mem = GlobalAlloc(GMEM_SHARED, size);
    dst = GlobalLock(mem);
    filled = 0;
    pos = 0;
    __asm {
        mov  esi, p
        mov  edi, dst
        mov  ebx, offset g_lz_ring
    item:
        cmp  bit, 8
        jne  test_bit
        mov  bit, 0                     ; next flag byte
        xor  eax, eax
        mov  al, [esi]
        mov  flags, eax
        inc  esi
        dec  left
    test_bit:
        mov  edx, edi
        mov  edi, offset g_lz_bits
        mov  eax, bit
        shl  eax, 2
        add  edi, eax
        mov  eax, flags
        and  eax, [edi]
        mov  edi, edx
        cmp  eax, 0
        je   copy

        mov  al, [esi]                  ; one byte, to the output and the ring
        mov  [edi], al
        mov  [ebx], al
        inc  edi
        inc  ebx
        dec  left
        inc  esi
        inc  pos
        and  pos, 7ffh
        jne  byte_1
        mov  ebx, offset g_lz_ring
    byte_1:
        cmp  filled, 800h
        jge  byte_2
        inc  filled
    byte_2:
        jmp  next

    copy:
        xor  eax, eax
        mov  ax, [esi]
        add  esi, 2
        sub  left, 2
        mov  edx, eax
        and  edx, 0fh
        shr  eax, 4                     ; ring position
        cmp  edx, 0fh
        jge  long_copy
        add  edx, 3
        jmp  copy_out
    long_copy:
        mov  dl, [esi]
        inc  esi
        dec  left
        add  edx, 12h
    copy_out:
        push esi
        mov  esi, offset g_lz_ring
        push ebx
        mov  ebx, esi
        add  ebx, eax
        mov  ecx, edx
        push edx
        mov  edx, eax
    out_1:
        mov  al, [ebx]
        mov  [edi], al
        inc  edi
        inc  ebx
        inc  edx
        cmp  edx, filled
        jl   out_2
        mov  ebx, esi
        xor  edx, edx
    out_2:
        loop out_1
        pop  ecx
        pop  ebx
        sub  edi, ecx
        mov  edx, pos
    ring_1:                             ; now the copied bytes enter the ring
        mov  al, [edi]
        mov  [ebx], al
        inc  edi
        inc  ebx
        inc  edx
        and  edx, 7ffh
        jne  ring_2
        mov  ebx, esi
    ring_2:
        cmp  filled, 800h
        jge  ring_3
        inc  filled
    ring_3:
        loop ring_1
        mov  pos, edx
        pop  esi
    next:
        inc  bit
        cmp  left, 0
        jne  item
    }
    GlobalUnlock(mem);
    *out = mem;
    return size;
}

/* Replaces the extension of a file name, or adds one. */
// FUNCTION 0x42BA00
void name_set_ext(char *name, char *ext)
{
    int i = 0;

    while (1) {
        if (name[i] == '.' || name[i] == 0)
            break;
        i++;
    }
    str_format(name + i, (BYTE *)".%s", ext);
}

/* Whether name can be read (saving 0) or written; tells the user if not. For writing,
 * confirm 1 asks before an existing file is overwritten. A missing file is created here,
 * and its handle is never closed. */
// FUNCTION 0x42BA30
int file_check(char *name, int saving, int confirm)
{
    OFSTRUCT of;
    HFILE    f;

    if (!saving) {
        f = OpenFile(name, &of, OF_READ);
        if (f != HFILE_ERROR) {
            _lclose(f);
            return 1;
        }
        str_format(g_msg, (BYTE *)MSG_MISSING, name);
        MessageBox(g_hwnd, g_msg, MSG_TITLE, MB_OK);
        return 0;
    }
    f = OpenFile(name, &of, OF_WRITE);
    if (f != HFILE_ERROR) {
        _lclose(f);
        if (confirm == 1) {
            str_format(g_msg, (BYTE *)MSG_OVERWRITE, name);
            return MessageBox(g_hwnd, g_msg, MSG_TITLE, MB_OKCANCEL) == IDOK;
        }
        return 1;
    }
    f = OpenFile(name, &of, OF_CREATE);
    if (f != HFILE_ERROR)
        return 1;
    str_format(g_msg, (BYTE *)MSG_CREATE, name);
    MessageBox(g_hwnd, g_msg, MSG_TITLE, MB_OK);
    return 0;
}

/* Loads a whole file, 15 bytes of room behind it. Returns its size, 0 without one. */
// FUNCTION 0x42BB70
int file_load(char *name, HGLOBAL *out, int check)
{
    OFSTRUCT of;
    HFILE    f;
    HGLOBAL  mem = 0;
    int      size = 0;
    void    *p;

    if (!check || file_check(name, 0, 0) == 1) {
        f = OpenFile(name, &of, OF_READ);
        if (f != HFILE_ERROR) {
            size = _llseek(f, 0, 2);
            _llseek(f, 0, 0);
            mem = GlobalAlloc(GMEM_SHARED, size + 15);
            p = GlobalLock(mem);
            _lread(f, p, size);
            _lclose(f);
            GlobalUnlock(mem);
        }
    }
    *out = mem;
    return size;
}

/* append 1 adds to an existing file, 0 writes a new one. */
// FUNCTION 0x42BC10
int file_save(char *name, void *data, UINT size, int check, int append, int confirm)
{
    OFSTRUCT of;
    HFILE    f;

    if (append) {
        if (!check || file_check(name, 1, confirm) == 1) {
            f = OpenFile(name, &of, OF_WRITE);
            if (f != HFILE_ERROR) {
                _llseek(f, 0, 2);
                _lwrite(f, data, size);
                _lclose(f);
                return 1;
            }
            str_format(g_msg, (BYTE *)MSG_NO_APPEND, name);
            MessageBox(g_hwnd, g_msg, MSG_TITLE, MB_OK);
            return 0;
        }
    } else {
        if (!check || file_check(name, 1, confirm) == 1) {
            f = OpenFile(name, &of, OF_CREATE | OF_WRITE);
            if (f != HFILE_ERROR) {
                _lwrite(f, data, size);
                _lclose(f);
                return 1;
            }
        }
    }
    return 0;
}

// FUNCTION 0x42BD30
void pak_close(void)
{
    if (g_pak_dir_mem) {
        GlobalUnlock(g_pak_dir_mem);
        GlobalFree(g_pak_dir_mem);
        g_pak_dir_mem = 0;
        g_pak_dir = 0;
        g_pak_count = 0;
        g_pak_dir_size = 0;
        _lclose(g_pak_file);
    }
}

/* Keeps an archive open: pak_load then looks there, whatever archive it is given. */
// FUNCTION 0x42BD80
void pak_open(char *pak)
{
    pak_close();
    if (pak) {
        g_pak_file = OpenFile(pak, &g_pak_of, OF_READ);
        if (g_pak_file != HFILE_ERROR) {
            _lread(g_pak_file, &g_pak_count, 4);
            g_pak_dir_size = g_pak_count * sizeof(PakEntry);
            g_pak_dir_mem = GlobalAlloc(GMEM_SHARED, g_pak_dir_size);
            g_pak_dir = GlobalLock(g_pak_dir_mem);
            _lread(g_pak_file, g_pak_dir, g_pak_dir_size);
        }
    }
}

/* Loads name from: a loose file, the resource archive, the archive pak_open keeps, or
 * pak. unpack 0 leaves a packed entry packed. Returns the size (of a packed entry left
 * packed: the packed size), 0 if there is none. Reads go on to a 4 KB boundary of the
 * file, so the block is larger than the entry. */
// FUNCTION 0x42BE00
int pak_load(char *pak, char *name, int unpack, HGLOBAL *out, int check)
{
    OFSTRUCT  of;
    HFILE     f;
    HGLOBAL   mem = 0, dir_mem, tmp;
    PakEntry *dir;
    BYTE     *buf;
    char     *a, *b;
    int       size, n, i, m, found;
    DWORD     count, lo, hi, mid, last, len, offset, packed, dir_size;

    size = file_load(name, &mem, check);
    if (size) {
        *out = mem;
        return size;
    }
    size = pak_load_res(g_pak_res, name, unpack, &mem, check);
    if (size) {
        *out = mem;
        return size;
    }
    if (g_pak_dir) {
        size = pak_load_open(pak, name, unpack, &mem, check);
        *out = mem;
        return size;
    }
    if (!pak) {
        *out = mem;
        return 0;
    }
    f = OpenFile(pak, &of, OF_READ);
    if (f != HFILE_ERROR) {
        _lread(f, &count, 4);
        dir_size = count * sizeof(PakEntry);
        dir_mem = GlobalAlloc(GMEM_SHARED, dir_size);
        dir = GlobalLock(dir_mem);
        _lread(f, dir, dir_size);
        lo = 0;
        mid = count >> 1;
        hi = count;
        while (1) {
            a = name;
            n = str_size((BYTE *)a);
            b = dir[mid].name;
            m = str_size((BYTE *)b);
            found = 0;
            if (n == m)
                found = 1;
            else if (n < m)             /* up to the longer one; the final 0 ends it earlier */
                n = m;
            for (i = 0; i < n; i++) {
                if (*a < *b) {
                    last = mid;
                    hi = mid;
                    mid = (mid + lo) >> 1;
                    found = 0;
                    break;
                } else if (*a > *b) {
                    last = mid;
                    lo = mid;
                    mid = (mid + hi) >> 1;
                    found = 0;
                    break;
                }
                b++;
                a++;
            }
            if (found == 1) {
                offset = dir[mid].offset;
                size = dir[mid].size;
                packed = dir[mid].packed;
                len = size - ((offset + size) & 0xfff) + 0x1000;
                if (offset && size) {
                    switch (packed) {
                    case 0:
                        _llseek(f, offset, 0);
                        mem = GlobalAlloc(GMEM_SHARED, len);
                        buf = GlobalLock(mem);
                        _lread(f, buf, len);
                        GlobalUnlock(mem);
                        break;
                    case 1:
                        _llseek(f, offset, 0);
                        if (unpack == 1) {
                            tmp = GlobalAlloc(GMEM_SHARED, len);
                            buf = GlobalLock(tmp);
                            _lread(f, buf, len);
                            size = lz_unpack(buf, &mem);
                            GlobalUnlock(tmp);
                            GlobalFree(tmp);
                        } else {
                            mem = GlobalAlloc(GMEM_SHARED, len);
                            buf = GlobalLock(mem);
                            _lread(f, buf, len);
                            GlobalUnlock(mem);
                        }
                        break;
                    }
                }
                break;
            }
            if (mid == last || mid >= count)
                break;
        }
        _lclose(f);
        GlobalUnlock(dir_mem);
        GlobalFree(dir_mem);
    }
    *out = mem;
    return size;
}

/* pak_load from an archive in memory. The copy of its directory is never freed. */
// FUNCTION 0x42C150
int pak_load_res(HGLOBAL res, char *name, int unpack, HGLOBAL *out, int check)
{
    HGLOBAL   mem = 0, tmp;
    int       size = 0;
    BYTE     *base, *buf;
    PakEntry *dir;
    char     *a, *b;
    int       n, i, m, found;
    DWORD     count, lo, hi, mid, last, offset, packed;

    if (!res) {
        *out = 0;
        return 0;
    }
    base = LockResource(res);
    if (!base) {
        *out = 0;
        return 0;
    }
    count = *(DWORD *)base;
    dir = GlobalLock(GlobalAlloc(GMEM_SHARED, count * sizeof(PakEntry)));
    mem_copy(dir, base + 4, count * sizeof(PakEntry));
    lo = 0;
    mid = count >> 1;
    hi = count;
    while (1) {
        a = name;
        n = str_size((BYTE *)a);
        b = dir[mid].name;
        m = str_size((BYTE *)b);
        found = 0;
        if (n == m)
            found = 1;
        else if (n < m)
            n = m;
        for (i = 0; i < n; i++) {
            if (*a < *b) {
                last = mid;
                hi = mid;
                mid = (mid + lo) >> 1;
                found = 0;
                break;
            } else if (*a > *b) {
                last = mid;
                lo = mid;
                mid = (mid + hi) >> 1;
                found = 0;
                break;
            }
            a++;
            b++;
        }
        if (found == 1) {
            size = dir[mid].size;
            offset = dir[mid].offset;
            packed = dir[mid].packed;
            if (offset && size) {
                switch (packed) {
                case 0:
                    mem = GlobalAlloc(GMEM_SHARED, size);
                    buf = GlobalLock(mem);
                    mem_copy(buf, base + offset, size);
                    GlobalUnlock(mem);
                    break;
                case 1:
                    if (unpack == 1) {
                        tmp = GlobalAlloc(GMEM_SHARED, size);
                        buf = GlobalLock(tmp);
                        mem_copy(buf, base + offset, size);
                        size = lz_unpack(buf, &mem);
                        GlobalUnlock(tmp);
                        GlobalFree(tmp);
                    } else {
                        mem = GlobalAlloc(GMEM_SHARED, size);
                        buf = GlobalLock(mem);
                        mem_copy(buf, base + offset, size);
                        GlobalUnlock(mem);
                    }
                    break;
                }
            }
            break;
        }
        if (mid == last || mid >= count)
            break;
    }
    FreeResource(res);
    *out = mem;
    return size;
}

/* pak_load from the archive pak_open keeps; pak only has to be there. */
// FUNCTION 0x42C360
int pak_load_open(char *pak, char *name, int unpack, HGLOBAL *out, int check)
{
    HGLOBAL   mem = 0, tmp;
    int       size = 0;
    BYTE     *buf;
    PakEntry *e;
    char     *a, *b;
    int       n, i, m, found;
    DWORD     lo, hi, mid, last, len, offset, packed;

    if (!pak) {
        *out = 0;
        return 0;
    }
    lo = 0;
    mid = g_pak_count >> 1;
    hi = g_pak_count;
    while (1) {
        a = name;
        n = str_size((BYTE *)name);
        b = g_pak_dir[mid].name;
        m = str_size((BYTE *)b);
        found = 0;
        if (n == m)
            found = 1;
        else if (n < m)
            n = m;
        for (i = 0; i < n; i++) {
            if (*a < *b) {
                last = mid;
                hi = mid;
                mid = (mid + lo) >> 1;
                found = 0;
                break;
            } else if (*a > *b) {
                last = mid;
                lo = mid;
                mid = (mid + hi) >> 1;
                found = 0;
                break;
            }
            a++;
            b++;
        }
        if (found == 1) {
            e = &g_pak_dir[mid];
            size = e->size;
            offset = e->offset;
            packed = e->packed;
            len = size + 0x1000 - ((offset + size) & 0xfff);
            if (offset && size) {
                switch (packed) {
                case 0:
                    _llseek(g_pak_file, offset, 0);
                    mem = GlobalAlloc(GMEM_SHARED, len);
                    buf = GlobalLock(mem);
                    _lread(g_pak_file, buf, len);
                    GlobalUnlock(mem);
                    break;
                case 1:
                    _llseek(g_pak_file, offset, 0);
                    if (unpack == 1) {
                        tmp = GlobalAlloc(GMEM_SHARED, len);
                        buf = GlobalLock(tmp);
                        _lread(g_pak_file, buf, len);
                        size = lz_unpack(buf, &mem);
                        GlobalUnlock(tmp);
                        GlobalFree(tmp);
                    } else {
                        mem = GlobalAlloc(GMEM_SHARED, len);
                        buf = GlobalLock(mem);
                        _lread(g_pak_file, buf, len);
                        GlobalUnlock(mem);
                    }
                    break;
                }
            }
            break;
        }
        if (mid == last || mid >= g_pak_count)
            break;
    }
    *out = mem;
    return size;
}
