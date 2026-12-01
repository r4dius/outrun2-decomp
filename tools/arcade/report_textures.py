#!/usr/bin/env python3
# Arcade / PC report, textures: every PC texture the game replaces with an arcade one
# (src/enhancements/arcade_texture_table.inc), PC left (enlarged to the arcade size) and arcade right as
# the game shows it, upright; and the list of PC textures left as they are.
#   python report_textures.py <pc3d folder (extract_3d.py)> <report folder> [--table <inc>]
# Writes <report>/textures/<group>/<n>_<HASH>.png, <report>/textures/kept/<group>/<HASH>_<W>x<H>.png
# and <report>/textures/textures.json (one record per texture: id, hash, PC file, sizes, arcade file /
# index, group, kept or replaced) for report_html.py. Groups: the stage, cars, characters, other.
import csv, io, json, os, re, shutil, sys
from PIL import Image, ImageDraw
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arcade_common import arcade_textures_all, DATA, need

STAGES = 'alas|alpi|amaz|beac|cape|cast|clou|dese|east|flor|fore|ghos|gran|impe|indu|lake|lasv|mach|maya|metr|newy|niag|palm|prin|ruin|sanf|sequ|snow|tuli|yose'

def group(pmt):
    p = pmt.lower()
    if p.startswith(('obj_plcar', 'obj_rc_', 'obj_othcar', 'obj_pc_color')): return 'cars'
    if p.startswith(('obj_chr', 'obj_driver')): return 'characters'
    m = re.search(r'_(%s)' % STAGES, p)
    return m.group(1) if m else 'other'

def table(path):
    out = {}
    for l in open(path):
        m = re.match(r'\{0x([0-9A-F]+)u,(\d+),(\d+),"([^"]+)",(\d+),(true|false),?(\d*)', l)
        if m:
            out[m.group(1)] = (m.group(4), int(m.group(5)), m.group(6) == 'true', int(m.group(7) or 0))
    return out

if __name__ == '__main__':
    need('OR2_ARCADE_DATA')
    pc3d, report = sys.argv[1], sys.argv[2]
    here = os.path.dirname(os.path.abspath(__file__))
    tpath = sys.argv[sys.argv.index('--table') + 1] if '--table' in sys.argv else os.path.join(here, '..', '..', 'src', 'enhancements', 'arcade_texture_table.inc')
    T = table(tpath)
    out = os.path.join(report, 'textures'); shutil.rmtree(out, ignore_errors=True); os.makedirs(out)
    rows = list(csv.DictReader(open(os.path.join(pc3d, 'index.csv'))))
    first = {}
    for r in rows:
        first.setdefault(r['hash'].zfill(8).upper(), r)
    cache = {}
    def arcade(stem, k):
        if stem not in cache:
            cache.clear()
            cache[stem] = {i: dds for i, w, h, fmt, dds in arcade_textures_all(os.path.join(DATA, stem + '_xmt.gz'))}
        return cache[stem].get(k)
    records = []
    order = sorted(T, key=lambda h: (group(first[h]['pmt']) if h in first else 'zz', T[h][0], h))
    for n, h in enumerate(order, 1):
        stem, k, flipped, tr = T[h]; r = first.get(h)
        if r is None:
            continue
        g = group(r['pmt'])
        pc = Image.open(os.path.join(pc3d, 'png', r['pmt'], '%s_%sx%s.png' % (r['hash'], r['width'], r['height']))).convert('RGBA')
        dds = arcade(stem, k)
        try:
            ar = Image.open(io.BytesIO(dds)).convert('RGBA')
            if not flipped:            # stored like the PC's, bottom-up: turned upright
                ar = ar.transpose(Image.FLIP_TOP_BOTTOM)
        except Exception:
            ar = Image.new('RGBA', (pc.width, pc.height), (255, 0, 255, 255))
        H = max(ar.height, 64); W = max(ar.width, 64)
        p2 = pc.resize((ar.width, ar.height), Image.NEAREST)
        s = Image.new('RGBA', (ar.width * 2 + 12, ar.height + 20), (40, 40, 48, 255))
        s.alpha_composite(p2, (0, 20)); s.alpha_composite(ar, (ar.width + 12, 20))
        d = ImageDraw.Draw(s)
        d.text((2, 4), 'T%04d PC %sx%s' % (n, r['width'], r['height']), fill=(255, 255, 255, 255))
        d.text((ar.width + 14, 4), 'arcade %dx%d%s' % (ar.width, ar.height, ' quad' if tr == 1 else ''), fill=(255, 200, 120, 255))
        os.makedirs(os.path.join(out, g), exist_ok=True)
        name = '%s/T%04d_%s.png' % (g, n, h); s.save(os.path.join(out, name))
        records.append({'id': 'T%04d' % n, 'hash': h, 'pmt': r['pmt'], 'also_in': r['also_in'], 'group': g, 'state': 'arcade',
                        'pc_size': '%sx%s' % (r['width'], r['height']), 'arcade': '%s#%d' % (stem, k),
                        'arcade_size': '%dx%d' % (ar.width, ar.height), 'quad': tr == 1, 'image': name})
    seen = set()
    for r in rows:
        h = r['hash'].zfill(8).upper()
        if h in T or h in seen:
            continue
        seen.add(h); g = group(r['pmt'])
        src = os.path.join(pc3d, 'png', r['pmt'], '%s_%sx%s.png' % (r['hash'], r['width'], r['height']))
        if not os.path.exists(src):
            continue
        os.makedirs(os.path.join(out, 'kept', g), exist_ok=True)
        name = 'kept/%s/%s_%sx%s.png' % (g, h, r['width'], r['height']); shutil.copy(src, os.path.join(out, name))
        records.append({'id': 'P' + h, 'hash': h, 'pmt': r['pmt'], 'also_in': r['also_in'], 'group': g, 'state': 'pc',
                        'pc_size': '%sx%s' % (r['width'], r['height']), 'image': name})
    json.dump(records, open(os.path.join(out, 'textures.json'), 'w'), indent=0)
    print(sum(1 for x in records if x['state'] == 'arcade'), 'replaced,', sum(1 for x in records if x['state'] == 'pc'), 'kept')
