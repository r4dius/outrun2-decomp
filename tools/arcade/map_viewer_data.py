"""Read the player's course models for the standalone comparison viewer."""
from dataclasses import dataclass
import os
from pathlib import Path
import struct
import sys
import zlib

import numpy as np
from PIL import Image

import arcade_model
from arcade_model_table import load_table
from pmt_obj import dds_png, textures, uv_offset

STAGE_NAMES = {'PALM':'Palm Beach', 'LAKE':'Deep Lake', 'INDU':'Industrial Complex', 'ALPI':'Alpine',
    'SNOW':'Snow Mountain', 'CLOU':'Cloudy Highland', 'CAST':'Castle Wall', 'GHOS':'Ghost Forest',
    'FORE':'Coniferous Forest', 'DESE':'Desert', 'TULI':'Tulip Garden', 'METR':'Metropolis',
    'RUIN':'Ancient Ruins', 'CAPE':'Cape Way', 'IMPE':'Imperial Avenue', 'BEAC':'Beach', 'SEQU':'Sequoia',
    'NIAG':'Niagara', 'LASV':'Las Vegas', 'ALAS':'Alaska', 'GRAN':'Grand Canyon', 'SANF':'San Francisco',
    'AMAZ':'Amazon', 'MACH':'Machu Picchu', 'YOSE':'Yosemite', 'MAYA':'Maya', 'NEWY':'New York',
    'PRIN':'Prince Edward Island', 'FLOR':'Florida', 'EAST':'Easter Island'}

C2C_JUNCTION = 'C2C_SUNNY_PALM'
STAGE_NAMES[C2C_JUNCTION] = 'C2C: Sunny Beach → Palm Beach'
PART_LABELS = {
    'beac_cs': 'Sunny Beach: course',
    'beac_env': 'Sunny Beach: environment',
    'palm_link_cs': 'Connector: road and scenery',
    'palm_link_env': 'Connector: environment',
    'palm_t_cs': 'Palm Beach (PALM_T): course',
    'palm_t_env': 'Palm Beach (PALM_T): environment',
}
# World matrices recorded from the first C2C race before and after the left
# connector. Row vectors use the same multiplication order as the PMT nodes.
_TURN = ((3.139164733e-7, 0, -1, 0), (0, 1, 0, 0), (1, 0, 3.139164733e-7, 0))
_CONNECTOR = (*_TURN, (-489.5145569, 0, -2917.893066, 1))
_PALM_T = (*_TURN, (-1477.114258, 0, -1710.265259, 1))
_C2C_BANKS = (
    ('beac_cs', 'stage/beac/cs_cs_beac_pmt.sz', None, None, True),
    ('beac_env', 'stage/beac/cs_env_beac_pmt.sz', None, None, True),
    ('palm_link_cs', 'bk/cs_bk_palm_pmt.sz', _CONNECTOR, (0, 1), True),
    ('palm_link_env', 'bk/env/cs_envbk_palm_pmt.sz', _CONNECTOR, (0, 1), True),
    ('palm_t_cs', 'stage/palm_t/cs_cs_palm_t_pmt.sz', _PALM_T, None, False),
    ('palm_t_env', 'stage/palm_t/cs_env_palm_t_pmt.sz', _PALM_T, None, False),
)


def resource(name):
    return Path(getattr(sys, '_MEIPASS', Path(__file__).resolve().parent)) / name


def find_case(directory, name):
    matches = [p for p in Path(directory).iterdir() if p.name.casefold() == name.casefold()]
    if len(matches) != 1:
        raise ValueError(f"Fichier introuvable ou ambigu : {name} dans {directory}")
    return matches[0]


def find_arcade(path):
    root = Path(path)
    candidates = ((), ('data',), ('Jennifer', 'data'), ('disk0', 'Jennifer', 'data'),
                  ('or2g', 'disk0', 'Jennifer', 'data'))
    for pieces in candidates:
        try:
            d = root
            for piece in pieces:
                d = find_case(d, piece)
            if any(p.name.lower().endswith('_xmt.gz') for p in d.iterdir()):
                return d
        except (OSError, ValueError):
            pass
    raise ValueError("Invalid arcade folder: no *_xmt.gz file found.")


def stages(root):
    folder = find_case(root, 'stage')
    stages = [p.name.upper() for p in folder.iterdir() if p.is_dir() and p.name.upper() in STAGE_NAMES and
              any(f.name.lower() == f'cs_cs_{p.name.lower()}_pmt.sz' for f in p.iterdir())]
    try:
        for _, path, _, _, _ in _C2C_BANKS:
            find_path(root, path)
        stages.append(C2C_JUNCTION)
    except (OSError, ValueError):
        pass
    return sorted(stages)


def find_path(root, relative):
    path = Path(root)
    for component in relative.split('/'):
        path = find_case(path, component)
    return path


@dataclass
class Batch:
    part: str
    obj: int
    material: int
    texture: int
    address: tuple
    vertices: np.ndarray
    node: int = -1
    mesh: int = -1
    two_sided: bool = False


@dataclass
class Model:
    batches: list
    images: dict
    orders: dict
    bounds: tuple
    objcounts: dict


def _triangles(kind, seq):
    seq = np.asarray(seq, dtype=np.uint32)
    if kind == 6:
        if len(seq) < 3:
            return np.empty((0, 3), dtype=np.uint32)
        a, b, c = seq[:-2].copy(), seq[1:-1].copy(), seq[2:]
        a[1::2], b[1::2] = b[1::2].copy(), a[1::2].copy()
        t = np.column_stack((a, b, c))
    elif kind in (4, 5):
        t = seq[:len(seq)//3*3].reshape(-1, 3)
    elif kind == 8:
        q = seq[:len(seq)//4*4].reshape(-1, 4)
        t = np.stack((q[:, [0, 1, 2]], q[:, [0, 2, 3]]), axis=1).reshape(-1, 3)
    else:
        return np.empty((0, 3), dtype=np.uint32)
    return t[(t[:, 0] != t[:, 1]) & (t[:, 1] != t[:, 2]) & (t[:, 0] != t[:, 2])]


def read_pmt(data, part):
    if len(data) < 16:
        raise ValueError(f'{part}: model too short')
    _, _, sysz, vidz = struct.unpack_from('<4I', data)
    if 16 + sysz + vidz > len(data):
        raise ValueError(f'{part}: invalid model size')
    s = data[16:16+sysz]
    v = data[16+sysz:16+sysz+vidz]
    u = lambda offset: struct.unpack_from('<I', s, offset)[0]
    nobj, ntex = u(4), u(8)
    if nobj > 4096 or ntex > 16384:
        raise ValueError(f'{part} : nombre d’objets ou de textures invalide')
    images = {}
    for index, dds in enumerate(textures(s, v, nobj, ntex)):
        im = dds_png(dds)
        if im is not None:
            # OpenGL reads the first row from the bottom.
            im = im.transpose(Image.Transpose.FLIP_TOP_BOTTOM)
            images[(part, index)] = (im.width, im.height, im.tobytes())

    grouped = {}
    for obj in range(nobj):
        o = 0x18 + obj * 0x3c
        info, groups = u(o+0x18), u(o+0x30)
        ngroups, nmat = u(info+0x24), u(info+0x2c)
        if ngroups > 16384 or nmat > 65536:
            raise ValueError(f'{part} objet {obj} : table invalide')
        streams = {}
        for group in range(ngroups):
            gr = groups + group*0x2c
            ib, vb, fvf, stride = u(gr+0x18), u(gr+0x1c), u(gr+0x20), u(gr+0x24)
            if stride < 12 or stride > 256 or not vb:
                continue
            vsrc = u(u(u(o+8)+group*16)+4)
            isrc = u(u(u(o+4)+group*4)+4)
            count = min(vb, max(0, len(v)-vsrc)) // stride
            ibytes = min(ib, max(0, len(s)-isrc)) // 2
            if not count:
                continue
            # The records may have additional attributes: retain position and UV.
            pos = np.ndarray((count, 3), dtype='<f4', buffer=v, offset=vsrc,
                             strides=(stride, 4)).copy()
            # Keep the game's world positions. Reflecting X makes a camera
            # following the course show right-hand scenery on the left.
            uv = np.zeros((count, 2), dtype=np.float32)
            uo = uv_offset(fvf, stride)
            if uo is not None and uo+8 <= stride:
                uv[:] = np.ndarray((count, 2), dtype='<f4', buffer=v,
                                   offset=vsrc+uo, strides=(stride, 4))
            streams[group] = (np.column_stack((pos, uv)),
                              np.frombuffer(s, dtype='<u2', count=ibytes, offset=isrc))
        nodes, meshes, prims, draws, ranges, mats = (u(o+k) for k in (0x1c, 0x20, 0x24, 0x28, 0x2c, 0x34))
        ncount = (meshes-nodes)//0x38
        if not 0 <= ncount <= 65536:
            raise ValueError(f'{part} object {obj}: invalid node table')
        # Row-vector matrices, as 409FD0: local * parent. The old inventory
        # enumerated primitives without following mesh ownership or node matrices.
        worlds = {}
        stack = [(0, np.eye(4, dtype=np.float64), frozenset())]
        while stack:
            ni, parent, ancestors = stack.pop()
            if ni < 0 or ni >= ncount or ni in ancestors:
                continue
            at = nodes+ni*0x38
            matrix, child, sibling = struct.unpack_from('<3i', s, at+0x1c)
            world = parent
            if matrix >= 0:
                ma = u(o+0x10)+matrix*64
                local = np.asarray(struct.unpack_from('<16f', s, ma), dtype=np.float64).reshape(4, 4)
                world = local @ parent
            worlds.setdefault(ni, world)
            if sibling >= 0:
                stack.append((sibling, parent, ancestors | {ni}))
            if child >= 0:
                stack.append((child, world, ancestors | {ni}))
        for ni, world in sorted(worlds.items()):
            node_flags = u(nodes+ni*0x38)
            mesh = struct.unpack_from('<i', s, nodes+ni*0x38+0x28)[0]
            if mesh < 0:
                continue
            first_prim, prim_count = struct.unpack_from('<Ii', s, meshes+mesh*8)
            if prim_count < 0 or prim_count > 65536:
                raise ValueError(f'{part} objet {obj} : plage de mesh invalide')
            for prim in range(first_prim, first_prim+prim_count):
                g, f0, f1, n0, n1 = struct.unpack_from('<5I', s, prims+prim*0x14)
                if g not in streams:
                    continue
                verts, indices = streams[g]
                for pass_index, (first, count) in enumerate(((f0, n0), (f1, n1))):
                    if not node_flags & (1 << pass_index):
                        continue
                    if count >= 0x10000:
                        continue
                    for k in range(first, first+count):
                        base, mat, rg = struct.unpack_from('<3I', s, draws+k*0x20)
                        kind, start, n = struct.unpack_from('<3I', s, ranges+rg*16)
                        amount = n+2 if kind == 6 else n*3 if kind in (4, 5) else n*4
                        if start + amount > len(indices):
                            raise ValueError(f'{part} objet {obj} : indices hors limites')
                        tri = _triangles(kind, indices[start:start+amount].astype(np.uint32)+base)
                        if len(tri) == 0:
                            continue
                        if int(tri.max()) >= len(verts):
                            raise ValueError(f'{part} objet {obj} : sommet hors limites')
                        tex = u(mats+mat*0x58+0x18) if mat < nmat else 0xffffffff
                        flags = u(mats+mat*0x58+8) if mat < nmat else 0
                        addr = ((flags >> 10) & 7, (flags >> 13) & 7)
                        transformed = verts[tri.ravel()].copy()
                        xyz = np.column_stack((transformed[:, :3], np.ones(len(transformed)))) @ world
                        transformed[:, :3] = xyz[:, :3]
                        two_sided = bool(u(mats+mat*0x58+4) & 2) if mat < nmat else False
                        grouped.setdefault((part, obj, mat, tex, addr, ni, mesh, two_sided), []).append(transformed)
    return [Batch(*k[:5], np.ascontiguousarray(np.concatenate(vs), dtype=np.float32), *k[5:])
            for k, vs in grouped.items()], images, nobj



def load_pair(pc_root, arcade_root, stage, progress=lambda _: None):
    root = Path(pc_root)
    data = find_arcade(arcade_root)
    if stage.upper() == C2C_JUNCTION:
        banks = _C2C_BANKS
    else:
        stage = stage.lower()
        if not stage.isascii() or not stage.isalnum():
            raise ValueError('Invalid course identifier')
        banks = tuple((part, f'stage/{stage}/{part}_{stage}_pmt.sz', None, None, True)
                      for part in ('cs_cs', 'cs_env'))
    # The converter's data path is normally set at import. The loader is serialized.
    arcade_model.DATA = str(data)
    table_path = resource('arcade_model_table.inc')
    if not table_path.exists():
        table_path = Path(__file__).resolve().parents[2] / 'src/enhancements/arcade_model_table.inc'
    table = load_table(str(table_path))
    pc_models = {relative: zlib.decompress(find_path(root, relative).read_bytes())
                 for _, relative, _, _, _ in banks}
    out = {}
    for side in ('PC', 'Arcade'):
        batches, images, orders, counts = [], {}, {}, {}
        for part, relative, matrix, objects, arcade_model_available in banks:
            progress(f'{side} · {part}…')
            stem = Path(relative).name.removesuffix('_pmt.sz')
            pc_bytes = pc_models[relative]
            if side == 'Arcade' and arcade_model_available:
                entry = table.get(relative)
                if not entry or entry[0] != 'order':
                    raise ValueError(f'{stem} : conversion arcade non disponible')
                find_case(data, f'{stem}_xmt.gz')
                raw = arcade_model.convert(stem, entry[1], pc_order=pc_bytes, pc_objects=entry[2])
                orders[part] = entry[1]
            else:
                raw = pc_bytes
            bs, ims, count = read_pmt(raw, part)
            if objects is not None:
                bs = [batch for batch in bs if batch.obj in objects]
                count = min(count, max(objects) + 1)
            if matrix is not None:
                world = np.asarray(matrix, dtype=np.float64)
                for batch in bs:
                    xyz = batch.vertices[:, :3]
                    xyz[:] = xyz @ world[:3, :3] + world[3, :3]
            batches.extend(bs); images.update(ims); counts[part] = count
        if not batches:
            raise ValueError(f'{side} : aucun triangle lisible')
        lo = np.min([b.vertices[:, :3].min(axis=0) for b in batches], axis=0)
        hi = np.max([b.vertices[:, :3].max(axis=0) for b in batches], axis=0)
        out[side] = Model(batches, images, orders, (lo, hi), counts)
    return out
