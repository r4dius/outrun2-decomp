"""Export an owned game font and a vector font at one shared size and baseline.

The native sheet uses nearest-neighbor enlargement, preserving every pixel.
The whole vector atlas uses one font size and one baseline. A shared origin
has minimal horizontal corrections where ink would cross a cell boundary.
No glyph is resized or stretched independently. New glyph metrics accompany
the transparent texture; native unmapped symbols retain their original pixels.
"""
from __future__ import annotations
import argparse
import io
import json
from pathlib import Path
import struct
import zlib
import hashlib
import math
import csv
import unicodedata
from PIL import Image, ImageDraw, ImageFont
from fontTools.ttLib import TTFont
from font9_mapping import ALIASES, NATIVE_ONLY, TEXT_BADGES, characters as font9_characters

REPO = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--font', type=Path, required=True)
    parser.add_argument('--data', type=Path, default=REPO/'work/enhancements/wingame')
    parser.add_argument('--exe-data', type=Path, default=REPO/'work/ps5perf/20261112-startup-traffic-distance/runtime/OR2006C2C.cache')
    parser.add_argument('--font-id', type=int, choices=range(10), default=9)
    parser.add_argument('--scale', type=int, choices=(4, 8), default=4)
    parser.add_argument('--pixel-size', type=int, help='Use one fixed font size instead of automatic fitting')
    parser.add_argument('--origin-x', type=int, help='Shared glyph origin in output pixels')
    parser.add_argument('--baseline', type=int, help='Shared glyph baseline in output pixels')
    parser.add_argument('--output', type=Path, default=REPO/'work/menu-layout-editor/font-export')
    args = parser.parse_args()
    scale = args.scale
    font_data = args.font.read_bytes()
    def load_font(pixel_size):
        return ImageFont.truetype(io.BytesIO(font_data), pixel_size)
    cache = args.exe_data.read_bytes()
    if cache[:8] != b'OR2IMG1\0':
        raise ValueError('Use a verified game image cache for --exe-data')
    exe = zlib.decompress(cache[64:])
    def u32(address):
        return struct.unpack_from('<I', exe, address-0x400000)[0]
    address = u32(0x76f7b8+args.font_id*4)
    token, mapping, kerning, cellw, cellh, first, spacing, _, count = struct.unpack_from('<IIIhhiiii', exe, address-0x400000)
    if not kerning:
        count = 128-first
    metrics = [struct.unpack_from('<bb', exe, mapping-0x400000+i*2) for i in range(count)]
    pairs = struct.unpack_from(f'<{count*count}b', exe, kerning-0x400000) if kerning else ()
    raw = zlib.decompress((args.data/'Sprite/spr_font_xst.sz').read_bytes())
    offsets = []
    cursor = 0
    while (cursor := raw.find(b'DDS ', cursor)) >= 0:
        offsets.append(cursor)
        cursor += 4
    if len(offsets) != 10 or not (0 <= token < 10):
        raise ValueError('Unexpected native font atlas table')
    # The game's font UVs address this DDS bottom-up. Export the logical,
    # readable orientation rather than an upside-down texture page.
    source = Image.open(io.BytesIO(raw[offsets[token]:])).convert('RGBA').transpose(Image.Transpose.FLIP_TOP_BOTTOM)
    alpha = source.getchannel('A')
    def cell(code):
        index = code-first
        return alpha.crop(((index&15)*cellw, (index>>4)*cellh, ((index&15)+1)*cellw, ((index>>4)+1)*cellh))
    reference = cell(ord('H')).getbbox()
    if not reference:
        raise ValueError('Native H is missing')
    left, top, _, bottom = reference
    cap = bottom-top
    # Matching the visible H height avoids confusing em size with letter size.
    size = min(range(8, 512), key=lambda n: abs(load_font(n).getbbox('H', anchor='ls')[3]-load_font(n).getbbox('H', anchor='ls')[1]-cap*scale))
    if args.pixel_size is not None:
        if args.pixel_size < 8:
            parser.error('--pixel-size must be at least 8')
        size = args.pixel_size
    vector = load_font(size)
    hbox = vector.getbbox('H', anchor='ls')
    native = Image.new('RGB', source.size, 'white')
    native.paste('black', (0, 0), alpha)
    native_scaled = native.resize((native.width*scale, native.height*scale), Image.Resampling.NEAREST)
    # Verify every custom slot, including repeated symbols and relocated
    # brackets. A present cmap entry must have a real glyph, not .notdef.
    characters = font9_characters()
    missing, fitted = [], []
    with TTFont(io.BytesIO(font_data)) as supplied_font:
        cmap = supplied_font.getBestCmap()
        if not cmap:
            raise ValueError('The supplied font has no Unicode character map')
        glyphs = supplied_font.getGlyphSet()
        supported = {code for code, name in cmap.items() if name != '.notdef' and name in glyphs}
    available = {code: char for code, char in characters.items()
                 if first <= code < first+count and ord(char) in supported}
    badges = {code: text for code, text in TEXT_BADGES.items()
              if first <= code < first+count and all(ord(char) in supported for char in text)}
    missing = sorted({f'U+{ord(char):04X}' for char in characters.values() if ord(char) not in supported})
    slot_audit = []
    for index in range(count):
        code = first+index
        char = characters.get(code)
        bounds = cell(code).getbbox()
        if code in badges:
            char = badges[code]
            source_kind, reason = 'ttf', 'Text badge rendered at a shared smaller font size'
        elif code in available:
            source_kind, reason = 'ttf', 'Unicode glyph present in supplied font'
        elif char is not None:
            source_kind, reason = 'native', 'Unicode glyph absent from supplied font'
        elif code in NATIVE_ONLY:
            source_kind, reason = 'native', NATIVE_ONLY[code]
        elif bounds:
            raise ValueError(f'Unclassified nonblank native slot 0x{code:02X}')
        else:
            source_kind, reason = 'blank', 'Unused native slot'
        slot_audit.append({'slot': f'0x{code:02X}', 'character': char or '',
                           'unicode': ' '.join(f'U+{ord(letter):04X}' for letter in char) if char else '',
                           'name': (f'Text badge {char}' if code in badges else unicodedata.name(char, '')) if char else reason,
                           'source': source_kind, 'reason': reason,
                           'duplicateOf': f'0x{ALIASES[code]:02X}' if code in ALIASES else ''})
    # A shared baseline must also leave room for accents AND descenders.
    # Choose one global size, at most the matched cap size, fitting the full
    # character set into the native cells with a shared padding margin.
    def font_geometry(pixel_size):
        font = load_font(pixel_size)
        high = load_font(pixel_size*4)
        boxes = [high.getbbox(char, anchor='ls') for char in available.values() if not char.isspace()]
        bounds = (math.floor(min(b[0] for b in boxes)/4), math.floor(min(b[1] for b in boxes)/4),
                  math.ceil(max(b[2] for b in boxes)/4), math.ceil(max(b[3] for b in boxes)/4))
        return font, bounds
    while True:
        vector, full_bounds = font_geometry(size)
        if args.pixel_size is not None or (full_bounds[2]-full_bounds[0] <= cellw*scale-scale and full_bounds[3]-full_bounds[1] <= cellh*scale-scale):
            break
        size -= 1
        if size < 8:
            raise ValueError('Font cannot fit the native character cells')
    origin, baseline = scale//2-full_bounds[0], scale//2-full_bounds[1]
    if args.origin_x is not None:
        origin = args.origin_x
    if args.baseline is not None:
        baseline = args.baseline
    hbox = vector.getbbox('H', anchor='ls')
    supersample = 4
    high_font = load_font(size*supersample)
    cw, ch = cellw*scale, cellh*scale
    padding = max(cw, ch)
    placements = {}
    glyph_tiles = {}
    for char in set(available.values()):
        # Measure actual antialiased ink on a padded canvas, not the advance
        # box. Only correct horizontal overflow; the baseline never varies.
        probe = Image.new('L', ((cw+2*padding)*supersample, (ch+2*padding)*supersample))
        ImageDraw.Draw(probe).text(((padding+origin)*supersample, (padding+baseline)*supersample),
                                   char, font=high_font, fill=255, anchor='ls')
        probe = probe.resize((cw+2*padding, ch+2*padding), Image.Resampling.LANCZOS)
        ink = probe.getbbox()
        ink = [value-padding for value in ink] if ink else None
        shift = max(0, -ink[0]) if ink else 0
        if ink and ink[2]+shift > cw:
            shift = cw-ink[2]
            if ink[0]+shift < 0:
                raise ValueError(f'U+{ord(char):04X} ink is wider than the cell at the shared size')
        placements[char] = (shift, ink)
        glyph_tiles[char] = probe.crop((padding-shift, padding, padding+cw-shift, padding+ch))
    fitted_alpha = Image.new('L', native_scaled.size)
    for index in range(count):
        code = index+first
        if code not in available:
            continue
        char = available[code]
        shift, ink = placements[char]
        x, y = (index&15)*cellw*scale, (index>>4)*cellh*scale
        # Keep clean atlas slots independent. The separated guide below keeps
        # the full vertical ink visible in its gutter, without moving glyphs.
        fitted_alpha.paste(glyph_tiles[char], (x, y))
        box = vector.getbbox(char, anchor='ls')
        fitted.append({'slot': code, 'character': char,
                       'advancePixels': vector.getlength(char),
                       'horizontalCorrectionPixels': shift,
                       'inkBoundsPixels': [ink[0]+shift, ink[1], ink[2]+shift, ink[3]] if ink else None,
                       'boundsPixels': [box[0]+origin+shift, box[1]+baseline, box[2]+origin+shift, box[3]+baseline]})
    # SP/DEL/END are small command labels, not full-size single glyphs. Keep
    # one smaller size and one shared baseline for all three complete words.
    badge_settings = None
    if badges:
        targets = {code: [value*scale for value in cell(code).getbbox()] for code in badges}
        def badge_bounds(font, text):
            image = Image.new('L', ((cw+2*padding)*supersample, (ch+2*padding)*supersample))
            ImageDraw.Draw(image).text((padding*supersample, padding*supersample),
                                       text, font=font, fill=255, anchor='ls')
            bounds = image.resize((cw+2*padding, ch+2*padding), Image.Resampling.LANCZOS).getbbox()
            return [value-padding for value in bounds]
        for badge_size in range(size, 7, -1):
            badge_font = load_font(badge_size*supersample)
            boxes = {code: badge_bounds(badge_font, text) for code, text in badges.items()}
            badge_origin = max(targets[code][0]-box[0] for code, box in boxes.items())
            badge_baseline = min(targets[code][3]-box[3] for code, box in boxes.items())
            if all(box[2]+badge_origin <= targets[code][2] and box[1]+badge_baseline >= targets[code][1]
                   for code, box in boxes.items()):
                break
        else:
            raise ValueError('Command badge text cannot fit the original badge areas')
        badge_settings = {'pixelSize': badge_size, 'originPixels': badge_origin,
                          'baselinePixels': badge_baseline}
        for code, text in badges.items():
            raster = Image.new('L', (cw*supersample, ch*supersample))
            ImageDraw.Draw(raster).text((badge_origin*supersample, badge_baseline*supersample),
                                        text, font=badge_font, fill=255, anchor='ls')
            raster = raster.resize((cw, ch), Image.Resampling.LANCZOS)
            index = code-first
            fitted_alpha.paste(raster, ((index&15)*cw, (index>>4)*ch))
            fitted.append({'slot': code, 'character': text, 'textBadge': True,
                           'pixelSize': badge_size,
                           'advancePixels': load_font(badge_size).getlength(text),
                           'horizontalCorrectionPixels': 0,
                           'inkBoundsPixels': list(raster.getbbox()),
                           'boundsPixels': list(raster.getbbox())})
    native_alpha_scaled = alpha.resize(native_scaled.size, Image.Resampling.NEAREST)
    for index in range(count):
        if index+first in available or index+first in badges:
            continue
        box = ((index&15)*cellw*scale, (index>>4)*cellh*scale,
               ((index&15)+1)*cellw*scale, ((index>>4)+1)*cellh*scale)
        fitted_alpha.paste(native_alpha_scaled.crop(box), box)
    vector_scaled = Image.new('RGB', native_scaled.size, 'white')
    vector_scaled.paste('black', (0, 0), fitted_alpha)
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    source.save(out/'game-font-raw.png')
    native.save(out/'game-font-native.png')
    native_scaled.save(out/f'game-font-x{scale}.png')
    vector_scaled.save(out/f'outrun-ttf-x{scale}.png')
    guide_widths = [int(cellw*.3)*scale if index+first == 32 else (width+spacing)*scale
                    for index, (_, width) in enumerate(metrics)]
    guide_pens = [bearing*scale for bearing, _ in metrics]
    def with_grid(glyph_alpha, vector_glyphs=False):
        # A texture slot is not a character's advance. White marks its
        # reference advance (ink width + spacing, before pair kerning),
        # beginning at the pen position. Blue marks the rest of the slot.
        # Apply the SAME original metrics to both fonts so a new glyph that
        # exceeds the game's allotted width remains visible over blue.
        # Glyphs are never cropped or independently scaled to fit this guide.
        grid = Image.new('RGB', glyph_alpha.size, (65, 125, 175))
        guide = ImageDraw.Draw(grid)
        cw, ch, gap = cellw*scale, cellh*scale, scale
        if 16*(cw+gap)+gap > grid.width or ((count+15)//16)*(ch+gap)+gap > grid.height:
            raise ValueError('Separated character cells exceed the atlas size')
        for index in range(count):
            column, row = index&15, index>>4
            x, y = gap+column*(cw+gap), gap+row*(ch+gap)
            left = x+guide_pens[index]
            width = guide_widths[index]
            if width:
                guide.rectangle((left, y, left+width-1, y+ch-1), fill='white')
        # Render vector glyphs onto the full separated sheet, so a requested
        # negative bearing remains visible in the gutter instead of clipping
        # at the texture slot boundary. Keep one shared size and baseline.
        guide_alpha = Image.new('L', (grid.width*supersample, grid.height*supersample)) if vector_glyphs else None
        guide_draw = ImageDraw.Draw(guide_alpha) if guide_alpha is not None else None
        for index in range(count):
            column, row = index&15, index>>4
            x, y = gap+column*(cw+gap), gap+row*(ch+gap)
            if guide_draw is not None and index+first in available:
                char = available[index+first]
                guide_draw.text(((x+origin+placements[char][0])*supersample, (y+baseline)*supersample), char,
                                font=high_font, fill=255, anchor='ls')
            else:
                tile = glyph_alpha.crop((column*cw, row*ch, (column+1)*cw, (row+1)*ch))
                grid.paste('black', (x, y, x+cw, y+ch), tile)
        if guide_alpha is not None:
            grid.paste('black', (0, 0), guide_alpha.resize(grid.size, Image.Resampling.LANCZOS))
        return grid
    with_grid(native_alpha_scaled).save(out/f'game-font-x{scale}-grid.png')
    with_grid(fitted_alpha, vector_glyphs=True).save(out/f'outrun-ttf-x{scale}-grid.png')
    vertical_overflows = [glyph for glyph in fitted if glyph['inkBoundsPixels'] and
                          (glyph['inkBoundsPixels'][1] < 0 or glyph['inkBoundsPixels'][3] > ch)]
    if not vertical_overflows:
        game_texture = Image.new('RGBA', native_scaled.size, (255, 255, 255, 0))
        # The runtime addresses the DDS bottom-up; the comparison sheet is upright.
        game_texture.putalpha(fitted_alpha.transpose(Image.Transpose.FLIP_TOP_BOTTOM))
        game_texture.save(out/'outrun-ttf-game.png')

    # Natural word spacing: the vector line uses the same global font size
    # as the atlas, not the native font's incompatible per-glyph widths.
    ratio = scale/4
    sheet = Image.new('RGB', (int(1600*ratio), int(700*ratio)), (246, 246, 243))
    d = ImageDraw.Draw(sheet)
    caption = load_font(int(29*ratio))
    def sample_text(text, glyph_alpha):
        mask = Image.new('L', (int(1550*ratio), cellh*scale))
        x = int(8*ratio)
        for i, char in enumerate(text):
            code = ord(char)
            if char == ' ':
                x += int(cellw*.3)*scale
                continue
            index = code-first
            tile = glyph_alpha.crop(((index&15)*cellw*scale, (index>>4)*cellh*scale,
                                     ((index&15)+1)*cellw*scale, ((index>>4)+1)*cellh*scale))
            mask.paste(tile, (x-metrics[index][0]*scale, 0))
            following = ord(text[i+1]) if i+1 < len(text) and text[i+1] != ' ' else 0
            advance = metrics[index][1]-(pairs[index*count+following-first] if pairs and following else 0)
            x += (advance+spacing+(spacing if not following else 0))*scale
        return mask
    d.text((int(28*ratio), int(20*ratio)), 'ONE GLOBAL FONT SIZE AND BASELINE / NO PER-GLYPH SCALING', font=caption, fill=(45, 48, 52))
    for label, y, is_native in [(f'Game font 9 - x{scale} pixels', 80, True), (args.font.name+' - '+vector.getname()[0], 365, False)]:
        d.text((int(28*ratio), int(y*ratio)), label, font=caption, fill=(65, 70, 76))
        for offset, phrase in [(48, 'S O R G M I K  0123456789'), (130, 'RETURN TO GAME  OPTIONS  VOLUME')]:
            if is_native:
                mask = sample_text(phrase, native_alpha_scaled)
            else:
                high = Image.new('L', (int(1550*ratio)*supersample, cellh*scale*supersample))
                ImageDraw.Draw(high).text(((int(8*ratio)+origin)*supersample, baseline*supersample), phrase,
                                         font=high_font, fill=255, anchor='ls')
                mask = high.resize((int(1550*ratio), cellh*scale), Image.Resampling.LANCZOS)
            sheet.paste((30, 32, 36), (int(28*ratio), int((y+offset)*ratio)), mask)
    sheet.save(out/'comparison.png')
    info = {'gameFont': args.font_id, 'atlas': list(source.size), 'scale': scale, 'scaledAtlas': list(native_scaled.size),
            'cell': [cellw, cellh], 'nativeCapHeight': cap, 'vectorCapHeight': hbox[3]-hbox[1],
            'vectorPixelSize': size, 'vectorFamily': vector.getname()[0], 'vectorStyle': vector.getname()[1],
            'fontSha256': hashlib.sha256(font_data).hexdigest(),
            'baselinePixels': baseline, 'originPixels': origin, 'globalScale': True,
            'guideCellPixels': [cellw*scale, cellh*scale], 'guideGutterPixels': scale,
            'guideReferenceAdvancePixels': guide_widths, 'guidePenOffsetPixels': guide_pens,
            'guideMeaning': 'White = original reference advance (ink width + spacing), before pair kerning. Space uses the native 0.3-cell advance. Both sheets use the same original widths. Blue = outside this advance. Ink beyond white is preserved, not clipped.',
            'guideBackgroundRgb': [65, 125, 175],
            'missingCharacters': missing, 'fittedGlyphs': fitted,
            'commandBadgeSettings': badge_settings,
            'runtimeTextureReady': not vertical_overflows,
            'verticalOverflowSlots': [f"0x{glyph['slot']:02X}" for glyph in vertical_overflows],
            'horizontalCorrections': {f'U+{ord(char):04X}': shift for char, (shift, _) in sorted(placements.items()) if shift},
            'note': 'One global size and baseline, no per-glyph scaling or vertical shifts. Minimal horizontal corrections preserve ink at cell boundaries. Runtime integration requires the accompanying new advances/bearings, not the old font metrics. Unmapped symbols retain native pixels. RGBA texture has the original bottom-up orientation; comparison is upright.'}
    (out/'details.json').write_text(json.dumps(info, indent=2)+'\n', encoding='utf-8')
    with (out/'character-map.csv').open('w', encoding='utf-8-sig', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=tuple(slot_audit[0]))
        writer.writeheader()
        writer.writerows(slot_audit)
    fallbacks = [row for row in slot_audit if row['source'] == 'native']
    lines = ['# Font slot verification', '',
             f'TTF slots: {len(available)+len(badges)}. Native fallback slots: {len(fallbacks)}.',
             'The original byte layout, repeated glyphs, one global font size,',
             'origin, baseline, and x8 reference guides are retained.', '',
             '## Native fallback slots', '', '| Slot | Character or picture | Reason |',
             '|---|---|---|']
    for row in fallbacks:
        lines.append(f"| {row['slot']} | {row['character'] or row['name']} | {row['reason']} |")
    lines += ['', '## Placement', '',
              'One shared baseline and size are retained. Only horizontal shifts',
              'are applied where needed to keep actual ink inside a slot.',
              'The separated guide retains vertical overhangs in its gutters.',
              f'Runtime texture ready: {not vertical_overflows}.']
    if badge_settings:
        lines += [f'SP/DEL/END use one shared {badge_size}-pixel TTF size and',
                  'one shared smaller-label baseline within their original badge areas.']
    if vertical_overflows:
        lines += ['A runtime texture is not exported while ink exceeds the native',
                  'cell height at the requested shared size and baseline. The clean',
                  'atlas is a cell-bounded comparison; use the separated guide to',
                  'inspect the complete characters. No vertical per-glyph adjustment',
                  'or per-glyph resizing is applied.']
    (out/'character-map.md').write_text('\n'.join(lines)+'\n', encoding='utf-8')
    print(json.dumps(info))
    print(f'TTF slots: {len(available)+len(badges)}; native fallback slots: {len(fallbacks)}; all {count} slots classified.')
    print(out)


if __name__ == '__main__':
    main()
