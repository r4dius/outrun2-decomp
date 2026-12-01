#!/usr/bin/env python3
"""Static audit of fixed values at the platform boundary.

The ported game code computes what the screen shows (sprite tokens, scenes,
pictures). The platform presenter (src/runtime/host_platform.hpp, the
HostPresenter interface the Switch / PS5 / Xbox / Mac renderers implement)
only receives it. A presenter call with a number written in the port glue
instead of the game's value replaces the original's choice; nothing compares
port glue with the EXE, so the decompilation checks never see it
(2026-10-08: set_start_loading_scene(0u) showed the OutRun2SP route map
before every race; START's 499CC0 picks the picture of the course preset).

This audit lists every call of a HostPresenter member whose arguments hold
an integer or floating literal (true / false / nullptr are not counted: they
switch an overlay, they do not choose content). Hits listed in
tools/decomp_platform_literals_allow.txt with the reason the value is the
original's are accepted; --check fails on any other hit.

usage: decomp_platform_literals.py [--check]
"""
import argparse, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
INTERFACE = os.path.join(ROOT, 'src', 'runtime', 'host_platform.hpp')
SCAN = [os.path.join(ROOT, 'src', 'runtime')]
ALLOW = os.path.join(ROOT, 'tools', 'decomp_platform_literals_allow.txt')
LITERAL = re.compile(r'(?<![\w.])(?:0x[0-9a-fA-F]+|\d+(?:\.\d*)?(?:[eE][+-]?\d+)?)[uUlLfF]*(?![\w.])')


def strip_comments(t):
    t = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group(0).count('\n'), t, flags=re.S)
    return re.sub(r'//[^\n]*', '', t)


def members():
    text = strip_comments(open(INTERFACE, encoding='utf-8').read())
    return sorted(set(re.findall(r'virtual\s+[\w:<>]+\s+(\w+)\s*\(', text)))


def call_args(text, start):
    """The argument text of the call whose '(' is at text[start]."""
    depth = 0
    for i in range(start, len(text)):
        c = text[i]
        if c == '(':
            depth += 1
        elif c == ')':
            depth -= 1
            if depth == 0:
                return text[start + 1:i]
    return ''


def hits():
    names = members()
    pattern = re.compile(r'(?:\.|->)\s*(' + '|'.join(names) + r')\s*\(')
    out = []
    for base in SCAN:
        for dirpath, _, files in os.walk(base):
            for f in sorted(files):
                if not f.endswith(('.cpp', '.hpp', '.inc')):
                    continue
                path = os.path.join(dirpath, f)
                text = strip_comments(open(path, encoding='utf-8', errors='replace').read())
                for m in pattern.finditer(text):
                    args = call_args(text, m.end() - 1)
                    if '{' in args:        # a callback (set_pc_scene's lambda): its body is game code
                        continue
                    lits = LITERAL.findall(args)
                    if not lits:
                        continue
                    rel = os.path.relpath(path, ROOT).replace(os.sep, '/')
                    line = text.count('\n', 0, m.start()) + 1
                    key = rel + '|' + m.group(1) + '|' + ' '.join(args.split())
                    out.append((key, line))
    return out


def allowed():
    keys = set()
    if os.path.exists(ALLOW):
        for raw in open(ALLOW, encoding='utf-8'):
            line = raw.split('#', 1)[0].strip()
            if line:
                keys.add(line)
    return keys


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--check', action='store_true')
    a = ap.parse_args()
    ok = allowed()
    bad = [(k, l) for k, l in hits() if k not in ok]
    for k, l in hits():
        print(('accepted ' if k in ok else 'LITERAL  ') + k.split('|', 1)[0] + ':' + str(l) + '  ' + k.split('|', 1)[1])
    if a.check and bad:
        print(f'{len(bad)} presenter call(s) with a fixed value: pass the game\'s value, '
              'or list the call in tools/decomp_platform_literals_allow.txt with the reason.', file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
