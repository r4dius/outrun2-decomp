#!/usr/bin/env python3
"""Find which EXE functions come unchanged from a static library (.lib).

Every code section of every library member becomes a byte pattern with its
relocation fields as wildcards. A hit is only accepted when the symbols it
defines and references agree with the addresses already established by other
hits (large unique hits seed the table), so short look-alike stubs cannot be
mistaken for one another. Writes matching/lib_matches.csv
(va,size,library,member,symbol).
"""
import argparse, os, re, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import mtool  # noqa: E402


def ar_members(path):
    with open(path, 'rb') as f:
        d = f.read()
    assert d[:8] == b'!<arch>\n'
    p = 8
    longnames = b''
    while p + 60 <= len(d):
        hdr = d[p:p + 60]
        name = hdr[:16].decode('latin1').strip()
        size = int(hdr[48:58].decode().strip())
        body = d[p + 60:p + 60 + size]
        if name == '//':
            longnames = body
        elif name.startswith('/') and name[1:].isdigit():
            off = int(name[1:])
            end = longnames.find(b'\0', off)
            name = longnames[off:end if end >= 0 else None].decode('latin1')
            yield name, body
        elif name not in ('/', '//'):
            yield name.rstrip('/'), body
        p += 60 + size + (size & 1)


def coff_sections(obj):
    """[(section name, bytes, [(offset, type, symbol)], [(offset, defined symbol)])] for code sections."""
    if len(obj) < 20:
        return []
    mach, nsec, _, symptr, nsym, optsz, _ = struct.unpack_from('<HHIIIHH', obj, 0)
    if mach != 0x14c:
        return []
    strtab_off = symptr + nsym * 18

    def sname(raw):
        if raw[:4] == b'\0\0\0\0':
            off = struct.unpack_from('<I', raw, 4)[0]
            e = obj.index(b'\0', strtab_off + off)
            return obj[strtab_off + off:e].decode('latin1')
        return raw.rstrip(b'\0').decode('latin1')
    names = {}
    defs = {}
    k = 0
    while k < nsym:
        raw = obj[symptr + 18 * k:symptr + 18 * k + 18]
        val, secno, typ, cls, naux = struct.unpack_from('<IhHBB', raw, 8)
        n = sname(raw[:8])
        names[k] = n if cls == 2 else None   # only external symbols are checkable
        if 0 < secno <= nsec and cls in (2, 3) and typ == 0x20:
            defs.setdefault(secno - 1, []).append((val, n))
        k += 1 + naux
    out = []
    sh = 20 + optsz
    for i in range(nsec):
        raw = obj[sh:sh + 40]
        size, rawptr, relptr, _, nrel, _, ch = struct.unpack_from('<IIIIHHI', raw, 16)
        sh += 40
        if not (ch & 0x20) or not rawptr:
            continue
        rel = []
        for r in range(nrel):
            va, si, typ = struct.unpack_from('<IIH', obj, relptr + 10 * r)
            if typ in (6, 7, 0x14):  # DIR32, DIR32NB, REL32
                rel.append((va, typ, names.get(si)))
        out.append((raw[:8].rstrip(b'\0').decode('latin1'), obj[rawptr:rawptr + size], rel,
                    sorted(defs.get(i, []))))
    return out


def pattern(data, rel):
    mask = bytearray(len(data))
    for o, _, _ in rel:
        for k in range(o, min(o + 4, len(data))):
            mask[k] = 1
    parts = []
    for i, b in enumerate(data):
        parts.append(b'.' if mask[i] else re.escape(bytes([b])))
    return re.compile(b''.join(parts), re.DOTALL)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('libs', nargs='+')
    ap.add_argument('--lo', type=lambda x: int(x, 16), default=0x401000)
    ap.add_argument('--hi', type=lambda x: int(x, 16), default=0x596000)
    ap.add_argument('--skip-regions', default='game,demonware')
    ap.add_argument('--out', default=os.path.join(mtool.MDIR, 'lib_matches.csv'))
    a = ap.parse_args()
    exe = mtool.PE(mtool.cfg('exe', 'OR2_EXE'))
    funcs = mtool.load_functions()
    starts = sorted(funcs)
    text = exe.read(a.lo, a.hi - a.lo)
    skip = a.skip_regions.split(',')
    cands = []
    for lib in a.libs:
        for member, body in ar_members(lib):
            for sec, data, rel, defs in coff_sections(body):
                if len(data) < 5:
                    continue
                hits = [a.lo + m.start() for m in pattern(data, rel).finditer(text)]
                hits = [h for h in hits if h in funcs and funcs[h][1] not in skip]
                for h in hits:
                    cands.append({'va': h, 'data': data, 'rel': rel, 'defs': defs, 'unique': len(hits) == 1,
                                  'lib': os.path.basename(lib), 'member': member.split('\\')[-1], 'sec': sec})

    def facts(c):
        out = [(n, c['va'] + o) for o, n in c['defs']]
        for o, typ, n in c['rel']:
            if n is None:
                continue
            v = struct.unpack_from('<I', exe.read(c['va'] + o, 4))[0]
            if typ == 0x14:
                v = (c['va'] + o + 4 + v) & 0xffffffff
            out.append((n, v))
        return out

    known = {}
    accepted = []
    pending = list(cands)
    changed = True
    first = True
    while changed:
        changed = False
        rest = []
        for c in pending:
            fs = facts(c)
            conflict = any(n in known and known[n] != v for n, v in fs)
            verified = any(n in known and known[n] == v for n, v in fs)
            strong = c['unique'] and len(c['data']) >= 32
            if conflict:
                continue
            if strong or (not first and (verified or (c['unique'] and not c['rel']))):
                accepted.append(c)
                for n, v in fs:
                    known.setdefault(n, v)
                changed = True
            else:
                rest.append(c)
        pending = rest
        if first:
            first = False
            changed = True
    found = {}
    for c in accepted:
        va, end = c['va'], c['va'] + len(c['data'])
        i = starts.index(va)
        while i < len(starts) and starts[i] < end:
            f = starts[i]
            if f + funcs[f][0] <= end and f not in found:
                sym = [s for o, s in c['defs'] if o == f - va]
                found[f] = (funcs[f][0], c['lib'], c['member'], sym[0] if sym else c['sec'])
            i += 1
    with open(a.out, 'w', newline='\n') as f:
        f.write('va,size,library,member,symbol\n')
        for va in sorted(found):
            s, l, mem, sym = found[va]
            f.write('%06x,%d,%s,%s,%s\n' % (va, s, l, mem, sym))
    by = {}
    for va, (s, l, mem, sym) in found.items():
        e = by.setdefault((l, funcs[va][1]), [0, 0])
        e[0] += 1
        e[1] += s
    for k in sorted(by):
        print('%-16s %-10s %5d functions %8d bytes' % (k[0], k[1], by[k][0], by[k][1]))
    print('%d library symbols located' % len(known))


if __name__ == '__main__':
    main()
