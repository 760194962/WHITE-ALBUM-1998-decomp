"""Links WhiteAlb.exe again with Visual C++ 5.0's own LINK.EXE and compares it with the original.

  py decomp/build.py --vc <Visual C++ folder> --exe <WhiteAlb.exe> [--out FILE] [--keep DIR]

The code comes from the C files of this folder, the resources from game.rc, the C library and the import table from the libraries
of the compiler. What has no source yet is read from the original at build time and never kept here:
functions that are not written yet, the time of the build, and the order of the slots in the import table. The report says how much that is, so an
identical file alone does not mean that everything has a source. The file is for comparing only."""
import argparse, glob, os, re, struct, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from check import vc_env
from match import Exe, parse_obj, link

HERE = os.path.dirname(os.path.abspath(__file__))
SHARED = 0x467DC0                         # from here on they are linked as one
TEXT, TEXT_END = 0x401000, 0x4395A0         # the game's own code
DATA, DATA_END = 0x43D020, 0x44C1D0         # its data; behind that comes the C library's
BSS, BSS_END = 0x44E640, 0x467ADC         # variables without a value that belong to one file
COMMON, COMMON_END = 0x467DA4, 0x475604   # those that all files share stand behind the library's
LIBS = 'kernel32 user32 gdi32 winspool comdlg32 advapi32 shell32 ole32 oleaut32 uuid odbc32 odbccp32 winmm'.split()


def sources():
    text = {p: open(p, encoding='utf-8').read() for p in sorted(glob.glob(os.path.join(HERE, '*.c')))
            if os.path.basename(p) != 'check.c'}
    symbols, funcs = {}, {}
    for p, t in text.items():
        for m in re.finditer(r'// SYMBOL (0x[0-9A-F]+) (\w+)', t):
            symbols[m[2]] = int(m[1], 16)
        found = [(int(m[1], 16), m[2]) for m in re.finditer(r'// FUNCTION (0x[0-9A-F]+)\n[^\n(]*?(\w+)\(', t)]
        if not found:                                       # data.c
            continue
        funcs[p] = found
        symbols.update((n, va) for va, n in funcs[p])
    return symbols, funcs


def contents(exe, symbols, funcs, strings, path, raw):
    """The game's data as data.c and the strings of the other files give it, and notes. The tables stand
    where data.c says; a string stands where the original has it, if it is the same there."""
    t = open(path, encoding='utf-8').read()
    at = {m[2]: int(m[1], 16) for m in re.finditer(r'// GLOBAL (0x[0-9A-F]+)\n[^=\n]*?(\w+)(?:\[\d+\])* =', t)}
    known = {**symbols, **{n: va for l in funcs.values() for va, n in l}, **at}
    out, notes = bytearray(DATA_END - DATA), []

    def put(va, d):
        out[va - DATA:va - DATA + len(d)] = d
    syms, secs = parse_obj(raw)
    texts = dict(strings)
    for sn, val, sec, _ in sorted(syms.values(), key=lambda s: at.get(s[0][1:], 0)):
        va = at.get(sn[1:])
        if va is None or sec <= 0:
            continue
        body, rels = secs[sec - 1]
        end = min([s[1] for s in syms.values() if s[2] == sec and s[1] > val] + [len(body)])
        d = bytearray(body[val:end])
        for rva, si, _ in rels:
            if val <= rva < end:
                tn, tval, tsec, _ = syms[si]
                add = struct.unpack_from('<i', d, rva - val)[0]
                to = known.get(tn[1:])
                if to is None:
                    text = secs[tsec - 1][0][tval:]
                    text = text[:text.index(b'\0') + 1]
                    to = struct.unpack('<i', exe.rd(va + rva - val, 4))[0] - add
                    if not DATA <= to < DATA_END or exe.rd(to, len(text)) != text:
                        notes.append('%s: string %r elsewhere' % (sn, text))
                        continue
                    texts[to] = text
                struct.pack_into('<i', d, rva - val, to + add)
        put(va, d)                                          # with what fills up to the next in our object
    for va, d in texts.items():
        put(va, d)
    return bytes(out), notes


def coff(secs, syms):
    """an object file; secs: (name, bytes or size, flags), syms: (name, value, section)"""
    head, body, names, table = b'', b'', b'', b''
    at = 20 + 40 * len(secs)
    for name, d, flags in secs:
        raw = d if isinstance(d, bytes) else b''
        head += struct.pack('<8s6I2HI', name, 0, 0, len(raw) if raw else d, at + len(body) if raw else 0, 0, 0, 0, 0, flags)
        body += raw
    for name, val, sec in syms:
        b = name.encode()
        n = b.ljust(8, b'\0') if len(b) <= 8 else struct.pack('<II', 0, 4 + len(names))
        if len(b) > 8:
            names += b + b'\0'
        table += n + struct.pack('<IhHBB', val, sec, 0, 2, 0)
    return (struct.pack('<HHIIIHH', 0x14c, len(secs), 0, at + len(body), len(syms), 0, 0) + head + body + table +
            struct.pack('<I', 4 + len(names)) + names)


def icon():
    """icon.txt as an .ico file: 32 x 32 points, a digit is one of the 16 colours of Windows, a dot lets through"""
    rows = open(os.path.join(HERE, 'icon.txt')).read().split()[::-1]            # the lowest line comes first
    colours = [(0, 0, 0), (128, 0, 0), (0, 128, 0), (128, 128, 0), (0, 0, 128), (128, 0, 128), (0, 128, 128), (192, 192, 192),
               (128, 128, 128), (255, 0, 0), (0, 255, 0), (255, 255, 0), (0, 0, 255), (255, 0, 255), (0, 255, 255), (255, 255, 255)]
    image = (struct.pack('<IiiHHIIiiII', 40, 32, 64, 1, 4, 0, 640, 0, 0, 0, 0) + b''.join(bytes((b, g, r, 0)) for r, g, b in colours) +
             b''.join(bytes.fromhex(r.replace('.', '0')) for r in rows) +
             b''.join(struct.pack('>I', int(''.join('01'[c == '.'] for c in r), 2)) for r in rows))
    return struct.pack('<HHHBBBBHHII', 0, 1, 1, 32, 32, 16, 0, 1, 4, len(image), 22) + image


def resources(vc, td):
    """game.rc through the resource compiler"""
    text = open(os.path.join(HERE, 'game.rc'), encoding='utf-8').read()
    open(os.path.join(td, 'game.rc'), 'wb').write(text.encode('cp932'))
    open(os.path.join(td, 'game.ico'), 'wb').write(icon())
    out = os.path.join(td, 'game.res')
    r = subprocess.run([os.path.join(vc, 'bin', 'RC.EXE'), '/c932', '/i' + HERE, '/fo' + out, 'game.rc'], cwd=td,
                       env=vc_env(vc), capture_output=True, text=True, errors='replace')
    if r.returncode:
        sys.exit(r.stdout + r.stderr)
    return out


def imports(exe):
    """dll: (where the name is, the name, its slot in the first table, in the second), in the order of the file"""
    b, out = exe.b, {}
    at = exe.base + struct.unpack_from('<I', b, struct.unpack_from('<I', b, 60)[0] + 128)[0]
    while True:
        names, _, _, dll, slots = struct.unpack('<5I', exe.rd(at, 20))
        if not dll:
            return out
        l, k = out.setdefault(exe.rd(exe.base + dll, 32).split(b'\0')[0].decode(), []), 0
        while True:
            v = struct.unpack('<I', exe.rd(exe.base + names + k, 4))[0]
            if not v:
                break
            l.append((v, exe.rd(exe.base + v + 2, 64).split(b'\0')[0].decode(), (exe.base + names + k, exe.base + slots + k)))
            k += 4
        at += 20


def rearrange(b, new, exe):
    """The linker sorts the slots of the imports with a method that leaves equals in any order, and the
    one that linked the original left another. So the slots change places here, and the code with them."""
    offset = lambda va: next(ro + va - new.base - rva for _, rva, rs, ro in new.secs if 0 <= va - new.base - rva < rs)
    want, have, moved = imports(exe), imports(new), {}
    if {d: {x[1] for x in l} for d, l in want.items()} != {d: {x[1] for x in l} for d, l in have.items()}:
        return False
    for d in want:
        where = {n: (v, at) for v, n, at in have[d]}
        for (_, n, _), (_, _, to) in zip(want[d], have[d]):
            v, at = where[n]
            moved[at[1]] = to[1]
            # the number beside the name comes from the import library; that of USER32 was another one
            struct.pack_into('<2s', b, offset(new.base + v), exe.rd(exe.base + v, 2))
            for t in to:
                struct.pack_into('<I', b, offset(t), v)
    start = offset(TEXT)
    k, end = start, start + new.secs[0][0]
    while k < end - 3:                                      # every address of a slot in the code
        v = struct.unpack_from('<I', b, k)[0]
        if v in moved:
            struct.pack_into('<I', b, k, moved[v])
            k += 4
        else:
            k += 1
    return True


def rework(exe, symbols, funcs, there, missing, strings, raw):
    """One object: strings and globals are looked for in the data object, functions without C are put in."""
    b, (syms, secs) = bytearray(raw), parse_obj(raw)
    symoff, nsym = struct.unpack_from('<II', b, 8)
    where, extra, notes = {}, {}, []
    code = {s[2] for s in syms.values() if s[3] == 0x20 and s[2] > 0}
    funcs = sorted(funcs)
    off = {re.sub(r'@\d+$', '', s[0])[1:]: (s[2], s[1]) for s in syms.values() if s[2] in code and s[3] == 0x20}
    got = [(off[n], va, n) for va, n in funcs if n in off]
    if [x[1] for x in sorted(got)] != [x[1] for x in got]:
        notes.append('functions in another order than in the exe')
    for (fs, o), va, name in got:
        body, rels = secs[fs - 1]
        end = min([x for q, x in off.values() if q == fs and x > o] + [len(body)])
        same = link(exe, symbols, (syms, secs), name, va)
        if same[1] or same[0] != exe.rd(va, len(same[0])):
            notes.append(name + ' is not the same')
        for rva, si, typ in rels:
            sn, val, sec, _ = syms[si]
            if o <= rva < end and sec > 0 and sec not in code:
                add = struct.unpack_from('<i', body, rva)[0]
                where.setdefault(si, set()).add(struct.unpack('<i', exe.rd(va + rva - o, 4))[0] - add)
    for i, (sn, val, sec, typ) in syms.items():
        if sec > 0 and sec not in code:
            o, plain = symoff + 18 * i, sn[1:]
            if plain in symbols:
                b[o + 8:o + 18] = struct.pack('<IhHBB', 0, 0, 0, 2, 0)
            elif i in where:
                if len(where[i]) > 1:
                    notes.append('%s stands at %s' % (sn, ', '.join('%#x' % x for x in where[i])))
                va = min(where[i])
                b[o:o + 18] = struct.pack('<8sIhHBB', b'd%x' % va, 0, 0, 0, 2, 0)
                extra['d%x' % va] = va
                text = secs[sec - 1][0][val:]
                strings[va] = text[:text.index(b'\0') + 1]
    for k in range(len(secs)):
        o = 20 + 40 * k
        if b[o:o + 5] in (b'.data', b'.bss\0', b'.rdat'):
            struct.pack_into('<I', b, o + 36, struct.unpack_from('<I', b, o + 36)[0] & ~0x1000 | 0x800)
            struct.pack_into('<III', b, o + 16, 0, 0, 0)
            struct.pack_into('<H', b, o + 32, 0)
    table, names = b[symoff:symoff + 18 * nsym], b[symoff + 18 * nsym + 4:]
    del b[symoff:]

    def named(n):
        names.extend(n.encode() + b'\0')
        return struct.pack('<II', 0, len(names) + 3 - len(n))
    # what is called by another name than the one it has in its own file
    for i, (sn, val, sec, typ) in syms.items():
        real = there.get(symbols.get(sn[1:]))
        if (sec == 0 or sec > 0 and sec not in code) and real and real != sn[1:]:
            table[18 * i:18 * i + 8] = named('_' + real)
        elif sec > 0 and sec not in code and sn[1:] in symbols:     # a static one, without its $S123
            table[18 * i:18 * i + 8] = named(sn)
    # the common variables from SHARED on: one symbol and the distance from it
    far = {i: symbols[s[0][1:]] - SHARED for i, s in syms.items()
           if s[2] == 0 and SHARED <= symbols.get(s[0][1:], 0) < COMMON_END}
    for i in far:
        table[18 * i:18 * i + 8] = named('shared')
        table[18 * i + 8:18 * i + 12] = bytes(4)
    for k in range(len(secs)):
        ptr = struct.unpack_from('<I', raw, 20 + 40 * k + 20)[0]
        for rva, si, _ in secs[k][1]:
            if si in far:
                struct.pack_into('<i', b, ptr + rva, struct.unpack_from('<i', raw, ptr + rva)[0] + far[si])
    # a function without C: its bytes from the exe go behind the one before it
    for va, end, name in missing:
        before = [x for x in got if x[1] < va and va <= max(f[0] for f in funcs)]
        if before:
            (fs, o), pva, _ = max(before, key=lambda x: x[1])
            h = 20 + 40 * (fs - 1)
            at, size = struct.unpack_from('<I', b, h + 20)[0], len(secs[fs - 1][0])
            body = bytes(b[at:at + size]).ljust(va - pva + o, b'\x90') + exe.rd(va, (end - va + 15) // 16 * 16)
            struct.pack_into('<II', b, h + 16, len(body), len(b))
            b += body
            table += named('_' + name) + struct.pack('<IhHBB', va - pva + o, fs, 0x20, 2, 0)
            nsym += 1
    struct.pack_into('<II', b, 8, len(b), nsym)
    b += table + struct.pack('<I', len(names) + 4) + names
    return bytes(b), extra, notes


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--vc', default=os.environ.get('WA_VC'), required='WA_VC' not in os.environ)
    ap.add_argument('--exe', default=os.environ.get('WA_EXE'), required='WA_EXE' not in os.environ)
    ap.add_argument('--out')
    ap.add_argument('--keep')
    a = ap.parse_args()
    exe = Exe(a.exe)
    symbols, funcs = sources()
    temp = None if a.keep else tempfile.TemporaryDirectory()
    td = os.path.abspath(a.keep) if a.keep else temp.name
    os.makedirs(td, exist_ok=True)

    def cc(p):
        o = os.path.join(td, os.path.basename(p)[:-2] + '.obj')
        r = subprocess.run([os.path.join(a.vc, 'bin', 'CL.EXE'), '/nologo', '/c', '/W3', '/O2', '/Fo' + o, p], cwd=td,
                           env=vc_env(a.vc), capture_output=True, text=True, errors='replace')
        if r.returncode:
            sys.exit(r.stdout + r.stderr)
        return o
    order = sorted(funcs, key=lambda p: min(funcs[p])[0])
    with ThreadPoolExecutor(8) as ex:
        objs = list(ex.map(cc, order))
    there = {va: n for l in funcs.values() for va, n in l}
    for n, va in sorted(symbols.items()):
        if va >= DATA:
            there[va] = n                               # of several names for a variable the last one
    missing = []
    for n, va in sorted(symbols.items(), key=lambda x: x[1]):
        if TEXT <= va < TEXT_END and va not in there and va not in [m[0] for m in missing]:
            end = min(x for x in there if x > va)
            missing.append((va, va + len(exe.rd(va, end - va).rstrip(b'\x90')), n))
    extra, strings = {}, {}
    for p, o in zip(order, objs):
        raw, e, notes = rework(exe, symbols, funcs[p], there, missing, strings, open(o, 'rb').read())
        open(o, 'wb').write(raw)
        extra.update(e)
        for n in notes:
            print(os.path.basename(p) + ': ' + n)
    names = {('_' + n if n in symbols else n): va for n, va in {**symbols, **extra}.items() if va >= DATA}
    place, shared = [], []
    for n, va in sorted(names.items()):
        if DATA <= va < DATA_END:
            place.append((n, va - DATA, 1))
        elif BSS <= va < BSS_END:
            place.append((n, va - BSS, 2))
        elif COMMON <= va < COMMON_END:
            shared.append((va, n))
        else:
            print('%s %#x is none of the game\'s' % (n, va))
    shared.sort()
    alone = sorted((va, there[va]) for va in {x[0] for x in shared} if va < SHARED)
    ends = [va for va, _ in alone[1:]] + [SHARED]
    # no section, but a size: common variables. The linker lays them out from the last to the first.
    place += [('shared', COMMON_END - SHARED, 0)] + [('_' + n, e - va, 0) for (va, n), e in zip(alone, ends)][::-1]
    path = os.path.join(HERE, 'data.c')
    values, notes = contents(exe, symbols, funcs, strings, path, open(cc(path), 'rb').read())
    for n in notes:
        print('data.c: ' + n)
    data = os.path.join(td, 'data_.obj')
    open(data, 'wb').write(coff([(b'.data', values, 0xc0300040), (b'.bss', BSS_END - BSS, 0xc0300080)], place))
    # The exe names comdlg32.dll but takes nothing from it: a function that nobody called used it.
    gone = os.path.join(td, 'gone_.c')
    open(gone, 'w').write('#include <windows.h>\n#include <commdlg.h>\nvoid gone(OPENFILENAME *p) { GetOpenFileName(p); }\n')
    objs.append(cc(gone))
    res = resources(a.vc, td)
    tool = os.path.join(a.vc, 'bin', 'LINK.EXE')

    def run(*args):
        r = subprocess.run([tool, *args, '/nologo'], cwd=td, env=vc_env(a.vc), capture_output=True, text=True, errors='replace')
        if r.returncode:
            sys.exit(r.stdout[-4000:] + r.stderr)
    # WINNLSEnableIME is not in the user32.lib of this compiler
    open(os.path.join(td, 'ime_.def'), 'w').write('LIBRARY USER32.dll\nEXPORTS\n    WINNLSEnableIME@8\n')
    run('/lib', '/machine:I386', '/def:ime_.def', '/out:ime_.lib')
    lib = bytearray(open(os.path.join(td, 'ime_.lib'), 'rb').read())
    for m in re.finditer(rb'`\n(?=\x4c\x01)', bytes(lib)):          # the name in the dll has no @8
        for k in range(struct.unpack_from('<H', lib, m.end() + 2)[0]):
            h = m.end() + 20 + 40 * k
            size, ptr = struct.unpack_from('<II', lib, h + 16)
            if lib[m.end() + ptr + 2:m.end() + ptr + 19] == b'WINNLSEnableIME@8':
                lib[m.end() + ptr + 17:m.end() + ptr + 19] = b'\0\0'
                struct.pack_into('<I', lib, h + 16, 18)
    open(os.path.join(td, 'ime_.lib'), 'wb').write(lib)
    run('/lib', '/out:user32w.lib', os.path.join(a.vc, 'lib', 'user32.lib'), 'ime_.lib')
    libs = [l.replace('user32', 'user32w') + '.lib' for l in LIBS]
    out = os.path.abspath(a.out or os.path.join(td, 'WhiteAlb.exe'))
    # The names of the imports stand in the order in which the linker first met them, which is that of
    # the objects but for a few. An object that only names them comes first and puts those right.
    full = {}
    for l in libs:
        p = os.path.join(td, l)
        for m in re.finditer(rb'__imp__(\w+?)(@\d+)?\0', open(p if os.path.exists(p) else os.path.join(a.vc, 'lib', l), 'rb').read()):
            full[m[1].decode()] = m[0][:-1].decode()
    full['WINNLSEnableIME'] = '_WINNLSEnableIME@8'          # called without __declspec(dllimport)
    used = set(re.findall(rb'_(?:_imp__)?(\w+?)@\d+\0', b''.join(open(o, 'rb').read() for o in objs)))
    first = [n for _, n in sorted((v, n) for l in imports(exe).values() for v, n, _ in l) if n.encode() in used]
    open(os.path.join(td, 'order_.obj'), 'wb').write(coff([(b'.bss', 0, 0xc0300080)], [(full[n], 0, 0) for n in first]))
    run('/subsystem:windows', '/incremental:no', '/machine:I386', '/opt:ref,noicf', '/map:out.map', '/out:' + out,
        'order_.obj', *objs, data, res, *libs)
    b, o = bytearray(open(out, 'rb').read()), exe.b
    p, q = struct.unpack_from('<I', b, 60)[0], struct.unpack_from('<I', o, 60)[0]
    b[p + 8:p + 12] = o[q + 8:q + 12]                       # the time of the build
    if not rearrange(b, Exe(out), exe):
        print('the imports are not those of the original')
    dirs, k = [0], 0                                        # the time in every directory of the resources
    top, old = Exe(out).secs[-1][3], exe.secs[-1][3]
    while k < len(dirs):
        at = dirs[k]
        b[top + at + 4:top + at + 8] = o[old + at + 4:old + at + 8]
        for i in range(sum(struct.unpack_from('<HH', b, top + at + 12))):
            v = struct.unpack_from('<I', b, top + at + 20 + 8 * i)[0]
            if v >> 31:
                dirs.append(v & 0x7fffffff)
        k += 1
    open(out, 'wb').write(b)
    new = Exe(out)
    print('taken from the original: functions without C %d (%s), the build time,\n'
          '  and the order and numbers of the imports' % (sum(m[1] - m[0] for m in missing),
                                                       ', '.join(m[2] for m in missing) or 'none'))
    for k, (x, y) in enumerate(zip(exe.secs, new.secs)):
        d, e = o[x[3]:x[3] + x[2]], b[y[3]:y[3] + y[2]]
        diff = [i for i in range(max(len(d), len(e))) if d[i:i + 1] != e[i:i + 1]]
        print('%-7s original %s ours %s: %d bytes differ%s' % (
            o[q + 24 + 224 + 40 * k:][:8].rstrip(b'\0').decode(), [hex(v) for v in x], [hex(v) for v in y], len(diff),
            ', the first at %#x' % (exe.base + x[1] + diff[0]) if diff else ''))
    print('header: %d bytes differ' % sum(u != v for u, v in zip(o[:0x400], b[:0x400])))
    print('identical' if bytes(b) == o else '%d of %d bytes differ' % (sum(u != v for u, v in zip(o, b)) + abs(len(o) - len(b)), len(o)))
    return bytes(b) != o


if __name__ == '__main__':
    sys.exit(main())
