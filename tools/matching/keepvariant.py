#!/usr/bin/env python3
"""Collapse every `#if VARIANT == n` ladder in a source file to one branch.

usage: keepvariant.py FILE N   (N = the variant to keep; the #else branch is
the fallback when N has no branch of its own)
"""
import re, sys


def collapse(text, keep):
    lines = text.split('\n')
    out = []
    i = 0
    while i < len(lines):
        if re.match(r'#if VARIANT == \d+\s*$', lines[i]):
            branches = []
            cur = None
            body = []
            depth = 0
            while True:
                l = lines[i]
                m = re.match(r'#(if|elif) VARIANT == (\d+)\s*$', l)
                if depth == 0 and m:
                    if cur is not None:
                        branches.append((cur, body))
                    cur, body = int(m.group(2)), []
                elif depth == 0 and l.strip() == '#else':
                    branches.append((cur, body))
                    cur, body = 'else', []
                elif depth == 0 and l.strip() == '#endif':
                    branches.append((cur, body))
                    i += 1
                    break
                else:
                    if l.startswith('#if'):
                        depth += 1
                    elif l.startswith('#endif'):
                        depth -= 1
                    body.append(l)
                i += 1
            chosen = [b for k, b in branches if k == keep] or [b for k, b in branches if k == 'else']
            out.extend(chosen[0] if chosen else [])
            continue
        out.append(lines[i])
        i += 1
    return '\n'.join(out)


if __name__ == '__main__':
    p, n = sys.argv[1], int(sys.argv[2])
    with open(p) as f:
        t = f.read()
    with open(p, 'w', newline='\n') as f:
        f.write(collapse(t, n))
