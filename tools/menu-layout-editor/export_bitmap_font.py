"""Make an editable TrueType font from an owned native bitmap font export.

Original coordinate system, advances and pair kerning are retained. Potrace
fits smooth Bezier contours to the bitmap instead of preserving pixel stairs.
This is a reconstruction, not a recovery of the lost original vector curves.
"""
from __future__ import annotations
import argparse
import json
from pathlib import Path
import struct
import zlib
import sys
from PIL import Image, ImageDraw, ImageFont, ImageOps, ImageFilter
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.pens.cu2quPen import Cu2QuPen
from fontTools.ttLib import TTFont, newTable
from fontTools.ttLib.tables._k_e_r_n import KernTable_format_0
from fontTools.feaLib.builder import addOpenTypeFeaturesFromString

REPO = Path(__file__).resolve().parents[2]
try:
    from potrace import Bitmap
except ImportError:
    sys.path.insert(0, str(REPO/'work/menu-layout-editor/font-tools-deps'))
    from potrace import Bitmap


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    folder = REPO/'work/menu-layout-editor/font-export'
    parser.add_argument('--atlas', type=Path, default=folder/'game-font-raw.png')
    parser.add_argument('--exe-data', type=Path, default=REPO/'work/ps5perf/20261112-startup-traffic-distance/runtime/OR2006C2C.cache')
    parser.add_argument('--output', type=Path, default=folder)
    args = parser.parse_args()
    raw = args.exe_data.read_bytes()
    if raw[:8] != b'OR2IMG1\0': raise ValueError('Expected verified game image cache')
    exe = zlib.decompress(raw[64:])
    address = struct.unpack_from('<I', exe, 0x76f7b8+9*4-0x400000)[0]
    _, mapping, kerning, cellw, cellh, first, spacing, _, count = struct.unpack_from('<IIIhhiiii', exe, address-0x400000)
    metrics = [struct.unpack_from('<bb', exe, mapping-0x400000+i*2) for i in range(count)]
    pairs = struct.unpack_from(f'<{count*count}b', exe, kerning-0x400000)
    alpha = Image.open(args.atlas).convert('RGBA').getchannel('A')
    hindex = ord('H')-first
    hbox = alpha.crop(((hindex&15)*cellw, (hindex>>4)*cellh,
                      ((hindex&15)+1)*cellw, ((hindex>>4)+1)*cellh)).getbbox()
    baseline = hbox[3]
    unit = 64
    characters = {code: chr(code) for code in range(32, 127)}
    for code in (0x5b, 0x5d, 0x7b, 0x7c, 0x7d, 0x7e): characters.pop(code, None)
    characters.update({0x8a+i: c for i, c in enumerate('àáâäèéêëìíîïòóôöùúûü')})
    characters.update({0xa4+i: c for i, c in enumerate('ÀÁÂÄÈÉÊËÌÍÎÏÒÓÔÖÙÚÛÜ')})
    characters.update({0x9e: 'ý', 0x9f: 'ÿ', 0xa0: 'ç', 0xa1: 'ß', 0xa2: 'ã',
                       0xa3: 'æ', 0xba: 'Ç', 0xcc: 'ñ', 0xce: 'Ñ', 0xcf: '¿', 0xd0: '¡'})
    names = {code: f'game{code:02X}' for code in range(first, first+count)}
    glyphs = {'.notdef': TTGlyphPen(None).glyph()}
    horizontal = {'.notdef': (cellw*unit, 0)}
    cmap = {}
    records = []
    for code, name in names.items():
        index = code-first; bearing, ink_width = metrics[index]
        tile = alpha.crop(((index&15)*cellw, (index>>4)*cellh,
                           ((index&15)+1)*cellw, ((index>>4)+1)*cellh))
        # The game draws the entire cell at pen minus bearing, then advances
        # by ink_width + spacing minus pair kerning. Retain both separately.
        sampled = tile
        pen = TTGlyphPen(None); curves = Cu2QuPen(pen, max_err=1.0, reverse_direction=True)
        trace_scale = 8
        def position(point):
            return ((point.x/trace_scale-bearing)*unit, (baseline-point.y/trace_scale)*unit)
        # Reconstruct the grayscale edge first. Tracing the 10-pixel binary
        # letter directly rounds entire stems/terminals or retains the stairs.
        # A small fixed radius is shared by the whole font, never fit per glyph.
        edge = sampled.resize((cellw*trace_scale, cellh*trace_scale), Image.Resampling.BICUBIC)
        edge = edge.filter(ImageFilter.GaussianBlur(.35*trace_scale))
        traced = Bitmap(ImageOps.invert(edge)).trace(turdsize=0, alphamax=1.0,
                                                    opticurve=True, opttolerance=.4)
        for path in traced:
            if path.start_point is None: continue
            curves.moveTo(position(path.start_point))
            for segment in path:
                if segment.is_corner:
                    curves.lineTo(position(segment.c)); curves.lineTo(position(segment.end_point))
                else:
                    curves.curveTo(position(segment.c1), position(segment.c2), position(segment.end_point))
            curves.closePath()
        glyph = pen.glyph(); glyph.recalcBounds({})
        glyphs[name] = glyph
        advance = (int(cellw*.3) if code == 32 else ink_width+spacing)*unit
        horizontal[name] = (advance, glyph.xMin if glyph.numberOfContours else 0)
        unicode_value = ord(characters[code]) if code in characters else 0xe000+code
        cmap[unicode_value] = name
        records.append(dict(slot=code, unicode=f'U+{unicode_value:04X}', glyph=name,
                            advance=advance, originalBearing=bearing, originalInkWidth=ink_width))
    builder = FontBuilder(cellh*unit, isTTF=True)
    builder.setupGlyphOrder(['.notdef']+list(names.values()))
    builder.setupCharacterMap(cmap)
    builder.setupGlyf(glyphs)
    builder.setupHorizontalMetrics(horizontal)
    builder.setupHorizontalHeader(ascent=baseline*unit, descent=-(cellh-baseline)*unit, lineGap=0)
    builder.setupNameTable(dict(familyName='OutRun Menu Editable', styleName='Regular',
                               uniqueFontIdentifier='OutRunMenuEditable-Smooth-2',
                               fullName='OutRun Menu Editable', psName='OutRunMenuEditable',
                               version='Version 2.0'))
    builder.setupOS2(sTypoAscender=baseline*unit, sTypoDescender=-(cellh-baseline)*unit,
                     sTypoLineGap=0, usWinAscent=baseline*unit, usWinDescent=(cellh-baseline)*unit,
                     sCapHeight=(hbox[3]-hbox[1])*unit)
    builder.setupPost(); builder.setupMaxp()
    kern = newTable('kern'); kern.version=0
    kerning_values = {(names[first+i], names[first+j]): -int(pairs[i*count+j])*unit
                      for i in range(count) for j in range(count) if pairs[i*count+j] and first+i != 32 and first+j != 32}
    # A word boundary follows the game's no-next-character branch, which
    # contributes one additional spacing unit before the space itself.
    for code in names:
        if code != 32: kerning_values[(names[code], names[32])] = spacing*unit
    entries = list(kerning_values.items()); kern.kernTables=[]
    for offset in range(0, len(entries), 10000):
        sub = KernTable_format_0(); sub.version=0; sub.coverage=1
        sub.kernTable = dict(entries[offset:offset+10000]); kern.kernTables.append(sub)
    builder.font['kern']=kern
    # Modern editors/shapers use GPOS. Keep kern as a fallback, but provide
    # the same pairs through a standard OpenType feature as well.
    feature = ['languagesystem DFLT dflt;', 'languagesystem latn dflt;', 'feature kern {']
    for (left, right), amount in kerning_values.items():
        feature.append(f'pos {left} {right} {amount};')
    feature.append('} kern;')
    addOpenTypeFeaturesFromString(builder.font, '\n'.join(feature))
    out = args.output.resolve(); out.mkdir(parents=True, exist_ok=True)
    target = out/'game-font-editable.ttf'; builder.save(target)
    check = TTFont(target); assert len(check.getGlyphOrder()) == count+1
    assert all(check['hmtx'].metrics[names[first+i]][0] == (int(cellw*.3) if first+i == 32 else metrics[i][1]+spacing)*unit for i in range(count))
    assert sum(len(table.kernTable) for table in check['kern'].kernTables) == len(kerning_values)
    for code in (ord('S'), ord('O')):
        assert any(not (flag & 1) for flag in check['glyf'][names[code]].flags), 'Expected real curves'
    # TrueType specimen at exactly four pixels per original bitmap pixel.
    font = ImageFont.truetype(str(target), cellh*4)
    sheet = Image.new('RGB', (1600, 260), 'white'); draw=ImageDraw.Draw(sheet)
    # Pillow builds without Raqm do not apply legacy kerning in the same
    # units as an OpenType shaper. Place the specimen at the game's exact
    # pair advances, still using one unchanged font size for every glyph.
    for phrase, y in [('S O R G M I K  0123456789', 20), ('RETURN TO GAME  OPTIONS  VOLUME', 110)]:
        x = 28
        for i, char in enumerate(phrase):
            code = ord(char)
            if char == ' ':
                x += int(cellw*.3)*4
                continue
            draw.text((x, y+baseline*4), char, font=font, fill='black', anchor='ls')
            following = ord(phrase[i+1]) if i+1 < len(phrase) else 0
            index = code-first
            advance = metrics[index][1]+spacing
            advance += spacing if following in (0,32) else -pairs[index*count+following-first]
            x += advance*4
    sheet.save(out/'game-font-editable-x4.png')
    large = Image.new('RGB', (1500, 380), 'white')
    large_font = ImageFont.truetype(str(target), cellh*16)
    ImageDraw.Draw(large).text((32, 30+baseline*16), 'S O R G M', font=large_font, fill='black', anchor='ls')
    large.save(out/'game-font-editable-curves.png')
    (out/'editable-font-metrics.json').write_text(json.dumps(dict(unitsPerEm=cellh*unit,
        unitsPerOriginalPixel=unit, originalCell=[cellw,cellh], baselinePixels=baseline,
        nativePixelSize=cellh, x4PixelSize=cellh*4, glyphs=records), indent=2)+'\n', encoding='utf-8')
    (out/'EDITABLE-FONT.txt').write_text(
        'Open game-font-editable.ttf in a font editor. Native size: '+str(cellh)+' px; x4: '+str(cellh*4)+' px.\n'
        'Each original pixel is 64 font units. Original sampled margins, advances, baseline and pair kerning are retained.\n'
        'Outlines use smooth Bezier reconstruction. No per-character resizing is applied.\n'
        'Replace shapes inside the existing glyphs while retaining their metrics to preserve menu layout.\n'
        'Unmapped game symbols are kept in Unicode Private Use Area U+E000 + original byte slot.\n'
        'The original alpha reference remains in game-font-raw.png. This is an editable reconstruction, not recovered original vector curves.\n', encoding='utf-8')
    print(target); print(f'{count} original slots, {len(kerning_values)} kerning pairs, native cell {cellw}x{cellh}')


if __name__ == '__main__': main()
