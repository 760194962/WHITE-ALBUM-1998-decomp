"""Patch the original WhiteAlb.exe (Ver.2.01): hold Ctrl to skip text, read or not.

usage: py -3 tools/patch_ctrl_skip.py <WhiteAlb.exe in> <patched exe out>

The exe has no Ctrl key: only the menu's 見た文章を速く skips, and only text already
read. Its skip state is [0x47432c] (with [0x459738]), set by 0x424c20 when the
current message is read ([0x468230]) and the menu flag [0x4712fc] is on.

The patch hooks the input poll 0x432960, which the message pump (0x4388bb) calls
every frame right after GetKeyboardState fills 0x464bd8[256]:
  Ctrl down: turn skipping on (as 0x424c20 does, with the redraw flag 0x472b8c).
  Ctrl up:   if Ctrl turned it on, turn it back off unless the menu skip would
             keep it (message read and 見た文章を速く on).
The code goes in the .text slack after 0x43b2c6 and a state byte at 0x475f00, the
zero tail of .data's last page. Nothing of the game is copied here: only the
addresses it patches and the bytes it expects to find there.
"""
import struct, sys

HOOK_VA, HOOK_ORIG, HOOK_BACK = 0x43299b, bytes.fromhex('a0d94b4600'), 0x4329a0
CAVE_VA, FLAG = 0x43b2d0, 0x475f00


def d32(v):
    return struct.pack('<I', v)


def cave_code():
    c = bytearray()
    lab, fix = {}, []

    def jcc(op, name):           # short jump, fixed up later
        c.extend([op, 0]); fix.append((len(c) - 1, name))

    def mov_d(addr, v):          # mov dword [addr], imm32
        c.extend(b'\xc7\x05' + d32(addr) + d32(v))

    def cmp_d0(addr):            # cmp dword [addr], 0
        c.extend(b'\x83\x3d' + d32(addr) + b'\x00')

    c.extend(b'\xf6\x05' + d32(0x464be9) + b'\x80')   # test byte [VK_CONTROL], 0x80
    jcc(0x74, 'up')
    cmp_d0(0x459738); jcc(0x75, 'on')
    mov_d(0x472b8c, 1)                                # entering skip: redraw (0x424c42)
    lab['on'] = len(c)
    mov_d(0x459738, 1); mov_d(0x47432c, 1)
    c.extend(b'\xc6\x05' + d32(FLAG) + b'\x01')       # Ctrl turned it on
    jcc(0xeb, 'done')
    lab['up'] = len(c)
    c.extend(b'\x80\x3d' + d32(FLAG) + b'\x00'); jcc(0x74, 'done')
    c.extend(b'\xc6\x05' + d32(FLAG) + b'\x00')
    cmp_d0(0x468230); jcc(0x74, 'clr')                # message not read
    cmp_d0(0x4712fc); jcc(0x75, 'done')               # menu skip on: keep it
    lab['clr'] = len(c)
    mov_d(0x459738, 0); mov_d(0x47432c, 0)
    lab['done'] = len(c)
    c.extend(HOOK_ORIG)                               # mov al, [0x464bd9]
    c.append(0xe9); c.extend(d32((HOOK_BACK - (CAVE_VA + len(c) + 4)) & 0xffffffff))
    for at, name in fix:
        rel = lab[name] - (at + 1)
        assert -128 <= rel < 128
        c[at] = rel & 0xff
    return bytes(c)


def sections(d):
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    n = struct.unpack_from('<H', d, pe + 6)[0]
    so = pe + 24 + struct.unpack_from('<H', d, pe + 20)[0]
    return [struct.unpack_from('<8sIIII', d, so + 40 * i) for i in range(n)]


def file_off(secs, va):
    for _, vs, va0, rs, ro in secs:
        if va0 <= va - 0x400000 < va0 + rs:
            return ro + va - 0x400000 - va0
    raise ValueError(hex(va))


def main(src, dst):
    d = bytearray(open(src, 'rb').read())
    secs = sections(d)
    text = next(s for s in secs if s[0].rstrip(b'\0') == b'.text')
    data = next(s for s in secs if s[0].rstrip(b'\0') == b'.data')
    code = cave_code()
    h = file_off(secs, HOOK_VA)
    c = file_off(secs, CAVE_VA)
    if d[h:h + 5] == b'\xe9' + d32(CAVE_VA - (HOOK_VA + 5)) and d[c:c + len(code)] == code:
        sys.exit('already patched')
    if bytes(d[h:h + 5]) != HOOK_ORIG:
        sys.exit('not WhiteAlb.exe Ver.2.01 (hook bytes differ)')
    # the cave must lie in .text's zero slack, the flag in .data's last page past its size
    assert 0x400000 + text[2] + text[1] <= CAVE_VA and CAVE_VA + len(code) <= 0x400000 + text[2] + text[3]
    assert not any(d[c:c + len(code)])
    end = 0x400000 + data[2] + data[1]
    assert end <= FLAG < (end + 0xfff) & ~0xfff
    d[c:c + len(code)] = code
    d[h:h + 5] = b'\xe9' + d32(CAVE_VA - (HOOK_VA + 5))
    open(dst, 'wb').write(d)
    print('patched %d bytes of code at %#x, hook at %#x -> %s' % (len(code), CAVE_VA, HOOK_VA, dst))


if __name__ == '__main__':
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
