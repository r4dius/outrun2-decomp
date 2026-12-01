"""Export retail and integrated menu fonts on an identical Photoshop canvas."""
from pathlib import Path
import io
import json
import math
import struct
import zlib
import zipfile

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[2]
OUTPUT = ROOT / 'work/menu-layout-editor/font-overlay'
SCALE = 8
CELL = 160
GUTTER = 8
PEN = 16
BASELINE = 112
SIZE = (GUTTER + 16 * (CELL + GUTTER), GUTTER + 12 * (CELL + GUTTER))


def main():
    cache = (ROOT / 'work/ps5perf/20261112-startup-traffic-distance/runtime/OR2006C2C.cache').read_bytes()
    if cache[:8] != b'OR2IMG1\0':
        raise ValueError('Expected an owned game image cache')
    exe = zlib.decompress(cache[64:])
    address = struct.unpack_from('<I', exe, 0x76f7b8 + 9 * 4 - 0x400000)[0]
    token, mapping, _, width, height, first, spacing, _, count = struct.unpack_from(
        '<IIIhhiiii', exe, address - 0x400000)
    source = zlib.decompress((ROOT / 'work/enhancements/wingame/Sprite/spr_font_xst.sz').read_bytes())
    offsets, cursor = [], 0
    while (cursor := source.find(b'DDS ', cursor)) >= 0:
        offsets.append(cursor)
        cursor += 4
    retail = Image.open(io.BytesIO(source[offsets[token]:])).convert('RGBA').transpose(
        Image.Transpose.FLIP_TOP_BOTTOM).getchannel('A')
    assets = ROOT / 'assets/enhancements/fonts'
    info = json.loads((assets / 'font9.json').read_text())
    current = Image.open(assets / 'font9.png').convert('RGBA').getchannel('A')
    assert first == 32 and count == len(info['glyphs']) == 192 and info['scale'] == SCALE
    OUTPUT.mkdir(parents=True, exist_ok=True)
    masks = {name: Image.new('L', SIZE) for name in ('original', 'new')}
    sheets = {name: Image.new('RGB', SIZE, (65, 125, 175)) for name in masks}
    layout = []
    for index, record in enumerate(info['glyphs']):
        assert record['slot'] == first + index
        col, row = index % 16, index // 16
        x, y = GUTTER + col * (CELL + GUTTER), GUTTER + row * (CELL + GUTTER)
        offset, advance = struct.unpack_from('<bb', exe, mapping - 0x400000 + index * 2)
        native = retail.crop((col * width, row * height, (col + 1) * width, (row + 1) * height))
        native = native.resize((width * SCALE, height * SCALE), Image.Resampling.NEAREST)
        packed_cell = info['cell'] * SCALE
        custom = current.crop((col * packed_cell, row * packed_cell,
                               (col + 1) * packed_cell, (row + 1) * packed_cell))
        entries = (
            ('original', native, -offset * SCALE,
             (int(width * .3) if record['slot'] == 32 else advance + spacing) * SCALE),
            ('new', custom, round(record['offsetX'] * SCALE), record['advance'] * SCALE),
        )
        for name, tile, bearing, next_pen in entries:
            local = Image.new('L', (CELL, CELL))
            ink = tile.getbbox()
            if ink and not (0 <= PEN + bearing + ink[0] < PEN + bearing + ink[2] <= CELL
                            and 0 <= ink[1] < ink[3] <= CELL):
                raise ValueError(f'{name} slot {record["slot"]:02X} would be clipped')
            local.paste(tile, (PEN + bearing, 0))
            masks[name].paste(local, (x, y))
            draw = ImageDraw.Draw(sheets[name])
            if next_pen > 0:
                draw.rectangle((x + PEN, y, x + PEN + math.ceil(next_pen) - 1, y + CELL - 1), fill='white')
            sheets[name].paste('black', (x, y, x + CELL, y + CELL), local)
        layout.append({'slot': record['slot'], 'cell': [x, y, CELL, CELL], 'pen': [x + PEN, y],
                       'baselineY': y + BASELINE})
    for name, mask in masks.items():
        transparent = Image.new('RGBA', SIZE, (0, 0, 0, 0))
        transparent.putalpha(mask)
        transparent.save(OUTPUT / f'{name}-x8-transparent.png')
        sheets[name].save(OUTPUT / f'{name}-x8-padding.png')
    # This optional common layer has precisely the same guides for both fonts.
    guides = Image.new('RGBA', SIZE)
    draw = ImageDraw.Draw(guides)
    for entry in layout:
        x, y, w, h = entry['cell']
        draw.rectangle((x, y, x + w - 1, y + h - 1), outline=(150, 150, 150, 160))
        draw.line((x + PEN, y, x + PEN, y + h - 1), fill=(205, 35, 145, 255))
        draw.line((x, y + BASELINE, x + w - 1, y + BASELINE), fill=(0, 170, 175, 255))
    guides.save(OUTPUT / 'shared-guides.png')
    (OUTPUT / 'layout.json').write_text(json.dumps(layout, indent=2) + '\n', encoding='utf-8')
    (OUTPUT / 'README.txt').write_text(
        f'Original / integrated menu font, exact x8 overlay\n\n'
        f'Both canvases: {SIZE[0]} x {SIZE[1]} pixels. Slots 20-DF, 16 columns.\n'
        f'Cell: {CELL} x {CELL}. Gutter: {GUTTER}. Shared pen X: {PEN}.\n'
        'Import both transparent PNGs as layers at X=0, Y=0, scale=100%.\n'
        'Use shared-guides.png as an optional third layer at the same origin.\n'
        'The original pixels are enlarged with nearest-neighbor sampling.\n'
        'The new font is copied from the integrated runtime atlas, not rendered again.\n'
        'Actual horizontal bearings and individual advances are preserved.\n'
        'There is no per-character scaling or vertical realignment.\n'
        'The padding sheets use white for the font advance and blue outside it.\n'
        'Both sheets keep the same pen position, even where character widths differ.\n'
        'The larger common cell preserves every glyph without clipping.\n'
        'These inspection sheets are not runtime texture replacements.\n', encoding='utf-8')
    with zipfile.ZipFile(OUTPUT / 'photoshop-font-maps-x8.zip', 'w', zipfile.ZIP_DEFLATED) as archive:
        for path in sorted(OUTPUT.iterdir()):
            if path.suffix in ('.png', '.txt', '.json'):
                archive.write(path, path.name)
    print(f'Exported both maps: {SIZE[0]} x {SIZE[1]}, 192 slots, no clipped glyphs.')


if __name__ == '__main__':
    main()
