#!/usr/bin/env python3
# Second check of arcade_match.py's "larger" matches: the luminance correlation (mean removed) of the
# PC texture and the arcade one scaled to the PC size, in the matched row order. A real match of a
# textured picture is near 1; flat or noisy pictures (grass, asphalt) can pass the mean difference
# with another texture, so a low correlation marks the match as doubtful. Adds columns ncc / status
# to <match>/match.csv -> <match>/verified.csv and writes side-by-side sheets of the doubtful ones.
#   python arcade_verify.py [<arcade match folder> [<pc3d folder>]]
import csv, io, os, pickle, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arcade_common import MATCH, PC3D, similarity
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
GOOD = 0.85

def lum(im):
    a = np.asarray(im.convert('RGBA'), dtype=np.float32)   # premultiplied, as arcade_match.py
    return (a[..., :3] * (a[..., 3:4] / 255.0)) @ np.array([0.299, 0.587, 0.114], dtype=np.float32)

if __name__ == '__main__':
    match = sys.argv[1] if len(sys.argv) > 1 else MATCH
    pc3d = sys.argv[2] if len(sys.argv) > 2 else PC3D
    keep = pickle.load(open(os.path.join(match, 'arcade.pkl'), 'rb'))
    rows = list(csv.DictReader(open(os.path.join(match, 'match.csv'), encoding='utf-8')))
    doubt = []
    for r in rows:
        r['ncc'] = ''; r['status'] = ''
        if r['verdict'] not in ('larger', 'same') or r['hash'] not in keep:
            continue
        pc = Image.open(os.path.join(pc3d, 'dump', r['pmt'], '%s_%sx%s.dds' % (r['hash'], r['w'], r['h'])))
        k = keep[r['hash']]; ar = Image.open(io.BytesIO(k['dds'])).convert('RGBA').resize((int(r['w']), int(r['h'])), Image.BOX)
        if k['flip']:
            ar = ar.transpose(Image.FLIP_TOP_BOTTOM)
        ncc = similarity(np.asarray(pc.convert('RGBA'), dtype=np.float32), np.asarray(ar, dtype=np.float32))
        r['ncc'] = '%.3f' % ncc
        r['status'] = 'ok' if ncc >= GOOD else 'doubtful'
        if r['verdict'] == 'larger' and ncc < GOOD:
            doubt.append((r, pc.convert('RGB'), Image.open(io.BytesIO(k['dds'])).convert('RGB')))
    with open(os.path.join(match, 'verified.csv'), 'w', newline='\n', encoding='utf-8') as o:
        wr = csv.DictWriter(o, fieldnames=list(rows[0].keys()), lineterminator='\n'); wr.writeheader(); wr.writerows(rows)
    larger = [r for r in rows if r['verdict'] == 'larger']
    print(len(larger), 'larger:', sum(r['status'] == 'ok' for r in larger), 'ok,', len(doubt), 'doubtful')
    # sheets of the doubtful ones: PC (upright) | arcade (upright), 128 px high
    d = os.path.join(match, 'doubtful'); os.makedirs(d, exist_ok=True)
    for i in range(0, len(doubt), 12):
        tiles = []
        for r, pc, ar in doubt[i:i + 12]:
            pc = pc.transpose(Image.FLIP_TOP_BOTTOM)
            if not keep[r['hash']]['flip']:
                ar = ar.transpose(Image.FLIP_TOP_BOTTOM)
            s = 128 / pc.height; p2 = pc.resize((max(1, int(pc.width * s)), 128), Image.NEAREST)
            a2 = ar.resize((p2.width, 128), Image.BOX)
            t = Image.new('RGB', (p2.width * 2 + 6, 128), (255, 0, 255)); t.paste(p2, (0, 0)); t.paste(a2, (p2.width + 6, 0)); tiles.append(t)
        W = max(t.width for t in tiles); sheet = Image.new('RGB', (W, 134 * len(tiles)), (30, 30, 30))
        for j, t in enumerate(tiles):
            sheet.paste(t, (0, j * 134))
        sheet.save(os.path.join(d, 'doubtful_%02d.png' % (i // 12)))
    for r, _, _ in doubt:
        print(' ', r['pmt'], r['hash'], r['w'] + 'x' + r['h'], '->', r['arcade_file'], r['aw'] + 'x' + r['ah'], 'diff', r['diff'], 'ncc', r['ncc'])
