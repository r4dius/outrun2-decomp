#!/usr/bin/env python3
"""decomp_empty_handlers.py --check EXE: a native dispatcher branch for a PC with an empty body
(`callback==0x414a40u){}`, `pc==0x..u){}`) is only right when the original function does nothing
(its first instruction is RET / RET n). The title's movie quad 414A40 was such a branch: the
original draws the Bink frame there, the port drew nothing (and a platform layer covered the frame).
Every empty branch for a PC whose code is not a bare RET needs its reason in
tools/decomp_empty_handlers_allow.txt (`PC :: why`); --check fails otherwise."""
import glob, os, re, struct, sys
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
ALLOWF = 'tools/decomp_empty_handlers_allow.txt'
ALLOW = {}
if os.path.exists(ALLOWF):
    for l in open(ALLOWF):
        l = l.strip()
        if l and not l.startswith('#') and '::' in l: ALLOW[l.split('::')[0].strip().lower()] = l.split('::', 1)[1].strip()
exe_path = next((a for a in sys.argv[1:] if not a.startswith('--')), os.environ.get('OR2_EXE'))
if not exe_path or not os.path.exists(exe_path):
    print('no EXE given: skipped'); sys.exit(0)
d = open(exe_path, 'rb').read()
pe = struct.unpack_from('<I', d, 0x3c)[0]; n = struct.unpack_from('<H', d, pe + 6)[0]
opt = struct.unpack_from('<H', d, pe + 20)[0]; base = struct.unpack_from('<I', d, pe + 24 + 28)[0]
secs = []
for i in range(n):
    o = pe + 24 + opt + i * 40
    vs, va, rs, ro = struct.unpack_from('<IIII', d, o + 8); secs.append((base + va, min(vs, rs), ro))
def byte_at(a):
    for va, size, ro in secs:
        if va <= a < va + size: return d[ro + a - va]
    return None
EMPTY = re.compile(r'\b(?:callback|pc|cb|token|pc_entry)\s*==\s*0x0*([0-9a-fA-F]{6})u?\s*\)\s*\{\s*\}')
found = {}
for f in glob.glob('src/**/*.cpp', recursive=True) + glob.glob('src/**/*.inc', recursive=True):
    if f.endswith('_tr.cpp'): continue
    for i, l in enumerate(open(f, errors='replace')):
        for m in EMPTY.finditer(l): found.setdefault(m.group(1).lower(), []).append('%s:%d' % (f.replace(chr(92), '/'), i + 1))
bad = []
for pc, where in sorted(found.items()):
    b = byte_at(int(pc, 16))
    if b in (0xc3, 0xc2): continue          # the original returns at once
    if pc in ALLOW: continue
    bad.append((pc, b, where))
print(len(found), 'empty native branches;', len(bad), 'for a PC whose code is not a bare RET and has no recorded reason')
for pc, b, where in bad: print('NEW', pc, 'first byte %02X' % b if b is not None else 'outside the image', ' '.join(where[:3]))
if '--check' in sys.argv and bad: sys.exit(1)
