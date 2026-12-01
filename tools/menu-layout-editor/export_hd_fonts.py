"""Extract font atlases from a locally owned HD GUI pack without resampling.

The optional x8 menu sheet uses the same native reference advances and slot
positions as export_font_comparison.py. Pack assets remain local in work/.
"""
from __future__ import annotations

import argparse
import hashlib
import io
import json
from pathlib import Path
import struct
from zipfile import ZipFile

from PIL import Image, ImageDraw

REPO = Path(__file__).resolve().parents[2]
FONT_HASHES = (
    '7B65A191', 'CE41E71C', 'D7CE8BC3', '23DDB6EC', 'B3ED3652',
    'FDC6BAD7', 'B7EEB2D9', 'E86D77E8', '6B8ED9DA', '20389D70',
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--pack', type=Path, required=True)
    parser.add_argument('--output', type=Path,
                        default=REPO/'work/menu-layout-editor/font-export/hd-gui')
    parser.add_argument('--reference', type=Path,
                        default=REPO/'work/menu-layout-editor/font-export/details.json')
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    rows = []
    with ZipFile(args.pack) as archive:
        for entry in archive.infolist():
            path = Path(entry.filename.replace('\\', '/'))
            if path.parent.name.lower() != 'spr_font_xst' or path.suffix.lower() != '.dds':
                continue
            fields = path.stem.split('_')
            texture_hash = fields[-2].upper()
            if texture_hash not in FONT_HASHES:
                continue
            font_id = FONT_HASHES.index(texture_hash)
            original_size = tuple(map(int, fields[-1].split('x')))
            data = archive.read(entry)
            height, width = struct.unpack_from('<II', data, 12)
            atlas = Image.open(io.BytesIO(data)).convert('RGBA').transpose(Image.Transpose.FLIP_TOP_BOTTOM)
            assert atlas.size == (width, height)
            output = f'font-{font_id:02d}-{width}x{height}.png'
            atlas.save(args.output/output)
            # Verify that the PNG preserves the decoded pixels and alpha exactly.
            assert Image.open(args.output/output).tobytes() == atlas.tobytes()
            factor = (width/original_size[0], height/original_size[1])
            row = {'font': font_id, 'entry': entry.filename, 'originalSize': original_size,
                   'packSize': atlas.size, 'scale': factor, 'png': output,
                   'ddsSha256': hashlib.sha256(data).hexdigest()}
            if font_id == 9:
                alpha = atlas.getchannel('A')
                paper = Image.new('RGB', atlas.size, 'white')
                paper.paste('black', (0, 0), alpha)
                paper.save(args.output/'menu-font-native.png')
                row['cellPixels'] = [int(17*factor[0]), int(17*factor[1])]
                h = alpha.crop((8*row['cellPixels'][0], 2*row['cellPixels'][1],
                                9*row['cellPixels'][0], 3*row['cellPixels'][1])).getbbox()
                row['visibleHHeight'] = h[3]-h[1] if h else None
                if args.reference.is_file():
                    reference = json.loads(args.reference.read_text(encoding='utf-8'))
                    assert reference['gameFont'] == 9 and reference['scale'] == 8
                    target = tuple(reference['scaledAtlas'])
                    enlarged = alpha.resize(target, Image.Resampling.NEAREST)
                    paper = Image.new('RGB', target, 'white')
                    paper.paste('black', (0, 0), enlarged)
                    paper.save(args.output/'menu-font-x8.png')
                    cw, ch = reference['guideCellPixels']
                    gap = reference['guideGutterPixels']
                    grid = Image.new('RGB', target, tuple(reference['guideBackgroundRgb']))
                    draw = ImageDraw.Draw(grid)
                    for index, advance in enumerate(reference['guideReferenceAdvancePixels']):
                        col, row_index = index & 15, index >> 4
                        x, y = gap+col*(cw+gap), gap+row_index*(ch+gap)
                        left = x+reference['guidePenOffsetPixels'][index]
                        if advance:
                            draw.rectangle((left, y, left+advance-1, y+ch-1), fill='white')
                        tile = enlarged.crop((col*cw, row_index*ch, (col+1)*cw, (row_index+1)*ch))
                        grid.paste('black', (x, y, x+cw, y+ch), tile)
                    grid.save(args.output/'menu-font-x8-grid.png')
                    row['comparison'] = 'x8 is a nearest-neighbor 2x enlargement of the pack; no extra detail.'
            rows.append(row)
    rows.sort(key=lambda row: row['font'])
    present = {row['font'] for row in rows}
    missing = [i for i in range(10) if i not in present]
    (args.output/'sizes.json').write_text(json.dumps({'fonts': rows, 'notReplacedByPack': missing}, indent=2)+'\n', encoding='utf-8')
    lines = ['# HD GUI font extraction', '',
             'PNG files retain the decoded DDS pixels and alpha, flipped upright.',
             'No font file, game asset, or pack has been modified.', '',
             '| Font | Original atlas | Pack atlas | Scale |',
             '|---|---|---|---|']
    for row in rows:
        original = ' x '.join(map(str, row['originalSize']))
        size = ' x '.join(map(str, row['packSize']))
        lines.append(f"| {row['font']} | {original} | {size} | {row['scale'][0]:g}x |")
    lines += ['', 'Font 9 is the menu font. Its pack cells are 68 x 68 pixels.',
              'menu-font-native.png shows black glyphs on white at the pack resolution.',
              'menu-font-x8-grid.png uses the same positions and original reference',
              'advances as the existing x8 comparisons. It doubles the x4 pack',
              'with nearest-neighbor sampling; this does not add detail.',
              f'Font IDs not replaced by this pack: {missing}.', '']
    (args.output/'README.md').write_text('\n'.join(lines), encoding='utf-8')
    for row in rows:
        print(f"Font {row['font']}: {tuple(row['packSize'])}, scale {row['scale'][0]:g}x")
    print('Not replaced:', missing)
    print(args.output.resolve())


if __name__ == '__main__':
    main()
