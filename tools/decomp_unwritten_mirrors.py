#!/usr/bin/env python3
"""Fields named after a PC global (name_xxxxxx) that the code reads but nothing ever writes.
Such a field is a copy of a game word the port forgot to feed: it keeps its boot value whatever the
game does (PcSceneRenderer::pause_780248 was never written, 2026-10-17: the renderer's camera, sun
passes and car pulse never saw the pause).

A field counts as written when any source assigns it (=, op=, ++/--), takes its address or a
reference to it, passes it to memcpy / fill / std::array methods, iterates it with a range-for, or
passes it whole in a braced list or a call (a reference parameter may write it). Reviewed exceptions: tools/decomp_unwritten_mirrors_allow.txt.
--strict excludes test-only writes and does not assume that a value passed to
a call/braced list is mutable. It is a conservative audit queue, not proof that
every candidate is a defect. Raw pointer/ref aliases still need manual review.
usage: decomp_unwritten_mirrors.py [--check] [--strict]
"""
import glob, os, re, sys
from pathlib import Path

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ALLOW = os.path.join(ROOT, 'tools', 'decomp_unwritten_mirrors_allow.txt')
DECL = re.compile(r'^\s+(?:const\s+)?(?:std::)?(?:u?int\d+_t|float|bool|double)\s+([^;()]+);', re.M)
NAME = re.compile(r'^\s*([A-Za-z_]\w*_[0-9a-f]{6}(?:_\w+)?)\b')


def main():
    strict = "--strict" in sys.argv
    fields = {}
    for h in glob.glob(os.path.join(ROOT, 'src', '**', '*.hpp'), recursive=True):
        for m in DECL.finditer(Path(h).read_text(errors='replace')):
            for part in m.group(1).split(','):
                n = NAME.match(part)
                if n: fields.setdefault(n.group(1), os.path.relpath(h, ROOT).replace('\\', '/'))
    pats = ('src/**/*.cpp', 'src/**/*.hpp', 'src/**/*.inc', 'switch/source/*.cpp', 'ps5/source/*.cpp', 'ps4/source/*.cpp',
            'linux/source/*.cpp', 'windows/source/*.cpp', 'mac/source/*.cpp', 'mac/source/*.mm', 'vita/source/*.cpp', 'tests/*.cpp')
    text = '\n'.join(Path(f).read_text(errors='replace') for p in pats for f in glob.glob(os.path.join(ROOT, p), recursive=True)
                     if 'bulk_tr' not in f and not (strict and p.startswith('tests/')))
    ident = re.compile(r'\b(\w+_[0-9a-f]{6}(?:_\w+)?)\b')
    reads, writes = {}, set()
    for m in ident.finditer(text):
        n = m.group(1)
        if n not in fields: continue
        reads[n] = reads.get(n, 0) + 1
        after = text[m.end():m.end() + 40]; before = text[max(0, m.start() - 40):m.start()]
        if re.match(r'\s*(\[[^\]]*\])*\s*(=[^=]|\+\+|--|[-+|&^*/%]=|<<=|>>=)', after) or re.search(r'(\+\+|--)\s*[\w.>\-\[\]]*$', before) \
           or re.search(r'&\s*[\w.>\-\[\]]*$', before) or re.search(r'auto\s*&\s*\w+\s*:\s*[\w.>\-\[\]]*$', before) \
           or re.match(r'\s*\.\s*(fill|assign|data|begin|swap|at|resize|push_back|emplace_back|insert|clear)\b', after) \
           or re.search(r'memcpy\(\s*[\w.>\-\[\]]*$', before) \
           or (not strict and re.search(r'[{(,]\s*[\w.>\-\[\]]*$', before) and re.match(r'\s*[,})]', after)):
            writes.add(n)
    allow = set()
    if os.path.exists(ALLOW):
        for l in Path(ALLOW).read_text(errors='replace').splitlines():
            l = l.split('#')[0].strip()
            if l: allow.add(l.split()[0])
    bad = sorted(n for n in fields if n not in writes and reads.get(n, 0) > 1 and n not in allow)
    for n in bad: print(('%s %s (%s, %d uses)' % ('REVIEW_WRITER' if strict else 'UNWRITTEN', n, fields[n], reads[n])))
    print('%d PC-named fields, %d read but never written outside the allow list' % (len(fields), len(bad)))
    return 1 if (('--check' in sys.argv or strict) and bad) else 0


if __name__ == '__main__':
    sys.exit(main())
