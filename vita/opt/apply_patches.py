#!/usr/bin/env python3
# apply_patches.py SRC_ROOT OUT_ROOT [--host]: the PS Vita's modified copies of original source
# files (the originals in src/ are never changed for a port): each vita/opt/patches/*.patch
# (and patches/host/*.patch with --host, the host_nro check build) is applied to SRC_ROOT/<path>
# and written to OUT_ROOT/<path>. A patch that no longer applies stops with an error.
import os, subprocess, sys, glob, shutil
here = os.path.dirname(os.path.abspath(__file__))
src, out = sys.argv[1], sys.argv[2]
patches = sorted(glob.glob(os.path.join(here, 'patches', '*.patch')))
if '--host' in sys.argv: patches += sorted(glob.glob(os.path.join(here, 'patches', 'host', '*.patch')))
for p in patches:
    first = open(p).readline().split()[1]            # --- a/<path>
    rel = first[2:] if first.startswith('a/') else first
    dst = os.path.join(out, rel); os.makedirs(os.path.dirname(dst), exist_ok=True)
    # A checkout can mix CRLF and LF sources. Normalize only the temporary
    # patch input; original shared files remain byte-for-byte untouched.
    tmp = dst + '.orig'
    with open(os.path.join(src, rel), encoding='utf-8') as source:
        text = source.read()
    with open(tmp, 'w', encoding='utf-8', newline='\n') as source:
        source.write(text)
    with open(p, encoding='utf-8') as patch:
        patch_text = patch.read()
    candidate = dst + '.patched'
    if os.path.exists(candidate): os.remove(candidate)
    r = subprocess.run(['patch', '--quiet', '-o', candidate, tmp], input=patch_text, capture_output=True, text=True)
    os.remove(tmp)
    if r.returncode: sys.exit('patch failed: %s\n%s%s' % (p, r.stdout, r.stderr))
    # A CMake reconfigure must not touch every generated header/source and
    # invalidate the whole Vita build when just one overlay changed.
    same = False
    if os.path.exists(dst):
        with open(dst, 'rb') as previous, open(candidate, 'rb') as current:
            same = previous.read() == current.read()
    if same:
        os.remove(candidate)
    else:
        os.replace(candidate, dst)
    print(rel)
