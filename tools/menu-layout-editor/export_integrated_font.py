"""Export the integrated atlas and its actual positioning, without retail metrics."""
from pathlib import Path
import csv
import json
import math
from PIL import Image, ImageDraw
from font9_mapping import characters, TEXT_BADGES

ROOT = Path(__file__).resolve().parents[2]
ASSETS = ROOT / 'assets/enhancements/fonts'
OUTPUT = ROOT / 'work/menu-layout-editor/font-integration'


def main():
    OUTPUT.mkdir(parents=True, exist_ok=True)
    info = json.loads((ASSETS/'font9.json').read_text())
    atlas = Image.open(ASSETS/'font9.png').convert('RGBA')
    scale, cell, gutter = info['scale'], info['cell']*info['scale'], 8
    pitch = cell+gutter
    sheet = Image.new('RGB', (gutter+16*pitch, gutter+12*pitch), (65, 125, 175))
    guide = sheet.copy()
    clean = atlas.copy()
    clean.paste((0, 0, 0), (0, 0, atlas.width, atlas.height))
    clean.putalpha(atlas.getchannel('A'))
    clean.save(OUTPUT/'font9-atlas-x8.png')
    rows, layout = [], []
    glyphs = characters()
    for index, record in enumerate(info['glyphs']):
        col, row = index&15, index>>4
        x, y = gutter+col*pitch, gutter+row*pitch
        alpha = atlas.getchannel('A').crop((col*cell, row*cell, (col+1)*cell, (row+1)*cell))
        pen = -record['offsetX']*scale
        end = pen+record['advance']*scale
        background = Image.new('RGB', (cell, cell), (65, 125, 175))
        if end>pen:
            ImageDraw.Draw(background).rectangle((math.floor(pen), 0, min(cell-1, math.ceil(end)-1), cell-1), fill='white')
        background.paste((0, 0, 0), (0, 0, cell, cell), alpha)
        sheet.paste(background, (x, y))
        guide.paste(background, (x, y))
        draw = ImageDraw.Draw(guide)
        draw.line((x+pen, y, x+pen, y+cell-1), fill=(205, 35, 145))
        draw.line((x+end, y, x+end, y+cell-1), fill=(230, 125, 0))
        baseline=record.get('baselinePixels',info['baselinePixels'])
        draw.line((x, y+baseline, x+cell-1, y+baseline), fill=(0, 170, 175))
        # The original image primitive excludes one logical texel on the right.
        draw.line((x+cell-scale, y, x+cell-scale, y+cell-1), fill=(215, 50, 45))
        bounds = record['inkBoundsPixels']
        if bounds:
            left = record['offsetX']+bounds[0]/scale
            right = record['advance']-record['offsetX']-bounds[2]/scale
        else:
            left, right = 0, record['advance']
        code = record['slot']
        rows.append({'slot':f'{code:02X}', 'character':TEXT_BADGES.get(code, glyphs.get(code, '')),
                     'kind':record['kind'], 'advance_x8':record['advance']*scale,
                     'left_padding_x8':left*scale, 'right_padding_x8':right*scale,
                     'packing_offset_x8':record['offsetX']*scale,
                     'baseline_x8':baseline})
        layout.append({'slot':code, 'rect':[x,y,cell,cell], 'penX':pen,
                       'advanceEndX':end, 'inkBounds':bounds})
    sheet.save(OUTPUT/'font9-editable-x8.png')
    guide.save(OUTPUT/'font9-padding-x8.png')
    with (OUTPUT/'font9-padding.csv').open('w', newline='', encoding='utf-8-sig') as stream:
        writer=csv.DictWriter(stream, fieldnames=list(rows[0]));writer.writeheader();writer.writerows(rows)
    (OUTPUT/'font9-map-layout.json').write_text(json.dumps(layout,indent=2)+'\n')
    (OUTPUT/'FONT-MAP.txt').write_text(
        'Integrated menu font, exact x8 export\n\n'
        'font9-atlas-x8.png: exact runtime atlas, black ink on transparency.\n'
        'font9-editable-x8.png: separated cells for artwork editing, with no guide lines.\n'
        'font9-padding-x8.png: same separated cells with positioning guides.\n'
        'White: advance area. Blue: outside that area and between cells.\n'
        'Magenta: pen origin. Orange: next character origin. Cyan: baseline (common for letters).\n'
        'Red: native right sampling limit. No current glyph crosses it.\n'
        'One game unit equals eight pixels here; the gutter is eight pixels.\n'
        'Letters share one 112-pixel size and baseline. They are never resized individually.\n'
        'Badges SP/DEL/END deliberately use a smaller common text size.\n'
        'font9-padding.csv records exact fractional widths and side bearings in x8 pixels.\n'
        'Negative padding means intentional ink overhang, not clipping.\n'
        'Cells run from slot 20 through DF, left to right, sixteen per row.\n\n'
        'Edit the TTF for ordinary glyph shapes, side bearings and advances.\n'
        'Keep vertical alignment global. The eleven authored symbols are stored separately\n'
        'in assets/enhancements/fonts/symbols.png. Keep a copy of a modified inspection PNG;\n'
        'inspection sheets are not loaded directly as runtime textures.\n', encoding='utf-8')
    print('Exported the exact x8 atlas, editable map, padding guide and fractional metrics.')


if __name__=='__main__':
    main()
