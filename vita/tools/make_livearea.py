#!/usr/bin/env python3
"""Builds the PS Vita bubble and LiveArea images (8-bit indexed PNGs, as the
system requires) from the project's icon.png / bg.png, without dependencies.

usage: make_livearea.py <icon.png> <bg.png> <output folder>
writes sce_sys/icon0.png (128x128), sce_sys/livearea/contents/bg.png (840x500),
startup.png (280x158) and template.xml.
"""
import struct
import sys
import zlib
from pathlib import Path


def read_png(path):
    data = Path(path).read_bytes()
    assert data[:8] == b'\x89PNG\r\n\x1a\n', path
    at, idat, width, height, kind = 8, b'', 0, 0, 0
    while at < len(data):
        n, tag = struct.unpack('>I4s', data[at:at + 8])
        body = data[at + 8:at + 8 + n]
        if tag == b'IHDR':
            width, height, depth, kind, _, _, interlace = struct.unpack('>IIBBBBB', body)
            assert depth == 8 and kind in (2, 6) and interlace == 0, 'RGB(A) 8-bit non-interlaced PNG expected'
        elif tag == b'IDAT':
            idat += body
        at += 12 + n
    bpp = 3 if kind == 2 else 4
    raw, stride = zlib.decompress(idat), width * bpp
    rows, prev, pos = [], bytearray(stride), 0
    for _ in range(height):
        f, line = raw[pos], bytearray(raw[pos + 1:pos + 1 + stride])
        pos += 1 + stride
        for i in range(stride):
            a = line[i - bpp] if i >= bpp else 0
            b = prev[i]
            c = prev[i - bpp] if i >= bpp else 0
            if f == 1:
                line[i] = (line[i] + a) & 255
            elif f == 2:
                line[i] = (line[i] + b) & 255
            elif f == 3:
                line[i] = (line[i] + (a + b) // 2) & 255
            elif f == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        rows.append([tuple(line[x * bpp:x * bpp + 3]) for x in range(width)])
        prev = line
    return width, height, rows


def resize(src, w, h, fit_cover=True):
    """Box-filtered scale of src to cover (crop) w x h."""
    sw, sh, rows = src
    scale = max(w / sw, h / sh) if fit_cover else min(w / sw, h / sh)
    ox, oy = (sw - w / scale) / 2, (sh - h / scale) / 2
    out = []
    for y in range(h):
        y0, y1 = oy + y / scale, oy + (y + 1) / scale
        line = []
        for x in range(w):
            x0, x1 = ox + x / scale, ox + (x + 1) / scale
            acc, n = [0, 0, 0], 0
            for yy in range(int(y0), max(int(y0) + 1, int(y1))):
                for xx in range(int(x0), max(int(x0) + 1, int(x1))):
                    p = rows[min(sh - 1, yy)][min(sw - 1, xx)]
                    acc[0] += p[0]; acc[1] += p[1]; acc[2] += p[2]; n += 1
            line.append(tuple(v // n for v in acc))
        out.append(line)
    return out


def write_indexed(path, rows):
    # 6x7x6 colour cube (252 entries) with ordered dithering.
    levels = (6, 7, 6)
    palette = b''.join(bytes((r * 255 // 5, g * 255 // 6, b * 255 // 5)) for r in range(6) for g in range(7) for b in range(6))
    bayer = ((0, 8, 2, 10), (12, 4, 14, 6), (3, 11, 1, 9), (15, 7, 13, 5))
    h, w = len(rows), len(rows[0])
    raw = bytearray()
    for y, line in enumerate(rows):
        raw.append(0)
        for x, p in enumerate(line):
            d = (bayer[y & 3][x & 3] + 0.5) / 16 - 0.5
            q = [min(n - 1, max(0, int(round(p[k] / 255 * (n - 1) + d)))) for k, n in enumerate(levels)]
            raw.append(q[0] * 42 + q[1] * 6 + q[2])

    def chunk(tag, body):
        return struct.pack('>I', len(body)) + tag + body + struct.pack('>I', zlib.crc32(tag + body) & 0xffffffff)
    png = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 3, 0, 0, 0))
    png += chunk(b'PLTE', palette) + chunk(b'IDAT', zlib.compress(bytes(raw), 9)) + chunk(b'IEND', b'')
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    Path(path).write_bytes(png)


TEMPLATE = '''<?xml version="1.0" encoding="utf-8"?>
<livearea style="a1" format-ver="01.00" content-rev="1">
  <livearea-background>
    <image>bg.png</image>
  </livearea-background>
  <gate>
    <startup-image>startup.png</startup-image>
  </gate>
</livearea>
'''


def main():
    icon, bg, out = read_png(sys.argv[1]), read_png(sys.argv[2]), Path(sys.argv[3])
    write_indexed(out / 'sce_sys/icon0.png', resize(icon, 128, 128))
    write_indexed(out / 'sce_sys/livearea/contents/bg.png', resize(bg, 840, 500))
    write_indexed(out / 'sce_sys/livearea/contents/startup.png', resize(bg, 280, 158))
    (out / 'sce_sys/livearea/contents/template.xml').write_text(TEMPLATE)


if __name__ == '__main__':
    main()
