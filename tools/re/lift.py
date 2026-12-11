"""Mechanical x86 -> C lifter for WhiteAlb.exe v2.01 game-logic functions.

Translates a closed set of pure logic functions (event scheduling, date checks, ...)
instruction by instruction into C that keeps x86 semantics: 32-bit registers, flags,
an emulated stack, and memory mapped by original address:
  0x471360 .. +WA_SAV_SLOT_SIZE  -> g_wa_state.raw (the save block lives there in RAM)
  small static tables            -> copied as numbers into the generated file
  anything else                  -> sparse shadow RAM (scratch globals)
The exe RNG (0x436f30) calls wa_exe_rand(mode), the same generator in C.

usage: WA_EXE=<WhiteAlb.exe v2.01> py -3 lift.py src/x86_logic.c <root ...> [s:<ui stub> ...]
(the exact command is in tools/re/lift.sh)
"""
import os, sys, struct, json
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
# C replacements, called like the original (return address slot pushed, cdecl args above it)
BUILTIN = {0x4370b0: 'x86_memcpy', 0x4325a0: 'x86_strcpy',          # MSVC CRT
           0x418870: 'x86_bridge_choice_text', 0x419150: 'x86_bridge_choice_run',  # choice menu
           0x437ec0: 'x86_tick_store', 0x437ed0: 'x86_tick_wait'}  # GetTickCount timers
# EVE dispatcher loop addresses: an opcode handler ends when it jumps to one of these
EXITS = {0x409013, 0x409018, 0x40b498}
STUBS = set()   # UI functions: calls become no-ops (eax = 0); the port draws its own UI
TAIL_DIST = 0x400

def insn(a):
    return next(md.disasm(rd(a, 16), a))

def table_bound(ins, body):
    """Entry count of a switch table from the guard before the indirect jmp:
    `cmp idx, N / ja default`, optionally through a byte table
    (`mov cl, byte ptr [idx + btbl]`). None if not found."""
    prev = {a + i.size: a for a, i in body.items()}
    a, seen, bound, btbl = ins.address, 0, None, None
    while a in prev and seen < 10:
        a = prev[a]; i = body[a]; seen += 1
        if i.mnemonic == 'mov' and i.operands[1].type == X86_OP_MEM and i.operands[1].size == 1 \
                and i.operands[1].mem.disp > 0x400000:
            btbl = i.operands[1].mem.disp & 0xffffffff
        if i.mnemonic == 'cmp':
            o1 = i.operands[1]
            if o1.type == X86_OP_IMM:
                bound = o1.imm + 1
            elif o1.type == X86_OP_REG:   # cmp idx, reg -- reg set by an earlier mov reg, imm
                # nearest earlier write to that register (in address order) must be mov reg, imm
                b, k = a, 0
                while b in prev and k < 400:
                    b = prev[b]; j = body[b]; k += 1
                    if not j.operands or j.operands[0].type != X86_OP_REG: continue
                    if j.reg_name(j.operands[0].reg) != i.reg_name(o1.reg): continue
                    if j.mnemonic in ('cmp', 'test', 'push', 'pop'): continue
                    if j.mnemonic == 'mov' and j.operands[1].type == X86_OP_IMM:
                        bound = j.operands[1].imm + 1
                    break
            break
    if bound is None: return None
    if btbl is not None:
        return max(rd(btbl, bound)) + 1
    return bound

def jump_table(ins, fstart, body=None):
    """indirect jmp [reg*4 + tbl] -> list of targets"""
    op = ins.operands[0]
    if op.type != X86_OP_MEM or op.mem.scale != 4 or op.mem.base != 0:
        raise ValueError('unsupported indirect jmp at %x' % ins.address)
    tbl = op.mem.disp & 0xffffffff
    n = table_bound(ins, body) if body else None
    if n is not None and 0 < n <= 256:
        return [struct.unpack('<I', rd(tbl + 4 * i, 4))[0] for i in range(n)]
    # no guard found: code addresses of this function, up to the next known table
    nxt = min([t for t in all_tables() if t > tbl] + [tbl + 1024])
    out = []
    for i in range((nxt - tbl) // 4):
        t = struct.unpack('<I', rd(tbl + 4 * i, 4))[0]
        if not (fstart - 0x40 <= t < tbl): break
        out.append(t)
    return out

_ALL_TABLES = None
def all_tables():
    """displacements of every `jmp dword ptr [reg*4 + disp]` in .text (linear sweep)"""
    global _ALL_TABLES
    if _ALL_TABLES is None:
        _ALL_TABLES = set()
        code = rd(0x401000, 0x3c000)
        for k in range(len(code) - 7):
            if code[k] == 0xff and code[k + 1] == 0x24 and (code[k + 2] & 0xc7) == 0x85:
                _ALL_TABLES.add(struct.unpack_from('<I', code, k + 3)[0])
    return _ALL_TABLES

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
                    if t in EXITS or abs(t - f) > TAIL_DIST: break
                    a = t; continue
                tables[a] = jump_table(i, f, body)
                work.extend(tables[a]); break
            if m.startswith('j') or m == 'loop':
                t = i.operands[0].imm & 0xffffffff
                if t not in EXITS: work.append(t)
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
        if (i.mnemonic.startswith('j') or i.mnemonic == 'loop') and i.operands[0].type == X86_OP_IMM:
            t = i.operands[0].imm & 0xffffffff
            if t in body and t not in EXITS: targets.add(t)
    for ts in tables.values(): targets.update(ts)
    out = ['static void %s(void) {' % fname(f)]
    order = sorted(body)
    # a tail jump to lower code (0x40c740 -> jmp 0x40c6f0) puts that block first:
    # enter at the function's own address
    if order and order[0] != f:
        targets.add(f)
        out.append('    goto L_%06x;' % f)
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
        elif m == 'rep stosb':
            c = 'while (ecx) { WR(edi, 1, eax); edi += 1; ecx--; }'
        elif m == 'rep movsb':
            c = 'while (ecx) { WR(edi, 1, RD(esi, 1)); edi += 1; esi += 1; ecx--; }'
        elif m == 'rep movsd':
            c = 'while (ecx) { WR(edi, 4, RD(esi, 4)); edi += 4; esi += 4; ecx--; }'
        elif m == 'stosd':
            c = 'WR(edi, 4, eax); edi += 4;'
        elif m == 'rep stosd':
            c = 'while (ecx) { WR(edi, 4, eax); edi += 4; ecx--; }'
        elif m == 'nop' or m == 'cld':   # string ops run forward (DF clear)
            c = ''
        elif m == 'stosb':
            c = 'WR(edi, 1, eax); edi += 1;'
        elif m == 'stosw':
            c = 'WR(edi, 2, eax); edi += 2;'
        elif m == 'lodsb':
            c = 'eax = (eax & 0xffffff00u) | RD(esi, 1); esi += 1;'
        elif m == 'movsb':
            c = 'WR(edi, 1, RD(esi, 1)); edi += 1; esi += 1;'
        elif m == 'movsd':
            c = 'WR(edi, 4, RD(esi, 4)); edi += 4; esi += 4;'
        elif m == 'rep stosw':
            c = 'while (ecx) { WR(edi, 2, eax); edi += 2; ecx--; }'
        elif m == 'rcr' and ops[1].type == X86_OP_IMM and ops[1].imm == 1 and ops[0].size == 4:
            v = get(ops[0], i)
            c = '{ uint32_t v_ = %s; uint32_t c_ = cf ? 0x80000000u : 0u; cf = v_ & 1u; %s }' % (v, put(ops[0], i, '(v_ >> 1) | c_'))
        elif m == 'pushf':
            c = 'PUSH(0u); /* flags: only popped back */'
        elif m == 'popf':
            c = 'esp += 4;'
        elif m == 'loop':
            c = 'if (--ecx) goto L_%06x;' % (ops[0].imm & 0xffffffff)
        elif m == 'ret':
            n = ops[0].imm if ops else 0
            c = 'esp += %du; return;' % (4 + n)
        elif m == 'call':
            t = ops[0].imm & 0xffffffff
            if t == RAND: c = 'eax = wa_exe_rand(RD(esp, 4));'
            elif t in BUILTIN: c = 'esp -= 4; %s(); esp += 4;' % BUILTIN[t]
            elif t in STUBS: c = 'eax = 0; /* UI stub */'
            else:
                callees.add(t); c = 'esp -= 4; %s();' % fname(t)
        elif m == 'jmp':
            op = ops[0]
            if op.type == X86_OP_IMM:
                t = op.imm & 0xffffffff
                if t in EXITS: c = 'x86_exit = 0x%xu; return;' % t
                elif t in body: c = 'goto L_%06x;' % t
                elif t in STUBS: c = 'eax = 0; esp += 4; return; /* UI stub (tail) */'
                else:
                    callees.add(t); c = '%s(); return;' % fname(t)
            else:
                reg = i.reg_name(op.mem.index)
                cases = ' '.join('case %d: goto L_%06x;' % (k, t) for k, t in enumerate(tables[a]))
                c = 'switch (%s) { %s default: X86_BAD(0x%xu); return; }' % (reg, cases, a)
        elif m in COND:
            t = ops[0].imm & 0xffffffff
            if t in EXITS: c = 'if (%s) { x86_exit = 0x%xu; return; }' % (COND[m], t)
            else: c = 'if (%s) goto L_%06x;' % (COND[m], t)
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
    roots = [int(x, 16) for x in sys.argv[2:] if not x.startswith(('s:', 'eveops'))]
    # eveops=LO-HI/skip,skip: EVE opcode handlers of that range, found through the
    # dispatcher's byte table 0x40b804 and jump table 0x40b6b4 (ops 0x1ae..0x26f)
    eve_ops = []
    for x in sys.argv[2:]:
        if not x.startswith('eveops='): continue
        rng, _, skip = x[7:].partition('/')
        lo, hi = (int(v, 16) for v in rng.split('-'))
        skip = {int(v, 16) for v in skip.split(',') if v}
        tbl = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'eve_ops.json')))
        for op in sorted(int(k, 16) for k in tbl):
            if lo <= op <= hi and op not in skip and 0x1ae <= op <= 0x26f:
                ent = struct.unpack('<I', rd(0x40b6b4 + 4 * rd(0x40b804 + op - 0x1ae, 1)[0], 4))[0]
                eve_ops.append((op, ent)); roots.append(ent)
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
    L.append('const struct X86EveOp { uint16_t op; uint32_t entry; } k_x86_eve_ops[] = {')
    for op, ent in eve_ops: L.append('    { 0x%x, 0x%xu },' % (op, ent))
    L.append('    { 0, 0u }\n};\n')
    L.append('void x86_dispatch(uint32_t fn) {\n    switch (fn) {')
    for f in sorted(set(roots)): L.append('    case 0x%xu: %s(); return;' % (f, fname(f)))
    L.append('    default: X86_BAD(fn); return;\n    }\n}')
    open(outp, 'w', newline='\n').write('\n'.join(L) + '\n')
    print('lifted', len(done), 'functions,', len(merged), 'static windows', sum(h - l for l, h in merged), 'bytes')

if __name__ == '__main__':
    main()
