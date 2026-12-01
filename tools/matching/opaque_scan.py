# Scans `mtool diff -v` output: in our code, a caller-saved register (ecx, edx,
# xmm*) read after a call without being rewritten means our LTCG assumed the
# callee preserves it. Lists callee (EXE address) -> callers.
import re, sys
from collections import defaultdict

text = open(sys.argv[1], encoding='utf-8', errors='replace').read().split('\n')
VOL = ['ecx', 'edx', 'cx', 'cl', 'dx', 'dl'] + ['xmm%d' % i for i in range(8)]
WRITERS = ('mov', 'lea', 'movzx', 'movsx', 'movss', 'movsd', 'movaps', 'cvtsi2ss', 'cvttss2si', 'pop', 'setl', 'sete', 'setne', 'setg')

def regs(s):
    return set(r for r in re.findall(r'\b(e?[a-d]x|[a-d][lh]|xmm\d|e[sd]i|ebp)\b', s))

def norm(r):
    if r in ('cx', 'cl', 'ch'):
        return 'ecx'
    if r in ('dx', 'dl', 'dh'):
        return 'edx'
    return r

hits = defaultdict(set)
cur = None
rows = []
def flush():
    if not cur:
        return
    pending = None  # (callee, live set)
    for ours, exe in rows:
        m = re.match(r'\s*[0-9a-f]+\s+(\w+)\s*(.*)', ours)
        if not m:
            continue
        mn, ops = m.group(1), m.group(2)
        if pending and mn == 'push' and ops.strip() in ('ecx', 'edx'):
            continue
        if pending:
            callee, written = pending
            parts = ops.split(',', 1)
            dst = parts[0]
            src = parts[1] if len(parts) > 1 else ''
            rd = set(norm(r) for r in regs(src))
            if '[' in dst or mn not in WRITERS:
                rd |= set(norm(r) for r in regs(dst))
            if mn == 'xor' and len(parts) > 1 and parts[0].strip() == parts[1].strip():
                rd -= set(norm(r) for r in regs(dst))
            for r in rd:
                if r in ('ecx', 'edx') or r.startswith('xmm'):
                    if r not in written:
                        hits[callee].add((cur, r))
            if mn in WRITERS or mn == 'xor':
                if '[' not in dst:
                    written |= set(norm(r) for r in regs(dst))
            if mn in ('call', 'ret', 'jmp') or mn.startswith('j'):
                pending = None
        if mn == 'call':
            em = re.search(r'call\s+(0x[0-9a-f]+)', exe)
            pending = (em.group(1) if em else '?', set(['eax']))
for l in text:
    m = re.match(r'(DIFF|MATCH)\s+([0-9a-f]+)', l)
    if m:
        flush()
        cur = m.group(2) if m.group(1) == 'DIFF' else None
        rows = []
        continue
    if cur and '|' in l and not l.startswith('ours'):
        a, b = l.split('|', 1)
        rows.append((a.lstrip('* '), b))
flush()
for callee, s in sorted(hits.items(), key=lambda kv: -len(set(c for c, _ in kv[1]))):
    callers = sorted(set(c for c, _ in s))
    print(callee, len(callers), ' '.join(callers[:12]))
