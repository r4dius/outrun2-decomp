#!/usr/bin/env python3
"""decomp_uncovered_calls.py [--check] [--strict] [--write-baseline]: the PCs native code calls by literal
(call(0x..u) / byte_call / q / leaf ...) that no dispatcher has a case for (`case 0x..u:` /
`pc==0x..u`), no port lists (bulk_native Ported / PortedNet) and no shipped translation holds
(*_tr.cpp tables). At run time such a call reaches a default branch (native_default_call, a
bulk / network fallback, or a hole): the 465EB0 / 492690 quit message of the title was one.
Every such PC needs its case / port, or a reason in tools/decomp_uncovered_calls_allow.txt
(`PC :: why`; TRIAGE entries are still being checked, OPEN ones are reachable or unproven). --check fails on a PC with neither. --strict also rejects acknowledged OPEN/TRIAGE gaps."""
import glob, os, re, sys
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
ALLOWF = 'tools/decomp_uncovered_calls_allow.txt'
NL = chr(10)
ALLOW = {}
if os.path.exists(ALLOWF):
    for l in open(ALLOWF):
        l = l.strip()
        if l and not l.startswith('#') and '::' in l: ALLOW[l.split('::')[0].strip().lower()] = l.split('::', 1)[1].strip()
srcs = [f.replace(chr(92), '/') for f in glob.glob('src/**/*.cpp', recursive=True) + glob.glob('src/**/*.inc', recursive=True)
        + glob.glob('src/**/*.hpp', recursive=True) if not f.endswith('_tr.cpp')]
SERVICE = re.compile(r'\b(?:\w*(?:call|callr|forward|service|draw)\w*|q|leaf)\(\s*(?:[A-Za-z_][\w.]*\s*,\s*)?0x0*([0-9a-fA-F]{6})u?\b')
calls = {}; cases = set()
for f in srcs:
    t = open(f, errors='replace').read()
    for m in SERVICE.finditer(t): calls.setdefault(m.group(1).lower(), set()).add(f)
    cases |= set(x.lower() for x in re.findall(r'case\s+0x0*([0-9a-fA-F]{6})u?\s*:', t))
    cases |= set(x.lower() for x in re.findall(r'(?:pc|pc_entry|callback|fn|k\.pc|q\.pc)\s*==\s*0x0*([0-9a-fA-F]{6})u?\b', t))
t = open('src/platform/bulk_native.cpp', errors='replace').read()
for name in ('Ported', 'PortedNet'):
    m = re.search(r'static const std::uint32_t %s\[\]=\{(.*?)\};' % name, t, re.S)
    if m: cases |= set(re.findall(r'0x([0-9a-f]{6})u', m.group(1)))
tr = set()
for f in glob.glob('src/platform/*_tr.cpp'):
    tr |= set(re.findall(r'\{0x([0-9a-f]{6})u,[\w:]*F_', open(f, errors='replace').read()))
# Only code addresses: an object / data address passed first to a call-named helper (thiscall
# objects 7F9460 / 7DE418, the network singletons 83612C / 988EB4 ...) is not a callee.
TEXT_END = 0x596000
missing = sorted(p for p in calls if p not in cases and p not in tr and 0x401000 <= int(p, 16) < TEXT_END)
if '--write-baseline' in sys.argv:
    with open(ALLOWF, 'w', newline=NL) as f:
        f.write('# tools/decomp_uncovered_calls.py: PCs native code calls with no dispatcher case, port or shipped' + NL)
        f.write('# translation (they reach a default branch: native_default_call, a bulk / network fallback or a' + NL)
        f.write('# hole). Format: PC :: why it is answered (TRIAGE: still to check). A new PC must be added here' + NL)
        f.write('# with its reason, or get its case / port.' + NL)
        for p in missing: f.write('%s :: %s%s' % (p, ALLOW.get(p, 'TRIAGE: ' + ' '.join(sorted(calls[p])[:2])), NL))
    print('baseline written:', len(missing)); sys.exit(0)
new = [p for p in missing if p not in ALLOW]
print(len(calls), 'called PCs;', len(missing), 'with no case, port or translation;', len(new), 'not in the allow file;',
      sum(1 for p in missing if ALLOW.get(p, '').startswith('TRIAGE')), 'still in triage;',
      sum(1 for p in missing if ALLOW.get(p, '').startswith('OPEN')), 'open (reachable or unproven: to port or to check)')
for p in new: print('NEW', p, ' '.join(sorted(calls[p])[:3]))
if '--strict' in sys.argv:
    # Release/audit gate: an acknowledged but unverified gap is still open.
    unresolved = [p for p in missing if ALLOW.get(p, '').startswith(('OPEN', 'TRIAGE'))]
    for p in unresolved: print('UNRESOLVED', p, ALLOW[p])
    if new or unresolved: sys.exit(1)
if '--check' in sys.argv and new: sys.exit(1)
