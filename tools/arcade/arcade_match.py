#!/usr/bin/env python3
# Arcade textures: match every PC 3D texture (extracted/pc3d/dump, by XXH32 hash) to the
# OutRun 2 SP SDX Lindbergh arcade textures (*_xmt.gz) by content, over the whole arcade data.
#   python arcade_match.py [<Jennifer/data> [<pc3d folder> [<out folder>]]]
# Writes <out>/match.csv (one row per distinct PC texture: arcade file/index/size, mean abs
# difference at the PC size, row order, verdict larger/same/smaller/none) and <out>/arcade.pkl
# (the arcade DDS bytes of every matched texture, for arcade_pack.py). Folders: arcade_common.py.
# The outputs are game data: keep them out of the repository.
import csv, io, os, pickle, re, struct, sys
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arcade_common import arcade_textures, arcade_name, similarity, excluded, FAR, MAX_SCALE, DATA, PC3D, MATCH as OUT, need

HERE = os.path.dirname(os.path.abspath(__file__))
T = 16          # thumbnail edge
CLOSE = 10.0    # mean abs difference (0..255, premultiplied RGBA) accepted as the same picture
SAME = 0.85     # and similarity() (luminance and alpha shape correlation)

def is_far(stem):
    """A file of distant scenery: the environment / backdrop models and the skies."""
    s = stem.lower()
    return s.startswith(('cs_env', 'cs_envbk', 'cs_lrbk')) or '_sk_' in s or '_sky_' in s

def rgb(dds):
    # premultiplied RGB + alpha: cut-out textures (trees, fences) are compared by their shape, not by
    # the colour left in their transparent texels
    a = np.asarray(Image.open(io.BytesIO(dds)).convert('RGBA'), dtype=np.float32)
    a[..., :3] *= a[..., 3:4] / 255.0
    return Image.fromarray(a.round().astype(np.uint8), 'RGBA')

def thumb(im):
    return np.asarray(im.resize((T, T), Image.BOX), dtype=np.float32).reshape(-1)

if __name__ == '__main__':
    need('OR2_ARCADE_DATA')
    data = sys.argv[1] if len(sys.argv) > 1 else DATA
    pc3d = sys.argv[2] if len(sys.argv) > 2 else PC3D
    out = sys.argv[3] if len(sys.argv) > 3 else OUT
    os.makedirs(out, exist_ok=True)
    # arcade side
    arc, skipped = [], 0
    for f in sorted(os.listdir(data)):
        if not f.endswith('_xmt.gz'):
            continue
        for k, w, h, fmt, dds in arcade_textures(os.path.join(data, f)):
            if dds is None:
                skipped += 1; continue
            try:
                im = rgb(dds)
            except Exception:
                skipped += 1; continue
            arc.append(dict(file=f[:-7], index=k, w=w, h=h, fmt=fmt, dds=dds, th=thumb(im),
                            thf=thumb(im.transpose(Image.FLIP_TOP_BOTTOM))))
    print(len(arc), 'arcade textures,', skipped, 'non-DXT skipped')
    # PC side: one entry per distinct hash
    pcs = {}
    for r in csv.DictReader(open(os.path.join(pc3d, 'index.csv'), encoding='utf-8')):
        if r['hash'] in pcs or r['cube']:
            continue
        p = os.path.join(pc3d, 'dump', r['pmt'], '%s_%sx%s.dds' % (r['hash'], r['width'], r['height']))
        if os.path.exists(p):
            pcs[r['hash']] = dict(pmt=r['pmt'], w=int(r['width']), h=int(r['height']), fmt=r['format'], path=p)
    print(len(pcs), 'distinct PC textures')
    # every arcade texture is a candidate whatever its shape: the PC often keeps a picture squeezed
    # to half its width or height (128x64 for the arcade's 256x64); the 16x16 thumbnails and the
    # comparison at the PC's size do not depend on it (the model's UVs address the texture 0..1)
    every = list(range(len(arc)))
    skip = excluded()
    allst = (np.stack([arc[i]['th'] for i in every]), np.stack([arc[i]['thf'] for i in every]), every)
    rows, keep = [], {}
    for n, (hsh, p) in enumerate(sorted(pcs.items())):
        try:
            pim = rgb(open(p['path'], 'rb').read())
        except Exception:
            rows.append([hsh, p['pmt'], p['w'], p['h'], p['fmt'], '', '', '', '', '', '', '', 'unreadable', '', '', '', '']); continue
        st = allst
        home = arcade_name(p['pmt'])
        far = is_far(p['pmt']) and FAR == 'arcade'
        verdict, best, big = 'none', None, None
        if st is not None:
            pt = thumb(pim)
            d0 = np.abs(st[0] - pt).mean(1); d1 = np.abs(st[1] - pt).mean(1)
            order = np.argsort(np.minimum(d0, d1))[:20]
            pa = np.asarray(pim, dtype=np.float32)
            straight = np.asarray(Image.open(p['path']).convert('RGBA'), dtype=np.float32)
            # among the close candidates the largest wins (the same picture is often kept at several
            # sizes in other stages' files), then the closest; else the closest for the report
            for j in order:
                a = arc[st[2][j]]; flip = bool(d1[j] < d0[j])
                if (hsh.upper().zfill(8), a['file'].lower(), a['index']) in skip:
                    continue
                s = rgb(a['dds']).resize((p['w'], p['h']), Image.BOX)
                if flip:
                    s = s.transpose(Image.FLIP_TOP_BOTTOM)
                d = float(np.abs(np.asarray(s, dtype=np.float32) - pa).mean())
                ok = d < CLOSE
                if ok:   # the same picture, not a look-alike (soft shadows, flat colours, grass)
                    t = Image.open(io.BytesIO(a['dds'])).convert('RGBA').resize((p['w'], p['h']), Image.BOX)
                    if flip:
                        t = t.transpose(Image.FLIP_TOP_BOTTOM)
                    ok = similarity(straight, np.asarray(t, dtype=np.float32)) >= SAME
                # the largest of the same pictures (the arcade often keeps a larger copy in another
                # stage's or model's file), then the one of the same model / stage, then the closest;
                # similarity() keeps look-alikes (other skies, shadows, dust) out
                within = a['w'] * a['h'] <= MAX_SCALE * p['w'] * p['h']
                # distant scenery (ENV files, reverse-course skies) takes the arcade's own distant copy
                # when it has one, as the cabinet does, not the larger course copy
                role = ok and (not far or a['file'] == home)   # its own stage's distant file
                rank = (ok, ok and within, role, a['w'] * a['h'] if ok else 0, ok and a['file'] == home, -d)
                if best is None or rank > best[3]:
                    best = (d, st[2][j], flip, rank)
                if ok and not within and (not far or a['file'] == home) and (big is None or a['w'] * a['h'] > arc[big[0]]['w'] * arc[big[0]]['h']):
                    big = (st[2][j], flip)
        if best and best[3][0] and not best[3][1]:   # only larger than MAX_SCALE: none automatic
            big = big or (best[1], best[2]); best = None
        if big and best and best[3][0] and far and arc[best[1]]['file'] == home:
            big = None   # the arcade's own distant copy is the one to use
        if big:
            b = arc[big[0]]; keep[hsh + '_big'] = dict(dds=b['dds'], flip=big[1], w=b['w'], h=b['h'], fmt=b['fmt'], file=b['file'], index=b['index'])
        if best and best[3][0]:
            a = arc[best[1]]
            area, parea = a['w'] * a['h'], p['w'] * p['h']   # by texel count: the shapes may differ
            verdict = 'larger' if area > parea else 'smaller' if area < parea else 'same'
            keep[hsh] = dict(dds=a['dds'], flip=best[2], w=a['w'], h=a['h'], fmt=a['fmt'])
        a = arc[best[1]] if best else None
        rows.append([hsh, p['pmt'], p['w'], p['h'], p['fmt'],
                     a['file'] if a else '', a['index'] if a else '', a['w'] if a else '', a['h'] if a else '',
                     a['fmt'] if a else '', '%.2f' % best[0] if best else '', ('flip' if best[2] else 'same') if best else '', verdict,
                     arc[big[0]]['file'] if big else '', arc[big[0]]['index'] if big else '', arc[big[0]]['w'] if big else '', arc[big[0]]['h'] if big else ''])
        if n % 500 == 0:
            print(n, '/', len(pcs))
    with open(os.path.join(out, 'match.csv'), 'w', newline='\n', encoding='utf-8') as o:
        wr = csv.writer(o, lineterminator='\n')
        wr.writerow(['hash', 'pmt', 'w', 'h', 'format', 'arcade_file', 'arcade_index', 'aw', 'ah', 'arcade_format', 'diff', 'rows', 'verdict',
                     'big_file', 'big_index', 'big_w', 'big_h'])
        wr.writerows(rows)
    pickle.dump(keep, open(os.path.join(out, 'arcade.pkl'), 'wb'))
    from collections import Counter
    print(Counter(r[12] for r in rows))
