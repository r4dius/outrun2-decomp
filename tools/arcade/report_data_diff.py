#!/usr/bin/env python3
# Arcade / PC report, data files the game keeps from the PC (placements oso_*, collisions coli_*,
# splines *_spl_*, lighting scn_env_sun_*, fog scn_env_fog_*, ...): each arcade *.gz against the PC
# *.sz of the same name, inflated (the arcade's start "or2 <size> " then gzip; the PC's are zlib with a
# u32 size first or not): same bytes, same size with N dwords different, or other size.
#   python report_data_diff.py <report folder>     ->  <report>/data_files.json
import glob, gzip, json, os, re, sys, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arcade_common import GAME, DATA, need

def inflate_pc(b):
    for off in (0, 4):
        try:
            return zlib.decompress(b[off:])
        except Exception:
            pass
    return None

def inflate_ar(b):
    i = b.find(bytes([0x1f, 0x8b]))
    try:
        return gzip.decompress(b[i:]) if i >= 0 else None
    except Exception:
        return None

if __name__ == '__main__':
    need('OR2_PC_GAME', 'OR2_ARCADE_DATA')
    report = sys.argv[1]
    pcs = {}
    for root, _, files in os.walk(GAME):
        for f in files:
            if f.lower().endswith('.sz'):
                pcs.setdefault(f.lower()[:-3], os.path.join(root, f))
    out = []
    for a in sorted(os.path.join(DATA, f) for f in os.listdir(DATA) if f.endswith('.gz')):   # no glob: the folder name has [ ]
        stem = os.path.basename(a)[:-3].lower()
        if stem.endswith('_xmt') or stem.startswith(('ani_', 'spr_')):
            continue    # models / textures (report_models / report_textures), 2D (not compared here)
        p = pcs.get(stem) or pcs.get(stem.replace('_bin', '_bin'))
        rec = {'file': stem, 'kind': re.sub(r'_.*', '', stem)}
        if not p:
            rec['verdict'] = 'arcade only'; out.append(rec); continue
        ad, pd = inflate_ar(open(a, 'rb').read()), inflate_pc(open(p, 'rb').read())
        if ad is None or pd is None:
            rec['verdict'] = 'unreadable'; out.append(rec); continue
        if len(pd) == len(ad) + 4:
            pd = pd[4:]
        rec['pc'] = os.path.relpath(p, GAME).replace(os.sep, '/'); rec['size'] = [len(pd), len(ad)]
        if pd == ad:
            rec['verdict'] = 'same'
        elif len(pd) == len(ad):
            n = sum(1 for k in range(0, len(ad) - 3, 4) if ad[k:k + 4] != pd[k:k + 4])
            rec['verdict'] = 'same size, %d dwords differ' % n
        else:
            rec['verdict'] = 'other size'
        out.append(rec)
    json.dump(out, open(os.path.join(report, 'data_files.json'), 'w'), indent=0)
    from collections import Counter
    c = Counter((r['kind'], r['verdict'].split(',')[0]) for r in out)
    for k, v in sorted(c.items()):
        print(k, v)
