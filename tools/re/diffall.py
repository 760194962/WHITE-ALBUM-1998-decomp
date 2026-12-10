"""Run difftest over every lifted root on a spread of day snapshots: diffall.py <dump dir>"""
import difftest, os, sys
D = sys.argv[1] if len(sys.argv) > 1 else 'dumps'
days = [D + '/day%03d.bin' % d for d in (2, 5, 9, 16, 23, 31, 44, 60, 77, 90, 104, 118)]
days = [d for d in days if os.path.exists(d)]
tests = [(f, []) for f in (0x40cdd0, 0x40cee0, 0x40cf00, 0x40cfa0, 0x40cfe0, 0x424010, 0x411490, 0x4114e0,
                          0x411630, 0x411660, 0x411690, 0x4116c0, 0x4116f0, 0x411720, 0x411750, 0x40da90,
                          0x40e720, 0x410c50, 0x426570, 0x40c940)]
tests += [(0x40d120, [0]), (0x40d120, [1]), (0x426890, [0]), (0x426890, [1]), (0x426340, [12, 29]),
          (0x40c7f0, [2, 1]), (0x40c650, [1])]
bad = 0
for fn, args in tests:
    res = []
    for d in days:
        try:
            c, x, df = difftest.run(d, fn, args)
        except Exception as e:
            res.append('%s:ERR %s' % (d[-7:-4], e)); bad += 1; continue
        if c != x or df:
            bad += 1
            res.append('%s: eax %d/%d diffs %d %s' % (d[-7:-4], c, x, len(df), [(hex(a), v, w) for a, v, w in df[:3]]))
    print(hex(fn), args, 'OK' if not res else res)
print('bad', bad)
