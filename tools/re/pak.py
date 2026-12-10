"""WA*.pak reader (LZSS, .c16, .grp, .gad) for the scan tools."""
import struct, sys, os
GAME = os.environ.get('WA_GAME', '.')  # folder with the original WA*.pak files
_cache = {}
def entries(pak):
    if pak not in _cache:
        d = open(os.path.join(GAME, pak), 'rb').read()
        n = struct.unpack_from('<I', d, 0)[0]
        es = {}
        for i in range(n):
            name, sz, comp, off = struct.unpack_from('<16sIII', d, 4 + i * 28)
            es[name.split(b'\0')[0].decode().lower()] = (sz, comp, off)
        _cache[pak] = (d, es)
    return _cache[pak]
def lzss(src):
    comp, orig = struct.unpack_from('<II', src, 0)
    dst = bytearray(); ring = bytearray(2048); rp = 0; rl = 0
    p = 8; rem = comp - 8; bit = 8; flags = 0
    while rem > 0 and len(dst) < orig:
        if bit == 8:
            bit = 0; flags = src[p]; p += 1; rem -= 1
            if rem <= 0: break
        if flags & (1 << bit):
            b = src[p]; p += 1; rem -= 1; dst.append(b); ring[rp] = b; rp = (rp + 1) & 0x7ff; rl = min(rl + 1, 0x800)
        else:
            code = src[p] | (src[p+1] << 8); p += 2; rem -= 2
            ln = code & 15; off = code >> 4
            if ln < 15: ln += 3
            else: ln = src[p] + 18; p += 1; rem -= 1
            st = len(dst); r = off
            for _ in range(ln):
                if len(dst) >= orig: break
                dst.append(ring[r % rl] if rl else 0); r += 1
                if r >= rl: r = 0
            for b in dst[st:]:
                ring[rp] = b; rp = (rp + 1) & 0x7ff; rl = min(rl + 1, 0x800)
        bit += 1
    return bytes(dst)
def load(pak, name):
    d, es = entries(pak)
    e = es.get(name.lower())
    if not e: return None
    sz, comp, off = e
    b = d[off:off+sz]
    return lzss(b) if comp else b
def c16(b, pal=None):
    pal = pal or [(0,0,0)] * 256
    n = struct.unpack_from('<H', b, 0)[0]
    for i in range(n):
        idx, bb, g, r = b[2+i*4:6+i*4]; pal[idx] = (r, g, bb)
    return pal
def grp_img(g, pal, trans=None):
    from PIL import Image
    w, h = struct.unpack_from('<HH', g, 0)
    im = Image.frombytes('P', (w, h), g[4:4+w*h])
    flat = []
    for c in pal: flat += c
    im.putpalette(flat)
    return im
if __name__ == '__main__':
    d, es = entries(sys.argv[1])
    for k, v in es.items():
        if len(sys.argv) < 3 or sys.argv[2] in k: print(k, v)
def gad_frames(b):
    n = struct.unpack_from('<I', b, 0)[0]
    offs = list(struct.unpack_from('<%dI' % n, b, 4)) + [len(b)]
    return [b[offs[i]:offs[i+1]] for i in range(n)]
