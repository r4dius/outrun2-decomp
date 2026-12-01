#!/usr/bin/env python3
# Every PC model file (and course section list) that the arcade has under the same name, converted by
# arcade_model.py into <out>/<lower-case PC relative path> (the arcade_models/ folder layout):
#   *_pmt.sz  <- <lower-case stem>_xmt.gz          (models + their textures)
#   cs_*_bin.sz (course / environment / backdrop section lists) <- cs_*_bin.gz
# Only the files of src/enhancements/arcade_model_table.inc (arcade_model_table.py: the arcade file with
# its textures in the PC's order, or merged with the PC file). Collision (coli_*), placement (oso_*), splines and lighting files
# stay the PC's.
# With --pc-lighting, the PC car files with the arcade's lighting table instead (arcade_model.py
# pc_lighting; CAR LIGHTING arcade with the PC models), only those with a change.
#   python arcade_models_all.py [<out folder>] [--only <substring>] [--pc-lighting]
import os, sys, zlib, traceback
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arcade_common import GAME, DATA, WORK, need
from arcade_model import convert, convert_bin, pc_lighting
from arcade_model_table import load_table

if __name__ == '__main__':
    need('OR2_PC_GAME', 'OR2_ARCADE_DATA')
    args = [a for i, a in enumerate(sys.argv[1:], 1) if not a.startswith('--') and sys.argv[i - 1] != '--only']
    out = args[0] if args else os.path.join(WORK, 'arcade-models')
    only = sys.argv[sys.argv.index('--only') + 1].lower() if '--only' in sys.argv else ''
    have = {f.lower() for f in os.listdir(DATA)}
    table = load_table()
    done = failed = 0
    for root, _, files in os.walk(GAME):
        for f in sorted(files):
            low = f.lower()
            if only and only not in low:
                continue
            rel = os.path.relpath(os.path.join(root, f), GAME).replace(os.sep, '/').lower()
            if rel not in table:
                continue
            if low.endswith('_pmt.sz') and low[:-7] + '_xmt.gz' in have:
                e = table[rel]
                if e[0] == 'merge':
                    pc = zlib.decompress(open(os.path.join(root, f), 'rb').read())
                    job = (lambda stem, pc=pc, e=e, rel=rel: convert(stem, None, pc, e[1], e[2], lighting=rel.startswith('cars/')), low[:-7])
                elif e[1]:   # an "order" entry: the PC file for its slots' PC pictures (and -(k+2) picks)
                    pc = zlib.decompress(open(os.path.join(root, f), 'rb').read())
                    job = (lambda stem, pc=pc, e=e, rel=rel: convert(stem, e[1], pc_order=pc, lighting=rel.startswith('cars/'), pc_objects=e[2]), low[:-7])
                else:
                    job = (lambda stem, e=e: convert(stem, e[1]), low[:-7])
            elif low.startswith('cs_') and low.endswith('_bin.sz') and low[:-7] + '_bin.gz' in have:
                pe = table.get(rel[:-7] + '_pmt.sz')   # the PC objects its model entry keeps take the PC's lists
                job = (lambda name, pcb=os.path.join(root, f), pe=pe: convert_bin(name, pcb, *((pe[2], pe[3], pe[1]) if pe and pe[0] == 'order' else ())), low[:-7] + '_bin.gz')
            else:
                continue
            if '--pc-lighting' in sys.argv:
                if not (rel.startswith('cars/') and low.endswith('_pmt.sz')):
                    continue
                job = (lambda stem, job=job, src=os.path.join(root, f): pc_lighting(zlib.decompress(open(src, 'rb').read()), job[0](stem)), job[1])
            dst = os.path.join(out, rel)
            try:
                data = job[0](job[1])
                if data is None:
                    print('same', rel); continue
                os.makedirs(os.path.dirname(dst), exist_ok=True)
                open(dst, 'wb').write(zlib.compress(data, 6)); done += 1
                print('ok  ', rel)
            except BaseException as e:
                failed += 1
                print('FAIL', rel, '-', e if isinstance(e, SystemExit) else traceback.format_exc().splitlines()[-1])
    print(done, 'converted,', failed, 'failed ->', out)
