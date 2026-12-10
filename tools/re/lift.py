"""Mechanical x86 -> C lifter for WhiteAlb.exe v2.01 game-logic functions.

Translates a closed set of pure logic functions (event scheduling, date checks, ...)
instruction by instruction into C that keeps x86 semantics: 32-bit registers, flags,
an emulated stack, and memory mapped by original address:
  0x471360 .. +WA_SAV_SLOT_SIZE  -> g_wa_state.raw (the save block lives there in RAM)
  small static tables            -> copied as numbers into the generated file
  anything else                  -> sparse shadow RAM (scratch globals)
CRT rand (0x436f30) is replaced by an MSVC-compatible LCG.

usage: WA_EXE=<WhiteAlb.exe v2.01> py -3 lift.py src/x86_logic.c <root ...> [s:<ui stub> ...]
(the exact command is in tools/re/lift.sh)
"""
import os, sys, struct
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_REG, X86_OP_IMM, X86_OP_MEM

PE = os.environ.get('WA_EXE', 'WhiteAlb.exe')
d = open(PE, 'rb').read()
pe = struct.unpack_from('<I', d, 0x3c)[0]
nsec = struct.unpack_from('<H', d, pe + 6)[0]
opt = struct.unpack_from('<H', d, pe + 20)[0]
IMAGE = struct.unpack_from('<I', d, pe + 24 + 28)[0]
secs = []
for i in range(nsec):
    o = pe + 24 + opt + i * 40
    name = d[o:o + 8].rstrip(b'\0').decode()
    vs, va, rs, ro = struct.unpack_from('<IIII', d, o + 8)
    secs.append((name, IMAGE + va, max(vs, rs), ro, rs))

def rd(va, n):
    for name, base, size, ro, rs in secs:
        if base <= va < base + size:
            off = va - base
            b = d[ro + off: ro + min(off + n, rs)]
            return b + b'\0' * (n - len(b))
    raise ValueError(hex(va))

def is_text(va): return secs[0][1] <= va < secs[0][1] + secs[0][2]

md = Cs(CS_ARCH_X86, CS_MODE_32)
md.detail = True
SAVE_LO, SAVE_HI = 0x471360, 0x471360 + 6004
RAND = 0x436f30
BUILTIN = {0x4370b0: 'x86_memcpy();', 0x4325a0: 'x86_strcpy();'}   # MSVC CRT, cdecl (dst, src[, n])
STUBS = set()   # UI functions: calls become no-ops (eax = 0); the port draws its own UI
TAIL_DIST = 0x400

def insn(a):
    return next(md.disasm(rd(a, 16), a))

def jump_table(ins, fstart):
    """indirect jmp [reg*4 + tbl] -> list of targets"""
    op = ins.operands[0]
    if op.type != X86_OP_MEM or op.mem.scale != 4 or op.mem.base != 0:
        raise ValueError('unsupported indirect jmp at %x' % ins.address)
    tbl = op.mem.disp & 0xffffffff
    out = []
    for i in range(256):
        t = struct.unpack('<I', rd(tbl + 4 * i, 4))[0]
        if not (fstart - 0x40 <= t < fstart + 0x1000): break
        out.append(t)
    return out

def sweep(f):
    body = {}; work = [f]; tables = {}
    while work:
        a = work.pop()
        while a not in body:
            i = insn(a); body[a] = i; m = i.mnemonic
            if m in ('ret',): break
            if m == 'jmp':
                op = i.operands[0]
                if op.type == X86_OP_IMM:
                    t = op.imm & 0xffffffff
                    if abs(t - f) > TAIL_DIST: break
                    a = t; continue
                tables[a] = jump_table(i, f)
                work.extend(tables[a]); break
            if m.startswith('j'):
                work.append(i.operands[0].imm & 0xffffffff)
            a += i.size
    return body, tables

R32 = {'eax', 'ecx', 'edx', 'ebx', 'esp', 'ebp', 'esi', 'edi'}
R8 = {'al': ('eax', 0), 'cl': ('ecx', 0), 'dl': ('edx', 0), 'bl': ('ebx', 0),
      'ah': ('eax', 8), 'ch': ('ecx', 8), 'dh': ('edx', 8), 'bh': ('ebx', 8)}
R16 = {'ax': 'eax', 'cx': 'ecx', 'dx': 'edx', 'bx': 'ebx', 'si': 'esi', 'di': 'edi', 'bp': 'ebp'}
static_refs = set()

def addr_expr(m):
    parts = []
    if m.base: parts.append(ins_reg(m.base))
    if m.index: parts.append('%s*%d' % (ins_reg(m.index), m.scale))
    disp = m.disp & 0xffffffff
    if disp or not parts: parts.append('0x%xu' % disp)
    if not m.base and not m.index: static_refs.add(disp)
    elif disp > 0x400000: static_refs.add(disp)
    return '(uint32_t)(' + ' + '.join(parts) + ')'

CUR = None
def ins_reg(r): return CUR.reg_name(r)

def get(op, ins):
    if op.type == X86_OP_IMM: return '0x%xu' % (op.imm & 0xffffffff)
    if op.type == X86_OP_REG:
        n = ins.reg_name(op.reg)
        if n in R32: return n
        if n in R8:
            r, sh = R8[n]; return '((%s >> %d) & 0xffu)' % (r, sh)
        if n in R16: return '(%s & 0xffffu)' % R16[n]
        raise ValueError(n)
    return 'RD(%s, %d)' % (addr_expr(op.mem), op.size)

def put(op, ins, val):
    if op.type == X86_OP_REG:
        n = ins.reg_name(op.reg)
        if n in R32: return '%s = (uint32_t)(%s);' % (n, val)
        if n in R8:
            r, sh = R8[n]
            return '%s = (%s & ~(0xffu << %d)) | (((uint32_t)(%s) & 0xffu) << %d);' % (r, r, sh, val, sh)
        if n in R16:
            r = R16[n]; return '%s = (%s & 0xffff0000u) | ((uint32_t)(%s) & 0xffffu);' % (r, r, val)
    if op.type == X86_OP_MEM:
        return 'WR(%s, %d, %s);' % (addr_expr(op.mem), op.size, val)
    raise ValueError

def size_of(op, ins):
    return op.size

COND = {'je': 'zf', 'jne': '!zf', 'jl': '(sf != of)', 'jge': '(sf == of)', 'jle': '(zf || sf != of)',
        'jg': '(!zf && sf == of)', 'jb': 'cf', 'jae': '!cf', 'ja': '(!cf && !zf)', 'jbe': '(cf || zf)',
        'js': 'sf', 'jns': '!sf'}

def fname(a): return 'F_%06x' % a

def lift(f):
    global CUR
    body, tables = sweep(f)
    targets = set()
    for a, i in body.items():
        if i.mnemonic.startswith('j') and i.operands[0].type == X86_OP_IMM:
            t = i.operands[0].imm & 0xffffffff
            if t in body: targets.add(t)
    for ts in tables.values(): targets.update(ts)
    out = ['static void %s(void) {' % fname(f)]
    order = sorted(body)
    callees = set()
    for idx, a in enumerate(order):
        i = body[a]; CUR = i; m = i.mnemonic; ops = i.operands
        if a in targets: out.append('L_%06x:' % a)
        # fallthrough to non-consecutive address -> explicit goto
        c = None
        if m == 'mov':
            c = put(ops[0], i, get(ops[1], i))
        elif m in ('movzx',):
            c = put(ops[0], i, get(ops[1], i))
        elif m == 'movsx':
            bits = ops[1].size * 8
            c = put(ops[0], i, '(uint32_t)(int32_t)(int%d_t)%s' % (bits, get(ops[1], i)))
        elif m == 'lea':
            c = put(ops[0], i, addr_expr(ops[1].mem))
        elif m in ('cmp', 'sub', 'add', 'and', 'or', 'xor', 'test'):
            n = ops[0].size
            fn = {'cmp': 'SUB', 'sub': 'SUB', 'add': 'ADD', 'and': 'LOG', 'test': 'LOG', 'or': 'LOG', 'xor': 'LOG'}[m]
            opc = {'and': '&', 'test': '&', 'or': '|', 'xor': '^'}.get(m)
            a0, a1 = get(ops[0], i), get(ops[1], i)
            if fn == 'LOG':
                expr = 'LOG((%s) %s (%s), %d)' % (a0, opc, a1, n)
            else:
                expr = '%s(%s, %s, %d)' % (fn, a0, a1, n)
            c = (put(ops[0], i, expr) if m not in ('cmp', 'test') else '(void)%s;' % expr)
        elif m in ('sbb', 'adc'):
            n = ops[0].size
            fn = 'SBB' if m == 'sbb' else 'ADC'
            c = put(ops[0], i, '%s(%s, %s, %d)' % (fn, get(ops[0], i), get(ops[1], i), n))
        elif m in ('inc', 'dec'):
            n = ops[0].size
            c = put(ops[0], i, '%s(%s, %d)' % (m.upper(), get(ops[0], i), n))
        elif m == 'neg':
            c = put(ops[0], i, 'NEG(%s, %d)' % (get(ops[0], i), ops[0].size))
        elif m in ('shl', 'shr', 'sar'):
            cnt = get(ops[1], i) if len(ops) > 1 else '1u'
            c = put(ops[0], i, '%s(%s, %s, %d)' % (m.upper(), get(ops[0], i), cnt, ops[0].size))
        elif m.startswith('set'):
            c = put(ops[0], i, '(%s) ? 1u : 0u' % COND['j' + m[3:]])
        elif m == 'push':
            c = 'PUSH(%s);' % get(ops[0], i)
        elif m == 'pop':
            c = 'esp += 4; ' + put(ops[0], i, 'RD(esp - 4, 4)')
        elif m == 'cdq':
            c = 'edx = (eax & 0x80000000u) ? 0xffffffffu : 0u;'
        elif m == 'div':
            c = '{ uint64_t n_ = ((uint64_t)edx << 32) | eax; uint32_t d_ = %s; eax = (uint32_t)(n_ / d_); edx = (uint32_t)(n_ %% d_); }' % get(ops[0], i)
        elif m == 'idiv':
            c = '{ int64_t n_ = (int64_t)(((uint64_t)edx << 32) | eax); int32_t d_ = (int32_t)%s; eax = (uint32_t)(int32_t)(n_ / d_); edx = (uint32_t)(int32_t)(n_ %% d_); }' % get(ops[0], i)
        elif m == 'mul':
            c = '{ uint64_t p_ = (uint64_t)eax * %s; eax = (uint32_t)p_; edx = (uint32_t)(p_ >> 32); cf = of = (edx != 0); }' % get(ops[0], i)
        elif m == 'imul':
            if len(ops) == 1:
                c = '{ int64_t p_ = (int64_t)(int32_t)eax * (int32_t)%s; eax = (uint32_t)p_; edx = (uint32_t)((uint64_t)p_ >> 32); }' % get(ops[0], i)
            elif len(ops) == 2:
                c = put(ops[0], i, '(uint32_t)((int32_t)%s * (int32_t)%s)' % (get(ops[0], i), get(ops[1], i)))
            else:
                c = put(ops[0], i, '(uint32_t)((int32_t)%s * (int32_t)%s)' % (get(ops[1], i), get(ops[2], i)))
        elif m == 'rep movsd':
            c = 'while (ecx) { WR(edi, 4, RD(esi, 4)); edi += 4; esi += 4; ecx--; }'
        elif m == 'stosd' or i.mnemonic == 'rep stosd':
            c = 'while (ecx) { WR(edi, 4, eax); edi += 4; ecx--; }'
        elif m == 'nop':
            c = ''
        elif m == 'ret':
            n = ops[0].imm if ops else 0
            c = 'esp += %du; return;' % (4 + n)
        elif m == 'call':
            t = ops[0].imm & 0xffffffff
            if t == RAND: c = 'eax = msvc_rand();'
            elif t in BUILTIN: c = BUILTIN[t]
            elif t in STUBS: c = 'eax = 0; /* UI stub */'
            else:
                callees.add(t); c = 'esp -= 4; %s();' % fname(t)
        elif m == 'jmp':
            op = ops[0]
            if op.type == X86_OP_IMM:
                t = op.imm & 0xffffffff
                if t in body: c = 'goto L_%06x;' % t
                elif t in STUBS: c = 'eax = 0; esp += 4; return; /* UI stub (tail) */'
                else:
                    callees.add(t); c = '%s(); return;' % fname(t)
            else:
                reg = i.reg_name(op.mem.index)
                cases = ' '.join('case %d: goto L_%06x;' % (k, t) for k, t in enumerate(tables[a]))
                c = 'switch (%s) { %s default: X86_BAD(0x%xu); return; }' % (reg, cases, a)
        elif m in COND:
            c = 'if (%s) goto L_%06x;' % (COND[m], ops[0].imm & 0xffffffff)
        else:
            raise ValueError('unhandled %s %s at %x' % (m, i.op_str, a))
        out.append('    %s /* %06x: %s %s */' % (c, a, m, i.op_str))
        nxt = a + i.size
        ends = m in ('ret',) or (m == 'jmp')
        if not ends and (idx + 1 >= len(order) or order[idx + 1] != nxt):
            out.append('    goto L_%06x;' % nxt); targets.add(nxt)
    # labels for synthetic fallthrough gotos must exist
    text = '\n'.join(out)
    for t in sorted(targets):
        if 'L_%06x:' % t not in text:
            raise ValueError('missing label %x in %x' % (t, f))
    return text + '\n}\n', callees

def main():
    outp = sys.argv[1]
    roots = [int(x, 16) for x in sys.argv[2:] if not x.startswith('s:')]
    STUBS.update(int(x[2:], 16) for x in sys.argv[2:] if x.startswith('s:'))
    done = {}; work = list(roots); parent = {}
    while work:
        f = work.pop()
        if f in done or f == RAND or f in BUILTIN or f in STUBS: continue
        try:
            code, callees = lift(f)
        except Exception as e:
            chain = [f]
            while chain[-1] in parent and len(chain) < 20: chain.append(parent[chain[-1]][0])
            raise SystemExit('lifting %x: %s\n  chain: %s' % (f, e, ' <- '.join('%x' % c for c in chain)))
        done[f] = code
        for c in callees: parent.setdefault(c, []).append(f)
        work.extend(callees)
    # static data: copy every referenced static window
    windows = []
    for v in sorted(static_refs):
        # only tiny switch-index tables inside .text are copied; .data is read at run
        # time from the user's own WhiteAlb.exe (port/exe_data.c)
        if not is_text(v): continue
        windows.append((v, v + 0x40))
    merged = []
    for lo, hi in windows:
        if merged and lo <= merged[-1][1]: merged[-1] = (merged[-1][0], max(hi, merged[-1][1]))
        else: merged.append((lo, hi))
    L = []
    L.append('/* Generated by tools/re/lift.py from WhiteAlb.exe Ver.2.01 -- do not edit.')
    L.append(' * %d game-logic functions lifted instruction by instruction (see lift.py). */' % len(done))
    L.append('#include "x86_logic.h"\n#include "x86_rt.h"\n')
    for i, (lo, hi) in enumerate(merged):
        b = rd(lo, hi - lo)
        L.append('static const uint8_t k_static_%d[%d] = {' % (i, hi - lo))
        for j in range(0, len(b), 24):
            L.append('    ' + ', '.join('%d' % x for x in b[j:j + 24]) + ',')
        L.append('};')
    L.append('const X86Static k_x86_static[] = {')
    for i, (lo, hi) in enumerate(merged):
        L.append('    { 0x%xu, %du, k_static_%d },' % (lo, hi - lo, i))
    L.append('    { 0u, 0u, NULL }\n};\n')
    for f in sorted(done): L.append('static void %s(void);' % fname(f))
    L.append('')
    for f in sorted(done): L.append(done[f])
    L.append('void x86_dispatch(uint32_t fn) {\n    switch (fn) {')
    for f in sorted(roots): L.append('    case 0x%xu: %s(); return;' % (f, fname(f)))
    L.append('    default: X86_BAD(fn); return;\n    }\n}')
    open(outp, 'w', newline='\n').write('\n'.join(L) + '\n')
    print('lifted', len(done), 'functions,', len(merged), 'static windows', sum(h - l for l, h in merged), 'bytes')

if __name__ == '__main__':
    main()
