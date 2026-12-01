#!/usr/bin/env python3
"""Catch blocks in src/ that swallow an exception without reporting it.

A catch reports when its body calls OR2_PORT_FAULT (system/port_fault.hpp), fault_log, or throws
(a rethrow or a translated exception). Everything else is silent: the fault disappears, as the wall
crash did on 2026-10-18 (5038D0 threw on every accepted crash; the catch only stored the message).

usage: decomp_silent_catches.py            list silent catches, exit 1 if any (CTest)
       decomp_silent_catches.py --fix      insert OR2_PORT_FAULT(); into each and the include
"""
import os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SKIP = re.compile(r'(_tr\.cpp$|bulk_tr|port_fault\.hpp$|fault_log\.hpp$|pecompact_memory)')
REPORTS = re.compile(r'OR2_PORT_FAULT|fault_log\s*\(|\bthrow\b')
CATCH = re.compile(r'\bcatch\s*\(([^)]*)\)\s*\{')
INCLUDE = '#include "system/port_fault.hpp"'


def blank_comments_and_strings(s):
    out = []
    i = 0
    n = len(s)
    while i < n:
        if s.startswith('//', i):
            j = s.find('\n', i); j = n if j < 0 else j
            out.append(' ' * (j - i)); i = j
        elif s.startswith('/*', i):
            j = s.find('*/', i + 2); j = n if j < 0 else j + 2
            out.append(''.join(c if c == '\n' else ' ' for c in s[i:j])); i = j
        elif s[i] == '"' or (s[i] == "'" and i + 2 < n):
            q = s[i]; j = i + 1
            while j < n and s[j] != q and s[j] != '\n':
                j += 2 if s[j] == '\\' else 1
            out.append(q + ' ' * (j - i - 1) + (q if j < n else '')); i = j + 1
        else:
            out.append(s[i]); i += 1
    return ''.join(out)


def silent_catches(text):
    code = blank_comments_and_strings(text)
    found = []
    for m in CATCH.finditer(code):
        i = m.end(); d = 1; j = i
        while d and j < len(code):
            if code[j] == '{': d += 1
            elif code[j] == '}': d -= 1
            j += 1
        if not REPORTS.search(code[i:j - 1]):
            found.append(m.end())          # offset just after the opening brace
    return found


def sources():
    for base in ('src',):
        for dp, _, fs in os.walk(os.path.join(ROOT, base)):
            for f in fs:
                p = os.path.join(dp, f)
                if f.endswith(('.cpp', '.hpp', '.inc', '.h', '.mm')) and not SKIP.search(p.replace(os.sep, '/')):
                    yield p


def add_include(text, path):
    # .inc files are included inside namespaces: their includer carries the header.
    if INCLUDE in text or path.endswith('.inc'):
        return text
    lines = text.split('\n')
    depth = 0
    for k, l in enumerate(lines):
        s = l.strip()
        if s.startswith('#if'):
            depth += 1
        elif s.startswith('#endif'):
            depth -= 1
        elif s.startswith('#include') and depth == 0:     # never inside a platform #if
            lines.insert(k + 1, INCLUDE)
            return '\n'.join(lines)
    k = 1 if lines and lines[0].startswith('#pragma once') else 0
    lines.insert(k, INCLUDE)
    return '\n'.join(lines)


def main():
    fix = '--fix' in sys.argv
    total = 0
    for p in sorted(sources()):
        raw = open(p, 'rb').read()
        text = raw.decode('utf-8', errors='surrogateescape')
        offs = silent_catches(text)
        if not offs:
            continue
        rel = os.path.relpath(p, ROOT).replace(os.sep, '/')
        total += len(offs)
        if fix:
            for o in reversed(offs):
                text = text[:o] + 'OR2_PORT_FAULT();' + text[o:]
            text = add_include(text, p)
            open(p, 'wb').write(text.encode('utf-8', errors='surrogateescape'))
        else:
            for o in offs:
                print('%s:%d: catch without OR2_PORT_FAULT' % (rel, text.count('\n', 0, o) + 1))
    print('%s silent catches: %d' % ('fixed' if fix else 'found', total))
    return 1 if total and not fix else 0


if __name__ == '__main__':
    sys.exit(main())
