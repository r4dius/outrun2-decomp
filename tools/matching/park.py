#!/usr/bin/env python3
"""Mark a function as a parked attempt: `// NONMATCHING: reason` above it.

usage: park.py FUN_xxxxxx "reason"   (searches every source under matching/src)
"""
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import mtool  # noqa: E402


def main():
    name, reason = sys.argv[1], sys.argv[2]
    for src in mtool.sources():
        lines = open(src).read().split('\n')
        for i, l in enumerate(lines):
            if re.search(r'\b%s\(' % name, l) and not l.startswith((' ', 'KEEP_')) and i + 1 < len(lines) \
                    and lines[i + 1] == '{':
                if i > 0 and lines[i - 1].startswith('// NONMATCHING'):
                    print('already parked')
                    return
                lines.insert(i, '// NONMATCHING: %s' % reason)
                with open(src, 'w', newline='\n') as f:
                    f.write('\n'.join(lines))
                print('parked in %s' % os.path.relpath(src, mtool.ROOT))
                return
    raise SystemExit('definition of %s not found' % name)


if __name__ == '__main__':
    main()
