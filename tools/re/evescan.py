"""Static scan of every WAEVE.pak:n2eve*.eve block with the exe's operand table;
reports opcodes the port (src/eve.c) is missing or decodes with the wrong operand count.
usage: WA_GAME=<game dir> py -3 evescan.py"""
import json, struct, collections, re, pak
# --- exe operand table: eve_ops.json, produced by opemu.py (emulating 0x409000) ---
import os
_tbl = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'eve_ops.json')))
T = {int(k, 16): v for k, v in _tbl.items()}
real = set(T)
# --- port operand table (src/eve.c) ---
P = {0: 0, 1: 1, 2: 1, 3: 1, 4: 1, 5: 1, 6: 0, 0xe: 0, 7: 1, 0xc: 1, 0xd: 1, 8: 2, 9: 2, 0xa: 4, 0xb: 4,
     0x15: 1, 0x17: 1, 0x19: 1, 0x16: 2, 0x18: 2, 0x1a: 2, 0x1b: 2, 0x1c: 1, 0x32: 1, 0x33: 1, 0x3eb: 1,
     0x37: 0, 0x38: 0, 0x3d: 1, 0x3e: 1, 0x46: 1, 0x47: 2, 0x48: 3, 0x49: 2, 0x50: 1, 0x51: 2, 0x52: 3,
     0x53: 2, 0x54: 0, 0x64: 3, 0x96: 0, 0xc8: 0, 0x12c: 2, 0x12d: 1, 0x12e: 1, 0x12f: 1, 0x130: 1,
     0x131: 2, 0x132: 2, 0x143: 1, 0x144: 0, 0x190: 1, 0x191: 1, 0x192: 1, 0x19a: 2, 0x19b: 2, 0x1a4: 2,
     0x1ae: 0, 0x208: 0, 0x209: 1, 0x384: 0, 0x385: 1, 0x3e9: 1, 0x3ea: 1, 0x3ec: 1, 0x386: 0}
for o in range(0x133, 0x139): P[o] = 3
for o in (0x139, 0x13a, 0x141, 0x142): P[o] = 2
for o in range(0x13b, 0x141): P[o] = 3
for o in range(0x15e, 0x168): P[o] = 0
for o in range(0x7d0, 0x7db): P[o] = 0

d, es = pak.entries('WAEVE.pak')
use = collections.Counter(); files = collections.defaultdict(set); bad = collections.Counter()
for name in sorted(es):
    if not name.endswith('.eve'): continue
    if es[name][0] < 8: continue
    b = pak.load('WAEVE.pak', name)
    nb = struct.unpack_from('<I', b, 0)[0]
    base = 4 + nb * 4
    offs = [base + (struct.unpack_from('<I', b, 4 + i * 4)[0] & ~3) for i in range(nb)]
    ends = sorted(set(offs + [len(b)]))
    for o in offs:
        e = next(x for x in ends if x > o) if any(x > o for x in ends) else len(b)
        ip = o
        while ip + 4 <= e:
            op = struct.unpack_from('<I', b, ip)[0]
            if op not in real:
                bad[(name, op)] += 1; break
            use[op] += 1; files[op].add(name)
            ip += 4 + 4 * (T.get(op) or 0)
print('eve files:', sum(1 for n in es if n.endswith('.eve')))
print('decode stops (unknown op):', len(bad), list(bad.items())[:10])
print('\n%-7s %6s %5s %5s  %s' % ('op', 'uses', 'exe', 'port', 'status'))
for op, c in sorted(use.items()):
    pe = P.get(op)
    st = 'MISSING' if pe is None else ('ARGS-MISMATCH' if pe != T.get(op) else 'ok')
    print('%#07x %6d %5s %5s  %s  e.g. %s' % (op, c, T.get(op), pe, st, sorted(files[op])[0]))
