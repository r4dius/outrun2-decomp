#!/usr/bin/env python3
# Arcade model -> PC model: builds a PC *_pmt.sz from an OutRun 2 SP SDX (Lindbergh) *_xmt.gz.
#   python arcade_model.py <arcade xmt stem> <out _pmt.sz>
#   python arcade_model.py <arcade *_bin.gz> <out _bin.sz>   (same format: the PC's adds a u32 size first)
# Both builds keep the same model records; the arcade's are Xbox-style (pointers inside one block per
# object, vertex normals packed). The PC file (pc_pmt_loader.cpp) is:
#   header u32 objects, textures, system size, video size; then the system section, then the video one
#   system: +0 0, +4 objects, +8 textures; objects (0x3C) from +0x18; a texture handle table
#     (textures * 4 + 4) then an XPR0 header (magic, header + texture bytes, header = 0xC + textures * 0x14) and its
#     0x14-byte records {0x40001, video offset, 0, Xbox format, payload size}; then per object its
#     info (0x34: nodes, matrices, meshes, primitives, draws, ranges, groups, materials, colours as
#     offsets, then the counts: groups +0x24, materials +0x28 / +0x2C, colours +0x30), the records,
#     the shader records (groups * materials, 0x18, zero), the vertex buffer slots (4 per group) and
#     index buffer slots (1 per group), each slot pointing to {0, source offset, 0}; index data last.
#   video: the DDS files (0x80 header + payload), then the vertices.
# Arcade object block: the same info (offsets relative to the block), the same records, groups with
# +4 index data and +8 .. +0x14 vertex data offsets, one per stream (the PC's are 0); vertices with an FVF normal store it as
# NORMPACKED3 (x 11, y 11, z 10 bits signed) in 4 bytes: the PC wants 3 floats.
import bisect, math, os, struct, sys, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arcade_common import members, arcade_textures_all, DATA, need

D3DFVF_NORMAL, D3DFVF_DIFFUSE, D3DFVF_SPECULAR = 0x10, 0x40, 0x80
ARCADE_OBJECT_LIGHTING_TAG = 0x4132524F  # "OR2A", native object +00; never applied to retained PC objects
ARCADE_DIFFUSE_ALPHA_INFO_TAG = 0x4144524F  # "ORDA", converted object info +0x34

POSITION_BYTES = {0x2: 12, 0x4: 16, 0x6: 16, 0x8: 20, 0xA: 24, 0xC: 28, 0xE: 32}   # XYZ, XYZRHW, XYZB1..5

def normal_offset(fvf):
    """Where the normal sits: after the position (and blend weights) of an FVF; 12 for the custom
    vertex declarations (FVF 0, a vertex shader: position, normal, then the shader's inputs)."""
    return POSITION_BYTES.get(fvf & 0xE, 12) if fvf else 12

def fvf_stride(fvf, packed, arcade_stride=0):
    """Vertex size of an FVF: position, normal (12 bytes, or 4 packed), colours, texture pairs. A custom
    declaration (FVF 0) is the arcade's stride with the normal unpacked (+8)."""
    if not fvf:
        return arcade_stride if packed else arcade_stride + 8
    n = POSITION_BYTES.get(fvf & 0xE, 12)
    if fvf & D3DFVF_NORMAL:
        n += 4 if packed else 12
    if fvf & D3DFVF_DIFFUSE:
        n += 4
    if fvf & D3DFVF_SPECULAR:
        n += 4
    n += 8 * ((fvf >> 8) & 0xF)
    return n

def unpack_normal(v):
    x = v & 0x7FF; y = (v >> 11) & 0x7FF; z = (v >> 22) & 0x3FF
    x = x - 0x800 if x & 0x400 else x; y = y - 0x800 if y & 0x400 else y; z = z - 0x400 if z & 0x200 else z
    return x / 1023.0, y / 1023.0, z / 511.0

def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]

def tangent_of(b, n):
    """T = B x N in float arithmetic (arcade_models.cpp): the arcade's binormal to the PC's tangent."""
    return (f32(f32(b[1] * n[2]) - f32(b[2] * n[1])), f32(f32(b[2] * n[0]) - f32(b[0] * n[2])),
            f32(f32(b[0] * n[1]) - f32(b[1] * n[0])))

def range_indices(kind, cnt):
    """Indices a range (type, first, count) reads: a strip count + 2, lists 3 per triangle, quads 4."""
    return cnt + 2 if kind == 6 else cnt * 3 if kind in (4, 5) else cnt * 4

def unit_mean(vs):
    m = [sum(v[k] for v in vs) / len(vs) for k in range(3)]
    l = math.sqrt(sum(x * x for x in m))
    return [x / l for x in m] if l > 1e-6 else [0.0, 0.0, 0.0]

def pc_draw_shapes(ps, pv, q):
    """(layer 0 texture slot, centre, unit mean normal) of each draw of PC object q (vertex stream 0)."""
    u = lambda o: struct.unpack_from('<I', ps, o)[0]
    o = 0x18 + q * 0x3C
    prims, draws, ranges, groups, mats = u(o + 0x24), u(o + 0x28), u(o + 0x2C), u(o + 0x30), u(o + 0x34)
    out = []
    for p in range((draws - prims) // 0x14):
        try:
            g, f0, f1, n0, n1 = struct.unpack_from('<5I', ps, prims + p * 0x14)
            gr = groups + g * 0x2C
            ib, vb, fvf, st = u(gr + 0x18), u(gr + 0x1C), u(gr + 0x20), u(gr + 0x24)
            if not st or not vb or not ((fvf & D3DFVF_NORMAL) or not fvf): continue
            vsrc = u(u(u(o + 0x08) + g * 16) + 4); isrc = u(u(u(o + 0x04) + g * 4) + 4)
        except struct.error:   # records of other layouts (skinned characters)
            continue
        no = normal_offset(fvf); nv = min(vb, len(pv) - vsrc) // st
        for first, n in ((f0, n0), (f1, n1)):
            if n >= 0x10000: continue
            for dk in range(first, first + n):
                try:
                    base, mat, rg = struct.unpack_from('<3I', ps, draws + dk * 0x20)
                    kind, s0, cnt = struct.unpack_from('<3I', ps, ranges + rg * 16)
                    tex = u(mats + mat * 0x58 + 0x18)
                except struct.error:
                    continue
                k = range_indices(kind, cnt)
                if isrc + (s0 + k) * 2 > len(ps): continue
                vi = [base + x for x in struct.unpack_from('<%dH' % k, ps, isrc + s0 * 2)]
                vi = sorted({x for x in vi if x < nv})
                if not vi: continue
                try:
                    pos = [struct.unpack_from('<3f', pv, vsrc + x * st) for x in vi]
                    nrm = [struct.unpack_from('<3f', pv, vsrc + x * st + no) for x in vi]
                except struct.error:
                    continue
                out.append((tex, [sum(c[j] for c in pos) / len(pos) for j in range(3)], unit_mean(nrm)))
    return out

def arcade_draw_shapes(a, ob, offs, sysb, mats):
    """(group, vertex indices, texture slot (the converted material's, mats), centre, unit mean normal) of
    each draw of an arcade object (stream 0, the packed normals)."""
    u = lambda o: struct.unpack_from('<I', a, o)[0]
    out = []
    for p in range((offs[4] - offs[3]) // 0x14):
        try:
            g, f0, f1, n0, n1 = struct.unpack_from('<5I', a, ob + offs[3] + p * 0x14)
            gr = ob + offs[6] + g * 0x2C
            ioff, voff = u(gr + 4), u(gr + 8)
            ib, vb, fvf, st = u(gr + 0x18), u(gr + 0x1C), u(gr + 0x20), u(gr + 0x24)
        except struct.error:
            continue
        if not st or not vb or not ((fvf & D3DFVF_NORMAL) or not fvf): continue
        no = normal_offset(fvf); nv = vb // st
        for first, n in ((f0, n0), (f1, n1)):
            if n >= 0x10000: continue
            for dk in range(first, first + n):
                try:
                    base, mat, rg = struct.unpack_from('<3I', a, ob + offs[4] + dk * 0x20)
                    kind, s0, cnt = struct.unpack_from('<3I', a, ob + offs[5] + rg * 16)
                    tex = struct.unpack_from('<I', sysb, mats + mat * 0x58 + 0x18)[0]
                except struct.error:
                    continue
                k = range_indices(kind, cnt)
                if (s0 + k) * 2 > ib: continue
                vi = sorted({base + x for x in struct.unpack_from('<%dH' % k, a, ob + ioff + s0 * 2) if base + x < nv})
                if not vi: continue
                try:
                    pos = [struct.unpack_from('<3f', a, ob + voff + x * st) for x in vi]
                    nrm = [unpack_normal(struct.unpack_from('<I', a, ob + voff + x * st + no)[0]) for x in vi]
                except struct.error:
                    continue
                out.append((g, vi, tex, [sum(c[j] for c in pos) / len(pos) for j in range(3)], unit_mean(nrm)))
    return out

def strip_of(kind, idx):
    """A range's indices as one triangle strip (the PC draws every range as a strip): type 6 as is,
    5 (triangle list) and 8 (quad list, the arcade's) joined with degenerate triangles, each piece
    starting at an even position so its winding is kept (a quad a b c d is the strip b c a d)."""
    if kind == 6:
        return list(idx)
    pieces = [list(idx[k:k + 3]) for k in range(0, len(idx) - 2, 3)] if kind == 5 else \
             [[idx[k + 1], idx[k + 2], idx[k], idx[k + 3]] for k in range(0, len(idx) - 3, 4)]
    out = []
    for p in pieces:
        if out:
            out.append(out[-1]); out.append(p[0])
            if len(out) % 2:
                out.append(p[0])
        out += p
    return out

def material_textures(a, ob):
    """The texture indices the materials of the arcade object at `ob` name (layers, environment)."""
    info = struct.unpack_from('<13I', a, ob)
    out = set()
    for mk in range(info[11]):
        for f in (0x18, 0x2C, 0x40, 0x54):
            out.add(struct.unpack_from('<I', a, ob + info[7] + mk * 0x58 + f)[0])
    return out

def repair_palm_wall_corner(data):
    """Repair four collapsed top-corner seam copies in the original arcade Palm wall.
    Preserve topology, normals and UVs; leave other layouts/revisions untouched.
    Mirrors the guarded runtime repair in arcade_models.cpp.
    """
    if len(data) < 16: return data
    _, _, sysz, vidz = struct.unpack_from('<4I', data)
    if 16 + sysz + vidz > len(data) or sysz < 0x90: return data
    u = lambda at: struct.unpack_from('<I', data, 16 + at)[0] if at + 4 <= sysz else 0
    obj = 0x18 + 0x3c
    if u(4) < 2 or u(obj) != 0x4132524f: return data
    info, groups, slots = u(obj + 0x18), u(obj + 0x30), u(obj + 8)
    if info + 0x28 > sysz or u(info + 0x24) < 3 or groups + 3 * 0x2c > sysz or slots + 48 > sysz: return data
    group = groups + 2 * 0x2c; rec = u(slots + 32)
    if rec + 8 > sysz or u(group + 0x20) != 0x212 or u(group + 0x24) != 40: return data
    off, size = u(rec + 4), u(group + 0x1c)
    if off + size > vidz or size % 40: return data
    matches = []
    for k in range(0, size, 40):
        at = 16 + sysz + off + k
        x, y, z = struct.unpack_from('<3f', data, at); v = struct.unpack_from('<f', data, at + 28)[0]
        if abs(x + 575.726013) < .001 and abs(y - 19.989429) < .001 and abs(z + 1654.70105) < .001 and abs(v - .909091) < .00001:
            matches.append(at + 4)
    if len(matches) != 4: return data
    fixed = bytearray(data)
    for at in matches: struct.pack_into('<f', fixed, at, 20.90723)
    return bytes(fixed)


def convert(stem, order=None, pc=None, objects=None, textures=None, pc_order=None, lighting=False, pc_objects=None):
    """The PC model file. order (arcade_model_table.py "order" entries): texture slot -> arcade texture
    index, the materials' texture indices follow. pc, objects, textures ("merge" entries): the PC file
    (inflated) and, per PC object / texture slot, the arcade one to take (-1: the PC's); the arcade
    textures the taken objects name and no slot has follow. pc_order: the PC file (inflated) of an
    "order" entry (the PC's texture of a -(k+2) slot, standing for arcade texture k; every other slot's
    PC picture goes with its arcade texture, 'OR2P', taken with TEXTURES PC). pc_objects (an "order" entry's
    "|j=k", arcade_model_pc_objects.txt): arcade object j is the PC's object k of pc_order."""
    m = members(open(os.path.join(DATA, stem + '_xmt.gz'), 'rb').read())
    a = m['mdl.bin']
    u = lambda o: struct.unpack_from('<I', a, o)[0]
    blocks = [u(u(8) + i * 4) for i in range(u(4))]
    texs = list(arcade_textures_all(os.path.join(DATA, stem + '_xmt.gz')))
    # the arcade tex.bin records' format dwords (kept: the PC records carry the same Xbox format)
    tex = m['tex.bin']; tfmt = [struct.unpack_from('<I', tex, 0x2c + k * 0x14 + 0xc)[0] for k in range(len(texs))]
    alias = {}
    ptex = 0; pc_slot = []; ps = None   # per slot: the PC texture slot whose picture goes with the arcade one
    if pc is None:
        objs = [('p', pc_objects[i]) if pc_objects and i in pc_objects else ('a', ob) for i, ob in enumerate(blocks)]
        # past the arcade's objects: PC objects added after them, in order (r4dius 2026-10-24: Metropolis's
        # fireworks, PC object 10, which the arcade file has not)
        for j in sorted(k for k in (pc_objects or {}) if k >= len(blocks)):
            if j != len(objs):
                raise SystemExit('%s: PC object added at %d after %d objects' % (stem, j, len(objs)))
            objs.append(('p', pc_objects[j]))
        slots = [('a', k) if k >= 0 else ('p', q) for q, k in enumerate(order or range(len(texs)))]
        alias = {-k - 2: q for q, k in enumerate(order or []) if k <= -2}
        if any(kind == 'p' for kind, _ in slots) or (order and pc_order is not None) or pc_objects:
            pobj, ptex, psz, pvz = struct.unpack_from('<4I', pc_order, 0)
            ps = pc_order[16:16 + psz]; pv = pc_order[16 + psz:16 + psz + pvz]
            precs = 0x18 + pobj * 0x3C + ptex * 4 + 4 + 0xC
    else:
        pobj, ptex, psz, pvz = struct.unpack_from('<4I', pc, 0)
        ps = pc[16:16 + psz]; pv = pc[16 + psz:16 + psz + pvz]
        precs = 0x18 + pobj * 0x3C + ptex * 4 + 4 + 0xC
        objs = [('a', blocks[j]) if j >= 0 else ('p', i) for i, j in enumerate(objects)]
        slots = [('a', k) if k >= 0 else ('p', p) for p, k in enumerate(textures)]
        named = set()
        for kind, ob in objs:
            if kind == 'a':
                named |= {t for t in material_textures(a, ob) if t < len(texs)}
        # -(k+2): the PC's texture, which the arcade objects naming arcade texture k use too
        alias = {-k - 2: p for p, k in enumerate(textures) if k <= -2}
        pc_slot = [p < ptex and k >= 0 for p, k in enumerate(textures)]
        slots += [('a', k) for k in sorted(named - {k for kind, k in slots if kind == 'a'} - set(alias))]
    slot = {}
    for n, (kind, k) in enumerate(slots):
        if kind == 'a':
            slot.setdefault(k, n)
    for k, p in alias.items():
        slot.setdefault(k, p)
    nobj, ntex = len(objs), len(slots)
    sysb = bytearray(); vid = bytearray()
    def put(buf, data, align=4):
        while len(buf) % align:
            buf.append(0)
        at = len(buf); buf += data; return at
    # system header + object records (filled later)
    put(sysb, struct.pack('<6I', 0, nobj, ntex, 0, 0, 0))
    obj_at = put(sysb, bytes(0x3C * nobj))
    # texture handle table, XPR0 header, records; DDS files to the video section
    put(sysb, bytes(ntex * 4 + 4))
    xpr = put(sysb, struct.pack('<3I', 0x30525058, 0, 0xC + ntex * 0x14))
    if pc is None and order and ptex:
        pc_slot = [q < ptex and k >= 0 for q, k in enumerate(order)]
    # the bump maps (layer 0 of an arcade material in mode 5, 408F90 flags >> 19 & 0xF): the arcade stores
    # their V offset (green) the other way, G' = 254 - G gives the PC's (arcade_models.cpp)
    bump = set()
    for kind, ob in objs:
        if kind == 'a':
            info = struct.unpack_from('<13I', a, ob)
            for mk in range(info[11]):
                m = ob + info[7] + mk * 0x58
                if (struct.unpack_from('<I', a, m + 4)[0] >> 19) & 0xF == 5:
                    bump.add(struct.unpack_from('<I', a, m + 0x18)[0])
    recs = []
    for n, (kind, k) in enumerate(slots):
        if kind == 'a':
            _, w, h, fmt, dds = texs[k]
            if dds is None:
                raise SystemExit('%s: texture %d is not DXT (%s)' % (stem, k, fmt))
            if k in bump and struct.unpack_from('<2I', dds, 0x54) == (0, 32):   # uncompressed 32-bit (B, G, R, A)
                dds = bytearray(dds)
                for i in range(0x81, len(dds), 4):
                    dds[i] = 0 if dds[i] > 254 else 254 - dds[i]
                dds = bytes(dds)
            # 'OR2A' in the DDS header's reserved words (+0x20): an arcade texture, loaded with its
            # whole mip chain (pc_pmt_loader; the PC's own keep the EXE's 4 levels)
            dds = dds[:0x20] + b'OR2A' + dds[0x24:]
            off = put(vid, dds, 128)
            # standing for a PC slot: that slot's PC picture after it, 'OR2P' {offset, size} in the
            # next reserved words (pc_pmt_loader takes it with TEXTURES PC)
            if n < len(pc_slot) and pc_slot[n]:
                _, poff, _, _, psize = struct.unpack_from('<5I', ps, precs + n * 0x14)
                alt = put(vid, pv[poff:poff + psize + 0x80], 128)
                vid[off + 0x24:off + 0x30] = b'OR2P' + struct.pack('<2I', alt, psize + 0x80)
            recs.append(struct.pack('<5I', 0x40001, off, 0, tfmt[k], len(dds) - 0x80))
        else:
            r0, off, r2, f, size = struct.unpack_from('<5I', ps, precs + k * 0x14)
            recs.append(struct.pack('<5I', r0, put(vid, pv[off:off + size + 0x80], 128), r2, f, size))
    for r in recs:
        put(sysb, r)
    struct.pack_into('<I', sysb, xpr + 4, 0xC + ntex * 0x14 + len(vid))   # header + texture bytes
    if pc is not None or any(kind == 'p' for kind, _ in objs):
        # the PC's records, index data and vertex buffer slots after the texture records, moved as one
        # block (delta keeps their 16-byte alignment); the PC objects kept point into it
        tail = precs + ptex * 0x14
        while (len(sysb) - tail) % 16:
            sysb.append(0)
        delta = len(sysb) - tail
        sysb += ps[tail:]
        moved = set(); vmap = {}
        def move(at):
            if at not in moved:
                moved.add(at)
                v = struct.unpack_from('<I', sysb, at)[0]
                if v:
                    struct.pack_into('<I', sysb, at, v + delta)
            return struct.unpack_from('<I', sysb, at)[0]
        for i, (kind, k) in enumerate(objs):
            if kind != 'p':
                continue
            rec = list(struct.unpack_from('<15I', ps, 0x18 + k * 0x3C))
            rec = [rec[0]] + [v + delta if v else 0 for v in rec[1:]]
            struct.pack_into('<15I', sysb, obj_at + i * 0x3C, *rec)
            for n in range(9):
                move(rec[6] + n * 4)
            ngroups = struct.unpack_from('<i', sysb, rec[6] + 0x24)[0]
            for g in range(ngroups):
                group = rec[12] + g * 0x2C
                frames = struct.unpack_from('<i', sysb, group)[0]
                for f in range(4):
                    s = move(rec[2] + (g * 4 + f) * 4)
                    if f < frames and s and (s + 4) not in moved:
                        moved.add(s + 4)
                        src = struct.unpack_from('<I', sysb, s + 4)[0]; n = struct.unpack_from('<I', sysb, group + 0x1C)[0]
                        if (src, n) not in vmap:
                            vmap[(src, n)] = put(vid, pv[src:src + n], 16)
                        struct.pack_into('<I', sysb, s + 4, vmap[(src, n)])
                s = move(rec[1] + g * 4)
                if s:
                    move(s + 4)
    infos = {i: put(sysb, bytes(0x3C)) for i, (kind, k) in enumerate(objs) if kind == 'a'}
    index_jobs = []   # (slot record offset, index bytes)
    lights = []   # (car lighting) (system offset, arcade record, PC record)
    pc_nodes = None   # (x, y, z, radius, flags) of every PC node, for the LOD nodes' radius below
    # The PC object at the place of each arcade object, for the rules below that copy a PC object's
    # values: the PC object holding the most of the arcade object's node spheres, half of them at least,
    # else the one of its index. A course section keeps the arcade's object order, which is not always
    # the PC's (r4dius 2026-10-24, San Francisco: arcade 4 is PC 3 ... 12 is 9; the PC road's colour
    # exposure went to other objects, the road without its glow and signs and houses glowing).
    pc_place = {}
    if pc is None and ps is not None:
        pcount = struct.unpack_from('<I', ps, 4)[0]
        psph = [node_spheres(ps, struct.unpack_from('<I', ps, 0x18 + q * 0x3C + 0x1C)[0]) for q in range(pcount)]
        for i, (kind, ob) in enumerate(objs):
            if kind != 'a': continue
            asph = node_spheres(a, ob + struct.unpack_from('<I', a, ob)[0])
            best, q = 0.0, -1
            for k in range(pcount):
                x = sphere_share(asph, psph[k])
                if x > best: best, q = x, k
            if q >= 0 and best >= 0.5: pc_place[i] = q
        # one to one only: a PC object several arcade objects pick (a car's parts and LODs share their
        # nodes) leaves them all at their index
        picks = [q for i, q in pc_place.items() if q != i]
        pc_place = {i: q for i, q in pc_place.items() if q == i or picks.count(q) == 1}
    for i, (kind, ob) in enumerate(objs):
        if kind != 'a':
            continue
        pi = pc_place.get(i, i)   # the PC object at this place
        info = list(struct.unpack_from('<13I', a, ob))
        offs = info[:9]; ngroups, nmat_a, nmat, ncol = info[9], info[10], info[11], info[12]
        # the records: nodes .. colours, copied as they are (they index each other, no pointers)
        order = sorted(range(9), key=lambda k: offs[k])
        ends = {}
        for j, k in enumerate(order):
            ends[k] = offs[order[j + 1]] if j + 1 < len(order) else offs[k] + ncol * 0x48
        new = [0] * 9
        for k in range(9):
            new[k] = put(sysb, a[ob + offs[k]:ob + ends[k]])
        # (car lighting, arcade_models.cpp) the PC object's colours right after the arcade ones
        pc_colour_base = None; pcobj = None
        pcf = pc if pc is not None else pc_order
        if lighting and ps is not None and i < struct.unpack_from('<I', pcf, 0)[0]:
            pcobj = 0x18 + i * 0x3C
            pinfo, pcols = struct.unpack_from('<I', ps, pcobj + 0x18)[0], struct.unpack_from('<I', ps, pcobj + 0x38)[0]
            pn = struct.unpack_from('<I', ps, pinfo + 0x30)[0] if pinfo + 0x34 <= len(ps) else 0
            if pn and pcols + pn * 0x48 <= len(ps):
                while (len(sysb) - new[8]) % 0x48:
                    sysb.append(0)
                pc_colour_base = (len(sysb) - new[8]) // 0x48
                put(sysb, bytes(ps[pcols:pcols + pn * 0x48]))
        groups_at = new[6]
        # material texture indices (layers +0x18 / +0x2C / +0x40, environment +0x54) to the new slots
        for mk in range(nmat):
            for f in (0x18, 0x2C, 0x40, 0x54):
                t = struct.unpack_from('<I', sysb, new[7] + mk * 0x58 + f)[0]
                if t in slot:
                    struct.pack_into('<I', sysb, new[7] + mk * 0x58 + f, slot[t])
        # Keep the original sampler bias, including secondary building light maps.
        # the colours' exposure (+0x44, the glow alpha with sky_glow) the PC object at this place sets where
        # the arcade object left every one at 0: the same record with as many colours, else the PC's single
        # value, else the record of the same content (arcade_models.cpp)
        pcfile = pc if pc is not None else pc_order
        if not lighting and ps is not None and pi < struct.unpack_from('<I', pcfile, 0)[0] and ncol:
            ex = lambda k: new[8] + k * 0x48 + 0x44
            zero = all(sysb[ex(k):ex(k) + 4] == b'\0\0\0\0' for k in range(ncol))
            pinfo, pcols = struct.unpack_from('<I', ps, 0x18 + pi * 0x3C + 0x18)[0], struct.unpack_from('<I', ps, 0x18 + pi * 0x3C + 0x38)[0]
            pn = struct.unpack_from('<I', ps, pinfo + 0x30)[0] if pinfo + 0x34 <= len(ps) else 0
            if zero and pn and pcols + pn * 0x48 <= len(ps):
                pexp = lambda q: bytes(ps[pcols + q * 0x48 + 0x44:pcols + q * 0x48 + 0x48])
                uniform = all(pexp(q) == pexp(0) for q in range(1, pn))
                for k in range(ncol):
                    v = None
                    if pn == ncol: v = pexp(k)
                    elif uniform: v = pexp(0)
                    else:
                        body = bytes(sysb[new[8] + k * 0x48:new[8] + k * 0x48 + 0x44])
                        for q in range(pn):
                            if bytes(ps[pcols + q * 0x48:pcols + q * 0x48 + 0x44]) != body: continue
                            if v is None: v = pexp(q)
                            elif pexp(q) != v: v = None; break
                    if v is not None: sysb[ex(k):ex(k) + 4] = v
        # a colour record the PC object at this place has with the same content (its first 0x44 bytes) and
        # one exposure: the PC's exposure (r4dius 2026-10-24, Yosemite: the SLOW DOWN sign, -1 in the arcade
        # file where the PC's same colour has 0, came out dark); not for the cars (car lighting)
        if not lighting and ps is not None and pi < struct.unpack_from('<I', pcfile, 0)[0] and ncol:
            pinfo, pcols = struct.unpack_from('<I', ps, 0x18 + pi * 0x3C + 0x18)[0], struct.unpack_from('<I', ps, 0x18 + pi * 0x3C + 0x38)[0]
            pn = struct.unpack_from('<I', ps, pinfo + 0x30)[0] if pinfo + 0x34 <= len(ps) else 0
            if pn and pcols + pn * 0x48 <= len(ps):
                same = {}
                for q in range(pn):
                    same.setdefault(bytes(ps[pcols + q * 0x48:pcols + q * 0x48 + 0x44]), set()).add(bytes(ps[pcols + q * 0x48 + 0x44:pcols + q * 0x48 + 0x48]))
                for k in range(ncol):
                    e = same.get(bytes(sysb[new[8] + k * 0x48:new[8] + k * 0x48 + 0x44]))
                    if e and len(e) == 1: sysb[new[8] + k * 0x48 + 0x44:new[8] + k * 0x48 + 0x48] = next(iter(e))
        # the colours' diffuse alpha (+0x0C: the sky's glow strength with sky_glow) of a merged object whose
        # PC object sets one value below 1 to every colour and the arcade 1 (0.99 .. 1) to all of its own: the
        # PC's (r4dius 2026-10-24, Alaska: every course's sky is 0.25 on the PC, 1 in the arcade files, so
        # the sun and the sky burnt white with the glow four times as strong) (arcade_models.cpp)
        if pc is not None and ps is not None and i < struct.unpack_from('<I', pc, 0)[0] and ncol:
            pinfo, pcols = struct.unpack_from('<I', ps, 0x18 + i * 0x3C + 0x18)[0], struct.unpack_from('<I', ps, 0x18 + i * 0x3C + 0x38)[0]
            pn = struct.unpack_from('<I', ps, pinfo + 0x30)[0] if pinfo + 0x34 <= len(ps) else 0
            if pn and pcols + pn * 0x48 <= len(ps):
                pa = [bytes(ps[pcols + q * 0x48 + 0xC:pcols + q * 0x48 + 0x10]) for q in range(pn)]
                v = struct.unpack('<f', pa[0])[0]
                aa = [struct.unpack_from('<f', sysb, new[8] + k * 0x48 + 0xC)[0] for k in range(ncol)]
                if all(x == pa[0] for x in pa) and v < 0.98 and all(x >= 0.98 for x in aa):
                    authored = put(sysb, b''.join(sysb[new[8] + k * 0x48 + 0xC:new[8] + k * 0x48 + 0x10] for k in range(ncol)))
                    struct.pack_into('<II', sysb, infos[i] + 0x34, ARCADE_DIFFUSE_ALPHA_INFO_TAG, authored)
                    for k in range(ncol): sysb[new[8] + k * 0x48 + 0xC:new[8] + k * 0x48 + 0x10] = pa[0]
        # the bounding sphere (node +04 centre, +10 radius: the sort depth and culling) of the blended-pass
        # nodes the arcade splits a PC node into: where the PC object at this place draws a material from
        # one node (blended, no matrix, no LOD) and the arcade from several, those take the PC node's
        # sphere (arcade_models.cpp)
        if ps is not None and pi < struct.unpack_from('<I', pcfile, 0)[0]:
            prec = 0x18 + pi * 0x3C
            pnodes, pmeshes, pprims, pdraws = struct.unpack_from('<4I', ps, prec + 0x1C)
            def node_material(base, n, meshes, prims, draws):
                size = len(base); m = None
                for l in range(4):
                    mi = struct.unpack_from('<i', base, n + 0x28 + l * 4)[0]
                    if mi < 0: continue
                    me = meshes + mi * 8
                    if me + 8 > size: return -1
                    fp, np_ = struct.unpack_from('<Ii', base, me)
                    for q in range(np_):
                        pr = prims + (fp + q) * 0x14
                        if pr + 0x14 > size: return -1
                        for ps_ in range(2):
                            d0 = struct.unpack_from('<I', base, pr + 4 + ps_ * 4)[0]
                            c = struct.unpack_from('<i', base, pr + 12 + ps_ * 4)[0]
                            for r in range(max(c, 0)):
                                dr = draws + (d0 + r) * 0x20
                                if dr + 8 > size: return -1
                                mat = struct.unpack_from('<I', base, dr + 4)[0]
                                if m is None: m = mat
                                elif m != mat: return -1
                return m
            def blended(base, nodes, meshes, prims, draws):
                out = {}; stack = [0]; seen = set(); size = len(base)
                while stack:
                    k = stack.pop()
                    if k >= 65536 or k in seen: continue
                    seen.add(k)
                    n = nodes + k * 0x38
                    if n + 0x38 > size: continue
                    for off in (0x24, 0x20):
                        c = struct.unpack_from('<i', base, n + off)[0]
                        if c >= 0: stack.append(c)
                    fl = struct.unpack_from('<I', base, n)[0]
                    if not fl & 2 or fl & 0x10 or struct.unpack_from('<i', base, n + 0x1C)[0] >= 0: continue
                    m = node_material(base, n, meshes, prims, draws)
                    if m is not None and m >= 0: out.setdefault(m, []).append(n)
                return out
            pcn = blended(ps, pnodes, pmeshes, pprims, pdraws)
            arn = blended(sysb, new[0], new[2], new[3], new[4])
            for m, lst in arn.items():
                if len(lst) < 2 or len(pcn.get(m, [])) != 1: continue
                # (the same material: its texture the same slot as the PC's)
                pmats, pinfo = struct.unpack_from('<I', ps, prec + 0x34)[0], struct.unpack_from('<I', ps, prec + 0x18)[0]
                if pinfo + 0x34 > len(ps) or m >= struct.unpack_from('<I', ps, pinfo + 0x2C)[0] or m >= nmat or pmats + (m + 1) * 0x58 > len(ps): continue
                if struct.unpack_from('<I', ps, pmats + m * 0x58 + 0x18)[0] != struct.unpack_from('<I', sysb, new[7] + m * 0x58 + 0x18)[0]: continue
                for n in lst:
                    sysb[n + 4:n + 20] = ps[pcn[m][0] + 4:pcn[m][0] + 20]
        # the radius (+10: 404B00's size on screen, so the LOD and the smallest drawn) of the LOD nodes
        # (flag 0x10) the arcade gives one by one to what the PC puts under one LOD node: an arcade LOD node
        # with no PC node at its sphere (centre and radius within 1% of the radius + 0.05), inside exactly
        # one PC LOD node more than twice as large (5% slack), takes that node's radius, so it changes detail where the
        # PC's does (r4dius 2026-10-24: Alpine's sheep, each with its own 1 m LOD node, the PC's flock one of
        # 52 m, went to their low detail near the road) (arcade_models.cpp)
        if ps is not None:
            if pc_nodes is None:
                pc_nodes = []
                for q in range(struct.unpack_from('<I', ps, 4)[0]):
                    base = struct.unpack_from('<I', ps, 0x18 + q * 0x3C + 0x1C)[0]
                    for k, x in node_tree(ps, base).items():
                        pc_nodes.append((x[0], x[1], x[2], x[3], struct.unpack_from('<I', ps, base + k * 0x38)[0]))
            for k in sorted(node_tree(sysb, new[0])):
                n = new[0] + k * 0x38
                if not struct.unpack_from('<I', sysb, n)[0] & 0x10: continue
                c = struct.unpack_from('<4f', sysb, n + 4); tol = 0.01 * c[3] + 0.05
                if any(math.sqrt((c[0] - p[0]) ** 2 + (c[1] - p[1]) ** 2 + (c[2] - p[2]) ** 2) <= tol and abs(c[3] - p[3]) <= tol for p in pc_nodes): continue
                group = [p for p in pc_nodes if p[4] & 0x10 and p[3] > 2 * c[3]
                         and math.sqrt((c[0] - p[0]) ** 2 + (c[1] - p[1]) ** 2 + (c[2] - p[2]) ** 2) + c[3] <= 1.05 * p[3]]
                if len(group) == 1:
                    struct.pack_into('<f', sysb, n + 0x10, group[0][3])
        # the mip filter (layer flags bits 19-20) of a layer the PC object at this place samples with
        # mipmaps where the arcade layer has none, or linear ones where the arcade's are point, the same
        # material and texture (arcade_models.cpp)
        if ps is not None and pi < struct.unpack_from('<I', pcfile, 0)[0] and nmat:
            pinfo, pmats = struct.unpack_from('<I', ps, 0x18 + pi * 0x3C + 0x18)[0], struct.unpack_from('<I', ps, 0x18 + pi * 0x3C + 0x34)[0]
            pm = struct.unpack_from('<I', ps, pinfo + 0x2C)[0] if pinfo + 0x34 <= len(ps) else 0
            if pmats + pm * 0x58 <= len(ps):
                for mk in range(min(nmat, pm)):
                    for l in range(3):
                        at = new[7] + mk * 0x58 + 8 + l * 0x14; pl = pmats + mk * 0x58 + 8 + l * 0x14
                        f, ft = struct.unpack_from('<2I', sysb, at)[0], struct.unpack_from('<I', sysb, at + 0x10)[0]
                        pf, pt = struct.unpack_from('<I', ps, pl)[0], struct.unpack_from('<I', ps, pl + 0x10)[0]
                        if ft != pt or pt >= ptex: continue
                        if (f >> 19) & 3 < (pf >> 19) & 3:
                            struct.pack_into('<I', sysb, at, (f & ~0x180000 & 0xFFFFFFFF) | (pf & 0x180000))
        # (car lighting) each material's PC record: the PC material with the same textures (layers,
        # environment), the one with the same flags first; its colour index into the PC colours, the layers'
        # LOD bias as above
        if pc_colour_base is not None:
            pinfo, pmats = struct.unpack_from('<I', ps, pcobj + 0x18)[0], struct.unpack_from('<I', ps, pcobj + 0x34)[0]
            pm = struct.unpack_from('<I', ps, pinfo + 0x2C)[0] if pinfo + 0x34 <= len(ps) else 0
            if pmats + pm * 0x58 <= len(ps):
                for mk in range(nmat):
                    at = new[7] + mk * 0x58
                    best = None
                    for q in range(pm):
                        m = pmats + q * 0x58
                        if any(struct.unpack_from('<I', ps, m + f)[0] != struct.unpack_from('<I', sysb, at + f)[0] for f in (0x18, 0x2C, 0x40, 0x54)):
                            continue
                        if best is None: best = q
                        if struct.unpack_from('<I', ps, m + 4)[0] == struct.unpack_from('<I', sysb, at + 4)[0]:
                            best = q; break
                    if best is None: continue
                    arc = bytes(sysb[at:at + 0x58])
                    pcr = bytearray(ps[pmats + best * 0x58:pmats + best * 0x58 + 0x58])
                    # (the PC colour where the arcade's own one has the same content)
                    pci, aci = struct.unpack_from('<I', pcr, 0)[0], struct.unpack_from('<I', arc, 0)[0]
                    pcols = struct.unpack_from('<I', ps, pcobj + 0x38)[0]
                    same_colour = aci < ncol and pci < struct.unpack_from('<I', ps, pinfo + 0x30)[0] and bytes(ps[pcols + pci * 0x48:pcols + pci * 0x48 + 0x48]) == bytes(sysb[new[8] + aci * 0x48:new[8] + aci * 0x48 + 0x48])
                    struct.pack_into('<I', pcr, 0, aci if same_colour else (pc_colour_base + pci) & 0xFFFFFFFF)
                    for l in range(3):
                        pcr[8 + l * 0x14 + 8:8 + l * 0x14 + 12] = arc[8 + l * 0x14 + 8:8 + l * 0x14 + 12]
                    if bytes(pcr) != arc:
                        lights.append((at, arc, bytes(pcr)))
        # Keep the authored arcade normals and the material's lighting direction.
        # A PC draw with the same position/texture is not an arcade lighting oracle.
        # groups: vertex conversion, index data, slots
        vb_slots = put(sysb, bytes(4 * 4 * ngroups)); ib_slots = put(sysb, bytes(4 * ngroups))
        shader = put(sysb, bytes(0x18 * ngroups * nmat))
        for g in range(ngroups):
            gr = ob + offs[6] + g * 0x2C
            streams = max(1, struct.unpack_from('<i', a, gr)[0])   # 1..4 vertex streams (animated: 4)
            ioff = u(gr + 4)
            ib, vb, fvf, stride = u(gr + 0x18), u(gr + 0x1C), u(gr + 0x20), u(gr + 0x24)
            pc_stride = fvf_stride(fvf, False, stride)
            has_normal = (fvf & D3DFVF_NORMAL) or not fvf
            no = normal_offset(fvf)
            if fvf_stride(fvf, True, stride) != stride:
                raise SystemExit('%s object %d group %d: FVF 0x%x stride %d not understood' % (stem, i, g, fvf, stride))
            nv = vb // stride if stride else 0
            stream_bytes = 0
            for k in range(4):   # the arcade group keeps one vertex offset per stream at +8 .. +0x14
                rec = put(sysb, struct.pack('<3I', 0, 0, 0))
                struct.pack_into('<I', sysb, vb_slots + (g * 4 + k) * 4, rec)
                if k >= streams:
                    continue
                voff = u(gr + 8 + k * 4)
                src = a[ob + voff:ob + voff + vb]
                out = bytearray()
                for vtx in range(nv):
                    v = src[vtx * stride:(vtx + 1) * stride]
                    if has_normal:
                        n = [f32(x) for x in unpack_normal(struct.unpack_from('<I', v, no)[0])]
                        w = bytearray(v[:no] + struct.pack('<3f', *n) + v[no + 4:])
                        # the custom declaration (FVF 0, 52 bytes): the arcade's binormal B = N x T in
                        # the last vector. Type 1 needs T = B x N; arcade water keeps its raw basis.
                        if not fvf and pc_stride == 52:
                            if u(gr + 0x28) != 3:
                                w[40:52] = struct.pack('<3f', *tangent_of(struct.unpack_from('<3f', w, 40), n))
                            # Declaration 625BE0: raw arcade basis at 32, secondary UV at 44.
                            if u(gr + 0x28) == 3:
                                uv1, basis = bytes(w[32:40]), bytes(w[40:52])
                                w[32:44], w[44:52] = basis, uv1
                        out += w
                    else:
                        out += v
                stream_bytes = len(out)
                index_jobs.append(('v', rec, bytes(out)))
            rec = put(sysb, struct.pack('<3I', 0, 0, 0))
            struct.pack_into('<I', sysb, ib_slots + g * 4, rec)
            index_jobs.append(('i', (rec, (i, g)), a[ob + ioff:ob + ioff + ib]))
            pg = groups_at + g * 0x2C
            struct.pack_into('<5I', sysb, pg + 4, 0, 0, 0, 0, 0)
            struct.pack_into('<I', sysb, pg + 0x1C, stream_bytes)
            struct.pack_into('<I', sysb, pg + 0x24, pc_stride)
        # ranges drawn as strips by the PC: the arcade's lists / quad lists become strips appended to
        # their group's index data (primitives: group, first draw[2], draws[2]; draws: range at +8)
        group_idx = {rec[1][1]: j for j, (kind, rec, data) in enumerate(index_jobs) if kind == 'i' and rec[1][0] == i}
        nprims = (offs[4] - offs[3]) // 0x14
        done = set()
        for pk in range(nprims):
            pr = new[3] + pk * 0x14
            g, f0, f1, n0, n1 = struct.unpack_from('<5I', sysb, pr)
            if g not in group_idx:
                continue
            for first, n in ((f0, n0), (f1, n1)):
                for dk in range(first, first + n):
                    rg = struct.unpack_from('<I', sysb, new[4] + dk * 0x20 + 8)[0]
                    if rg in done:
                        continue
                    done.add(rg)
                    rr = new[5] + rg * 16
                    kind, st, cnt = struct.unpack_from('<3I', sysb, rr)
                    if kind == 6:
                        continue
                    j = group_idx[g]; data = bytearray(index_jobs[j][2])
                    n_idx = cnt * 3 if kind == 5 else cnt * 4
                    idx = struct.unpack_from('<%dH' % n_idx, data, st * 2)
                    strip = strip_of(kind, idx)
                    start = len(data) // 2
                    data += struct.pack('<%dH' % len(strip), *strip)
                    index_jobs[j] = ('i', index_jobs[j][1], bytes(data))
                    struct.pack_into('<3I', sysb, rr, 6, start, max(0, len(strip) - 2))
        for g, j in group_idx.items():
            struct.pack_into('<I', sysb, groups_at + g * 0x2C + 0x18, len(index_jobs[j][2]))
        struct.pack_into('<13I', sysb, infos[i], *(new + [ngroups, nmat_a, nmat, ncol]))
        struct.pack_into('<15I', sysb, obj_at + i * 0x3C, ARCADE_OBJECT_LIGHTING_TAG, ib_slots, vb_slots, shader, new[1], infos[i], infos[i],
                         new[0], new[2], new[3], new[4], new[5], new[6], new[7], new[8])
    # index data (system) and vertices (video), the slots' sources
    for kind, rec, data in index_jobs:
        if kind == 'i':
            struct.pack_into('<I', sysb, rec[0] + 4, put(sysb, data))
    for kind, rec, data in index_jobs:
        if kind == 'v':
            struct.pack_into('<I', sysb, rec + 4, put(vid, data, 16))
    if lights:   # (car lighting) {system offset, arcade record, PC record} each, then {count, start, 'OR2L'}
        while len(vid) % 4:
            vid.append(0)
        start = len(vid)
        for at, arc, pcr in lights:
            vid += struct.pack('<I', at) + arc + pcr
        vid += struct.pack('<2I', len(lights), start) + b'OR2L'
    while len(sysb) % 16:
        sysb.append(0)
    result = struct.pack('<4I', nobj, ntex, len(sysb), len(vid)) + bytes(sysb) + bytes(vid)
    if stem.lower() == 'cs_cs_palm':
        result = repair_palm_wall_corner(result)
    if stem.lower() == 'cs_cs_amaz':
        result = repair_jungle_foliage(result)
    return result

def repair_jungle_foliage(data):
    """Restore neutral PC-equivalent tint on two broken arcade tree crowns."""
    if len(data) < 16:
        return data
    sysz, vidz = struct.unpack_from('<2I', data, 8)
    if 16 + sysz + vidz > len(data):
        return data
    u = lambda at: struct.unpack_from('<I', data, 16 + at)[0] if at + 4 <= sysz else 0
    obj = 24 + 3 * 60
    if u(4) < 4 or u(obj) != ARCADE_OBJECT_LIGHTING_TAG:
        return data
    group, mats, slots = u(obj + 48) + 3 * 44, u(obj + 52), u(obj + 8)
    if group + 44 > sysz or mats + 35 * 88 > sysz or slots + 64 > sysz:
        return data
    if (u(mats + 34 * 88 + 24), u(mats + 34 * 88 + 44), u(group + 32),
            u(group + 36), u(group + 28)) != (35, 29, 0x252, 44, 33171 * 44):
        return data
    record = u(slots + 48)
    if record + 8 > sysz:
        return data
    off, size = u(record + 4), u(group + 28)
    if off + size > vidz:
        return data
    matches = [16 + sysz + off + k + 24 for k in range(0, size, 44)
               if struct.unpack_from('<I', data, 16 + sysz + off + k + 24)[0] == 0xff000000]
    if len(matches) != 336:
        return data
    result = bytearray(data)
    for at in matches:
        struct.pack_into('<I', result, at, 0xffffffff)
    return bytes(result)


def pc_lighting(pc, conv):
    """The PC car file `pc` (inflated) with the arcade's lighting as a car lighting table (CAR LIGHTING
    arcade with the PC models; arcade_models.cpp pc_arcade_lighting): per PC material, the material of the
    converted arcade file `conv` (convert) at the same object with the same textures (layers,
    environment), the one with the same flags first, with the PC's layer LOD bias; its colour the PC
    colour of the same content, else a copy of the arcade's appended to the object's colours (the
    object's colour array moved to the end of the system section, PC colours first). None: no material
    changes."""
    pobj, _, psz, pvz = struct.unpack_from('<4I', pc, 0)
    cobj, _, csz, _ = struct.unpack_from('<4I', conv, 0)
    sysb, vid = bytearray(pc[16:16 + psz]), bytearray(pc[16 + psz:16 + psz + pvz])
    cs = conv[16:16 + csz]
    lights = []
    u = lambda b, o: struct.unpack_from('<I', b, o)[0]
    for i in range(min(pobj, cobj)):
        po = co = 0x18 + i * 0x3C
        if po + 0x3C > psz or co + 0x3C > csz:
            break
        pinfo, pmats, pcols = u(sysb, po + 0x18), u(sysb, po + 0x34), u(sysb, po + 0x38)
        cinfo, cmats, ccols = u(cs, co + 0x18), u(cs, co + 0x34), u(cs, co + 0x38)
        if pinfo + 0x34 > psz or cinfo + 0x34 > csz:
            continue
        pm, pn, cm, cn = u(sysb, pinfo + 0x2C), u(sysb, pinfo + 0x30), u(cs, cinfo + 0x2C), u(cs, cinfo + 0x30)
        if pmats + pm * 0x58 > psz or pcols + pn * 0x48 > psz or cmats + cm * 0x58 > csz or ccols + cn * 0x48 > csz:
            continue
        added, obj = [], []
        for q in range(pm):
            at = pmats + q * 0x58
            best = None
            for k in range(cm):
                m = cmats + k * 0x58
                if any(u(cs, m + f) != u(sysb, at + f) for f in (0x18, 0x2C, 0x40, 0x54)):
                    continue
                if best is None: best = k
                if u(cs, m + 4) == u(sysb, at + 4):
                    best = k; break
            if best is None:
                continue
            arc = bytearray(cs[cmats + best * 0x58:cmats + best * 0x58 + 0x58])
            pcr = bytes(sysb[at:at + 0x58])
            for l in range(3):
                arc[8 + l * 0x14 + 8:8 + l * 0x14 + 12] = pcr[8 + l * 0x14 + 8:8 + l * 0x14 + 12]
            aci, ci = u(arc, 0), u(pcr, 0)
            if aci < cn:
                c = bytes(cs[ccols + aci * 0x48:ccols + aci * 0x48 + 0x48])
                found = next((k for k in range(pn) if bytes(sysb[pcols + k * 0x48:pcols + k * 0x48 + 0x48]) == c), None)
                if found is None and c in added: found = pn + added.index(c)
                if found is None:
                    found = pn + len(added); added.append(c)
                ci = found
            struct.pack_into('<I', arc, 0, ci)
            if bytes(arc) != pcr:
                obj.append((at, bytes(arc), pcr))
        if not obj:
            continue
        if added:   # the object's colours moved to the end, the arcade ones after the PC's
            while len(sysb) % 16:
                sysb.append(0)
            now = len(sysb)
            sysb += sysb[pcols:pcols + pn * 0x48] + b''.join(added)
            struct.pack_into('<I', sysb, po + 0x38, now); struct.pack_into('<I', sysb, pinfo + 0x30, pn + len(added))
        lights += obj
    if not lights:
        return None
    while len(sysb) % 16:
        sysb.append(0)
    while len(vid) % 4:
        vid.append(0)
    start = len(vid)
    for at, arc, pcr in lights:
        vid += struct.pack('<I', at) + arc + pcr
    vid += struct.pack('<2I', len(lights), start) + b'OR2L'
    return bytes(pc[:8]) + struct.pack('<2I', len(sysb), len(vid)) + bytes(sysb) + bytes(vid)

def section_tables(data, wide):
    """The node lists of a section list file, per object, per segment (lists16's layout): u32 ones (`wide`,
    the arcade's) or u16 ones (the PC's). None when not understood."""
    u = lambda o: struct.unpack_from('<I', data, o)[0]
    if len(data) < 12: return None
    first = u(8)
    if first < 12 or first > len(data) or (first - 8) % 4: return None
    n = (first - 8) // 4; out = []
    for k in range(n):
        t = u(8 + 4 * k)
        if t + 4 > len(data): return None
        segs = u(t) // 4; per = []
        for j in range(segs):
            if t + 4 * j + 4 > len(data): return None
            q = t + u(t + 4 * j); l = []
            while True:
                if q + (4 if wide else 2) > len(data): return None
                x = u(q) if wide else struct.unpack_from('<H', data, q)[0]
                q += 4 if wide else 2
                if x == (0xFFFFFFFF if wide else 0xFFFF): break
                l.append(x)
            per.append(l)
        out.append(per)
    return out

def node_tree(buf, nodes):
    """Node index -> (centre x, y, z, radius, child, sibling) of the tree from node 0."""
    out, stack = {}, [0]
    while stack:
        k = stack.pop()
        if k in out or k >= 65536: continue
        at = nodes + k * 0x38
        if at + 0x38 > len(buf): continue
        c = struct.unpack_from('<4f', buf, at + 4); ch, sb = struct.unpack_from('<2i', buf, at + 0x20)
        out[k] = c + (ch, sb)
        for x in (sb, ch):
            if x >= 0: stack.append(x)
    return out

def lists16(data, hidden=(), pc_tables=None, drop=None):
    """A section list file with its node lists in the PC's form. Both: a 0x30-byte header (two zeros, one
    offset per object table), then per object a table of one offset per course segment (relative to the
    table) and the lists. The PC's lists are u16 node indices ending with 0xFFFF (405360 reads them so,
    race_area_runtime.cpp); the arcade's are u32 ending with 0xFFFFFFFF, which the PC reads as
    index, 0, index, 0 ...: the object's root node in every list, i.e. the whole object, its distant copies
    and alternatives drawn over the course (r4dius 2026-10-23, Palm Beach city). Data already in u16 or
    not understood comes back as it is (arcade_models.cpp). The tables of the objects in `hidden` list
    nothing (hidden_objects); an object of `pc_tables` ({object: PC lists per segment}, the PC object
    drawn in its place: arcade_model_pc_objects.txt) takes the PC's lists, with as many segments; those past
    the arcade's objects (n, n + 1 ...) are added after them; the nodes of `drop` ({object: nodes}) leave
    that object's lists."""
    pc_tables = pc_tables or {}; drop = drop or {}
    u = lambda o: struct.unpack_from('<I', data, o)[0]
    if len(data) < 12:
        return data
    first = u(8)
    if first < 12 or first > len(data) or (first - 8) % 4:
        return data
    n = (first - 8) // 4
    offs = [u(8 + 4 * k) for k in range(n)]
    if any(offs[k] > len(data) for k in range(n)) or offs != sorted(offs):
        return data
    # PC objects drawn after the arcade's ones (objects n, n + 1 ...: the model entry's "|j=k" past them)
    extra = [k for k in sorted(pc_tables) if k >= n]
    if extra != list(range(n, n + len(extra))): extra = []
    out = bytearray(data[:8]) + bytes(4 * (n + len(extra))); new_offs = []
    for k in range(n):
        t, end = offs[k], (offs[k + 1] if k + 1 < n else len(data))
        if t + 4 > end:
            return data
        segs = u(t) // 4
        if segs * 4 > end - t:
            return data
        while len(out) % 4:
            out.append(0)
        base = len(out); new_offs.append(base)
        body = bytearray(); at = {}; rel = []
        if k in hidden:
            out += struct.pack('<%dI' % segs, *([segs * 4] * segs)) + struct.pack('<H', 0xFFFF)
            continue
        if k in pc_tables and len(pc_tables[k]) == segs:
            for l in pc_tables[k]:
                if tuple(l) not in at:
                    at[tuple(l)] = segs * 4 + len(body)
                    body += struct.pack('<%dH' % (len(l) + 1), *(list(l) + [0xFFFF]))
                rel.append(at[tuple(l)])
            out += struct.pack('<%dI' % segs, *rel) + body
            continue
        for j in range(segs):
            e = u(t + 4 * j)
            if e not in at:
                q = t + e; vals = []
                while True:
                    if q + 4 > end:
                        return data
                    x = u(q); q += 4
                    if x == 0xFFFFFFFF:
                        break
                    if x >= 0xFFFF:
                        return data
                    if x not in drop.get(k, ()): vals.append(x)
                at[e] = segs * 4 + len(body)
                body += struct.pack('<%dH' % (len(vals) + 1), *(vals + [0xFFFF]))
            rel.append(at[e])
        out += struct.pack('<%dI' % segs, *rel) + body
    for k in extra:
        while len(out) % 4:
            out.append(0)
        new_offs.append(len(out)); segs = len(pc_tables[k]); body = bytearray(); at = {}; rel = []
        for l in pc_tables[k]:
            if tuple(l) not in at:
                at[tuple(l)] = segs * 4 + len(body)
                body += struct.pack('<%dH' % (len(l) + 1), *(list(l) + [0xFFFF]))
            rel.append(at[tuple(l)])
        out += struct.pack('<%dI' % segs, *rel) + body
    for k, o in enumerate(new_offs):
        struct.pack_into('<I', out, 8 + 4 * k, o)
    return bytes(out)

def node_spheres(buf, nodes):
    """(x, y, z, radius) of the nodes of the tree from node 0 (child +20, sibling +24), by x."""
    out, stack, seen = [], [0], set()
    while stack:
        k = stack.pop()
        if k in seen or k >= 65536: continue
        seen.add(k); at = nodes + k * 0x38
        if at + 0x38 > len(buf): continue
        out.append(struct.unpack_from('<4f', buf, at + 4))
        for o in (0x24, 0x20):
            c = struct.unpack_from('<i', buf, at + o)[0]
            if c >= 0: stack.append(c)
    return sorted(out)

def sphere_share(p, q):
    """The part of the spheres p (node_spheres) with one in q: centre and radius within 1% of the radius + 0.05."""
    if not p: return 0.0
    xs = [c[0] for c in q]; hit = 0
    for c in p:
        tol = 0.01 * c[3] + 0.05
        for e in q[bisect.bisect_left(xs, c[0] - tol):bisect.bisect_right(xs, c[0] + tol)]:
            if math.sqrt((c[0] - e[0]) ** 2 + (c[1] - e[1]) ** 2 + (c[2] - e[2]) ** 2) <= tol and abs(c[3] - e[3]) <= tol:
                hit += 1; break
    return hit / len(p)

def hidden_objects(xmt, pc_pmt, pc_bin):
    """The arcade objects the PC never draws: a PC object whose section table lists nothing in every segment
    (r4dius 2026-10-23: Palm Beach's low-detail city blocks over the city, the PC's object 8 / the arcade's 3),
    matched by its root node (centre, radius) to exactly one arcade object, no listed PC object sharing it.
    Without an exact match, by all its nodes: the arcade object holding the most of the PC object's node
    spheres (centre and radius within 1% of the radius + 0.05), at least 90% of them, where no listed PC object
    has a larger share of its own in that arcade object (r4dius 2026-10-24: Deep Lake's bridge, the PC's
    object 8 / the arcade's 1, moved by 0.5: a second rail and parapet over the bridge's own, the arch's
    shadow on the road covered. Palm Beach's PC objects 4 and 9 are two variants sharing 55-76% with arcade 5
    and 6: those stay, arcade 5 holds the start's palm trees)."""
    spheres, share = node_spheres, sphere_share
    sysz = struct.unpack_from('<I', pc_pmt, 8)[0]; s = pc_pmt[16:16 + sysz]; us = lambda o: struct.unpack_from('<I', s, o)[0]
    pnodes = [us(0x18 + i * 0x3C + 0x1C) for i in range(us(4))]
    pr = [s[o:o + 0x14] for o in pnodes]
    a = members(xmt)['mdl.bin']; ua = lambda o: struct.unpack_from('<I', a, o)[0]
    blocks = [ua(ua(8) + i * 4) for i in range(ua(4))]
    ar = [a[b + ua(b):b + ua(b) + 0x14] for b in blocks]
    psph, asph = {}, {}
    pc_sph = lambda k: psph.setdefault(k, spheres(s, pnodes[k]))
    ar_sph = lambda j: asph.setdefault(j, spheres(a, blocks[j] + ua(blocks[j])))
    d = pc_bin; ud = lambda o: struct.unpack_from('<I', d, o)[0]
    first = ud(8); n = (first - 8) // 4; offs = [ud(8 + 4 * k) for k in range(n)]
    def never(k):
        t = offs[k]; segs = ud(t) // 4
        return segs > 0 and all(d[t + ud(t + 4 * j):t + ud(t + 4 * j) + 2] == bytes((255, 255)) for j in range(segs))
    out = set()
    for k in range(min(n, len(pr))):
        if not never(k): continue
        match = [j for j, r in enumerate(ar) if r[4:] == pr[k][4:]]
        shared = [q for q in range(min(n, len(pr))) if q != k and pr[q][4:] == pr[k][4:] and not never(q)]
        if len(match) == 1 and not shared: out.add(match[0]); continue
        if match: continue
        best, j = 0.0, -1
        for i in range(len(ar)):
            x = share(pc_sph(k), ar_sph(i))
            if x > best: best, j = x, i
        if j < 0 or best < 0.9: continue
        if any(share(pc_sph(q), ar_sph(j)) > best for q in range(min(n, len(pr))) if q != k and not never(q)): continue
        out.add(j)
    return out

def leaf_nodes_drawing(buf, nodes, meshes, prims, draws, mats, slots, slot_of=lambda t: t):
    """The leaf nodes (no child) of the tree from node 0 whose mesh 0 draws only texture slots of `slots`
    (layer 0's texture of each draw's material; slot_of maps a file's texture index to its slot)."""
    u = lambda o: struct.unpack_from('<I', buf, o)[0]
    out, stack, seen = set(), [0], set()
    while stack:
        k = stack.pop()
        if k in seen or k >= 65536: continue
        seen.add(k); n = nodes + k * 0x38
        if n + 0x38 > len(buf): continue
        ch, sb = struct.unpack_from('<2i', buf, n + 0x20)
        for c in (sb, ch):
            if c >= 0: stack.append(c)
        m = struct.unpack_from('<i', buf, n + 0x28)[0]
        if ch >= 0 or m < 0: continue
        fp, np_ = struct.unpack_from('<Ii', buf, meshes + m * 8); used = set()
        for q in range(fp, fp + max(np_, 0)):
            g, f0, f1, n0, n1 = struct.unpack_from('<5I', buf, prims + q * 0x14)
            for first, cnt in ((f0, n0), (f1, n1)):
                if cnt >= 0x10000: continue
                for dk in range(first, first + cnt): used.add(slot_of(u(mats + u(draws + dk * 0x20 + 4) * 0x58 + 0x18)))
        if used and used <= slots: out.add(k)
    return out

def convert_bin(name, pc_bin=None, pc_objects=None, pc_only=None, order=None):
    """An arcade *_bin.gz (one gzip member) as the PC's *_bin.sz content: u32 size, then the data, its node
    lists in u16 (lists16), the objects the PC never draws listing nothing (hidden_objects; with the PC's
    file, pc_bin, and its _pmt.sz beside it), the PC objects drawn in place of arcade ones (pc_objects,
    {arcade object: PC object}: the table entry's "|j=k") with the PC's lists. With texture slots (pc_only,
    "j=k/t+t", and order, the entry's slot -> arcade texture list), only part of the PC object: its lists
    keep the leaf nodes drawing only those slots, and the arcade object k loses its own such nodes."""
    m = members(open(os.path.join(DATA, name), 'rb').read())
    raw = next(iter(m.values()))
    hidden, tables, drop = set(), {}, {}
    if pc_bin and os.path.exists(pc_bin):
        b = zlib.decompress(open(pc_bin, 'rb').read())[4:]
        folder = os.path.dirname(pc_bin); want = os.path.basename(pc_bin).lower().replace('_bin.sz', '_pmt.sz')
        pmt = next((os.path.join(folder, f) for f in os.listdir(folder) if f.lower() == want), None)
        xmt = os.path.join(DATA, name[:-len('_bin.gz')] + '_xmt.gz')
        x = open(xmt, 'rb').read() if os.path.exists(xmt) else None
        p = zlib.decompress(open(pmt, 'rb').read()) if pmt else None
        if p is not None and x is not None:
            hidden = hidden_objects(x, p, b)
        pt = section_tables(b, False)
        if pt is not None:
            tables = {j: pt[k] for j, k in (pc_objects or {}).items() if k < len(pt)}
        for j, slots in (pc_only or {}).items():
            k = (pc_objects or {}).get(j)
            if j not in tables or p is None or x is None: continue
            s = p[16:16 + struct.unpack_from('<I', p, 8)[0]]; us = lambda o: struct.unpack_from('<I', s, o)[0]
            rec = 0x18 + k * 0x3C
            keep = leaf_nodes_drawing(s, us(rec + 0x1C), us(rec + 0x20), us(rec + 0x24), us(rec + 0x28), us(rec + 0x34), slots)
            tables[j] = [[q for q in l if q in keep] for l in tables[j]]
            a = members(x)['mdl.bin']; ua = lambda o: struct.unpack_from('<I', a, o)[0]
            if k < ua(4):
                ob = ua(ua(8) + k * 4); info = struct.unpack_from('<13I', a, ob)
                slot = {t: q for q, t in reversed(list(enumerate(order or []))) if t >= 0}
                drop[k] = leaf_nodes_drawing(a, ob + info[0], ob + info[2], ob + info[3], ob + info[4], ob + info[7], slots, lambda t: slot.get(t, -1))
    # Preserve the authored Palm city lists; PC object 8 being unused does not apply to arcade group 3.
    if name.lower() == 'cs_cs_palm_bin.gz': hidden.discard(3)
    data = lists16(raw, hidden - set(tables), tables, drop)
    return struct.pack('<I', len(data)) + data

if __name__ == '__main__':
    need('OR2_ARCADE_DATA')
    data = convert_bin(sys.argv[1]) if sys.argv[1].endswith('.gz') else convert(sys.argv[1])
    open(sys.argv[2], 'wb').write(zlib.compress(data, 9))
    print(sys.argv[2], len(data), 'bytes')
