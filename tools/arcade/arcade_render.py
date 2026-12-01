#!/usr/bin/env python3
# Side-by-side render of one model, PC PMT (left) vs arcade XMT (right): flat-shaded triangles
# (painter's order) with their edges, from the same camera, plus the vertex / triangle counts.
#   python arcade_render.py <pc pmt stem> <out.png> [--objects 0,4,...] [--view yaw,pitch] [--arcade <xmt stem>]
# Positions are the first 12 bytes (float3) of each vertex in both builds; index buffers are
# drawn through the objects' draw / range records (see _triangles). PC index data is in the system
# section, the arcade's at group +4 from the object block. Folders: arcade_common.py (OR2_PC_GAME, OR2_ARCADE_DATA).
import math, os, struct, sys, zlib
import numpy as np
from PIL import Image, ImageDraw
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arcade_common import members, arcade_name, GAME, DATA, need

# Both builds: object records keep primitives (0x14: group, first draw[2], draws[2] per pass),
# draws (0x20: base vertex, material, range) and ranges (0x10: type, first index, count). Type 6 is a
# triangle strip of count triangles (count + 2 indices), 8 (arcade only, Xbox) a quad list.
def _triangles(u, prims, draws, ranges, nprims, group_mesh):
    tris = []
    for k in range(nprims):
        g, f0, f1, n0, n1 = (u(prims + k * 0x14 + j) for j in range(0, 0x14, 4))
        if g not in group_mesh:
            continue
        pos, idx = group_mesh[g]
        for first, n in ((f0, n0), (f1, n1)):
            for dk in range(first, first + (n if n < 0x10000 else 0)):
                base, _, rg = u(draws + dk * 0x20), u(draws + dk * 0x20 + 4), u(draws + dk * 0x20 + 8)
                typ, st, cnt = u(ranges + rg * 16), u(ranges + rg * 16 + 4), u(ranges + rg * 16 + 8)
                if typ == 6:
                    seq = idx[st:st + cnt + 2].astype(np.int64) + base
                    for t in range(len(seq) - 2):
                        a, b, c = seq[t], seq[t + 1], seq[t + 2]
                        if a == b or b == c or a == c or max(a, b, c) >= len(pos):
                            continue
                        tris.append((pos[a], pos[b], pos[c]))
                elif typ == 8:
                    seq = idx[st:st + cnt * 4].astype(np.int64) + base
                    for q in range(0, len(seq) - 3, 4):
                        a, b, c, d = seq[q:q + 4]
                        if max(a, b, c, d) < len(pos):
                            tris += [(pos[a], pos[b], pos[c]), (pos[a], pos[c], pos[d])]
                elif typ == 4 or typ == 5:   # lists (D3D 4, Xbox 5)
                    seq = idx[st:st + cnt * 3].astype(np.int64) + base
                    for q in range(0, len(seq) - 2, 3):
                        a, b, c = seq[q:q + 3]
                        if max(a, b, c) < len(pos):
                            tris.append((pos[a], pos[b], pos[c]))
    return tris

def pc_meshes(stem):
    path = next(os.path.join(r, f) for r, _, fs in os.walk(GAME) for f in fs if f.lower() == stem.lower() + '.sz')
    d = zlib.decompress(open(path, 'rb').read())
    sysz, vidz = struct.unpack_from('<II', d, 8); s = d[16:16 + sysz]; v = d[16 + sysz:16 + sysz + vidz]
    u = lambda o: struct.unpack_from('<I', s, o)[0]
    out = []
    for i in range(u(4)):
        o = 0x18 + i * 0x3c; info = u(o + 0x18); groups = u(o + 0x30); ng = struct.unpack_from('<i', s, info + 0x24)[0]
        gm = {}
        for g in range(ng):
            gr = groups + g * 0x2c; ib, vb, st = u(gr + 0x18), u(gr + 0x1c), u(gr + 0x24)
            if not st:
                continue
            vsrc = u(u(u(o + 0x08) + g * 16) + 4); isrc = u(u(u(o + 0x04) + g * 4) + 4)
            gm[g] = (np.frombuffer(v[vsrc:vsrc + vb], dtype=np.uint8).reshape(-1, st)[:, :12].copy().view('<f4'),
                     np.frombuffer(s[isrc:isrc + ib], dtype='<u2'))
        prims, draws, ranges = u(o + 0x24), u(o + 0x28), u(o + 0x2c)
        out.append((_triangles(u, prims, draws, ranges, (draws - prims) // 0x14, gm), sum(len(p) for p, _ in gm.values())))
    return out

def arcade_meshes(stem):
    a = members(open(os.path.join(DATA, stem + '_xmt.gz'), 'rb').read())['mdl.bin']
    u = lambda o: struct.unpack_from('<I', a, o)[0]
    out = []
    for i in range(u(4)):
        o = u(u(8) + i * 4); lst = struct.unpack_from('<9I', a, o); ng = struct.unpack_from('<i', a, o + 0x24)[0]
        gm = {}
        for g in range(ng):
            gr = o + lst[6] + g * 0x2c; io_, vo, ib, vb, st = u(gr + 4), u(gr + 8), u(gr + 0x18), u(gr + 0x1c), u(gr + 0x24)
            if not st:
                continue
            gm[g] = (np.frombuffer(a[o + vo:o + vo + vb], dtype=np.uint8).reshape(-1, st)[:, :12].copy().view('<f4'),
                     np.frombuffer(a[o + io_:o + io_ + ib], dtype='<u2'))
        out.append((_triangles(u, o + lst[3], o + lst[4], o + lst[5], (lst[4] - lst[3]) // 0x14, gm), sum(len(p) for p, _ in gm.values())))
    return out

def render(tris, bounds, yaw, pitch, size=700):
    cy, sy, cp, sp = math.cos(yaw), math.sin(yaw), math.cos(pitch), math.sin(pitch)
    R = np.array([[cy, 0, sy], [0, 1, 0], [-sy, 0, cy]], dtype=np.float32) @ np.eye(3, dtype=np.float32)
    R = np.array([[1, 0, 0], [0, cp, -sp], [0, sp, cp]], dtype=np.float32) @ R
    lo, hi = bounds; c = (lo + hi) / 2; r = float(np.linalg.norm(hi - lo)) / 2 or 1.0
    p = (tris - c) @ R.T
    img = Image.new('RGB', (size, size), (236, 238, 242)); d = ImageDraw.Draw(img)
    if not len(p):
        return img
    nrm = np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]); ln = np.linalg.norm(nrm, axis=1) + 1e-9
    shade = np.abs(nrm[:, 2] / ln) * 0.6 + np.abs(nrm[:, 1] / ln) * 0.25 + 0.15
    order = np.argsort(p[:, :, 2].mean(1))          # far first (camera looks along -z)
    sc = size * 0.5 / r
    for t in order:
        pts = [(size / 2 + q[0] * sc, size / 2 - q[1] * sc) for q in p[t]]
        g = int(70 + 170 * min(1.0, shade[t]))
        d.polygon(pts, fill=(g, g, int(g * 1.05) if g < 243 else g), outline=(60, 60, 70))
    return img

if __name__ == '__main__':
    need('OR2_PC_GAME', 'OR2_ARCADE_DATA')
    stem, out = sys.argv[1], sys.argv[2]
    objs = [int(x) for x in sys.argv[sys.argv.index('--objects') + 1].split(',')] if '--objects' in sys.argv else None
    yaw, pitch = (math.radians(float(x)) for x in (sys.argv[sys.argv.index('--view') + 1].split(',') if '--view' in sys.argv else ('35', '20')))
    ar_stem = sys.argv[sys.argv.index('--arcade') + 1] if '--arcade' in sys.argv else arcade_name(stem)
    pc, ar = pc_meshes(stem), arcade_meshes(ar_stem)
    def pick(objects):
        sel = [o for i, o in enumerate(objects) if objs is None or i in objs]
        tris = [t for o in sel for t in o[0]]
        return np.array(tris, dtype=np.float32).reshape(-1, 3, 3), sum(o[1] for o in sel)
    tp, vp = pick(pc); ta, va = pick(ar)
    if '--hotspot' in sys.argv:
        # zoom on the 1/8 x 1/8 ground cell (x, z) where the arcade has the most triangles more than the PC
        allc = np.concatenate([x.mean(1) for x in (tp, ta) if len(x)])
        lo, hi = allc.min(0), allc.max(0); n = 8
        def hist(t):
            c = t.mean(1); i = np.clip(((c[:, 0] - lo[0]) / (hi[0] - lo[0] + 1e-6) * n).astype(int), 0, n - 1)
            j = np.clip(((c[:, 2] - lo[2]) / (hi[2] - lo[2] + 1e-6) * n).astype(int), 0, n - 1)
            h = np.zeros((n, n)); np.add.at(h, (i, j), 1); return h, i, j
        hp, ip, jp = hist(tp); ha, ia, ja = hist(ta)
        ci, cj = np.unravel_index(np.argmax(ha - hp), ha.shape)
        tp, ta = tp[(ip == ci) & (jp == cj)], ta[(ia == ci) & (ja == cj)]
        vp, va = len(tp) * 3, len(ta) * 3   # zoomed: triangle corners, not distinct vertices
    allp = np.concatenate([x.reshape(-1, 3) for x in (tp, ta) if len(x)])
    bounds = (allp.min(0), allp.max(0))
    a, b = render(tp, bounds, yaw, pitch), render(ta, bounds, yaw, pitch)
    sheet = Image.new('RGB', (a.width * 2 + 10, a.height + 30), (30, 30, 36)); dr = ImageDraw.Draw(sheet)
    dr.text((6, 8), 'PC %s: %d vertices, %d triangles' % (stem, vp, len(tp)), fill=(255, 255, 255))
    dr.text((a.width + 16, 8), 'arcade %s: %d vertices, %d triangles' % (ar_stem, va, len(ta)), fill=(255, 200, 120))
    sheet.paste(a, (0, 30)); sheet.paste(b, (a.width + 10, 30)); sheet.save(out)
    print(out, vp, len(tp), va, len(ta))
