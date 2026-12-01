#!/usr/bin/env python3
# Second pass after arcade_verify.py: PC textures with no arcade match because their transparency
# differs (the PC's DXT1 1-bit alpha against the arcade's DXT5 smooth alpha: a cut-out with soft
# edges). For each "none" row, the arcade textures of its own model / stage file with the same
# shape or a squeezed one, and at least its texel count, are compared on colour where both are opaque and on the alpha's
# shape (correlation). A hit becomes verdict "alpha" (status ok) in verified.csv, and its DDS goes to
# arcade.pkl, so arcade_pack.py and arcade_dirs.py take it like a larger texture.
#   python arcade_alpha.py [<arcade match folder> [<pc3d folder>]]
import csv, io, os, pickle, sys
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arcade_common import arcade_textures, arcade_name, DATA, MATCH, PC3D

HERE = os.path.dirname(os.path.abspath(__file__))
COLOUR = 10.0   # mean abs RGB difference where both are opaque
SHAPE = 0.85    # alpha correlation

def rgba(dds):
    return np.asarray(Image.open(io.BytesIO(dds)).convert('RGBA'), dtype=np.float32)

def corr(a, b):
    a = a - a.mean(); b = b - b.mean(); den = float(np.sqrt((a * a).sum() * (b * b).sum()))
    return float((a * b).sum() / den) if den > 1e-3 else 1.0

if __name__ == '__main__':
    match = sys.argv[1] if len(sys.argv) > 1 else MATCH
    pc3d = sys.argv[2] if len(sys.argv) > 2 else PC3D
    keep = pickle.load(open(os.path.join(match, 'arcade.pkl'), 'rb'))
    path = os.path.join(match, 'verified.csv')
    rows = list(csv.DictReader(open(path, encoding='utf-8')))
    cache, hits = {}, 0
    for r in rows:
        if r['verdict'] != 'none':
            continue
        home = arcade_name(r['pmt']); f = os.path.join(DATA, home + '_xmt.gz')
        if not os.path.exists(f):
            continue
        if home not in cache:
            cache[home] = [(k, w, h, fmt, dds) for k, w, h, fmt, dds in arcade_textures(f) if dds]
        w, h = int(r['w']), int(r['h'])
        pc = rgba(open(os.path.join(pc3d, 'dump', r['pmt'], '%s_%sx%s.dds' % (r['hash'], w, h)), 'rb').read())
        best = None
        for k, aw, ah, fmt, dds in cache[home]:
            if aw * ah < w * h:   # any shape (squeezed PC pictures), at least as many texels
                continue
            a = rgba(dds)
            for flip in (False, True):
                b = np.asarray(Image.fromarray(a.astype(np.uint8), 'RGBA').resize((w, h), Image.BOX), dtype=np.float32)
                if flip:
                    b = b[::-1]
                both = (pc[..., 3] > 128) & (b[..., 3] > 128)
                if both.sum() < 0.05 * w * h:
                    continue
                colour = float(np.abs(pc[..., :3] - b[..., :3])[both].mean())
                shape = corr(pc[..., 3], b[..., 3])
                if colour < COLOUR and shape >= SHAPE and (best is None or colour < best[0]):
                    best = (colour, shape, k, aw, ah, fmt, dds, flip)
        if best:
            colour, shape, k, aw, ah, fmt, dds, flip = best
            r.update(arcade_file=home, arcade_index=str(k), aw=str(aw), ah=str(ah), arcade_format=fmt,
                     diff='%.2f' % colour, rows='flip' if flip else 'same', verdict='alpha', ncc='%.3f' % shape, status='ok')
            keep[r['hash']] = dict(dds=dds, flip=flip, w=aw, h=ah, fmt=fmt); hits += 1
            print('%-28s %s %sx%s -> %s#%d %dx%d %s colour %.1f alpha corr %.2f' % (r['pmt'], r['hash'], w, h, home, k, aw, ah, fmt, colour, shape))
    with open(path, 'w', newline='\n', encoding='utf-8') as o:
        wr = csv.DictWriter(o, fieldnames=list(rows[0].keys()), lineterminator='\n'); wr.writeheader(); wr.writerows(rows)
    pickle.dump(keep, open(os.path.join(match, 'arcade.pkl'), 'wb'))
    print(hits, 'alpha matches added')
