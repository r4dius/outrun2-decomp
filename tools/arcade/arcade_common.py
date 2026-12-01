#!/usr/bin/env python3
# Arcade textures tools (tweak arcade_textures, src/enhancements/texture_packs.cpp): shared paths and
# readers. Everything they read and write is the user's own game data, kept out of the repository:
#   OR2_PC_GAME      the PC game folder (OutRun 2006: Coast 2 Coast, its *_pmt.sz files)
#   OR2_ARCADE_DATA  the OutRun 2 SP SDX (Lindbergh) data folder: or2g/disk0/Jennifer/data (*_xmt.gz)
#   OR2_ARCADE_WORK  where the extracts, the match tables and the DDS pack go (default ./arcade-work)
import os, re, struct, zlib

GAME = os.environ.get('OR2_PC_GAME', '')
DATA = os.environ.get('OR2_ARCADE_DATA', '')
WORK = os.path.abspath(os.environ.get('OR2_ARCADE_WORK', 'arcade-work'))
PC3D = os.path.join(WORK, 'pc3d')          # extract_3d.py: the PC 3D textures (dump/, png/, index.csv)
# OR2_ARCADE_FAR: how distant scenery (ENV files, skies) is matched. "sharp" (default): like the rest,
# the largest copy of the picture (often the arcade's course copy); "arcade": the arcade's own distant
# copy first, as the cabinet shows it (mostly the PC's size). Each mode has its own outputs.
FAR = os.environ.get('OR2_ARCADE_FAR', 'sharp')
_sfx = '' if FAR == 'sharp' else '-far'
MATCH = os.path.join(WORK, 'arcade' + _sfx)       # arcade_match.py ... arcade_alpha.py: match.csv, verified.csv, arcade.pkl
PACK = os.path.join(WORK, 'arcade-pack' + _sfx)   # arcade_pack.py: textures/arcade/<pmt>/<HASH>_<W>x<H>.dds

P1, P2, P3, P4, P5, M = 2654435761, 2246822519, 3266489917, 668265263, 374761393, 0xFFFFFFFF
def rotl(x, r):
    return ((x << r) | (x >> (32 - r))) & M

def xxh32(data, seed=0):
    """XXH32 as OutRun2006Tweaks and texture_packs.cpp name textures by (seed 0)."""
    n = len(data); i = 0
    if n >= 16:
        v = [(seed + P1 + P2) & M, (seed + P2) & M, seed & M, (seed - P1) & M]
        words = struct.unpack_from('<%dI' % (((n - 16) // 16 + 1) * 4), data, 0)
        for k in range(0, len(words), 4):
            for j in range(4):
                v[j] = (rotl((v[j] + words[k + j] * P2) & M, 13) * P1) & M
        i = len(words) * 4
        h = (rotl(v[0], 1) + rotl(v[1], 7) + rotl(v[2], 12) + rotl(v[3], 18)) & M
    else:
        h = (seed + P5) & M
    h = (h + n) & M
    while i + 4 <= n:
        h = (rotl((h + struct.unpack_from('<I', data, i)[0] * P3) & M, 17) * P4) & M; i += 4
    while i < n:
        h = (rotl((h + data[i] * P5) & M, 11) * P1) & M; i += 1
    h ^= h >> 15; h = (h * P2) & M; h ^= h >> 13; h = (h * P3) & M; h ^= h >> 16
    return h

def members(b):
    """The gzip members of a Lindbergh *_xmt.gz (a short header, then mdl.bin, tex.bin ...): name -> bytes."""
    out = {}
    i = b.find(b'\x1f\x8b\x08')
    while i >= 0:
        flags = b[i + 3]; j = i + 10; name = b''
        if flags & 4:
            j += 2 + struct.unpack_from('<H', b, j)[0]
        if flags & 8:
            k = b.index(b'\0', j); name = b[j:k]; j = k + 1
        d = zlib.decompressobj(-15); data = d.decompress(b[j:])
        out[name.decode('latin1')] = data
        i = b.find(b'\x1f\x8b\x08', j + len(b[j:]) - len(d.unused_data) + 8)
    return out

FOURCC = {0x0c: b'DXT1', 0x0e: b'DXT3', 0x0f: b'DXT5'}

def level_size(f, w, h):
    return max(1, (w + 3) // 4) * max(1, (h + 3) // 4) * (8 if f == 0x0c else 16)

def arcade_textures(path):
    """(index, w, h, fourcc, dds with its mip chain) of each texture of one *_xmt.gz; dds None when
    not DXT. tex.bin: u32 0, count, 0x20, then an Xbox XPR0 bundle at +0x20 (+8 header size; 0x14-byte
    records from +0xC: +4 data offset, +0xC format dword: bits 8..15 format, 16..19 levels, 20..27
    log2 size; bit 2: a cube map, six faces one after the other, each with its mip chain, every face
    starting on 128 bytes). DXT data is linear; rows are stored bottom-up as in the PC's DDS files."""
    tex = members(open(path, 'rb').read()).get('tex.bin')
    if not tex or tex[0x20:0x24] != b'XPR0':
        return
    n = struct.unpack_from('<I', tex, 4)[0]
    base = 0x20 + struct.unpack_from('<I', tex, 0x28)[0]
    for k in range(n):
        r = 0x2c + k * 0x14
        off, fmt = struct.unpack_from('<I', tex, r + 4)[0], struct.unpack_from('<I', tex, r + 0xc)[0]
        f = (fmt >> 8) & 0xff; levels = max(1, (fmt >> 16) & 15)
        w = 1 << ((fmt >> 20) & 15); h = 1 << ((fmt >> 24) & 15)
        if f not in FOURCC:
            yield k, w, h, 'fmt%02x' % f, None; continue
        size, lw, lh, top = 0, w, h, level_size(f, w, h)
        for _ in range(levels):
            size += level_size(f, lw, lh); lw = max(1, lw // 2); lh = max(1, lh // 2)
        cube = bool(fmt & 4)
        hdr = bytearray(128)
        struct.pack_into('<4sIIIIIII', hdr, 0, b'DDS ', 124, 0x2100f if levels > 1 else 0x81007, h, w, top, 0, levels)
        struct.pack_into('<II4s', hdr, 76, 32, 4, FOURCC[f])
        struct.pack_into('<I', hdr, 108, (0x401008 if levels > 1 else 0x1000) | (8 if cube else 0))
        if cube:
            struct.pack_into('<I', hdr, 112, 0xFE00)   # DDSCAPS2_CUBEMAP and its six faces
            stride = (size + 127) & ~127
            data = b''.join(tex[base + off + n * stride:base + off + n * stride + size] for n in range(6))
        else:
            data = tex[base + off:base + off + size]
        yield k, w, h, FOURCC[f].decode(), bytes(hdr) + data

def arcade_name(pc_stem):
    """The arcade *_xmt.gz stem of a PC *_pmt file (reverse / variant courses use the forward file)."""
    s = pc_stem.lower()[:-4]
    s = s.replace('obj_cors_obj', 'obj_course_obj').replace('obj_course_obj_sk_', 'obj_course_obj_sky_')
    s = re.sub(r'_(r|t|br|bt)$', '', s)
    return s.replace('360sp', '360s')

def need(*names):
    """Exit with a message when a needed folder variable is unset."""
    for n in names:
        if not os.environ.get(n):
            raise SystemExit('%s is not set (see tools/arcade/README.md)' % n)

def dxt_rgba(b, fourcc, w, h):
    """RGBA texels of one DXT level (rows as stored), the same arithmetic as texture_packs.cpp."""
    out = bytearray(w * h * 4); bs = 8 if fourcc == b'DXT1' else 16; at = 0
    for by in range(max(1, (h + 3) // 4)):
        for bx in range(max(1, (w + 3) // 4)):
            blk = b[at:at + bs]; at += bs
            c = blk if fourcc == b'DXT1' else blk[8:]
            c0, c1 = c[0] | c[1] << 8, c[2] | c[3] << 8
            p = [[0, 0, 0, 0] for _ in range(4)]
            for k, v in enumerate((c0, c1)):
                r, g, bl = (v >> 11) & 31, (v >> 5) & 63, v & 31
                p[k] = [r << 3 | r >> 2, g << 2 | g >> 4, bl << 3 | bl >> 2, 255]
            if fourcc != b'DXT1' or c0 > c1:
                p[2] = [(2 * p[0][k] + p[1][k]) // 3 for k in range(3)] + [255]
                p[3] = [(p[0][k] + 2 * p[1][k]) // 3 for k in range(3)] + [255]
            else:
                p[2] = [(p[0][k] + p[1][k]) // 2 for k in range(3)] + [255]; p[3] = [0, 0, 0, 0]
            bits = struct.unpack_from('<I', c, 4)[0]
            if fourcc == b'DXT5':
                a = [blk[0], blk[1]] + [0] * 6
                if a[0] > a[1]:
                    for k in range(1, 7): a[k + 1] = ((7 - k) * a[0] + k * a[1]) // 7
                else:
                    for k in range(1, 5): a[k + 1] = ((5 - k) * a[0] + k * a[1]) // 5
                    a[6], a[7] = 0, 255
                abits = int.from_bytes(blk[2:8], 'little')
            for i in range(16):
                x, y = bx * 4 + (i & 3), by * 4 + (i >> 2)
                if x >= w or y >= h:
                    continue
                o = (y * w + x) * 4; px = list(p[(bits >> (2 * i)) & 3])
                if fourcc == b'DXT3':
                    px[3] = ((blk[i // 2] >> ((i & 1) * 4)) & 15) * 17
                elif fourcc == b'DXT5':
                    px[3] = a[(abits >> (3 * i)) & 7]
                out[o:o + 4] = bytes(px)
    return bytes(out)

def quad_dds(q, n):
    """The whole picture from its quarter (rows as stored, the centre in its last texel): the quarter
    turned a quarter, a half and three quarters around the centre; an A8R8G8B8 DDS, one level."""
    m = 2 * n; hdr = bytearray(128)
    struct.pack_into('<4sIIIIIII', hdr, 0, b'DDS ', 124, 0x100f, m, m, m * 4, 0, 1)
    struct.pack_into('<IIIIIIII', hdr, 76, 32, 0x41, 0, 32, 0xff0000, 0xff00, 0xff, 0xff000000)
    struct.pack_into('<I', hdr, 108, 0x1000)
    px = bytearray(m * m * 4)
    for Y in range(m):
        for X in range(m):
            x, y = X % n, Y % n
            if X < n and Y < n: sx, sy = x, y
            elif Y < n: sx, sy = y, n - 1 - x
            elif X >= n: sx, sy = n - 1 - x, n - 1 - y
            else: sx, sy = n - 1 - y, x
            c = (sy * n + sx) * 4; o = (Y * m + X) * 4
            px[o:o + 4] = bytes((q[c + 2], q[c + 1], q[c], q[c + 3]))
    return bytes(hdr) + bytes(px)

def similarity(a, b):
    """How much two RGBA pictures (numpy float arrays of one size, straight alpha) are the same
    picture: the correlation of their premultiplied luminance and that of their alpha, the lower of
    the two that vary. A picture whose luminance (or alpha) is flat only matches another flat one
    there; two pictures whose visible colours differ in hue are not the same. 1 = the same, below
    0.85 = another picture. Shadows and other alpha-only textures are judged by their alpha's shape,
    0.1 lower (soft blobs correlate easily)."""
    import numpy as np
    w = np.array([0.299, 0.587, 0.114], dtype=np.float32)
    # the colour where both are visible: grass dust and exhaust smoke share a shape, not a colour
    seen = (a[..., 3] > 32) & (b[..., 3] > 32)
    if seen.sum() >= 4:
        ca, cb = a[..., :3][seen].mean(0), b[..., :3][seen].mean(0)
        if float(np.abs((ca - ca.mean()) - (cb - cb.mean())).max()) > 16.0:   # hue / saturation apart
            return 0.0
    out = []
    for f in (lambda x: (x[..., :3] * (x[..., 3:4] / 255.0)) @ w, lambda x: x[..., 3]):
        x, y = f(a), f(b); x = x - x.mean(); y = y - y.mean()
        fx, fy = float(x.std()) < 2.0, float(y.std()) < 2.0
        if fx and fy:
            continue
        if fx or fy:
            return 0.0
        out.append(float((x * y).sum() / np.sqrt((x * x).sum() * (y * y).sum())))
    if not out:
        return 1.0
    # alpha alone (shadows: no colour, soft blobs) correlates easily: 0.95 needed, given as 0.85
    lum_flat = float(np.std((a[..., :3] * (a[..., 3:4] / 255.0)) @ w)) < 2.0 and float(np.std((b[..., :3] * (b[..., 3:4] / 255.0)) @ w)) < 2.0
    return min(out) - (0.10 if lum_flat else 0.0)

# Automatic picks: at most MAX_SCALE times the PC texture's texel count (4x each way). A larger copy
# of the same picture (a tiny distance or reverse-course texture matched to a big one) is recorded
# as the "big" candidate and only taken through arcade_accept.txt.
MAX_SCALE = 16

def excluded():
    """arcade_exclude.txt: "<PC hash> <arcade stem> <index>" pairs checked by eye as another picture;
    arcade_match.py never takes that arcade texture for that PC texture."""
    p = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'arcade_exclude.txt')
    out = set()
    if os.path.exists(p):
        for l in open(p, encoding='utf-8'):
            f = l.split('#')[0].split()
            if len(f) == 3:
                out.add((f[0].upper().zfill(8), f[1].lower(), int(f[2])))
    return out

def _unswizzle_order(w, h):
    """Xbox swizzled texel order (Morton: x then y bits interleaved, the longer side's extra bits
    last): out[y * w + x] = the swizzled index of texel (x, y)."""
    import numpy as np
    xs, ys = np.meshgrid(np.arange(w), np.arange(h))
    out = np.zeros((h, w), dtype=np.int64); bit = 1; mx = my = 1
    while mx < w or my < h:
        if mx < w:
            out |= np.where(xs & mx, bit, 0); bit <<= 1; mx <<= 1
        if my < h:
            out |= np.where(ys & my, bit, 0); bit <<= 1; my <<= 1
    return out.reshape(-1)

def xbox_rgba_dds(tex, base, off, fmt, w, h, levels):
    """An uncompressed DDS (A8R8G8B8, all levels) from an Xbox swizzled texture: 0x06 A8R8G8B8,
    0x07 X8R8G8B8, 0x04 A4R4G4B4; None for other formats. A cube map (format bit 2): its six
    faces, each starting on 128 bytes."""
    import numpy as np
    f = (fmt >> 8) & 0xFF
    bpp = {0x06: 4, 0x07: 4, 0x04: 2}.get(f)
    if not bpp:
        return None
    cube = bool(fmt & 4)
    out, face_at = bytearray(), base + off
    for _face in range(6 if cube else 1):
        at, lw, lh = face_at, w, h
        for _ in range(levels):
            n = lw * lh
            raw = np.frombuffer(tex[at:at + n * bpp], dtype=np.uint8); at += n * bpp
            if bpp == 4:
                px = raw.reshape(n, 4).copy()                      # B, G, R, A
                if f == 0x07:
                    px[:, 3] = 255
            else:
                v = raw.view('<u2').astype(np.uint32)
                px = np.stack([(v & 0xF) * 17, ((v >> 4) & 0xF) * 17, ((v >> 8) & 0xF) * 17, ((v >> 12) & 0xF) * 17], 1).astype(np.uint8)
            out += px[_unswizzle_order(lw, lh)].tobytes()
            lw, lh = max(1, lw // 2), max(1, lh // 2)
        face_at += (at - face_at + 127) & ~127
    hdr = bytearray(128)
    struct.pack_into('<4sIIIIIII', hdr, 0, b'DDS ', 124, 0x2100F if levels > 1 else 0x100F, h, w, w * 4, 0, levels)
    struct.pack_into('<IIIIIIII', hdr, 76, 32, 0x41, 0, 32, 0xFF0000, 0xFF00, 0xFF, 0xFF000000)
    struct.pack_into('<I', hdr, 108, (0x401008 if levels > 1 else 0x1000) | (8 if cube else 0))
    if cube:
        struct.pack_into('<I', hdr, 112, 0xFE00)
    return bytes(hdr) + bytes(out)

def arcade_textures_all(path):
    """arcade_textures(), the uncompressed (swizzled) ones too, as A8R8G8B8 DDS files."""
    tex = members(open(path, 'rb').read()).get('tex.bin')
    if not tex or tex[0x20:0x24] != b'XPR0':
        return
    base = 0x20 + struct.unpack_from('<I', tex, 0x28)[0]
    for k, w, h, fmt, dds in arcade_textures(path):
        if dds is None:
            r = 0x2c + k * 0x14
            off, f = struct.unpack_from('<I', tex, r + 4)[0], struct.unpack_from('<I', tex, r + 0xc)[0]
            dds = xbox_rgba_dds(tex, base, off, f, w, h, max(1, (f >> 16) & 15))
        yield k, w, h, fmt, dds
