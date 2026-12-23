"""Shows that the end of WhiteAlb.exe is the C library that came with Visual C++ 5.0.

  py decomp/libc.py --vc <Visual C++ folder> --exe <WhiteAlb.exe> [-v]

Every piece of code in LIBC.LIB is looked for from 0x4395B0 on. A piece counts when each byte is the
same outside the addresses the linker fills in, and when each name it refers to leads to one and the
same address everywhere. So these functions need no C here: the linker takes them from the library."""
import argparse, os, re, struct, sys
from match import Exe

FIRST, LAST = 0x4395B0, 0x43B2C0


def members(b):
    o, names = 8, b''
    while o + 60 <= len(b):
        name, size = b[o:o + 16].decode('latin1').strip(), int(b[o + 48:o + 58])
        d = b[o + 60:o + 60 + size]
        o += 60 + size + (size & 1)
        if name == '//':
            names = d
        elif name != '/':
            if name[0] == '/':
                k = int(name[1:])
                name = names[k:names.index(b'\0', k)].decode('latin1')
            yield re.split(r'[\\/]', name.rstrip('/'))[-1], d


def code(d):
    """the code sections of an object file: bytes, what the linker fills in, names in it"""
    machine, nsec, _, symoff, nsym, opt, _ = struct.unpack_from('<HHIIIHH', d, 0)
    if machine != 0x14c:
        return
    end, syms, i = symoff + 18 * nsym, {}, 0
    while i < nsym:
        o = symoff + 18 * i
        if d[o:o + 4] == b'\0\0\0\0':
            q = end + struct.unpack_from('<I', d, o + 4)[0]
            name = d[q:d.index(b'\0', q)]
        else:
            name = d[o:o + 8].rstrip(b'\0')
        val, sec, _, cls, aux = struct.unpack_from('<IhHBB', d, o + 8)
        syms[i] = name.decode('latin1'), val, sec, cls
        i += 1 + aux
    for k in range(nsec):
        size, ptr, prel, _, nrel, _, flags = struct.unpack_from('<4I2HI', d, 20 + opt + 40 * k + 16)
        if flags & 0x20 and size >= 8:
            rel = [struct.unpack_from('<IIH', d, prel + 10 * j) for j in range(nrel)]
            yield k + 1, d[ptr:ptr + size], [(o, syms[s], t) for o, s, t in rel], syms.values()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--vc', required=True)
    ap.add_argument('--exe', required=True)
    ap.add_argument('-v', action='store_true', help='list the pieces')
    a = ap.parse_args()
    exe = Exe(a.exe)
    text = exe.rd(FIRST, LAST - FIRST)
    lib = open(os.path.join(a.vc, 'lib', 'LIBC.LIB'), 'rb').read()
    found = {}
    for member, d in members(lib):
        for sec, raw, rel, syms in code(d):
            fill = {o + i for o, _, _ in rel for i in range(4)}
            pat = b''.join(b'.' if i in fill else re.escape(raw[i:i + 1]) for i in range(len(raw)))
            for m in re.finditer(b'(?s)(?=' + pat + b')', text):
                found.setdefault(FIRST + m.start(), []).append((member, sec, raw, rel, syms))
    # from the start, piece after piece; between them only what fills up to the next 16 bytes
    at, where, bad, rows, funcs = FIRST, {}, 0, [], 0
    for va in sorted(found):
        if va < at:
            continue
        gap = text[at - FIRST:va - FIRST]
        if len(gap) > 15 or gap.strip(b'\x90\xcc\0'):
            print('  %#x..%#x is not in the library' % (at, va))
            bad += 1
        # the same bytes in several members: the one whose names agree
        for member, sec, raw, rel, syms in found[va]:
            here = {n if c == 2 else (member, n, s): va + v for n, v, s, c in syms if s == sec and n[0] != '.'}
            for o, (n, v, s, c), t in rel:
                x = struct.unpack_from('<I', text, va - FIRST + o)[0]
                x = (x + va + o + 4 if t == 0x14 else x) - struct.unpack_from('<I', raw, o)[0]
                if t in (6, 0x14):
                    here.setdefault(n if c == 2 else (member, n, s, v), x & 0xffffffff)
                    if here[n if c == 2 else (member, n, s, v)] != x & 0xffffffff:
                        break
            else:
                if all(where.get(k, x) == x for k, x in here.items()):
                    break
        else:
            print('  %#x %s: names lead elsewhere' % (va, found[va][0][0]))
            bad += 1
            continue
        where.update(here)
        names = [n for n, v, s, c in syms if s == sec and c == 2] or ['(own to it)']
        funcs += 1
        rows.append('  OK   %#x %-14s %4d bytes  %s' % (va, member, len(raw), ', '.join(names)))
        at = va + len(raw)
    if a.v:
        print('\n'.join(rows))
    if LAST - at > 15:
        print('  %#x..%#x is not in the library' % (at, LAST))
        bad += 1
    print('%d pieces of LIBC.LIB, %#x..%#x (%d bytes), %d wrong' % (funcs, FIRST, at, at - FIRST, bad))
    sys.exit(bool(bad))


if __name__ == '__main__':
    main()
