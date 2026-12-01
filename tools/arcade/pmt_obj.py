#!/usr/bin/env python3
# A PC model file (*_pmt.sz, the PC's or one arcade_models_all.py built from the arcade) as a Wavefront
# OBJ + MTL with its textures as PNG, for renders (tools/arcade/report_blender.py) and the arcade/PC report:
#   python pmt_obj.py <file _pmt.sz> <out folder> [--name <stem>]
# Layout (arcade_model.py's header): the object record (0x3C) holds the info (+0x18: node, matrix,
# mesh, primitive, draw, range, group, material, colour offsets, then the counts) and the vertex / index
# buffer slots (+0x08 / +0x04, 4 resp. 1 per group, each {0, source offset, 0}); a group (0x2C) has
# +0x18 index bytes, +0x1C vertex bytes, +0x20 FVF, +0x24 stride; a draw (0x20) +0 base vertex,
# +4 material, +8 range; a range (0x10) type (6 strip, 5 list, 4 list), first index, count; a material
# (0x58) its layer textures at +0x18 / +0x2C / +0x40 (texture slots, 0xFFFFFFFF none), layer 0's flags at +8
# (address U bits 10-12, V 13-15: a material named m_tNNN_aUV when not wrap, for report_blender.py).
# Node matrices are not applied: course sections and props are stored where they are drawn.
import io, os, struct, sys, zlib
from PIL import Image

D3DFVF_NORMAL, D3DFVF_DIFFUSE, D3DFVF_SPECULAR = 0x10, 0x40, 0x80
POSITION_BYTES = {0x2: 12, 0x4: 16, 0x6: 16, 0x8: 20, 0xA: 24, 0xC: 28, 0xE: 32}
NONE = 0xFFFFFFFF

def uv_offset(fvf, stride):
    """Where the first texture pair sits; None without one. FVF 0 (the 52-byte vertex shader
    declaration): position, normal, then the pair (24)."""
    if not fvf:
        return 24 if stride >= 32 else None
    n = POSITION_BYTES.get(fvf & 0xE, 12)
    if fvf & D3DFVF_NORMAL: n += 12
    if fvf & D3DFVF_DIFFUSE: n += 4
    if fvf & D3DFVF_SPECULAR: n += 4
    return n if (fvf >> 8) & 0xF else None

def triangles(kind, idx):
    if kind == 6:
        for t in range(len(idx) - 2):
            a, b, c = idx[t], idx[t + 1], idx[t + 2]
            if a != b and b != c and a != c:
                yield (a, b, c) if t % 2 == 0 else (b, a, c)
    elif kind in (4, 5):
        for t in range(0, len(idx) - 2, 3):
            yield idx[t], idx[t + 1], idx[t + 2]
    elif kind == 8:
        for t in range(0, len(idx) - 3, 4):
            a, b, c, d = idx[t:t + 4]
            yield a, b, c; yield a, c, d

def textures(s, v, nobj, ntex):
    rec = 0x18 + nobj * 0x3C + ntex * 4 + 4 + 0xC
    out = []
    for k in range(ntex):
        r = rec + k * 0x14
        src, size = struct.unpack_from('<I', s, r + 4)[0], struct.unpack_from('<I', s, r + 0x10)[0]
        out.append(v[src:src + size + 0x80])
    return out

def dds_png(dds):
    if dds[:4] != b'DDS ':
        return None
    try:
        im = Image.open(io.BytesIO(dds)); im.load()
        return im.convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM)   # rows bottom-up like the game's
    except Exception:
        return None

def export(path, out, name):
    d = zlib.decompress(open(path, 'rb').read())
    nobj, ntex, sysz, vidz = struct.unpack_from('<4I', d, 0)
    s = d[16:16 + sysz]; v = d[16 + sysz:16 + sysz + vidz]
    u = lambda o: struct.unpack_from('<I', s, o)[0]
    nobj, ntex = u(4), u(8)
    os.makedirs(out, exist_ok=True)
    texnames = {}
    for k, dds in enumerate(textures(s, v, nobj, ntex)):
        im = dds_png(dds)
        if im is not None:
            texnames[k] = '%s_t%03d.png' % (name, k); im.save(os.path.join(out, texnames[k]))
    obj = [ 'mtllib %s.mtl' % name ]; mtl = []; used = set(); vbase = 1; ntris = 0
    for i in range(nobj):
        o = 0x18 + i * 0x3C
        info = struct.unpack_from('<13I', s, u(o + 0x18))
        prims, draws, ranges, groups, mats = u(o + 0x24), u(o + 0x28), u(o + 0x2C), u(o + 0x30), u(o + 0x34)   # the record's offsets (the info's are the arcade's own in some PC files)
        ngroups, nmat = info[9], info[11]
        mesh = {}
        for g in range(ngroups):
            gr = groups + g * 0x2C
            ib, vb, fvf, st = u(gr + 0x18), u(gr + 0x1C), u(gr + 0x20), u(gr + 0x24)
            if not st or not vb or st > 256:
                continue
            try:    # groups of other layouts (skinned characters, empty slots) are left out
                vsrc = u(u(u(o + 0x08) + g * 16) + 4); isrc = u(u(u(o + 0x04) + g * 4) + 4)
                vb_bytes = v[vsrc:vsrc + vb]; nv = len(vb_bytes) // st
                uo = uv_offset(fvf, st)
                pos = [(lambda p: (-p[0], p[1], p[2]))(struct.unpack_from("<3f", vb_bytes, k * st)) for k in range(nv)]   # x turned over: Direct3D is left-handed, OBJ right-handed (text reads the right way)
                uv = [struct.unpack_from('<2f', vb_bytes, k * st + uo) for k in range(nv)] if uo is not None and uo + 8 <= st else None
                n16 = max(0, min(ib, len(s) - isrc)) // 2
                mesh[g] = (pos, uv, struct.unpack_from('<%dH' % n16, s, isrc))
            except (struct.error, IndexError):
                continue
        obj.append('o obj%03d' % i)
        nprims = (draws - prims) // 0x14
        for p in range(nprims):
            g, f0, f1, n0, n1 = struct.unpack_from('<5I', s, prims + p * 0x14)
            if g not in mesh:
                continue
            pos, uv, idx = mesh[g]
            for first, n in ((f0, n0), (f1, n1)):
                if n >= 0x10000:
                    continue
                for dk in range(first, first + n):
                    try:
                        base, m, rg = struct.unpack_from('<3I', s, draws + dk * 0x20)
                        kind, st0, cnt = struct.unpack_from('<3I', s, ranges + rg * 16)
                    except struct.error:
                        continue
                    count = cnt + 2 if kind == 6 else cnt * 3 if kind in (4, 5) else cnt * 4
                    seq = [base + x for x in idx[st0:st0 + count]]
                    tris = [t for t in triangles(kind, seq) if max(t) < len(pos)]
                    if not tris:
                        continue
                    tex = u(mats + m * 0x58 + 0x18) if m < nmat else NONE
                    fl = u(mats + m * 0x58 + 8) if m < nmat else 0
                    addr = ((fl >> 10) & 7, (fl >> 13) & 7)   # layer 0 address U / V (1 wrap, 2 mirror, 3 clamp)
                    mname = ('m_t%03d' % tex if tex in texnames else 'm_none') + ('_a%d%d' % addr if addr not in ((0, 0), (1, 1)) else '')
                    used.add((mname, texnames.get(tex)))
                    loc = {}
                    for t in tris:
                        for x in t:
                            if x not in loc:
                                loc[x] = len(loc)
                    order = sorted(loc, key=loc.get)
                    obj += ['v %.4f %.4f %.4f' % pos[x] for x in order]
                    # one vt per v (0 0 without a texture pair), so f uses the same index for both
                    obj += ['vt %.5f %.5f' % (uv[x][0], uv[x][1]) if uv else 'vt 0 0' for x in order]   # v as is: the PNG is the stored rows turned over, OBJ v counts from the bottom
                    obj.append('usemtl %s' % mname)
                    for t in tris:
                        a, b, c = (vbase + loc[x] for x in t)
                        obj.append('f %d/%d %d/%d %d/%d' % (a, a, b, b, c, c))
                    vbase += len(order); ntris += len(tris)
    for mname, tex in sorted(used, key=lambda x: x[0]):
        mtl += ['newmtl %s' % mname, 'Kd 1 1 1']
        if tex:
            mtl += ['map_Kd %s' % tex, 'map_d %s' % tex]
    open(os.path.join(out, name + '.obj'), 'w', newline='\n').write('\n'.join(obj) + '\n')
    open(os.path.join(out, name + '.mtl'), 'w', newline='\n').write('\n'.join(mtl) + '\n')
    return nobj, ntris, len(texnames)

if __name__ == '__main__':
    path, out = sys.argv[1], sys.argv[2]
    name = sys.argv[sys.argv.index('--name') + 1] if '--name' in sys.argv else os.path.basename(path).split('.')[0].lower()
    print(name, *export(path, out, name))
