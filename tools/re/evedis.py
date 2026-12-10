"""Disassemble one n2eveNNN.eve with the exe operand table.
usage: WA_GAME=<game dir> py -3 evedis.py <eve_id> [blk ...]"""
import sys, os, json, struct, pak
T = {int(k, 16): v for k, v in json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'eve_ops.json'))).items()}
eid = int(sys.argv[1]); want = [int(x) for x in sys.argv[2:]]
b = pak.load('WAEVE.pak', 'n2eve%03d.eve' % eid)
nb = struct.unpack_from('<I', b, 0)[0]; base = 4 + nb * 4
offs = [base + (struct.unpack_from('<I', b, 4 + i * 4)[0] & ~3) for i in range(nb)]
for i, o in enumerate(offs):
    if want and i not in want: continue
    e = min([x for x in offs + [len(b)] if x > o], default=len(b))
    print('--- blk %d (%d dwords)' % (i, (e - o) // 4))
    ip = o
    while ip + 4 <= e:
        op = struct.unpack_from('<I', b, ip)[0]; n = T.get(op, 0)
        args = struct.unpack_from('<%di' % n, b, ip + 4) if n else ()
        print('  %4d: %#05x %s' % ((ip - o) // 4, op, ' '.join(map(str, args))))
        ip += 4 + 4 * n
