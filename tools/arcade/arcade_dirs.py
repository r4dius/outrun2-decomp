#!/usr/bin/env python3
# Folders to review the arcade pack by eye (after arcade_match.py + arcade_verify.py):
#   <match>/review/replaced/<pc pmt>/<hash>.png   PC (left) | arcade (right), real size, upright:
#                                                 every texture arcade_pack.py replaces
#   <match>/review/pc_kept/<pc pmt>/<name>.png    the PC textures the pack leaves (plain extract)
#   <match>/review/arcade_unused/<xmt>/<k>_<W>x<H>.png  the arcade textures neither replacing a PC one
#                                                 nor equal to one (plain extract, upright)
#   python arcade_dirs.py [<arcade match folder> [<pc3d folder>]]
import csv, io, os, pickle, shutil, sys
from PIL import Image, ImageDraw
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arcade_common import arcade_textures, DATA, MATCH, PC3D

HERE = os.path.dirname(os.path.abspath(__file__))

def accepted():
    p = os.path.join(HERE, 'arcade_accept.txt')
    return {l.split('#')[0].strip().upper() for l in open(p, encoding='utf-8')} - {''} if os.path.exists(p) else set()

if __name__ == '__main__':
    match = sys.argv[1] if len(sys.argv) > 1 else MATCH
    pc3d = sys.argv[2] if len(sys.argv) > 2 else PC3D
    review = os.path.join(match, 'review')
    for d in ('replaced', 'replaced_alpha', 'pc_kept', 'arcade_unused'):
        shutil.rmtree(os.path.join(review, d), ignore_errors=True)
    keep = pickle.load(open(os.path.join(match, 'arcade.pkl'), 'rb'))
    acc = accepted()
    rows = list(csv.DictReader(open(os.path.join(match, 'verified.csv'), encoding='utf-8')))
    used, replaced = set(), set()
    # an arcade texture equal to a PC one (verdict same, checked) is in the game already: not "unused"
    used |= {(r['arcade_file'], int(r['arcade_index'])) for r in rows if r['verdict'] == 'same' and r['status'] == 'ok'}
    for r in rows:
        if r['verdict'] not in ('larger', 'alpha') or (r['status'] != 'ok' and r['hash'].upper() not in acc) or r['hash'] not in keep:
            continue
        replaced.add(r['hash']); used.add((r['arcade_file'], int(r['arcade_index'])))
        pc = Image.open(os.path.join(pc3d, 'dump', r['pmt'], '%s_%sx%s.dds' % (r['hash'], r['w'], r['h']))).convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM)
        ar = Image.open(io.BytesIO(keep[r['hash']]['dds'])).convert('RGBA')
        if not keep[r['hash']]['flip']:
            ar = ar.transpose(Image.FLIP_TOP_BOTTOM)
        W = pc.width + 12 + ar.width; H = max(pc.height, ar.height) + 18
        s = Image.new('RGBA', (W, H), (40, 40, 48, 255)); s.paste(pc, (0, 18)); s.paste(ar, (pc.width + 12, 18))
        t = ImageDraw.Draw(s)
        t.text((2, 3), 'PC %sx%s' % (r['w'], r['h']), fill=(255, 255, 255, 255))
        t.text((pc.width + 14, 3), 'arcade %sx%s %s#%s' % (r['aw'], r['ah'], r['arcade_file'], r['arcade_index']), fill=(255, 200, 120, 255))
        d = os.path.join(review, 'replaced' if r['verdict'] == 'larger' else 'replaced_alpha', r['pmt']); os.makedirs(d, exist_ok=True)
        s.save(os.path.join(d, r['hash'] + '.png'))
    # the PC textures left as they are (each distinct hash once, under its first pmt)
    kept = 0
    for r in rows:
        if r['hash'] in replaced:
            continue
        src = os.path.join(pc3d, 'png', r['pmt'], '%s_%sx%s.png' % (r['hash'], r['w'], r['h']))
        if os.path.exists(src):
            d = os.path.join(review, 'pc_kept', r['pmt']); os.makedirs(d, exist_ok=True)
            shutil.copy(src, d); kept += 1
    # the arcade textures no replacement uses
    unused = 0
    for f in sorted(os.listdir(DATA)):
        if not f.endswith('_xmt.gz'):
            continue
        stem = f[:-7]
        for k, w, h, fmt, dds in arcade_textures(os.path.join(DATA, f)):
            if dds is None or (stem, k) in used:
                continue
            d = os.path.join(review, 'arcade_unused', stem); os.makedirs(d, exist_ok=True)
            try:
                # upright: the arcade stores rows bottom-up like the PC (arcade_match.py rows "same")
                Image.open(io.BytesIO(dds)).convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM).save(os.path.join(d, '%03d_%dx%d.png' % (k, w, h))); unused += 1
            except Exception as e:
                print('arcade', stem, k, e)
    print(len(replaced), 'replaced,', kept, 'PC kept,', unused, 'arcade unused ->', review)
