"""Emulate one step of WhiteAlb.exe's EVE dispatcher (0x409000) per opcode to learn
operand counts. Calls are stubbed (eax=0). Prints opcode -> dwords consumed / outcome."""
import struct, sys, capstone
from unicorn import *
from unicorn.x86_const import *

import os
PE = os.environ.get('WA_EXE', 'WhiteAlb.exe')  # original Ver.2.01 executable (never in the repo)
d = open(PE, 'rb').read()
pe = struct.unpack_from('<I', d, 0x3c)[0]
nsec = struct.unpack_from('<H', d, pe + 6)[0]
opt = struct.unpack_from('<H', d, pe + 20)[0]
base = struct.unpack_from('<I', d, pe + 52)[0]
img_size = struct.unpack_from('<I', d, pe + 80)[0]
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)

IP_PTR, BLK_PTR, BUSY = 0x451278, 0x451274, 0x4684f8
BUF, STACK = 0x10000000, 0x20000000
LOOP_TOP, EXIT = 0x409018, 0x40b498

def make():
    mu = Uc(UC_ARCH_X86, UC_MODE_32)
    mu.mem_map(0, 0x100000)                      # null-ish page reads -> zeros
    mu.mem_map(base, (img_size + 0xfff) & ~0xfff)
    mu.mem_write(base, d[:0x1000])
    for i in range(nsec):
        o = pe + 24 + opt + i * 40
        vs, va, rs, ro = struct.unpack_from('<IIII', d, o + 8)
        mu.mem_write(base + va, d[ro:ro + min(rs, vs if vs else rs)])
    mu.mem_map(BUF, 0x100000)
    mu.mem_map(STACK, 0x100000)
    return mu

def step(op, nargs=16, argval=0):
    mu = make()
    code = struct.pack('<I', op) + struct.pack('<I', argval) * nargs + struct.pack('<I', 0) * 8
    mu.mem_write(BUF, code)
    mu.mem_write(IP_PTR, struct.pack('<I', BUF))
    mu.mem_write(BLK_PTR, struct.pack('<I', BUF))
    mu.mem_write(BUSY, b'\0\0\0\0')
    sp = STACK + 0x80000
    mu.mem_write(sp, struct.pack('<III', 0xdeadbeef, 0, 0))
    mu.reg_write(UC_X86_REG_ESP, sp)
    state = {'n': 0, 'out': None, 'calls': [], 'top': 0, 'trace': []}

    def hook(uc, addr, size, _):
        state['n'] += 1
        if state['top'] >= 1: state['trace'].append(addr)
        if state['n'] > 200000:
            state['out'] = 'loop'; uc.emu_stop(); return
        if addr == LOOP_TOP:
            state['top'] += 1
            if state['top'] >= 2:
                state['out'] = 'next'; uc.emu_stop(); return
        if addr == EXIT:
            state['out'] = 'exit'; uc.emu_stop(); return
        if addr == 0xdeadbeef:
            state['out'] = 'ret'; uc.emu_stop(); return
        ins = next(md.disasm(bytes(uc.mem_read(addr, 16)), addr), None)
        if ins and ins.mnemonic == 'call':
            state['calls'].append(ins.op_str)
            uc.reg_write(UC_X86_REG_EAX, 0)
            uc.reg_write(UC_X86_REG_EIP, addr + ins.size)
    mu.hook_add(UC_HOOK_CODE, hook)
    try:
        mu.emu_start(0x409000, 0xffffffff)
    except UcError as e:
        state['out'] = 'err:%s@%x' % (e, mu.reg_read(UC_X86_REG_EIP))
    ip = struct.unpack('<I', mu.mem_read(IP_PTR, 4))[0]
    return state['out'], (ip - BUF) // 4 - 1, state['calls'], tuple(state['trace'])

if __name__ == '__main__':
    ops = range(int(sys.argv[1], 0), int(sys.argv[2], 0)) if len(sys.argv) > 2 else range(0, 0x400)
    for op in ops:
        out, n, calls, _ = step(op)
        # unknown ops fall straight back to LOOP_TOP having consumed nothing via default path;
        # detect "default" by comparing with a known-invalid op result later.
        print('%#06x %-6s args=%d calls=%s' % (op, out, n, ','.join(sorted(set(calls)))[:120]))
