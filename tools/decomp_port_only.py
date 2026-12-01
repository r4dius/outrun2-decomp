#!/usr/bin/env python3
"""Inventory of port-only code: what the port added that the EXE does not have.

decomp_status.py answers "which EXE functions are ported, translated, missing".
This lists the other side: every C++ function of the game-side sources (src/
without the translations) that names no EXE address, i.e. code with no
original to compare against. Such code is either platform layer (device,
files, input, audio: expected) or an invention (a substitute screen, a fixed
choice, a shortcut) that changes what the original does.

A function counts as tied to the EXE when its name ends with an address
(foo_4d66d0), its signature or the comment block right above it names a PC
address (4xxxxx / 5xxxxx / 6xxxxx, 0x... or bare), or its body cites at least
two distinct ones (a transliteration, or a service table answering PC calls).

It also lists the bodies that only count, cast to void or return a constant:
services that answer a PC call without doing its work. The null-service audit
(decomp_empty_services.py) cannot see them, the member is not null.

usage: decomp_port_only.py [--out work/decomp/port-only.md] [--dir src/platform] [--check | --write-baseline]
"""
import argparse, collections, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASELINE = os.path.join(ROOT, 'tools', 'decomp_port_only_baseline.txt')
SKIP = re.compile(r'(_tr\.cpp$|bulk_tr\.cpp$|_generated\.cpp$|\.inc$)')
ADDR = re.compile(r'(?<![0-9a-fA-Fx])(?:0x)?[4-6][0-9a-fA-F]{5}(?![0-9a-fA-F])')
NAME_ADDR = re.compile(r'_[4-6][0-9a-f]{5}$')
PORT_MARK = re.compile(r'\b[Pp]ort\b(?! of)|not original|platform layer|diagnostic|host test hook|substitute', re.I)
# A function definition at namespace level: return type, name, parameter list, then '{'.
FUNC = re.compile(r'^(?:template<[^>]*>\s*)?(?:static\s+|inline\s+|constexpr\s+)*[\w:<>,*&\s]+?\b(\w+)\s*\(([^;{}]*)\)\s*(?:const\s*)?(?:override\s*)?\{', re.M)
LVALUE = r'[\w.>\-()*\[\]]+'
NOOP_STMT = re.compile(
    r'^(?:if\s*\([^;{}]*\)\s*)?(?:'
    r'\+\+' + LVALUE + r'|' + LVALUE + r'\s*\+\+'          # counters
    r'|\(void\)\s*\w+'                                       # unused parameters
    r'|return(?:\s*(?:true|false|0u?|1u?|nullptr|\{\}))?'    # constant answers
    r')$')


def noop(body):
    body = re.sub(r'//[^\n]*', '', body)
    body = re.sub(r'static_cast<[^>]*>\(\s*(\w+)\s*\)', r'\1', body)
    stmts = [x.strip() for x in re.split(r'[;{}]', body) if x.strip()]
    if not stmts:
        return False          # empty bodies: constructors / destructors, not services
    return all(NOOP_STMT.match(x) for x in stmts)


def functions(path):
    text = open(path, encoding='utf-8', errors='replace').read()
    lines = text.split('\n')
    for m in FUNC.finditer(text):
        name = m.group(1)
        if name in ('if', 'for', 'while', 'switch', 'return', 'catch', 'sizeof'):
            continue
        line = text.count('\n', 0, m.start())
        above = []
        i = line - 1
        while i >= 0 and lines[i].strip().startswith('//'):
            above.append(lines[i]); i -= 1
        comment = '\n'.join(reversed(above))
        sig = m.group(0)
        depth, end = 0, m.end() - 1
        for end in range(m.end() - 1, len(text)):
            if text[end] == '{':
                depth += 1
            elif text[end] == '}':
                depth -= 1
                if depth == 0:
                    break
        inner = text[m.end():end]
        body = set(a.lower().replace('0x', '') for a in ADDR.findall(inner))
        tied = bool(NAME_ADDR.search(name) or ADDR.search(sig) or ADDR.search(comment) or len(body) >= 2)
        yield name, line + 1, tied, bool(PORT_MARK.search(comment)), noop(inner)


def input_struct_fields():
    """Field names of every *Inputs struct (the PC globals a ported function reads)."""
    fields = {}
    for d in ('driving', 'platform'):
        base = os.path.join(ROOT, 'src', d)
        for f in os.listdir(base):
            if not f.endswith('.hpp'):
                continue
            t = open(os.path.join(base, f), encoding='utf-8', errors='replace').read()
            for m in re.finditer(r'struct (\w*Inputs\w*)\s*\{(.*?)\n\};', t, re.S):
                fields[m.group(1)] = re.findall(r'^\s*[\w:<>,\s*]+?\b(\w+)\s*(?:\{[^}]*\}|=\s*[^;]+)?\s*;',
                                                m.group(2), re.M)
    return fields


def unfilled_inputs(path, rel, fields):
    """`T x{};` of an *Inputs type whose fields are not all assigned before x is passed on:
    the ported function then reads 0 for a PC global (2026-10-08: the menu gate 445810
    never saw the pressed keys). A callback or helper filling x afterwards is a false hit."""
    text = open(path, encoding='utf-8', errors='replace').read()
    out = []
    for m in re.finditer(r'(?:driving::)?(\w*Inputs\w*)\s+(\w+)\s*\{\s*\}\s*;', text):
        typ, var = m.group(1), m.group(2)
        if typ not in fields:
            continue
        window = text[m.end():m.end() + 3000]
        use = re.search(r'[(,{]\s*' + var + r'\s*[,)}]', window)
        scope = window[:use.start()] if use else window
        assigned = set(re.findall(re.escape(var) + r'\.(\w+)\s*(?:=|\|=)', scope))
        missing = [x for x in fields[typ] if x not in assigned]
        if missing:
            out.append((rel, text.count('\n', 0, m.start()) + 1, typ, var, missing))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=os.path.join(ROOT, 'work', 'decomp', 'port-only.md'))
    ap.add_argument('--dir', action='append')
    ap.add_argument('--check', action='store_true')
    ap.add_argument('--write-baseline', action='store_true')
    a = ap.parse_args()
    dirs = a.dir or [os.path.join(ROOT, 'src', d) for d in ('platform', 'runtime', 'driving')]
    per_file = collections.OrderedDict()
    totals = collections.Counter()
    noops = []
    unfilled = []
    input_fields = input_struct_fields()
    for base in dirs:
        for dirpath, _, files in os.walk(base):
            for f in sorted(files):
                if not f.endswith('.cpp') or SKIP.search(f):
                    continue
                path = os.path.join(dirpath, f)
                rel = os.path.relpath(path, ROOT).replace(os.sep, '/')
                rows = list(functions(path))
                for _, _, tied, marked, _ in rows:
                    totals['tied' if tied else ('declared' if marked else 'untied')] += 1
                noops.extend((rel, n, l) for n, l, t, mk, nop in rows if nop)
                unfilled.extend(unfilled_inputs(path, rel, input_fields))
                untied = [(n, l, mk) for n, l, t, mk, _ in rows if not t]
                if untied:
                    per_file[rel] = (len(rows), untied)
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, 'w', encoding='utf-8') as o:
        o.write('# Port-only code inventory\n\n')
        o.write(f'Functions tied to an EXE address: {totals["tied"]}; declared port additions: {totals["declared"]}; '
                f'untied (no address, no port note): {totals["untied"]}.\n\n')
        o.write(f'Bodies that only count / cast to void / return a constant (services doing nothing): {len(noops)}\n\n')
        for rel, name, line in noops:
            o.write(f'- {rel}:{line} {name}\n')
        o.write(f'\n*Inputs built empty and not filled before use (PC globals read as 0): {len(unfilled)}\n\n')
        for rel, line, typ, var, missing in unfilled:
            o.write(f'- {rel}:{line} {typ} {var}: {", ".join(missing)}\n')
        o.write('\nUntied and declared functions per file (review: platform layer, or an invention?):\n\n')
        for rel, (n, rows) in sorted(per_file.items(), key=lambda kv: -len(kv[1][1])):
            o.write(f'## {rel} ({len(rows)} of {n})\n\n')
            for name, line, marked in rows:
                o.write(f'- {name} (line {line}){" [port note]" if marked else ""}\n')
            o.write('\n')
    print(f'tied {totals["tied"]} declared {totals["declared"]} untied {totals["untied"]} noop {len(noops)} -> {a.out}')
    # Baseline guard: every port-only function, do-nothing body and empty *Inputs known today is
    # listed in tools/decomp_port_only_baseline.txt (file|kind|name). --check fails on a new
    # one: write the EXE address it implements, or review it and add it with --write-baseline.
    keys = set()
    for rel, (_, rows) in per_file.items():
        for name, _, _ in rows:
            keys.add(f'{rel}|untied|{name}')
    keys.update(f'{rel}|noop|{name}' for rel, name, _ in noops)
    keys.update(f'{rel}|inputs|{typ} {var}' for rel, _, typ, var, _ in unfilled)
    if a.write_baseline:
        with open(BASELINE, 'w', encoding='utf-8') as o:
            o.write('# Reviewed port-only code (tools/decomp_port_only.py): file|kind|name.\n')
            o.write('# Classes and decisions: work/decomp/port-only-review.md.\n')
            for k in sorted(keys):
                o.write(k + '\n')
        print(f'baseline: {len(keys)} entries')
        return 0
    if a.check:
        known = set()
        if os.path.exists(BASELINE):
            known = {l.strip() for l in open(BASELINE, encoding='utf-8') if l.strip() and not l.startswith('#')}
        new = sorted(keys - known)
        for k in new:
            print('NEW ' + k, file=sys.stderr)
        if new:
            print(f'{len(new)} new port-only function(s) / empty service(s) / empty inputs: tie them to the '
                  'EXE address they implement, or review and record them (--write-baseline).', file=sys.stderr)
            return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
