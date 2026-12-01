#!/usr/bin/env python3
# Arcade / PC report: course geometry the PC draws and the converted arcade files do not. For a course
# section file (cs_*_pmt.sz + its cs_*_bin.sz section lists), every triangle of a node some segment's list
# draws (the listed node and its children, as 405360 walks them), both sides; a PC triangle with no
# arcade triangle within --near metres (centroids) is missing in the arcade, grouped by 20 m cell.
#   python report_missing.py <PC _pmt.sz> <PC _bin.sz> <arcade _pmt.sz> <arcade _bin.sz> [--near 1.5] [--min 20]
# Node matrices (+1C) apply from the listed node down, as 404D10 pushes them (row vectors, Direct3D).
import struct, sys, zlib, collections
import numpy as np
from scipy.spatial import cKDTree

def load(pmt):
    d = zlib.decompress(open(pmt, 'rb').read())
    sysz, vidz = struct.unpack_from('<2I', d, 8)
    s = d[16:16 + sysz]; v = d[16 + sysz:16 + sysz + vidz]
    return s, v

def section_lists(path):
    d = zlib.decompress(open(path, 'rb').read())[4:]
    u = lambda o: struct.unpack_from('<I', d, o)[0]
    n = (u(8) - 8) // 4; out = []
    for k in range(n):
        t = u(8 + 4 * k); segs = u(t) // 4; listed = set()
        for j in range(segs):
            p = t + u(t + 4 * j)
            while True:
                x = struct.unpack_from('<H', d, p)[0]; p += 2
                if x == 0xFFFF: break
                listed.add(x)
        out.append(listed)
    return out

def drawn_triangles(pmt, binf):
    s, v = load(pmt); lists = section_lists(binf)
    u = lambda o: struct.unpack_from('<I', s, o)[0]
    cents = []; tags = []
    for i in range(min(u(4), len(lists))):
        o = 0x18 + i * 0x3C
        mats, nodes, meshes, prims, draws, ranges, groups = (u(o + x) for x in (0x10, 0x1C, 0x20, 0x24, 0x28, 0x2C, 0x30))
        info = struct.unpack_from('<13I', s, u(o + 0x18)); ngroups = info[9]
        # the drawn nodes: each listed one and its children's trees
        drawn = {}; I = np.eye(4); todo = [(k, True, I) for k in lists[i]]
        while todo:
            k, top, parent = todo.pop()
            if k in drawn or k >= 65536: continue
            at = nodes + k * 0x38
            if at + 0x38 > len(s): continue
            mx = struct.unpack_from('<i', s, at + 0x1C)[0]
            here = parent
            if mx >= 0 and mats + (mx + 1) * 0x40 <= len(s):
                here = np.array(struct.unpack_from('<16f', s, mats + mx * 0x40), dtype=np.float64).reshape(4, 4) @ parent
            drawn[k] = here
            ch, sb = struct.unpack_from('<2i', s, at + 0x20)
            if ch >= 0: todo.append((ch, False, here))
            if sb >= 0 and not top: todo.append((sb, False, parent))
        gcache = {}
        def group(g):
            if g in gcache: return gcache[g]
            gr = groups + g * 0x2C
            ib, vb, fvf, st = u(gr + 0x18), u(gr + 0x1C), u(gr + 0x20), u(gr + 0x24)
            r = None
            try:
                vsrc = u(u(u(o + 0x08) + g * 16) + 4); isrc = u(u(u(o + 0x04) + g * 4) + 4)
                if st and vb and st <= 256:
                    vbytes = v[vsrc:vsrc + vb]; nv = len(vbytes) // st
                    pos = np.frombuffer(vbytes[:nv * st], dtype=np.uint8).reshape(nv, st)[:, :12].copy().view('<f4').reshape(nv, 3)
                    idx = np.frombuffer(s[isrc:isrc + ib], dtype='<u2')
                    r = (pos, idx)
            except (struct.error, IndexError, ValueError):
                r = None
            gcache[g] = r; return r
        for k, M in drawn.items():
            at = nodes + k * 0x38
            m = struct.unpack_from('<i', s, at + 0x28)[0]   # mesh 0 (the most detailed)
            if m < 0: continue
            fp, np_ = struct.unpack_from('<Ii', s, meshes + m * 8)
            for q in range(fp, fp + max(np_, 0)):
                g, f0, f1, n0, n1 = struct.unpack_from('<5I', s, prims + q * 0x14)
                gd = group(g)
                if gd is None: continue
                pos, idx = gd
                for first, cnt in ((f0, n0), (f1, n1)):
                    if cnt >= 0x10000: continue
                    for dk in range(first, first + cnt):
                        base, mat, rg = struct.unpack_from('<3I', s, draws + dk * 0x20)
                        kind, st0, c = struct.unpack_from('<3I', s, ranges + rg * 16)
                        count = c + 2 if kind == 6 else c * 3
                        seq = idx[st0:st0 + count].astype(np.int64) + base
                        if kind == 6 and len(seq) >= 3:
                            tri = np.stack([seq[:-2], seq[1:-1], seq[2:]], 1)
                        elif kind in (4, 5):
                            tri = seq[:len(seq) // 3 * 3].reshape(-1, 3)
                        else:
                            continue
                        tri = tri[(tri < len(pos)).all(1)]
                        tri = tri[(tri[:, 0] != tri[:, 1]) & (tri[:, 1] != tri[:, 2]) & (tri[:, 0] != tri[:, 2])]
                        if len(tri):
                            c = pos[tri].mean(1)
                            c = np.c_[c, np.ones(len(c))] @ M
                            cents.append(c[:, :3]); tags += [(i, mat)] * len(tri)
    return (np.concatenate(cents) if cents else np.zeros((0, 3))), tags

if __name__ == '__main__':
    a = sys.argv[1:5]
    near = float(sys.argv[sys.argv.index('--near') + 1]) if '--near' in sys.argv else 1.5
    mn = int(sys.argv[sys.argv.index('--min') + 1]) if '--min' in sys.argv else 20
    pc, pt = drawn_triangles(a[0], a[1]); ar, _ = drawn_triangles(a[2], a[3])
    print('drawn triangles PC %d arcade %d' % (len(pc), len(ar)))
    dist, _ = cKDTree(ar).query(pc, distance_upper_bound=near) if len(ar) else (np.full(len(pc), np.inf), None)
    miss = np.where(~np.isfinite(dist))[0]
    cells = collections.defaultdict(list)
    for k in miss: cells[tuple((pc[k] // 20).astype(int))].append(k)
    rows = sorted(cells.items(), key=lambda x: -len(x[1]))
    print('PC triangles with no arcade one within %.1f m: %d' % (near, len(miss)))
    for cell, ks in rows:
        if len(ks) < mn: break
        c = pc[ks].mean(0); objs = collections.Counter(pt[k] for k in ks).most_common(3)
        print('  %5d at (%7.0f %6.0f %7.0f)  object/material %s' % (len(ks), c[0], c[1], c[2], objs))
