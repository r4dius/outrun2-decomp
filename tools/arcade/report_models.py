#!/usr/bin/env python3
# Arcade / PC report, models: every model file the game builds from the arcade (arcade_models_all.py's
# output) next to the PC's, both exported by pmt_obj.py and rendered by Blender (report_blender.py)
# with the same cameras: circuits (cs_*) a top-down overview, two three-quarter views and oblique
# close-ups of an 8 x 8 grid; other models the overview and the three-quarter views.
#   python report_models.py <arcade-models folder> <report folder> [--only substring] [--res N] [--blender exe]
# Writes <report>/models/<pc relative path without _pmt.sz>/{pc,arcade}_<view>.jpg, views.json and
# meta.json (objects, triangles, textures per side); OBJ files go to a temporary folder, removed after.
import json, os, shutil, subprocess, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arcade_common import GAME, need
from pmt_obj import export

BLENDER = r'C:\Program Files\Blender Foundation\Blender\blender.exe'
HERE = os.path.dirname(os.path.abspath(__file__))

def pc_files():
    out = {}
    for root, _, files in os.walk(GAME):
        for f in files:
            if f.lower().endswith('_pmt.sz'):
                out[os.path.relpath(os.path.join(root, f), GAME).replace(os.sep, '/').lower()] = os.path.join(root, f)
    return out

def render(blender, obj, prefix, views, res, grid):
    r = subprocess.run([blender, '-b', '--factory-startup', '-P', os.path.join(HERE, 'report_blender.py'), '--',
                        obj, prefix, views, '--res', str(res), '--grid', str(grid)], capture_output=True, text=True)
    return sum(1 for l in r.stdout.splitlines() if l.startswith('rendered')), r.returncode

if __name__ == '__main__':
    need('OR2_PC_GAME')
    built, report = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
    opt = lambda k, d: sys.argv[sys.argv.index(k) + 1] if k in sys.argv else d
    only, res, blender = opt('--only', ''), int(opt('--res', '4096')), opt('--blender', BLENDER)
    pcs = pc_files()
    jobs = []
    for root, _, files in os.walk(built):
        for f in sorted(files):
            if f.endswith('_pmt.sz'):
                rel = os.path.relpath(os.path.join(root, f), built).replace(os.sep, '/')
                if only in rel and rel in pcs:
                    jobs.append(rel)
    for n, rel in enumerate(sorted(jobs), 1):
        stem = rel[:-len('_pmt.sz')]; out = os.path.join(report, 'models', stem); name = os.path.basename(stem)
        if os.path.exists(os.path.join(out, 'meta.json')):
            continue
        os.makedirs(out, exist_ok=True)
        grid = 8 if name.startswith('cs_') else 0
        tmp = tempfile.mkdtemp(prefix='or2rep_')
        meta = {'file': rel, 'grid': grid}
        try:
            views = os.path.join(out, 'views.json')
            for side, src in (('pc', pcs[rel]), ('arcade', os.path.join(built, rel))):
                nobj, ntris, ntex = export(src, os.path.join(tmp, side), name)
                k, rc = render(blender, os.path.join(tmp, side, name + '.obj'), os.path.join(out, side), views, res, grid)
                meta[side] = {'objects': nobj, 'triangles': ntris, 'textures': ntex, 'views': k, 'rc': rc}
            json.dump(meta, open(os.path.join(out, 'meta.json'), 'w'), indent=1)
            print('%d/%d %s pc %d tris, arcade %d tris, %d views' % (n, len(jobs), rel, meta['pc']['triangles'], meta['arcade']['triangles'], meta['pc']['views']), flush=True)
        except Exception as e:
            print('%d/%d %s FAILED %s' % (n, len(jobs), rel, e), flush=True)
        finally:
            shutil.rmtree(tmp, ignore_errors=True)
