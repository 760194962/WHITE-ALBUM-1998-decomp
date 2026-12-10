"""Differential test: lifted C (port --x86-selftest) vs the original x86 (Unicorn) on the same memory.

Snapshots come from a scan run with WA_DUMP_DIR=<dir> (one per morning).  WA_EXE must point at the
exe for opemu.  Usage: difftest.py <fn> [args...] <dump.bin[,dump.bin...]>
"""
import struct, subprocess, sys, os
import opemu
from unicorn import *
from unicorn.x86_const import *

HERE = os.path.dirname(os.path.abspath(__file__))
PORT = os.environ.get('WA_PORT', os.path.join(HERE, '..', '..', 'build', 'white-album-port.exe'))
GAME = os.environ['WA_GAME']   # game dir with WhiteAlb.exe + paks (read-only)
STUB = {0x423a50, 0x425f70, 0x424e30, 0x425980, 0x423030, 0x423470}
SAVE = 0x471360

def load(path):
    m = open(path, 'rb').read(); o = 0; recs = []; seed = None
    while o < len(m):
        va, sz = struct.unpack_from('<II', m, o); o += 8
        if va == 0xffff0000: seed = struct.unpack_from('<I', m, o)[0]
        else: recs.append((va, m[o:o+sz]))
        o += sz
    return recs, seed

def emu(recs, seed, fn, args):
    mu = opemu.make()
    for va, b in recs[1:] + recs[:1]: mu.mem_write(va, b)
    sp = opemu.STACK + 0x80000
    for a in reversed(args): sp -= 4; mu.mem_write(sp, struct.pack('<i', a))
    sp -= 4; mu.mem_write(sp, struct.pack('<I', 0xdead0000))
    mu.mem_map(0xdead0000, 0x1000)
    mu.reg_write(UC_X86_REG_ESP, sp)
    st = {'seed': seed}
    def hook(uc, addr, size, _):
        b = uc.mem_read(addr, size)
        if b[0] == 0xe8:
            t = (addr + 5 + struct.unpack('<i', bytes(b[1:5]))[0]) & 0xffffffff
            if t in STUB:
                uc.reg_write(UC_X86_REG_EIP, addr + 5); uc.reg_write(UC_X86_REG_EAX, 0)
            elif t == 0x436f30:
                st['seed'] = (st['seed'] * 214013 + 2531011) & 0xffffffff
                uc.reg_write(UC_X86_REG_EIP, addr + 5); uc.reg_write(UC_X86_REG_EAX, (st['seed'] >> 16) & 0x7fff)
        elif b[0] == 0xe9:  # tail jmp into a stub
            t = (addr + 5 + struct.unpack('<i', bytes(b[1:5]))[0]) & 0xffffffff
            if t in STUB:
                esp = uc.reg_read(UC_X86_REG_ESP)
                ret = struct.unpack('<I', uc.mem_read(esp, 4))[0]
                uc.reg_write(UC_X86_REG_ESP, esp + 4); uc.reg_write(UC_X86_REG_EIP, ret); uc.reg_write(UC_X86_REG_EAX, 0)
    mu.hook_add(UC_HOOK_CODE, hook)
    mu.emu_start(fn, 0xdead0000, count=20_000_000)
    return mu, mu.reg_read(UC_X86_REG_EAX)

def run(dump, fn, args):
    out = dump + '.out'
    r = subprocess.run([PORT, '--dir', GAME, '--x86-selftest', dump, out, hex(fn)] + [str(a) for a in args],
                       capture_output=True, text=True, timeout=120)
    eax_c = int([l for l in r.stdout.split('\n') if l.startswith('eax')][0].split()[1])
    recs_c, _ = load(out)
    recs, seed = load(dump)
    mu, eax_x = emu(recs, seed, fn, args)
    diffs = []
    for va, b in recs_c:
        if va == 0xffff0000 or va == 0x200000 - 0x10000: continue
        x = bytes(mu.mem_read(va, len(b)))
        for k in range(len(b)):
            a = va + k
            if va != SAVE and SAVE <= a < SAVE + 6004: continue
            if b[k] != x[k]: diffs.append((a, b[k], x[k]))
    eax_x = struct.unpack('<i', struct.pack('<I', eax_x))[0]
    return eax_c, eax_x, diffs

if __name__ == '__main__':
    fn = int(sys.argv[1], 16); args = [int(a, 0) for a in sys.argv[2:-1]] if len(sys.argv) > 3 else []
    for dump in sys.argv[-1].split(','):
        c, x, d = run(dump, fn, args)
        print(os.path.basename(dump), hex(fn), 'eax', c, x, 'diffs', len(d), [(hex(a), v, w) for a, v, w in d[:6]])
