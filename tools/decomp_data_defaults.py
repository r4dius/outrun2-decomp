#!/usr/bin/env python3
"""Static audit: PC globals recreated by the port without their EXE starting value.

Ported code keeps many PC globals as C++ fields (a name suffix _6xxxxx, or a
"PC 0x6xxxxx" / "[6xxxxx]" comment on the declaration). The EXE gives most of
them a starting value in .data; a field left at {} starts at 0 instead
(2026-10-08: PcUiNotifyGlobals::source_x/source_y, PC 631B30/631B34 = 60, 70:
"Not Signed In" was drawn at the top-left corner instead of under the title).

For every scalar field tied to one address (u8/u16/u32/i8/i16/i32/float/bool),
the default initializer is compared with the EXE's bytes at that address
(.bss and addresses past the section's raw data read as 0). Mismatches are
listed; accepted ones go in tools/decomp_data_defaults_allow.txt
(file|field # reason), e.g. a value the port sets at startup like the EXE's
own initialisation code does. --check fails on any other mismatch.

The EXE comes from OR2_EXE (the decompressed OR2006C2C image) or the
--exe argument; without one the audit is skipped (exit 0, message).

usage: decomp_data_defaults.py [--exe path] [--check]
"""
import argparse, os, re, struct, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ALLOW = os.path.join(ROOT, 'tools', 'decomp_data_defaults_allow.txt')
SKIP = re.compile(r'(_tr\.cpp$|bulk_tr\.cpp$|_generated\.cpp$)')
TYPES = {
    'std::uint8_t': ('<B', 1), 'uint8_t': ('<B', 1), 'unsigned char': ('<B', 1), 'bool': ('<B', 1),
    'std::int8_t': ('<b', 1), 'int8_t': ('<b', 1),
    'std::uint16_t': ('<H', 2), 'uint16_t': ('<H', 2), 'std::int16_t': ('<h', 2), 'int16_t': ('<h', 2),
    'std::uint32_t': ('<I', 4), 'uint32_t': ('<I', 4), 'unsigned': ('<I', 4), 'u32': ('<I', 4),
    'std::int32_t': ('<i', 4), 'int32_t': ('<i', 4), 'int': ('<i', 4),
    'float': ('<f', 4),
}
TYPE_RE = '|'.join(re.escape(t) for t in sorted(TYPES, key=len, reverse=True))
# type name{init};  or  type name=init;  then an optional comment.
FIELD = re.compile(r'^\s*(?:const\s+)?(' + TYPE_RE + r')\s+(\w+)\s*(?:\{([^{}]*)\}|=\s*([^;]+))?\s*;\s*(//.*)?$')
NAME_ADDR = re.compile(r'_([5-8][0-9a-f]{5})$')
COMMENT_ADDR = re.compile(r'(?:PC\s+0x|\[|\bPC\s+)([5-8][0-9A-Fa-f]{5})\b')


class Exe:
    def __init__(self, path):
        self.d = open(path, 'rb').read()
        d = self.d
        pe = struct.unpack_from('<I', d, 0x3c)[0]
        n = struct.unpack_from('<H', d, pe + 6)[0]
        opt = struct.unpack_from('<H', d, pe + 20)[0]
        self.base = struct.unpack_from('<I', d, pe + 52)[0]
        self.secs = []
        for i in range(n):
            o = pe + 24 + opt + i * 40
            vs, va, rs, ra = struct.unpack_from('<IIII', d, o + 8)
            self.secs.append((self.base + va, max(vs, rs), ra, rs))

    def read(self, addr, size):
        for va, vsize, ra, rs in self.secs:
            if va <= addr < va + vsize:
                off = addr - va
                if off + size <= rs:
                    return self.d[ra + off:ra + off + size]
                return bytes(size)          # .bss part of the section
        return None


def parse_value(fmt, text):
    if text is None:
        return 0
    t = text.strip()
    if t == '':
        return 0
    t = re.sub(r'(?<=[0-9a-fA-F.])[uUlLfF]+$', '', t)
    if t in ('true', 'false'):
        return 1 if t == 'true' else 0
    try:
        if fmt == '<f':
            return float(t)
        return int(t, 0)
    except ValueError:
        return None                         # an expression: not checked


def mismatches(exe):
    out = []
    for d in ('src/driving', 'src/platform', 'src/runtime'):
        base = os.path.join(ROOT, d)
        for f in sorted(os.listdir(base)):
            if not f.endswith(('.hpp', '.cpp')) or SKIP.search(f):
                continue
            rel = d + '/' + f
            for no, line in enumerate(open(os.path.join(base, f), encoding='utf-8', errors='replace'), 1):
                m = FIELD.match(line)
                if not m:
                    continue
                typ, name, brace, eq, comment = m.groups()
                a = NAME_ADDR.search(name)
                if not a and comment:
                    a = COMMENT_ADDR.search(comment)
                    # one address only: "PC 0x631B30" (not a range or a list of several)
                    if a and len(COMMENT_ADDR.findall(comment)) != 1:
                        a = None
                if not a:
                    continue
                addr = int(a.group(1), 16)
                fmt, size = TYPES[typ]
                want = parse_value(fmt, brace if brace is not None else eq)
                if want is None:
                    continue
                raw = exe.read(addr, size)
                if raw is None:
                    continue
                have = struct.unpack(fmt, raw)[0]
                same = abs(have - want) < 1e-6 if fmt == '<f' else (have == want or (typ == 'bool' and bool(have) == bool(want)))
                if not same:
                    out.append((rel, no, name, addr, want, have))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--exe', default=os.environ.get('OR2_EXE'))
    ap.add_argument('--check', action='store_true')
    a = ap.parse_args()
    if not a.exe or not os.path.exists(a.exe):
        print('decomp_data_defaults: no EXE (OR2_EXE / --exe): skipped')
        return 0
    exe = Exe(a.exe)
    allow = set()
    if os.path.exists(ALLOW):
        for raw in open(ALLOW, encoding='utf-8'):
            k = raw.split('#', 1)[0].strip()
            if k:
                allow.add(k)
    bad = 0
    for rel, no, name, addr, want, have in mismatches(exe):
        key = f'{rel}|{name}'
        tag = 'accepted' if key in allow else 'MISMATCH'
        if key not in allow:
            bad += 1
        print(f'{tag} {rel}:{no} {name} [{addr:06X}] port {want} exe {have}')
    if a.check and bad:
        print(f'{bad} PC global(s) start at another value than the EXE: give the field its .data value, '
              'or list it in tools/decomp_data_defaults_allow.txt with the reason.', file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
