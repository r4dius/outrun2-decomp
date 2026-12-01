#!/usr/bin/env python3
"""Move function definitions (and their KEEP_* lines) from one source to another.

usage: movefn.py SRC DST FUN_xxxxxx [FUN_yyyyyy ...]

A definition starts at the line holding `NAME(` that is followed by a line
`{` and ends at the next `}` in column 0; a `// NONMATCHING` comment right
above it moves too. Declarations the moved code needs are not handled.
"""
import re, sys


def extract(text, name):
    lines = text.split('\n')
    for i, l in enumerate(lines):
        if re.search(r'\b%s\(' % name, l) and not l.startswith((' ', 'KEEP_')) and i + 1 < len(lines) \
                and lines[i + 1] == '{':
            start = i
            if start > 0 and lines[start - 1].startswith('// NONMATCHING'):
                start -= 1
            end = i + 1
            while lines[end] != '}':
                end += 1
            block = lines[start:end + 1]
            rest = lines[:start] + lines[end + 1:]
            # drop one blank line left behind
            if start < len(rest) and rest[start] == '' and start > 0 and rest[start - 1] == '':
                del rest[start]
            return '\n'.join(block), '\n'.join(rest)
    raise SystemExit('definition of %s not found' % name)


def main():
    src, dst, names = sys.argv[1], sys.argv[2], sys.argv[3:]
    text = open(src).read()
    moved = []
    keeps = []
    for n in names:
        block, text = extract(text, n)
        moved.append(block)
        kl = [l for l in text.split('\n') if l.startswith('KEEP_') and re.search(r'\b%s\b' % n, l)]
        for l in kl:
            text = text.replace(l + '\n', '', 1)
            keeps.append(l)
    with open(src, 'w', newline='\n') as f:
        f.write(text)
    out = open(dst).read().rstrip('\n') + '\n\n' + '\n\n'.join(moved) + '\n'
    if keeps:
        out += '\n' + '\n'.join(keeps) + '\n'
    with open(dst, 'w', newline='\n') as f:
        f.write(out)
    print('moved %d functions' % len(moved))


if __name__ == '__main__':
    main()
