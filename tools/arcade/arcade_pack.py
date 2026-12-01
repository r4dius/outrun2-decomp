#!/usr/bin/env python3
# The arcade pack (tweak arcade_textures): the arcade textures that arcade_match.py found larger
# than the PC's, as <out>/textures/arcade/<pmt>/<HASH>_<W>x<H>.dds (the PC texture's name), in the
# PC's row order (DXT blocks flipped losslessly when the arcade stores rows the other way).
#   python arcade_pack.py [<arcade match folder> [<out folder>]] [--same]
# Reads arcade_verify.py's verified.csv (status ok only). --same also takes the same-size arcade textures that differ from the PC's (diff >= 1).
# The output is game data: never in the repository, a build or a release.
import csv, os, pickle, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from arcade_common import MATCH, PACK as OUT, PC3D, MAX_SCALE

HERE = os.path.dirname(os.path.abspath(__file__))
def flat(path):
    """A texture of one colour (luminance and alpha both flat): an arcade copy adds nothing."""
    import numpy as np
    from PIL import Image
    a = np.asarray(Image.open(path).convert('RGBA'), dtype=np.float32)
    return float((a[..., :3] @ np.array([0.299, 0.587, 0.114], dtype=np.float32)).std()) < 2.0 and float(a[..., 3].std()) < 2.0

def flip_block(b, fourcc, rows):
    """One 4x4 DXT block with its first `rows` pixel rows in reverse order."""
    b = bytearray(b)
    def rev(seq):
        return seq[:rows][::-1] + seq[rows:]
    colour = 0 if fourcc == b'DXT1' else 8
    idx = list(b[colour + 4:colour + 8]); b[colour + 4:colour + 8] = bytes(rev(idx))
    if fourcc == b'DXT3':
        pairs = [b[i * 2:i * 2 + 2] for i in range(4)]; b[0:8] = b''.join(rev(pairs))
    elif fourcc == b'DXT5':
        bits = int.from_bytes(b[2:8], 'little'); r = [(bits >> (12 * i)) & 0xfff for i in range(4)]
        r = rev(r); b[2:8] = sum(v << (12 * i) for i, v in enumerate(r)).to_bytes(6, 'little')
    return bytes(b)

def flip_dds(dds):
    h, w = struct.unpack_from('<II', dds, 12); levels = max(1, struct.unpack_from('<I', dds, 28)[0])
    fourcc = dds[84:88]; bs = 8 if fourcc == b'DXT1' else 16
    out, at = bytearray(dds[:128]), 128
    for _ in range(levels):
        bw, bh = max(1, (w + 3) // 4), max(1, (h + 3) // 4); n = bw * bh * bs
        lvl = dds[at:at + n]; at += n
        for by in reversed(range(bh)):
            for bx in range(bw):
                o = (by * bw + bx) * bs
                out += flip_block(lvl[o:o + bs], fourcc, min(4, h))
        w, h = max(1, w // 2), max(1, h // 2)
    return bytes(out)

if __name__ == '__main__':
    args = [a for i, a in enumerate(sys.argv[1:], 1) if not a.startswith('--') and sys.argv[i - 1] != '--table']
    same = '--same' in sys.argv
    match = args[0] if args else MATCH
    out = os.path.join(args[1] if len(args) > 1 else OUT, 'textures', 'arcade')
    keep = pickle.load(open(os.path.join(match, 'arcade.pkl'), 'rb'))
    import shutil
    shutil.rmtree(out, ignore_errors=True)   # no texture left from an earlier run
    n = total = 0
    table = []   # (hash, pc w, pc h, arcade stem, texture index, rows flipped): --table output
    too_large = []
    # arcade_accept.txt: hashes checked by eye and taken although arcade_verify.py doubted them
    accept = set()
    ap = os.path.join(HERE, 'arcade_accept.txt')
    if os.path.exists(ap):
        accept = {l.split('#')[0].strip().upper() for l in open(ap, encoding='utf-8')} - {''}
    # arcade_reject.txt: hashes the PC keeps although a larger arcade version was found (checked by eye)
    rp = os.path.join(HERE, 'arcade_reject.txt')
    reject = {l.split('#')[0].strip().upper().zfill(8) for l in open(rp, encoding='utf-8')} - {'00000000'} if os.path.exists(rp) else set()
    for r in csv.DictReader(open(os.path.join(match, 'verified.csv'), encoding='utf-8')):
        if r['hash'].upper().zfill(8) in reject:
            continue
        if r['status'] != 'ok' and r['hash'].upper() not in accept:
            continue                              # arcade_verify.py: doubtful match
        ok = r['verdict'] in ('larger', 'alpha') or (same and r['verdict'] == 'same' and float(r['diff']) >= 1.0)
        if not ok or r['hash'] not in keep:
            continue
        # flat colours: an arcade copy adds nothing
        if r['hash'].upper() not in accept and flat(os.path.join(PC3D, 'dump', r['pmt'], '%s_%sx%s.dds' % (r['hash'], r['w'], r['h']))):
            continue
        k = keep[r['hash']]; dds = flip_dds(k['dds']) if k['flip'] else k['dds']
        table.append((r['hash'], int(r['w']), int(r['h']), r['arcade_file'], int(r['arcade_index']), bool(k['flip']), 0))
        d = os.path.join(out, r['pmt']); os.makedirs(d, exist_ok=True)
        open(os.path.join(d, '%s_%sx%s.dds' % (r['hash'], r['w'], r['h'])), 'wb').write(dds)
        n += 1; total += len(dds)
    # the "big" candidates (more than MAX_SCALE times the PC's texels): taken when the hash is in
    # arcade_accept.txt, else listed in <match>/too_large.csv to check by eye
    for r in csv.DictReader(open(os.path.join(match, 'verified.csv'), encoding='utf-8')):
        b = keep.get(r['hash'] + '_big')
        if not b or r['hash'].upper().zfill(8) in reject:
            continue
        if r['hash'].upper() not in accept:
            too_large.append(r); continue
        table[:] = [t for t in table if t[0] != r['hash']]
        dds = flip_dds(b['dds']) if b['flip'] else b['dds']
        table.append((r['hash'], int(r['w']), int(r['h']), b['file'], int(b['index']), bool(b['flip']), 0))
        d = os.path.join(out, r['pmt']); os.makedirs(d, exist_ok=True)
        open(os.path.join(d, '%s_%sx%s.dds' % (r['hash'], r['w'], r['h'])), 'wb').write(dds)
        n += 1; total += len(dds)
    # arcade_extra.txt: an arcade texture of another file, chosen by eye; its row order is the one
    # that correlates with the PC texture (the arcade normally stores rows like the PC)
    ep = os.path.join(HERE, 'arcade_extra.txt')
    if os.path.exists(ep):
        import io
        import numpy as np
        from PIL import Image
        sys.path.insert(0, HERE)
        from arcade_common import arcade_textures, dxt_rgba, quad_dds, DATA, MATCH, PC3D
        pc3d = PC3D
        index = {r['hash']: r for r in csv.DictReader(open(os.path.join(pc3d, 'index.csv'), encoding='utf-8'))}
        def lum(im, size):
            a = np.asarray(im.convert('RGBA').resize(size, Image.BOX), dtype=np.float32)
            v = (a[..., :3] * (a[..., 3:4] / 255.0)) @ np.array([0.299, 0.587, 0.114], dtype=np.float32); return v - v.mean()
        for line in open(ep, encoding='utf-8'):
            f = line.split('#')[0].split()
            if len(f) not in (3, 4):
                continue
            hsh, stem, k = f[0].upper(), f[1], int(f[2]); r = index[hsh]
            quad = len(f) == 4 and f[3] == 'quad'   # the arcade texture is the top-left quarter
            if any(t[0].upper() == hsh for t in table):
                continue                          # already replaced from its own model / stage file
            dds = next(d for i, w, h, fmt, d in arcade_textures(os.path.join(DATA, stem + '_xmt.gz')) if i == k)
            pc = Image.open(os.path.join(pc3d, 'dump', r['pmt'], '%s_%sx%s.dds' % (hsh, r['width'], r['height'])))
            if quad:   # rows kept as stored (like the PC's), the whole picture made in RGBA
                flip = False
                w0 = struct.unpack_from('<I', dds, 16)[0]
                dds = quad_dds(dxt_rgba(dds[128:], dds[84:88], w0, w0), w0)
            else:
                a, b = lum(pc, pc.size), lum(Image.open(io.BytesIO(dds)), pc.size)
                flip = float((a * b[::-1]).sum()) > float((a * b).sum())
                if flip:
                    dds = flip_dds(dds)
            table.append((hsh, int(r['width']), int(r['height']), stem, k, flip, 1 if quad else 0))
            d = os.path.join(out, r['pmt']); os.makedirs(d, exist_ok=True)
            open(os.path.join(d, '%s_%sx%s.dds' % (hsh, r['width'], r['height'])), 'wb').write(dds)
            n += 1; total += len(dds)
    with open(os.path.join(match, 'too_large.csv'), 'w', newline='\n', encoding='utf-8') as o:
        wr = csv.writer(o, lineterminator='\n'); wr.writerow(['hash', 'pmt', 'w', 'h', 'big_file', 'big_index', 'big_w', 'big_h', 'automatic_pick'])
        for r in too_large:
            wr.writerow([r['hash'], r['pmt'], r['w'], r['h'], r['big_file'], r['big_index'], r['big_w'], r['big_h'],
                         '%s#%s %sx%s' % (r['arcade_file'], r['arcade_index'], r['aw'], r['ah']) if r['verdict'] == 'larger' else 'none'])
    print(len(too_large), 'more than %dx the PC texels, left for arcade_accept.txt (too_large.csv)' % MAX_SCALE)
    print(n, 'arcade textures,', total // 1024, 'KiB ->', out)
    # --table <file>: the C++ table the game reads the arcade files with (texture_packs.cpp); no
    # Sega bytes in it, only the PC hashes / sizes and where the arcade keeps each picture
    if '--table' in sys.argv:
        path = sys.argv[sys.argv.index('--table') + 1]
        with open(path, 'w', newline='\n', encoding='utf-8') as o:
            o.write('// Arcade textures (tweak arcade_textures): PC texture XXH32, its size, the OutRun 2 SP SDX\n')
            o.write('// (Lindbergh) file <stem>_xmt.gz and texture index that replaces it, and whether its rows are\n')
            o.write('// stored the other way up, and a transform (1: a quarter of the picture). Only arcade pictures larger than the PC\'s. Sorted by hash. Generated by tools/arcade/make_arcade.py --table.\n')
            last = {(t[0], t[1], t[2]): t for t in table}   # arcade_extra.txt comes last: it wins, as in the pack
            for h, w, hh, stem, k, flip, tr in sorted(last.values(), key=lambda t: (int(t[0], 16), t[1], t[2])):
                o.write('{0x%08Xu,%d,%d,"%s",%d,%s,%d},\n' % (int(h, 16), w, hh, stem, k, 'true' if flip else 'false', tr))
        print(len(last), 'table entries ->', path)
