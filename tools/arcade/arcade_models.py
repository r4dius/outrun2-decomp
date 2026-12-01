#!/usr/bin/env python3
# 3D check, PC PMT vs arcade XMT model: per object and group, the vertex count (vertex bytes /
# stride) and the index count. Both builds share the object layout: an object's info has the
# group count at +0x24; the 0x2c-byte group records have +0x18 index bytes, +0x1c vertex bytes,
# +0x24 vertex stride. PC objects are 0x3c-byte records from system+0x18 (groups at +0x30, info at
# +0x18); arcade mdl.bin has the object count at +4 and object offsets from +0x20, each object a
# block of offsets (info at +0x00 of the list, groups at list[6]).
#   python arcade_models.py <pc pmt stem> [<arcade xmt stem>]     e.g. obj_plcar_dino_pmt
import os, struct, sys, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arcade_common import members, GAME, DATA, arcade_name


def pc_objects(stem):
    path = next(os.path.join(r, f) for r, _, fs in os.walk(GAME) for f in fs if f.lower() == stem.lower() + '.sz')
    d = zlib.decompress(open(path, 'rb').read())
    sysz = struct.unpack_from('<I', d, 8)[0]; s = d[16:16 + sysz]
    n = struct.unpack_from('<I', s, 4)[0]; out = []
    for i in range(n):
        o = 0x18 + i * 0x3c
        info, groups = struct.unpack_from('<I', s, o + 0x18)[0], struct.unpack_from('<I', s, o + 0x30)[0]
        out.append(groups_of(s, groups, struct.unpack_from('<i', s, info + 0x24)[0]))
    return out

def arcade_objects(stem):
    a = members(open(os.path.join(DATA, stem + '_xmt.gz'), 'rb').read())['mdl.bin']
    n = struct.unpack_from('<I', a, 4)[0]; first = struct.unpack_from('<I', a, 8)[0]
    out = []
    for i in range(n):
        o = struct.unpack_from('<I', a, first + i * 4)[0]
        lst = struct.unpack_from('<9I', a, o)
        info = o + lst[0] - 0x34 + 0x0   # the info record starts the object block (its +0x24: groups)
        groups = struct.unpack_from('<i', a, o + 0x24)[0]
        out.append(groups_of(a, o + lst[6], groups))
    return out

def groups_of(buf, at, n):
    g = []
    for k in range(n):
        r = at + k * 0x2c
        ib, vb, stride = struct.unpack_from('<I', buf, r + 0x18)[0], struct.unpack_from('<I', buf, r + 0x1c)[0], struct.unpack_from('<I', buf, r + 0x24)[0]
        g.append((vb // stride if stride else 0, ib // 2, stride))
    return g

if __name__ == '__main__':
    pc_stem = sys.argv[1]; ar_stem = sys.argv[2] if len(sys.argv) > 2 else arcade_name(pc_stem)
    pc, ar = pc_objects(pc_stem), arcade_objects(ar_stem)
    print('%s: %d objects   %s: %d objects' % (pc_stem, len(pc), ar_stem, len(ar)))
    tv = [0, 0]; ti = [0, 0]
    for i in range(max(len(pc), len(ar))):
        p = pc[i] if i < len(pc) else []; a = ar[i] if i < len(ar) else []
        for k in range(max(len(p), len(a))):
            pv = p[k] if k < len(p) else (0, 0, 0); av = a[k] if k < len(a) else (0, 0, 0)
            tv[0] += pv[0]; tv[1] += av[0]; ti[0] += pv[1]; ti[1] += av[1]
            mark = '' if pv[0] == av[0] else '   <- vertices differ'
            print('  obj %2d group %d  vertices pc %6d arcade %6d   indices pc %6d arcade %6d   stride pc %2d arcade %2d%s'
                  % (i, k, pv[0], av[0], pv[1], av[1], pv[2], av[2], mark))
    print('total vertices pc %d arcade %d, indices pc %d arcade %d' % (tv[0], tv[1], ti[0], ti[1]))
