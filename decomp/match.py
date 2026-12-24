"""Compiles the files of this folder and compares each function with WhiteAlb.exe, byte by byte.

  py decomp/match.py --vc <Visual C++ folder> --exe <WhiteAlb.exe> [-d NAME|all] [files...]

A function stands under a line `// FUNCTION 0x432560`, a global has a line `// SYMBOL 0x4662C0 g_rand`.
OK: every byte is the same, and every call, global and string leads to the same address or
contents. `code` compares the instructions with registers and stack offsets left out: near 100%
the structure of the source is right even where the bytes differ. The exe was built by
Visual C++ 5.0; another version gives other registers."""
import argparse, difflib, glob, os, re, struct, subprocess, sys, tempfile
from check import vc_env

HERE = os.path.dirname(os.path.abspath(__file__))


class Exe:
    def __init__(self, path):
        b = self.b = open(path, 'rb').read()
        p = struct.unpack_from('<I', b, 0x3c)[0]
        self.base = struct.unpack_from('<I', b, p + 52)[0]
        n, opt = struct.unpack_from('<H', b, p + 6)[0], struct.unpack_from('<H', b, p + 20)[0]
        self.secs = [struct.unpack_from('<4I', b, p + 24 + opt + 40 * i + 8) for i in range(n)]
        self.imports, d = {}, self.base + struct.unpack_from('<I', b, p + 24 + 104)[0]
        while True:
            ilt, _, _, name, iat = struct.unpack('<5I', self.rd(d, 20))
            if not name:
                break
            for i in range(4096):
                t = struct.unpack('<I', self.rd(self.base + (ilt or iat) + 4 * i, 4))[0]
                if not t:
                    break
                if not t >> 31:
                    self.imports[self.rd(self.base + t + 2, 64).split(b'\0')[0].decode()] = self.base + iat + 4 * i
            d += 20

    def rd(self, va, n):
        for vs, rva, rs, ro in self.secs:
            o = va - self.base - rva
            if 0 <= o < max(vs, rs):
                return self.b[ro + o:ro + max(o, min(o + n, rs))].ljust(n, b'\0')
        raise ValueError('nothing at %#x' % va)


def parse_obj(b):
    _, nsec, _, symoff, nsym, opt, _ = struct.unpack_from('<HHIIIHH', b, 0)
    syms, i = {}, 0
    while i < nsym:
        o = symoff + 18 * i
        if b[o:o + 4] == b'\0\0\0\0':
            q = symoff + 18 * nsym + struct.unpack_from('<I', b, o + 4)[0]
            name = b[q:b.index(b'\0', q)]
        else:
            name = b[o:o + 8].rstrip(b'\0')
        val, sec, typ, cls, aux = struct.unpack_from('<IhHBB', b, o + 8)
        # static variables: _name$S123, and in a function _?name@?1??function@@9@9
        syms[i] = (re.sub(r'\$S\d+$|^_\?(\w+)@\?.*', lambda m: '_' + m[1] if m[1] else '', name.decode('latin1')), val, sec, typ)
        i += 1 + aux
    secs = []
    for k in range(nsec):
        o = 20 + opt + 40 * k
        size, ptr, prel = struct.unpack_from('<III', b, o + 16)
        nrel = struct.unpack_from('<H', b, o + 32)[0]
        secs.append((b[ptr:ptr + size], [struct.unpack_from('<IIH', b, prel + 10 * r) for r in range(nrel)]))
    return syms, secs


def disasm(code, va):
    with tempfile.TemporaryDirectory() as td:
        f = os.path.join(td, 'f.bin')
        open(f, 'wb').write(code)
        t = subprocess.run(['objdump', '-D', '-b', 'binary', '-m', 'i386', '-M', 'intel', '--no-show-raw-insn',
                            '--adjust-vma=%#x' % va, f], capture_output=True, text=True).stdout
    return [re.sub(r'\s+', ' ', l.split(':', 1)[1]).strip() for l in t.splitlines() if re.match(r'\s+[0-9a-f]+:', l)]


def plain(l):
    l = re.sub(r'\b(e?[abcd]x|[abcd][lh]|e?[sd]i|e?bp)\b', 'R', l)
    l = re.sub(r'\[esp[^\]]*\]|\[R[+-]0x[0-9a-f]{1,3}\]', '[S]', l)
    return re.sub(r'^(j\w+|call|loop) 0x4\w+', r'\1', l)


def link(exe, symbols, obj, name, va):
    """The bytes of one function with its addresses filled in, and what could not be."""
    syms, secs = obj
    hit = [s for s in syms.values() if s[2] > 0 and s[3] == 0x20 and re.sub(r'@\d+$', '', s[0]) == '_' + name]
    if not hit:
        return None, ['not in the object']
    _, off, sec, _ = hit[0]
    data, rels = secs[sec - 1]
    ends = [s[1] for s in syms.values() if s[2] == sec and s[3] == 0x20 and s[1] > off]
    code, notes = bytearray(data[off:min(ends + [len(data)])]), []
    for rva, si, typ in rels:
        k = rva - off
        if not 0 <= k <= len(code) - 4:
            continue
        sn, sval, ssec, styp = syms[si]
        nm = re.sub(r'@\d+$', '', sn[1:] if sn.startswith('_') else sn)
        add = struct.unpack_from('<i', code, k)[0]
        if sn.startswith('__imp__'):
            tgt = exe.imports.get(nm[6:])
        elif nm in symbols:
            tgt = symbols[nm]
        elif ssec == sec:
            tgt = va + sval - off
        elif ssec > 0:                      # a string: the same contents will do
            d = secs[ssec - 1][0]
            lit = d[sval:d.index(b'\0', sval) + 1]
            tgt = struct.unpack('<i', exe.rd(va + k, 4))[0] - add
            try:
                same = exe.rd(tgt, len(lit)) == lit
            except ValueError:
                same = False
            if not same:
                notes.append('string %r elsewhere' % lit[:16])
                continue
        else:
            tgt = None
        if tgt is None:
            notes.append('no address for ' + nm)
            continue
        struct.pack_into('<I', code, k, (tgt + add - (va + k + 4 if typ == 0x14 else 0)) & 0xffffffff)
    while code and code[-1] in (0x90, 0xcc):
        code.pop()
    return bytes(code), notes


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--vc', default=os.environ.get('WA_VC'), required='WA_VC' not in os.environ)
    ap.add_argument('--exe', default=os.environ.get('WA_EXE'), required='WA_EXE' not in os.environ)
    ap.add_argument('--flags', default='/O2')
    ap.add_argument('-d', '--diff')
    ap.add_argument('files', nargs='*')
    a = ap.parse_args()
    exe = Exe(a.exe)
    every = [p for p in sorted(glob.glob(os.path.join(HERE, '*.c'))) if os.path.basename(p) != 'check.c']
    text = {p: open(p, encoding='utf-8').read() for p in every}
    symbols, funcs = {}, {}
    for p, t in text.items():
        for m in re.finditer(r'// SYMBOL (0x[0-9A-F]+) (\w+)', t):
            symbols[m[2]] = int(m[1], 16)
        funcs[p] = [(int(m[1], 16), m[2]) for m in re.finditer(r'// FUNCTION (0x[0-9A-F]+)\n[^\n(]*?(\w+)\(', t)]
        symbols.update((n, va) for va, n in funcs[p])
    starts = sorted(va for l in funcs.values() for va, _ in l)
    good = total = size = 0
    for p in [os.path.abspath(f) for f in a.files] or every:
        with tempfile.TemporaryDirectory() as td:
            r = subprocess.run([os.path.join(a.vc, 'bin', 'CL.EXE'), '/nologo', '/c', '/W3', *a.flags.split(), '/Foo.obj', p],
                               cwd=td, env=vc_env(a.vc), capture_output=True, text=True, errors='replace')
            if r.returncode:
                print(r.stdout + r.stderr)
                return 2
            obj = parse_obj(open(os.path.join(td, 'o.obj'), 'rb').read())
        print(os.path.basename(p))
        for va, name in funcs[p]:
            total += 1
            code, notes = link(exe, symbols, obj, name, va)
            if code is None:
                print('  ?    %#x %-16s %s' % (va, name, notes[0]))
                continue
            n = len(code)
            ok = not notes and code == exe.rd(va, n) and ((va + n) % 16 == 0 or exe.rd(va + n, 1)[0] in (0x90, 0xcc))
            if ok:
                good += 1
                size += n
                print('  OK   %#x %-16s %4d bytes' % (va, name, n))
                continue
            # the original's end: the first padding before a 16-byte boundary after a ret or jmp
            end = va + 1
            while end % 16 or not (exe.rd(end - 1, 1)[0] in (0x90, 0xc3, 0xcc) and end - va >= 0.7 * n) and end not in starts:
                end += 1
            orig = exe.rd(va, end - va).rstrip(b'\x90\xcc')
            x, y = disasm(orig, va), disasm(code, va)
            if len(orig) != n:                  # then the strings are looked for in the wrong place
                notes = [t for t in notes if not t.startswith('string')]
            like = difflib.SequenceMatcher(None, [plain(l) for l in x], [plain(l) for l in y], autojunk=False).ratio()
            print('  diff %#x %-16s %4d bytes, original %4d, code %3d%% %s' % (va, name, n, len(orig), 100 * like, '; '.join(sorted(set(notes)))))
            if a.diff in (name, 'all'):
                for l in difflib.unified_diff(x, y, 'original', 'ours', lineterm='', n=2):
                    print('      ' + l)
    print('%d of %d functions match (%d bytes)' % (good, total, size))
    return good != total


if __name__ == '__main__':
    sys.exit(main())
