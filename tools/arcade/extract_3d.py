#!/usr/bin/env python3
# The PC game's 3D textures (every *_pmt.sz: stages, cars, characters, objects), read-only from the
# install, for HD remakes and to compare with the arcade textures (arcade_match.py):
#   python extract_3d.py [<game folder> [<out folder>]]
# Writes (default: $OR2_ARCADE_WORK/pc3d; game data, keep it out of the repository):
#   dump/<pmt stem>/<HASH>_<W>x<H>.dds   the texture as the game loads it (OutRun2006Tweaks' scene names)
#   png/<pmt stem>/<same name>.png       upright (the DDS rows are stored bottom-up; cube maps: first face)
#   index.csv                            pmt file, folder, hash, size, format, mips, cube, other pmts with it
# PMT (pc_pmt_loader.cpp): u32 ?, ?, system size, video size, then the sections. System: +4 object
# count (0x3C-byte objects from +0x18), +8 texture count; after the objects a handle table
# (count * 4 + 4) then 0x14-byte records from +0xC: +4 offset in the video section, +0x10 size; the
# DDS file is size + 0x80 bytes there.
import csv, io, os, struct, sys, zlib
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arcade_common import xxh32, GAME, PC3D as OUT, need


def pmt_textures(d):
    sysz, vidz = struct.unpack_from('<II', d, 8)
    s = d[16:16 + sysz]; v = d[16 + sysz:16 + sysz + vidz]
    objects, count = struct.unpack_from('<II', s, 4)
    records = 0x18 + objects * 0x3c + count * 4 + 4 + 0xc
    out = []
    for k in range(count):
        r = records + k * 0x14
        src, size = struct.unpack_from('<I', s, r + 4)[0], struct.unpack_from('<I', s, r + 0x10)[0]
        dds = v[src:src + size + 0x80]
        out.append(dds if dds[:4] == b'DDS ' else None)
    return out

if __name__ == '__main__':
    if len(sys.argv) < 2:
        need('OR2_PC_GAME')
    game = sys.argv[1] if len(sys.argv) > 1 else GAME
    out = sys.argv[2] if len(sys.argv) > 2 else OUT
    rows, where = [], {}
    for root, _, files in os.walk(game):
        for f in sorted(files):
            if '_pmt' not in f.lower() or not f.lower().endswith('.sz'):
                continue
            stem = f[:-3]; rel = os.path.relpath(root, game).replace('\\', '/')
            try:
                texs = pmt_textures(zlib.decompress(open(os.path.join(root, f), 'rb').read()))
            except Exception as e:
                print('skip', rel, f, e); continue
            n = 0
            for dds in texs:
                if not dds:
                    continue
                h, w = struct.unpack_from('<II', dds, 12)
                mips = struct.unpack_from('<I', dds, 28)[0]
                flags = struct.unpack_from('<I', dds, 80)[0]
                fmt = dds[84:88].decode('latin1') if flags & 4 else 'RGB%d' % struct.unpack_from('<I', dds, 88)[0]
                cube = struct.unpack_from('<I', dds, 112)[0] != 0
                hsh = xxh32(dds); name = '%X_%dx%d' % (hsh, w, h)
                where.setdefault(hsh, []).append(stem)
                for sub in ('dump', 'png'):
                    os.makedirs(os.path.join(out, sub, stem), exist_ok=True)
                p = os.path.join(out, 'dump', stem, name + '.dds')
                if not os.path.exists(p):
                    open(p, 'wb').write(dds)
                    try:
                        Image.open(io.BytesIO(dds)).convert('RGBA').transpose(Image.FLIP_TOP_BOTTOM).save(os.path.join(out, 'png', stem, name + '.png'))
                    except Exception as e:
                        print('png', stem, name, e)
                rows.append([stem, rel, '%X' % hsh, w, h, fmt, mips, 'cube' if cube else '']); n += 1
            print(rel, stem, n)
    with open(os.path.join(out, 'index.csv'), 'w', newline='\n', encoding='utf-8') as o:
        wr = csv.writer(o, lineterminator='\n')
        wr.writerow(['pmt', 'folder', 'hash', 'width', 'height', 'format', 'mips', 'cube', 'also_in'])
        for r in rows:
            wr.writerow(r + [' '.join(sorted(set(where[int(r[2], 16)]) - {r[0]}))])
    with open(os.path.join(out, 'README.txt'), 'w', newline='\n', encoding='utf-8') as o:
        o.write('pc3d: 3D textures of %s (*_pmt.sz). %d textures, %d distinct.\n' % (game, len(rows), len(where)))
        o.write('Made by tools/arcade/extract_3d.py. Sega data: local use only.\n')
        o.write('dump/<pmt>/<HASH>_<W>x<H>.dds: the names a 3D texture pack uses; png/: the same.\n')
    print(len(rows), 'textures,', len(where), 'distinct ->', out)
