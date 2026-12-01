#!/usr/bin/env python3
"""decomp_screen_keys.py [--check]: every frontend screen key of the EXE's factory table (R069,
object_runtime_init_4436C0: key -> 441xxx / 442xxx factory) must be one the port can build
(native_frontend_key_constructible: its case list, the license keys 21 / 24 and the network-layer
keys NetworkScreenKeys). A key it cannot build makes 4450A0 / 443FA0 / 444FE0 refuse the push: the
menu entry is a dead end (Time Attack > OUTRUN2SP > STAGE, key 39, was one). --check fails on a
key that is neither buildable nor recorded with a reason in tools/decomp_screen_keys_allow.txt."""
import os, re, sys
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
cc = open('src/driving/pc_common_control.cpp', errors='replace').read()
m = re.search(r'R069CallbackInitTable=\{\{(.*?)\}\};', cc, re.S)
table = {int(k): f for k, f in re.findall(r'\{(\d+),0x([0-9a-f]+)u\}', m.group(1))}
nr = open('src/platform/native_runtime.cpp', errors='replace').read()
f = re.search(r'bool native_frontend_key_constructible\(.*?\n\}', nr, re.S).group(0)
built = set(int(x, 0) for x in re.findall(r'case (0x[0-9a-f]+|\d+)u:', f))
net = re.search(r'NetworkScreenKeys\[\]\{(.*?)\};', nr, re.S).group(1)
net = re.sub(r'//[^\n]*', '', net)
import glob
netsrc = ''.join(open(x, errors='replace').read() for x in glob.glob('src/platform/pc_network*.inc') + ['src/platform/pc_network_tr.cpp'])
for x in re.findall(r'\d+', net):   # a network-layer key needs its factory there (a case or a translation)
    k = int(x)
    if k in table and re.search(r'(case |\{)0x%su[:,]' % table[k], netsrc): built.add(k)
allow = {}
af = 'tools/decomp_screen_keys_allow.txt'
if os.path.exists(af):
    for l in open(af):
        l = l.strip()
        if l and not l.startswith('#') and '::' in l: allow[int(l.split('::')[0])] = l.split('::', 1)[1].strip()
missing = sorted(k for k in table if k not in built)
bad = [k for k in missing if k not in allow]
print(len(table), 'screen keys;', len(table) - len(missing), 'buildable;', len(missing) - len(bad), 'recorded;', len(bad), 'dead ends')
for k in bad: print('DEAD-END key', k, 'factory', table[k])
if '--check' in sys.argv and bad: sys.exit(1)
