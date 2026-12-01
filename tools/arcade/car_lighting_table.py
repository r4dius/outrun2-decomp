#!/usr/bin/env python3
# The arcade's car lighting as a table built into the game (src/enhancements/car_lighting_table.inc), so
# CAR LIGHTING Arcade works on the PC cars without the player's arcade data. Per PC car file, the
# difference between the PC file and arcade_model.py pc_lighting's result: per object with a change, its
# arcade colours appended after the PC's and its materials' arcade records (system offset, 0x58 bytes).
# arcade_models.cpp car_lighting_builtin rebuilds pc_lighting's file from the PC file and this table; each
# file is checked here byte for byte against pc_lighting before it is written. The table holds the
# PC file's size and CRC-32: another PC file (a modded game) keeps its own lighting.
#   python car_lighting_table.py [<out .inc>]          # OR2_PC_GAME, OR2_ARCADE_DATA set
import os, struct, sys, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arcade_common import GAME, DATA, need
from arcade_model import convert, pc_lighting
from arcade_model_table import load_table

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', '..', 'src', 'enhancements', 'car_lighting_table.inc')
u32 = lambda b, o: struct.unpack_from('<I', b, o)[0]

def diff(pc, out):
    """The table blob of PC file `pc` (inflated) and pc_lighting's `out`: u32 objects, then per object
    u32 index, u32 added colours, the colours (0x48 each), u32 materials, per material u32 system offset
    and the 0x58-byte arcade record."""
    pobj, _, psz, _ = struct.unpack_from('<4I', pc, 0)
    _, _, osz, ovz = struct.unpack_from('<4I', out, 0)
    ps, os_, ov = pc[16:16 + psz], out[16:16 + osz], out[16 + osz:16 + osz + ovz]
    if ov[-4:] != b'OR2L':
        raise ValueError('no OR2L table')
    count, start = struct.unpack_from('<2I', ov, len(ov) - 12)
    lights = [(u32(ov, start + k * 0xB4), ov[start + k * 0xB4 + 4:start + k * 0xB4 + 0x5C]) for k in range(count)]
    objects = []
    for i in range(pobj):
        po = 0x18 + i * 0x3C
        pinfo, pmats = u32(ps, po + 0x18), u32(ps, po + 0x34)
        pm, pn = u32(ps, pinfo + 0x2C), u32(ps, pinfo + 0x30)
        mats = [(at, rec) for at, rec in lights if pmats <= at < pmats + pm * 0x58]
        if not mats:
            continue
        added = b''
        on = u32(os_, pinfo + 0x30)
        if on != pn:
            now = u32(os_, po + 0x38)
            added = os_[now + pn * 0x48:now + on * 0x48]
        objects.append((i, added, mats))
    if sum(len(m) for _, _, m in objects) != count:
        raise ValueError('a material outside its object')
    b = struct.pack('<I', len(objects))
    for i, added, mats in objects:
        b += struct.pack('<2I', i, len(added) // 0x48) + added + struct.pack('<I', len(mats))
        for at, rec in mats:
            b += struct.pack('<I', at) + rec
    return b

def apply(pc, t):
    """arcade_models.cpp car_lighting_builtin: pc_lighting's file from the PC file and its table blob."""
    _, _, psz, pvz = struct.unpack_from('<4I', pc, 0)
    sysb, vid = bytearray(pc[16:16 + psz]), bytearray(pc[16 + psz:16 + psz + pvz])
    o = 4; lights = []
    for _ in range(u32(t, 0)):
        i, na = struct.unpack_from('<2I', t, o); o += 8
        added = t[o:o + na * 0x48]; o += na * 0x48
        nm = u32(t, o); o += 4
        po = 0x18 + i * 0x3C
        pinfo, pcols = u32(sysb, po + 0x18), u32(sysb, po + 0x38)
        pn = u32(sysb, pinfo + 0x30)
        mats = []
        for _ in range(nm):
            at = u32(t, o); mats.append((at, t[o + 4:o + 0x5C], bytes(sysb[at:at + 0x58]))); o += 0x5C
        if na:
            while len(sysb) % 16:
                sysb.append(0)
            now = len(sysb)
            sysb += sysb[pcols:pcols + pn * 0x48] + added
            struct.pack_into('<I', sysb, po + 0x38, now); struct.pack_into('<I', sysb, pinfo + 0x30, pn + na)
        lights += mats
    while len(sysb) % 16:
        sysb.append(0)
    while len(vid) % 4:
        vid.append(0)
    start = len(vid)
    for at, arc, pcr in lights:
        vid += struct.pack('<I', at) + arc + pcr
    vid += struct.pack('<2I', len(lights), start) + b'OR2L'
    return bytes(pc[:8]) + struct.pack('<2I', len(sysb), len(vid)) + bytes(sysb) + bytes(vid)

if __name__ == '__main__':
    need('OR2_PC_GAME', 'OR2_ARCADE_DATA')
    out = sys.argv[1] if len(sys.argv) > 1 else OUT
    have = {f.lower() for f in os.listdir(DATA)}
    table = load_table()
    files = []
    for root, _, names in os.walk(GAME):
        for f in sorted(names):
            low = f.lower()
            rel = os.path.relpath(os.path.join(root, f), GAME).replace(os.sep, '/').lower()
            if not (rel.startswith('cars/') and low.endswith('_pmt.sz')) or rel not in table or low[:-7] + '_xmt.gz' not in have:
                continue
            e, stem = table[rel], low[:-7]
            pc = zlib.decompress(open(os.path.join(root, f), 'rb').read())
            if e[0] == 'merge':
                conv = convert(stem, None, pc, e[1], e[2], lighting=True)
            elif e[1]:
                conv = convert(stem, e[1], pc_order=pc, lighting=True, pc_objects=e[2])
            else:
                conv = convert(stem, e[1])
            lit = pc_lighting(pc, conv)
            if lit is None:
                print('same', rel); continue
            blob = diff(pc, lit)
            if apply(pc, blob) != lit:
                sys.exit('FAIL %s: the table does not rebuild pc_lighting' % rel)
            files.append((rel, len(pc), zlib.crc32(pc) & 0xFFFFFFFF, blob))
            print('ok  ', rel, len(blob), 'bytes')
    if not files:
        sys.exit('no car file: nothing written')
    lines = ['// Generated by tools/arcade/car_lighting_table.py (from the PC game and the arcade data): the arcade\'s',
             '// car lighting per PC car file (arcade_models.cpp car_lighting_builtin). Do not edit.']
    for k, (_, _, _, blob) in enumerate(files):
        lines.append('static const std::uint8_t CarLighting%d[]{' % k)
        for s in range(0, len(blob), 32):
            lines.append('    ' + ','.join('0x%02x' % c for c in blob[s:s + 32]) + ',')
        lines.append('};')
    lines.append('static const CarLightingFile CarLightingFiles[]{')
    for k, (rel, size, crc, blob) in enumerate(files):
        lines.append('    {"%s",%du,0x%08xu,CarLighting%d,sizeof CarLighting%d},' % (rel, size, crc, k, k))
    lines.append('};')
    open(out, 'w', newline='\n').write('\n'.join(lines) + '\n')
    print(len(files), 'car files,', sum(len(b) for *_, b in files), 'bytes ->', out)
