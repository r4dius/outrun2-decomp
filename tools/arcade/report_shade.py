#!/usr/bin/env python3
# Arcade / PC report: draws whose baked shade differs. For two model files (the PC's and the converted
# arcade one), each draw's centroid (node matrices not applied) and its brightness: the mean vertex
# colour (D3DFVF_DIFFUSE, or the 52-byte declaration's colour at +24) times the material colour's
# diffuse (+0); its exposure (+0x44, the glow alpha) is printed. A PC draw whose nearest arcade draw (centroid within --near m)
# is brighter by --ratio is listed, with both objects / draws / materials / textures and colours.
#   python report_shade.py <PC _pmt.sz> <arcade _pmt.sz> [--near 2] [--ratio 1.3]
import struct, sys, zlib
import numpy as np
from scipy.spatial import cKDTree

POSITION_BYTES = {0x2: 12, 0x4: 16, 0x6: 16, 0x8: 20, 0xA: 24, 0xC: 28, 0xE: 32}

def colour_offset(fvf, stride):
    if not fvf: return 24 if stride >= 28 else None
    if not fvf & 0x40: return None
    return POSITION_BYTES.get(fvf & 0xE, 12) + (12 if fvf & 0x10 else 0)

def draws(path):
    d = zlib.decompress(open(path, 'rb').read())
    sysz, vidz = struct.unpack_from('<2I', d, 8)
    s = d[16:16 + sysz]; v = d[16 + sysz:16 + sysz + vidz]
    u = lambda o: struct.unpack_from('<I', s, o)[0]
    out = []
    for i in range(u(4)):
        o = 0x18 + i * 0x3C
        prims, drw, ranges, groups, mtl, cols = (u(o + x) for x in (0x24, 0x28, 0x2C, 0x30, 0x34, 0x38))
        for q in range((drw - prims) // 0x14):
            g, f0, f1, n0, n1 = struct.unpack_from('<5I', s, prims + q * 0x14)
            gr = groups + g * 0x2C
            try:
                ib, vb, fvf, st = u(gr + 0x18), u(gr + 0x1C), u(gr + 0x20), u(gr + 0x24)
                vsrc = u(u(u(o + 0x08) + g * 16) + 4); isrc = u(u(u(o + 0x04) + g * 4) + 4)
            except struct.error:
                continue
            if not st or not vb or st > 256: continue
            nv = min(vb, len(v) - vsrc) // st
            if nv <= 0: continue
            raw = np.frombuffer(v[vsrc:vsrc + nv * st], dtype=np.uint8).reshape(nv, st)
            pos = raw[:, :12].copy().view('<f4').reshape(nv, 3)
            co = colour_offset(fvf, st)
            idx = np.frombuffer(s[isrc:isrc + (min(ib, len(s) - isrc) & ~1)], dtype='<u2')
            for first, n in ((f0, n0), (f1, n1)):
                if n >= 0x10000: continue
                for k in range(first, first + n):
                    try:
                        base, mat, rng = struct.unpack_from('<3I', s, drw + k * 0x20)
                        kind, st0, cnt = struct.unpack_from('<3I', s, ranges + rng * 0x10)
                        m = mtl + mat * 0x58; ci = u(m); tex = u(m + 0x18)
                        c = cols + ci * 0x48
                        diff = np.array(struct.unpack_from('<4f', s, c)); expo = struct.unpack_from('<f', s, c + 0x44)[0]
                    except struct.error:
                        continue
                    count = cnt + 2 if kind == 6 else cnt * 3 if kind in (4, 5) else cnt * 4
                    ii = idx[st0:st0 + count].astype(np.int64) + base
                    ii = ii[ii < nv]
                    if not len(ii): continue
                    vc = raw[ii, co:co + 4].astype(np.float64).mean(0) / 255 if co is not None and co + 4 <= st else np.ones(4)
                    bright = float(vc[:3].mean() * diff[:3].mean())   # BGRA bytes: the mean is order-free; the exposure (+0x44) is the glow alpha, printed apart
                    out.append((pos[ii].mean(0), bright, i, k, mat, tex, vc, diff, expo))
    return out

if __name__ == '__main__':
    a = [x for x in sys.argv[1:] if not x.startswith('--')]
    near = float(sys.argv[sys.argv.index('--near') + 1]) if '--near' in sys.argv else 2.0
    ratio = float(sys.argv[sys.argv.index('--ratio') + 1]) if '--ratio' in sys.argv else 1.3
    pc, ar = draws(a[0]), draws(a[1])
    tree = cKDTree(np.array([x[0] for x in ar]))
    for p in pc:
        dist, j = tree.query(p[0])
        if dist > near: continue
        q = ar[j]
        if q[1] > p[1] * ratio:
            print('PC obj %d draw %d mat %d tex %d  vc %s diff %s exp %.2f -> %.3f | AR obj %d draw %d mat %d tex %d  vc %s diff %s exp %.2f -> %.3f  at %s' % (
                p[2], p[3], p[4], p[5], np.round(p[6], 2), np.round(p[7], 2), p[8], p[1],
                q[2], q[3], q[4], q[5], np.round(q[6], 2), np.round(q[7], 2), q[8], q[1], np.round(p[0], 1)))
