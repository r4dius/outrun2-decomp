#!/usr/bin/env python3
"""Static audit of service answers that do nothing.

The runtimes answer the PCs that native and translated code call (PcRaceService lambdas and
dispatch switches: `case 0x..u:` labels). Function-level compares (game_selftest, netdiff, the PC
oracle, the lockstep) run both sides against the same services, so an answer that only counts or
marks the call and returns a constant drops whatever the original function does (draws, list
fills, waits, state resets) without any compare seeing it.

This audit lists every such answer: a case whose statements are only bookkeeping (++counters,
released(..) / routed(..) marks, `+=` tallies) followed by `return <constant>;`. Each hit has a
stable key "file|PC|answer". Hits listed in tools/decomp_stub_services_allow.txt with the evidence
that the original's effect is not needed there (EXE addresses, what the native code does instead)
are accepted; --check fails on any other hit, so a new do-nothing answer cannot be added unnoticed.

With --listing (an objdump -d -M intel listing of the Steam EXE, e.g. work/decomp/steam_raw.asm)
each hit also shows what the original function does: globals written, direct calls, indirect calls.

usage: decomp_stub_services.py [--check] [--listing LISTING] [--out FILE]
"""
import argparse, bisect, collections, csv, glob, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ALLOW = os.path.join(ROOT, 'tools', 'decomp_stub_services_allow.txt')
NL = chr(10)
CASE = re.compile(r'case\s+0x([0-9a-fA-F]{6})u?\s*:')
BOOK = r'(?:\+\+[\w.\[\]()]+|[\w.\[\]()]+\+\+|[\w.]+\s*\+=\s*[\w.]+|released\([^;]*\)|routed\([^;]*\)|\(void\)\w+)'
STUB = re.compile(r'\{?\s*(?:' + BOOK + r'\s*;\s*)*return\s+(?:0x[0-9a-fA-F]+u?|\d+u?|~0u)\s*;\s*\}?')


def strip_comments(t):
    t = re.sub(r'/\*.*?\*/', lambda m: NL * m.group(0).count(NL), t, flags=re.S)
    return re.sub(r'//[^' + NL + r']*', '', t)


def hits():
    out = []
    for p in sorted(glob.glob(os.path.join(ROOT, 'src', 'platform', '*.cpp')) + glob.glob(os.path.join(ROOT, 'src', 'platform', '*.inc'))):
        if p.endswith('_tr.cpp'): continue
        rel = os.path.relpath(p, ROOT).replace(chr(92), '/')
        t = strip_comments(open(p, errors='replace').read())
        labels = list(CASE.finditer(t))
        for i, m in enumerate(labels):
            end = labels[i + 1].start() if i + 1 < len(labels) else len(t)
            d = t.find('default:', m.end())
            if 0 <= d < end: end = d
            body = t[m.end():end].strip()
            if not body or not STUB.fullmatch(body): continue
            pcs = [m.group(1).lower()]
            j = i - 1
            while j >= 0 and t[labels[j].end():labels[j + 1].start()].strip() == '':
                pcs.append(labels[j].group(1).lower()); j -= 1
            answer = ' '.join(body.split())
            for pc in pcs:
                out.append(('%s|%s|%s' % (rel, pc.upper(), answer), rel, t.count(NL, 0, m.start()) + 1))
    return out


def effects_table(listing):
    rows = list(csv.DictReader(open(os.path.join(ROOT, 'work', 'decomp', 'functions.csv'))))
    size = {int(r['address'], 16): int(r['bytes']) for r in rows}
    starts = sorted(size)
    rx = re.compile(r'^\s*([0-9a-f]+):\t[0-9a-f ]+\t(\S+)\s*(.*)$')
    ins = collections.defaultdict(list)
    for l in open(listing, errors='replace'):
        m = rx.match(l)
        if not m: continue
        a = int(m.group(1), 16); i = bisect.bisect_right(starts, a) - 1
        if i >= 0 and a < starts[i] + size[starts[i]]: ins[starts[i]].append((m.group(2), m.group(3)))
    def effects(pc):
        w, c, ind = set(), set(), 0
        for mn, op in ins.get(pc, []):
            if mn == 'call':
                if re.fullmatch(r'0x[0-9a-f]+', op): c.add(op[2:])
                else: ind += 1
                continue
            first = op.split(',')[0]
            if ('[' in first or 'ds:' in first) and 'esp' not in first and mn.startswith(('mov', 'add', 'sub', 'inc', 'dec', 'or', 'and', 'xor', 'fst', 'fist', 'set', 'stos', 'rep')):
                mm = re.search(r'0x([0-9a-f]{6})', first)
                w.add(mm.group(1) if mm else 'ptr')
        return 'writes %s; calls %s; indirect %d' % (','.join(sorted(w)) or '-', ','.join(sorted(c)) or '-', ind)
    return effects


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--check', action='store_true')
    ap.add_argument('--listing')
    ap.add_argument('--out')
    a = ap.parse_args()
    allow = {}
    if os.path.exists(ALLOW):
        for line in open(ALLOW, errors='replace'):
            line = line.rstrip(NL).rstrip(chr(13))
            if not line or line.startswith('#'): continue
            key, _, reason = line.partition(' :: ')
            allow[key.strip()] = reason.strip()
    eff = effects_table(a.listing) if a.listing else None
    found = hits()
    bad = [h for h in found if h[0] not in allow or not allow[h[0]]]
    lines = ['# do-nothing service answers: %d (%d not in the allow list)' % (len(found), len(bad))]
    for key, rel, line in found:
        pc = int(key.split('|')[1], 16)
        state = 'allowed: ' + allow[key] if allow.get(key) else 'NOT ALLOWED'
        lines.append('%s:%d %s | %s%s' % (rel, line, key, state, (' | original: ' + eff(pc)) if eff else ''))
    stale = [k for k in allow if k not in {h[0] for h in found}]
    for k in stale: lines.append('stale allow entry (no such answer any more): ' + k)
    text = NL.join(lines) + NL
    if a.out: open(a.out, 'w', newline=NL).write(text)
    else: sys.stdout.write(text)
    if a.check and bad:
        sys.stderr.write('decomp_stub_services: %d do-nothing service answer(s) without evidence in %s' % (len(bad), os.path.relpath(ALLOW, ROOT)) + NL)
        for key, rel, line in bad: sys.stderr.write('  %s:%d %s' % (rel, line, key) + NL)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
