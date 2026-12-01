#!/usr/bin/env python3
"""decomp_boot_values.py [--check] EXE: the native state fields that stand for a PC global start
with the EXE's boot value.

A field counts when it is a scalar member (std::[u]int8/16/32_t, float, bool) named ..._<6 hex>
or v<6 hex> with an address in .data / .bss (0x62F000..0x990000) and a default initializer (or
none: zero). Its default must equal the EXE's boot value at that address (.data initial value, 0
in .bss), read from EXE (a decompressed Steam OR2006C2C.EXE; another file is skipped), or carry a
reason in tools/decomp_boot_values_allow.txt (`file|field :: why`): an input struct its callers
fill, a value the code writes before any read, a different representation of the same global...
--check fails on an unjustified mismatch."""
import glob, os, re, struct, sys
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
CHECK = '--check' in sys.argv
if CHECK: sys.argv.remove('--check')
if len(sys.argv) < 2 or not os.path.exists(sys.argv[1]) or open(sys.argv[1], 'rb').read(2) != b'MZ':
    print('decomp_boot_values: no decompressed EXE given (skipped)'); sys.exit(0)
ALLOW = {}
for l in open(os.path.join(R, 'tools/decomp_boot_values_allow.txt'), errors='replace'):
    l = l.strip()
    if l and not l.startswith('#') and '::' in l: ALLOW[l.split('::')[0].strip()] = l.split('::', 1)[1].strip()
d = open(sys.argv[1], 'rb').read()
pe = struct.unpack_from('<I', d, 0x3c)[0]; n = struct.unpack_from('<H', d, pe + 6)[0]
opt = struct.unpack_from('<H', d, pe + 20)[0]; sec = pe + 24 + opt
def rd(va, size):
    rva = va - 0x400000
    for i in range(n):
        o = sec + i * 40; vs, va2, rs, rp = struct.unpack_from('<IIII', d, o + 8)
        if va2 <= rva < va2 + max(vs, rs):
            if rva - va2 + size <= rs: return d[rp + rva - va2: rp + rva - va2 + size]
            return b'\0' * size
    return None
WIDTH = {'std::uint8_t': 1, 'std::int8_t': 1, 'std::uint16_t': 2, 'std::int16_t': 2, 'std::uint32_t': 4,
         'std::int32_t': 4, 'float': 4, 'bool': 1}
decl = re.compile(r'(?:^|(?<=;))[ \t]*(std::u?int(?:8|16|32)_t|float|bool)\s+([^;()]+);', re.M)   # also after a ';' on the line
member = re.compile(r'(\w+)\s*(\{[^}]*\})?\s*$')
bad = 0; checked = 0; used = set()
for f in sorted(glob.glob(os.path.join(R, 'src/platform/*.hpp')) + glob.glob(os.path.join(R, 'src/driving/*.hpp'))):
    t = open(f, errors='replace').read(); rel = os.path.relpath(f, R).replace('\\', '/')
    for m in decl.finditer(t):
        ty = m.group(1); line = t.count('\n', 0, m.start()) + 1
        for part in re.split(r',(?![^{]*\})', m.group(2)):
            mm = member.match(part.strip())
            if not mm: continue
            name, init = mm.group(1), mm.group(2)
            a = re.search(r'(?:^v|_)([0-9a-f]{6})$', name)
            if not a: continue
            va = int(a.group(1), 16)
            if not (0x62f000 <= va < 0x990000): continue
            raw = rd(va, WIDTH[ty])
            if raw is None: continue
            exe = struct.unpack('<f', raw)[0] if ty == 'float' else int.from_bytes(raw, 'little', signed=ty.startswith('std::int'))
            v = (init or '{}').strip('{} ')
            try:
                if v == '': nat = 0
                elif ty == 'float': nat = float(v.rstrip('f'))
                elif v in ('true', 'false'): nat = int(v == 'true')
                else: nat = int(v.rstrip('uU'), 0)
            except ValueError:
                continue
            checked += 1
            if ty != 'float' and ty.startswith('std::uint') and nat < 0: nat &= (1 << (8 * WIDTH[ty])) - 1
            if nat == exe: continue
            key = '%s|%s' % (rel, name)
            if key in ALLOW: used.add(key); continue
            bad += 1
            print('%s:%d %s [%06X] native %s exe %s' % (rel, line, name, va, nat, exe))
scalar_bad = bad

# Guest .data structures: every range the native code backs with its own bytes (an array named
# after its address, a map(0xADDR, ..., size) / map_const of a literal size, a {0xADDR, 0xSIZE}
# span) that holds non-zero .data bytes in the EXE must start from them: a load from the EXE image
# in the range (exe_image_bytes / OR2_EXE_COPY / the embedded ranges...), an array initializer
# equal to the EXE bytes, a mapped scalar the check above covers, or a reason in the allow file
# (`@ADDR+SIZE :: why`, lower-case hex).
DATA_LO, DATA_HI = 0x62f000, 0x990000
srcs = [p for p in glob.glob(os.path.join(R, 'src/**/*.*'), recursive=True)
        if p.endswith(('.cpp', '.hpp', '.inc')) and not re.search(r'_tr\.(cpp|inc)$', p)]
text = {os.path.relpath(p, R).replace('\\', '/'): open(p, errors='replace').read() for p in srcs}
ES = {'std::uint8_t': 1, 'std::int8_t': 1, 'char': 1, 'std::uint16_t': 2, 'std::int16_t': 2,
      'std::uint32_t': 4, 'std::int32_t': 4, 'float': 4, 'unsigned': 4}
consts = {}; carrays = {}
for t in text.values():
    for m in re.finditer(r'constexpr\s+[\w:]+\s+(\w+)\s*=\s*(0x[0-9a-fA-F]+|\d+)[uU]?\s*;', t): consts[m.group(1)] = int(m.group(2), 0)
    for m in re.finditer(r'constexpr\s+std::array<\s*([\w:]+)\s*,[^>]*>\s*(\w+)\s*\{\{?([^{}]*)\}?\}', t): carrays[m.group(2)] = (m.group(1), m.group(3))
def num(e):
    e = e.strip().rstrip('uU')
    try: return int(e, 0)
    except ValueError: pass
    if e in consts: return consts[e]
    mm = re.fullmatch(r'(\w+)\s*([-+*])\s*(\w+)', e)
    if mm:
        a, b = num(mm.group(1)), num(mm.group(3))
        if a is not None and b is not None: return {'-': a - b, '+': a + b, '*': a * b}[mm.group(2)]
    return None
def init_bytes(ty, body):
    out = b''
    for v in [x.strip() for x in body.split(',') if x.strip()]:
        try:
            if ty == 'float': out += struct.pack('<f', float(v.rstrip('fF')))
            else: out += (int(v.rstrip('uU'), 0) & ((1 << (8 * ES[ty])) - 1)).to_bytes(ES[ty], 'little')
        except (ValueError, KeyError): return None
    return out
def exe_bytes(a, s): return rd(a, s) or b'\0' * s
ranges = {}   # (addr, size) -> [where]
def add(a, s, where):
    if DATA_LO <= a < DATA_HI and s and 0 < s <= 0x400000: ranges.setdefault((a, s), []).append(where)
covered = set()
for rel, t in text.items():
    ln = lambda pos: '%s:%d' % (rel, t.count('\n', 0, pos) + 1)
    for m in re.finditer(r'std::array<\s*(std::u?int(?:8|16|32)_t|float|unsigned|char)\s*,\s*([^>]+)>\s*(\w*?_?([0-9a-f]{6}))\b\s*(\{\{?([^{}]*)\}?\})?', t):
        n = num(m.group(2))
        if n is None: continue
        a, s = int(m.group(4), 16), n * ES[m.group(1)]
        add(a, s, ln(m.start()) + ' ' + m.group(3))
        body = m.group(6)
        if body is not None and re.fullmatch(r'\s*\w+\s*', body) and body.strip() in carrays:
            ty2, body = carrays[body.strip()]
        ib = init_bytes(m.group(1), body) if body is not None else b''
        if ib is not None and ib and (ib + b'\0' * s)[:s] == exe_bytes(a, s): covered.add((a, s))
    for m in re.finditer(r'\bmap(?:_const)?\(\s*0x([0-9a-fA-F]{6})[uU]?\s*,([^;]*?),\s*(0x[0-9a-fA-F]+|\d+)[uU]?\s*\)', t):
        a, s = int(m.group(1), 16), int(m.group(3), 0)
        add(a, s, ln(m.start()) + ' map')
        f = re.search(r'&[\w.\->\[\]]*?_([0-9a-f]{6})\)?\s*$', m.group(2).strip())
        if f and int(f.group(1), 16) == a: covered.add((a, s))   # a named scalar: the field check covers it
    for m in re.finditer(r'\{0x([0-9a-fA-F]{6})[uU]?,\s*0x([0-9a-fA-F]+)[uU]?\}', t):
        add(int(m.group(1), 16), int(m.group(2), 16), ln(m.start()) + ' span')
loads = set()
for t in text.values():
    for m in re.finditer(r'(?:exe_image_bytes|pc_shader_data_u32|exe_word|exe_bytes|exe_u32|exe_f32|image_bytes|base\s*==)\s*\(?\s*0x([0-9a-fA-F]{6})', t): loads.add(int(m.group(1), 16))
    for m in re.finditer(r'OR2_EXE_(?:COPY|BIND)\(\s*\w+\s*,\s*0x([0-9a-fA-F]{6})', t): loads.add(int(m.group(1), 16))
    for m in re.finditer(r'\bExe([0-9a-fA-F]{6})', t): loads.add(int(m.group(1), 16))
data_bad = 0; data_checked = 0
for (a, s), where in sorted(ranges.items()):
    if not any(exe_bytes(a, s)): continue
    data_checked += 1
    if (a, s) in covered or any(a <= l < a + s for l in loads): continue
    key = '@%06x+%x' % (a, s)
    if key in ALLOW: used.add(key); continue
    data_bad += 1
    print('[%06X..%06X) non-zero in the EXE, zero in the port: %s (exe %s)' % (a, a + s, ' '.join(sorted(set(where)))[:240], exe_bytes(a, min(s, 16)).hex(' ')))
for k in sorted(set(ALLOW) - used): print('stale allow entry (now equal or gone):', k)
print('checked', checked, 'justified', len(used), 'unjustified', scalar_bad)
print('data ranges', len(ranges), 'with non-zero EXE bytes', data_checked, 'unjustified', data_bad)
if CHECK and (scalar_bad or data_bad):
    print('A native field or guest .data range named after a .data / .bss address starts with the EXE')
    print('boot value, or its reason goes in tools/decomp_boot_values_allow.txt (file|field :: why or')
    print('@addr+size :: why).')
    sys.exit(1)
