#!/usr/bin/env python3
# make_patches.py SRC_ROOT COPY_ROOT: writes vita/opt/patches/<file>.patch (switch/ files: patches/host/)
# for every file of COPY_ROOT (a tree made by apply_patches.py, then edited) against SRC_ROOT.
import os, subprocess, sys
here = os.path.dirname(os.path.abspath(__file__))
src, copy = sys.argv[1], sys.argv[2]
for root, _, files in os.walk(copy):
    for f in files:
        mod = os.path.join(root, f); rel = os.path.relpath(mod, copy).replace(os.sep, '/')
        r = subprocess.run(['diff', '-u', '--label', 'a/' + rel, '--label', 'b/' + rel, os.path.join(src, rel), mod],
                           capture_output=True)
        out = os.path.join(here, 'patches', 'host' if rel.startswith('switch/') else '', os.path.basename(rel) + '.patch')
        open(out, 'wb').write(r.stdout)
        print(rel, r.stdout.count(b'\n+') + r.stdout.count(b'\n-'))
