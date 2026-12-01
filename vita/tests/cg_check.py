#!/usr/bin/env python3
"""Compiles the Cg written by cg_check.cpp with Microsoft's fxc (shader model 3)
on Windows: a syntax and type check of the Vita device's generated programs.
Vertex inputs get TEXCOORD semantics first (the Vita compiler binds them by
name, fxc needs one).

usage: cg_check.py <folder> [fxc.exe]
"""
import re
import subprocess
import sys
from pathlib import Path

DEFAULT_FXC = r'C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x64\fxc.exe'


def with_semantics(text):
    n = [0]

    def sem(m):
        n[0] += 1
        return '%s : TEXCOORD%d' % (m.group(0), n[0] - 1)
    head, sep, rest = text.partition('void main(')
    if not sep:
        return text
    params, close, body = rest.partition(')')
    params = re.sub(r'(?<![\w ])\s*float[1-4]? a_\w+', sem, params)
    return head + sep + params + close + body


def main():
    folder = Path(sys.argv[1])
    fxc = sys.argv[2] if len(sys.argv) > 2 else DEFAULT_FXC
    failures = 0
    files = sorted(folder.glob('*.cg'))
    for f in files:
        profile = 'vs_3_0' if f.name.endswith('.vs.cg') else 'ps_3_0'
        text = f.read_text()
        if profile == 'vs_3_0':
            text = with_semantics(text)
        probe = folder / (f.name + '.hlsl')
        probe.write_text(text)
        r = subprocess.run([fxc, '/nologo', '/T', profile, '/E', 'main', '/Fo', 'NUL', str(probe)], capture_output=True, text=True)
        probe.unlink()
        if r.returncode:
            failures += 1
            errors = [l for l in (r.stdout + r.stderr).splitlines() if 'error' in l.lower()]
            print('== %s\n   %s' % (f.name, '\n   '.join(errors[:3])))
    print('%d/%d programs compile' % (len(files) - failures, len(files)))
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main())
