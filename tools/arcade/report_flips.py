#!/usr/bin/env python3
# Arcade / PC report: the draws whose mean normal turned over between two converted model folders (the
# arcade_models_all.py outputs before and after a rule, e.g. the reversed normals of arcade_model.py), per
# file with their texture slots.
#   python report_flips.py <new folder> <old folder>
import os, struct, sys, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arcade_model import pc_draw_shapes

def shapes(path):
    d = zlib.decompress(open(path, 'rb').read())
    n, t, sz, vz = struct.unpack_from('<4I', d, 0)
    return [pc_draw_shapes(d[16:16 + sz], d[16 + sz:16 + sz + vz], q) for q in range(n)]

if __name__ == '__main__':
    new, old = sys.argv[1:3]; total = 0
    for root, _, files in os.walk(new):
        for f in sorted(files):
            if not f.endswith('_pmt.sz'): continue
            rel = os.path.relpath(os.path.join(root, f), new); o = os.path.join(old, rel)
            if not os.path.exists(o): continue
            count = 0; texs = set()
            for x, y in zip(shapes(os.path.join(root, f)), shapes(o)):
                for p, q in zip(x, y):
                    if sum(i * j for i, j in zip(p[2], q[2])) < -0.9: count += 1; texs.add(p[0])
            if count: print(rel, count, sorted(texs)); total += count
    print('total', total)
