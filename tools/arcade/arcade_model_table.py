#!/usr/bin/env python3
# How each PC model file is built from the arcade one: src/enhancements/arcade_model_table.inc (indices
# only, no game data), read by the game's on-the-fly conversion (arcade_models.cpp) and by
# arcade_models_all.py.
#   python arcade_model_table.py [--out <inc>]
# The game reaches models by index: objects (the PC placement files oso_*, the effects of
# obj_course_obj_common, the car parts) and textures (car colours: 408C80 swaps the texture keyed
# (bank << 16 | texture index) for one of obj_pc_color's; texture animations). Two kinds of entries:
#   "order"     the course sections cs_* whose section list cs_*_bin.sz comes from the arcade too (the
#               list names the arcade's objects), and files whose PC textures are not DDS (Xbox-format
#               leftovers): the arcade file as it is, its textures in the PC's order (each PC slot gets
#               the arcade texture that is the same picture, one to one, best first, else its closest;
#               the arcade textures left over follow).
#   "m:objects;textures"  every other file, merged with the PC's: the PC's objects in the PC's order,
#               each one the arcade object found at the same place (root node centre and radius within
#               2%; with as many objects on both sides, an object left alone takes the arcade one of its
#               index), else the PC's own; each PC texture slot the arcade texture that is the same
#               picture (similarity() >= 0.85, one to one), else the PC's own (-1).
import io, math, os, struct, sys, zlib
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arcade_common import GAME, DATA, need, members, arcade_textures_all, similarity
from extract_3d import pmt_textures

REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
TABLE = os.path.join(REPO, 'src', 'enhancements', 'arcade_model_table.inc')
T = 32
SAME = 0.85
PLACE = 0.02
# arcade_model_keep_pc.txt: texture slots that keep the PC's picture, checked by eye (written -(k+2): the
# PC's texture of the slot, which the arcade objects naming arcade texture k use too)
KEEP_PC = {}
for _l in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'arcade_model_keep_pc.txt'), encoding='utf-8'):
    _f = _l.split('#')[0].split()
    if _f: KEEP_PC[_f[0].lower()] = {int(x) for x in _f[1:]}
# arcade_model_pc_objects.txt: course section objects drawn from the PC file in place of the arcade's
# ("order" entries' "|arcade=pc,..."), checked in game
# These PC spectator atlases have no counterpart in the section model.
PC_ONLY_TEXTURES = {
    "stage/tuli/cs_cs_tuli_pmt.sz": {133, 134},
    "stage/metr/cs_cs_metr_pmt.sz": {141, 142, 143},
}
PC_OBJECTS = {}
for _l in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'arcade_model_pc_objects.txt'), encoding='utf-8'):
    _f = _l.split('#')[0].split()
    if _f: PC_OBJECTS[_f[0].lower()] = _f[1:]

def parse_entry(text):
    """("order", [arcade index per slot], {arcade object: PC object}, {arcade object: texture slots}) or
    ("merge", objects, textures) of a table entry. "j=k/t+t...": only the nodes drawing those texture slots
    (arcade_model_pc_objects.txt)."""
    if text.startswith('m:'):
        o, t = text[2:].split(';', 1)
        return ('merge', [int(x) for x in o.split(',')] if o else [], [int(x) for x in t.split(',')] if t else [])
    text, _, objs = text.partition('|')
    pick, only = {}, {}
    for x in objs.split(','):
        if not x: continue
        j, k = x.split('='); k, _, t = k.partition('/')
        pick[int(j)] = int(k)
        if t: only[int(j)] = {int(y) for y in t.split('+')}
    return ('order', [int(x) for x in text.split(',')] if text else [], pick, only)

def load_table(path=TABLE):
    """{lower-case PC relative path: parse_entry()} from the .inc."""
    out = {}
    for line in open(path, encoding='utf-8'):
        line = line.strip()
        if line.startswith('{"'):
            rel, text = line[2:].split('","', 1)
            out[rel] = parse_entry(text.split('"', 1)[0])
    return out

def pic(dds):
    try:
        im = Image.open(io.BytesIO(dds)).convert('RGBA')
    except Exception:
        return None
    return np.asarray(im.resize((T, T), Image.BOX), dtype=np.float32)

def is_cube(dds):
    return bool(dds) and len(dds) >= 0x74 and struct.unpack_from('<I', dds, 0x70)[0] != 0

def bump_textures(mdl):
    """The arcade water bump maps: layer 0 of a material in mode 5 (408F90: flags >> 19 & 0xF)."""
    u = lambda o: struct.unpack_from('<I', mdl, o)[0]
    out = set()
    for i in range(u(4)):
        ob = u(u(8) + i * 4); info = struct.unpack_from('<13I', mdl, ob)
        for k in range(info[11]):
            m = ob + info[7] + k * 0x58
            if (u(m + 4) >> 19) & 0xF == 5:
                out.add(u(m + 0x18))
    return out

def similarities(pc, arc, bumps=()):
    """Picture similarity of every PC / arcade texture pair (a cube map only against a cube map), and
    their mean colour difference, the tie-break of equal similarities: flat pictures all score 1, so
    the 40 frames of the animated water bump maps (obj_course_obj_common) were paired in an arbitrary
    order and 8 of them kept the PC's picture: the water skipped twice a loop (r4dius 2026-11-22). The
    difference takes the arcade green either way (the arcade stores the bump maps' V offset inverted,
    arcade_models.cpp)."""
    P = [pic(d) if d else None for d in pc]; A = [pic(d) for d in arc]
    sim = np.full((len(P), len(A)), -1.0, dtype=np.float32)
    diff = np.full((len(P), len(A)), np.inf, dtype=np.float32)
    for p, x in enumerate(P):
        if x is None:
            continue
        for a, y in enumerate(A):
            if y is not None and is_cube(pc[p]) == is_cube(arc[a]):
                sim[p, a] = similarity(x, y)
                flipped = y.copy(); flipped[..., 1] = np.where(y[..., 1] > 254, 0, 254 - y[..., 1])
                diff[p, a] = min(np.abs(x[..., :3] - y[..., :3]).mean(), np.abs(x[..., :3] - flipped[..., :3]).mean())
                if a in bumps:
                    # a bump map's luminance is near flat (its offsets sit around 127): the colour
                    # difference is the measure; 8 of the 40 water frames scored 0 on luminance
                    sim[p, a] = max(0.0, 1.0 - float(diff[p, a]) / 16.0)
    return sim, diff

def one_to_one(sim, floor, diff=None):
    out = [-1] * sim.shape[0]; used = set()
    tie = (lambda t: diff[t]) if diff is not None else (lambda t: 0.0)
    for p, a in sorted(((p, a) for p in range(sim.shape[0]) for a in range(sim.shape[1])), key=lambda t: (-sim[t], tie(t))):
        if sim[p, a] < floor:
            break
        if out[p] < 0 and a not in used:
            out[p] = a; used.add(a)
    return out

def texture_order(sim, diff=None):
    """order[slot] = arcade texture index, every arcade texture once at least."""
    order = one_to_one(sim, 0.5, diff)
    same = sum(1 for p, a in enumerate(order) if a >= 0 and sim[p, a] >= SAME)
    for p in range(len(order)):
        if order[p] < 0 and sim.shape[1]:
            # no PC picture to compare (Xbox-format leftovers): the same index
            order[p] = int(np.argmax(sim[p])) if sim[p].max() >= 0 else min(p, sim.shape[1] - 1)
    order += [a for a in range(sim.shape[1]) if a not in set(order)]
    return order, same

def pc_places(d):
    """(groups, materials, root node centre xyz, radius) of each object of a PC model file."""
    sysz = struct.unpack_from('<I', d, 8)[0]; s = d[16:16 + sysz]; out = []
    for i in range(struct.unpack_from('<I', s, 4)[0]):
        o = 0x18 + i * 0x3c
        info, nodes = struct.unpack_from('<I', s, o + 0x18)[0], struct.unpack_from('<I', s, o + 0x1c)[0]
        out.append((struct.unpack_from('<i', s, info + 0x24)[0], struct.unpack_from('<i', s, info + 0x2c)[0], struct.unpack_from('<4f', s, nodes + 4)))
    return out

def pc_route_sign_objects(d, pc):
    """The PC objects that show the route's signs: their materials name a placeholder texture (8 x 8 or
    less) the game fills at run time with the current route's destination (one-way legs show the same
    destination twice); the arcade's objects carry fixed signs (user 2026-10-21, Palm City gantry)."""
    sysz = struct.unpack_from('<I', d, 8)[0]; s = d[16:16 + sysz]; out = set()
    small = {k for k, t in enumerate(pc) if t and struct.unpack_from('<I', t, 12)[0] <= 8 and struct.unpack_from('<I', t, 16)[0] <= 8}
    for i in range(struct.unpack_from('<I', s, 4)[0]):
        o = 0x18 + i * 0x3c; info, mats = struct.unpack_from('<I', s, o + 0x18)[0], struct.unpack_from('<I', s, o + 0x34)[0]
        for m in range(struct.unpack_from('<I', s, info + 0x2c)[0]):
            if any(struct.unpack_from('<I', s, mats + m * 0x58 + 8 + L * 20 + 16)[0] in small for L in range(3)):
                out.add(i)
    return out

def arcade_places(a):
    u = lambda o: struct.unpack_from('<I', a, o)[0]; out = []
    for i in range(u(4)):
        ob = u(u(8) + i * 4); info = struct.unpack_from('<13I', a, ob)
        out.append((info[9], info[11], struct.unpack_from('<4f', a, ob + info[0] + 4)))
    return out

def object_map(P, A):
    out = [-1] * len(P); used = set()
    for i, (ng, nm, (x, y, z, r)) in enumerate(P):
        best = None
        for j, (ng2, nm2, (x2, y2, z2, r2)) in enumerate(A):
            lim = PLACE * max(r, r2) + 0.05
            d = math.dist((x, y, z), (x2, y2, z2))
            if d <= lim and abs(r - r2) <= lim:
                key = (j in used, ng != ng2, nm != nm2, d + abs(r - r2))
                if best is None or key < best[0]:
                    best = (key, j)
        if best and best[1] not in used:
            out[i] = best[1]; used.add(best[1])
    if len(P) == len(A):
        for i in range(len(P)):
            if out[i] < 0 and i not in used:
                out[i] = i; used.add(i)
    return out

def arcade_texture_dds(stem):
    return [dds for _, _, _, _, dds in arcade_textures_all(os.path.join(DATA, stem + '_xmt.gz'))]

if __name__ == '__main__':
    need('OR2_PC_GAME', 'OR2_ARCADE_DATA')
    out = sys.argv[sys.argv.index('--out') + 1] if '--out' in sys.argv else TABLE
    have = {f.lower() for f in os.listdir(DATA)}
    rows, skipped, pmts = [], [], {}
    for root, _, files in sorted(os.walk(GAME)):
        for f in sorted(files):
            low = f.lower()
            if not (low.endswith('_pmt.sz') and low[:-7] + '_xmt.gz' in have):
                continue
            if 'obj_course_obj_bk_' in low:
                # the route signs over the road (user 2026-10-21): the PC's single gantry takes the current
                # route's signs at run time (placeholder textures swapped by the game, e.g. DeepLake twice on
                # a one-way C2C leg); the arcade file holds several gantries (fork / one way) the game would
                # reach by the PC's indices: the PC's file is kept
                skipped.append('%s: route sign gantry, the PC file kept' % f.lower()); continue
            rel = os.path.relpath(os.path.join(root, f), GAME).replace(os.sep, '/').lower()
            d = zlib.decompress(open(os.path.join(root, f), 'rb').read())
            mdl = members(open(os.path.join(DATA, low[:-7] + '_xmt.gz'), 'rb').read())['mdl.bin']
            pc = pmt_textures(d); arc = arcade_texture_dds(low[:-7])
            if pc and not arc:
                skipped.append('%s: no arcade textures' % rel); continue
            sim, diff = similarities(pc, arc, bump_textures(mdl))
            sections = low.startswith('cs_') and low[:-7] + '_bin.gz' in have
            if sections or any(t is None for t in pc):
                order, same = texture_order(sim, diff)
                pc_only = PC_ONLY_TEXTURES.get(rel, ())
                keep_pc = KEEP_PC.get(rel, ())
                for q, k in enumerate(order):
                    if q in pc_only:
                        order[q] = -1
                    elif q in keep_pc:
                        order[q] = -k - 2
                keep = ('|' + ','.join(PC_OBJECTS[rel])) if rel in PC_OBJECTS else ''
                rows.append((rel, ','.join(map(str, order)) + keep)); pmts[rel[:-7]] = True
                print('%-50s order  textures pc %3d arcade %3d, same picture %3d' % (rel, len(pc), len(arc), same))
                continue
            pc_objects, arcade_objects = pc_places(d), arcade_places(mdl)
            if low.startswith('obj_course_obj_sky_') and len(pc_objects) == len(arcade_objects):
                # Stage descriptors address skies by object slot. Their bounds
                # can change when the arcade splits off the lower hemisphere.
                objects = list(range(len(pc_objects)))
            else:
                objects = object_map(pc_objects, arcade_objects)
            signs = pc_route_sign_objects(d, pc) if low.startswith('obj_course_obj_cs_') else set()
            objects = [-1 if i in signs else j for i, j in enumerate(objects)]
            textures = one_to_one(sim, SAME, diff)
            textures = [-k - 2 if k >= 0 and q in KEEP_PC.get(rel, ()) else k for q, k in enumerate(textures)]
            rows.append((rel, 'm:%s;%s' % (','.join(map(str, objects)), ','.join(map(str, textures)))))
            print('%-50s merge  objects %3d/%3d arcade, textures %3d/%3d arcade' % (rel, sum(1 for x in objects if x >= 0), len(objects),
                  sum(1 for x in textures if x >= 0), len(textures)))
    for root, _, files in sorted(os.walk(GAME)):
        for f in sorted(files):
            low = f.lower(); rel = os.path.relpath(os.path.join(root, f), GAME).replace(os.sep, '/').lower()
            if low.startswith('cs_') and low.endswith('_bin.sz') and low[:-7] + '_bin.gz' in have and rel[:-7] in pmts:
                rows.append((rel, ''))
    with open(out, 'w', encoding='utf-8', newline='\n') as o:
        o.write('// Generated by tools/arcade/arcade_model_table.py: how each PC model file is built from the\n'
                '// arcade one. "a,b,...": the arcade file, its textures in this order (slot -> arcade index);\n'
                '// "m:objects;textures": merged with the PC file, per PC object the arcade object (-1: the\n'
                '// PC\'s), per PC texture slot the arcade texture (-1: the PC\'s; -(k+2): the PC\'s, which the arcade\n'
                '// objects naming arcade texture k use too: arcade_model_keep_pc.txt); "...|j=k": arcade object j\n'
                '// drawn from the PC\'s object k, with its section lists (arcade_model_pc_objects.txt).\n'
                '// cs_*_bin.sz: the arcade\'s.\n')
        for rel, text in sorted(rows):
            o.write('{"%s","%s"},\n' % (rel, text))
    print(len(rows), 'files,', len(skipped), 'left to the PC:')
    for s in skipped:
        print('  ' + s)
