/* Unpacking (LZ), used for the packs and the pictures */
#include "wa.h"

// SYMBOL 0x443BA8 g_lz_bits
// SYMBOL 0x461B98 g_lz_ring

extern int  g_lz_bits[8];       /* 1, 2, 4 .. 128 */
LOCAL BYTE g_lz_ring[2048];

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
#ifdef WA_C
    do {
        if (bit == 8) {                         /* next flag byte */
            bit = 0;
            flags = *p++;
            left--;
        }
        if (flags & g_lz_bits[bit]) {           /* one byte, to the output and the ring */
            g_lz_ring[pos] = *dst++ = *p++;
            left--;
            pos = (pos + 1) & 0x7ff;
            if (filled < 0x800) filled++;
        } else {
            int from = (p[0] | p[1] << 8) >> 4, n = (p[0] & 15) + 3, i;

            p += 2;
            left -= 2;
            if (n == 18) {
                n = *p++ + 18;
                left--;
            }
            for (i = 0; i < n; i++) {
                dst[i] = g_lz_ring[from];
                if (++from >= filled) from = 0;
            }
            for (i = 0; i < n; i++) {           /* now the copied bytes enter the ring */
                g_lz_ring[pos] = *dst++;
                pos = (pos + 1) & 0x7ff;
                if (filled < 0x800) filled++;
            }
        }
        bit++;
    } while (left);
#else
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
#endif
    GlobalUnlock(mem);
    *out = mem;
    return size;
}
