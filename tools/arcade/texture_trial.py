"""Create a reversible, single-texture HD-pack trial from owned game artwork.

Example: texture_trial.py --pc-game GAME --arcade-data DATA --runtime PORT
  --stage alpi --target-slot 30 --source-slot 19 --name alpine-terrain-trial
Select that name under HD PACK. Select Off to restore the original picture.
Use --image PNG to test edited artwork, or --tile-x/--tile-y to adapt its scale.
No source asset or UV is modified. The manifest retains exact source hashes.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import re
import struct
import zlib

from PIL import Image
import arcade_model
from arcade_common import arcade_textures_all, xxh32
from arcade_model_table import load_table
from extract_3d import pmt_textures
from map_viewer_data import find_case
from pmt_obj import dds_png


def bank(pc_game, arcade_data, stage, part, selection):
    folder = find_case(find_case(pc_game, 'stage'), stage)
    stem = f'{part}_{stage}'
    pc = zlib.decompress(find_case(folder, stem + '_pmt.sz').read_bytes())
    if selection == 'pc':
        return pc
    table = load_table(str(Path(__file__).resolve().parents[2] /
                           'src/enhancements/arcade_model_table.inc'))
    entry = table[f'stage/{stage}/{stem}_pmt.sz']
    if entry[0] != 'order':
        raise ValueError('This bank does not use the course conversion layout')
    arcade_model.DATA = str(arcade_data)
    return arcade_model.convert(stem, entry[1], pc_order=pc, pc_objects=entry[2])


def encode_dds(image):
    """BGRA8 with a complete mip chain, preserving alpha and stored row order."""
    image = image.convert('RGBA')
    width, height = image.size
    levels = 1 + int(math.log2(max(width, height)))
    header = bytearray(128)
    struct.pack_into('<4s7I', header, 0, b'DDS ', 124, 0x2100f,
                     height, width, width * 4, 0, levels)
    struct.pack_into('<8I', header, 76, 32, 0x41, 0, 32,
                     0xff0000, 0xff00, 0xff, 0xff000000)
    struct.pack_into('<I', header, 108, 0x401008)
    data = bytearray(header)
    for _ in range(levels):
        data.extend(image.tobytes('raw', 'BGRA'))
        image = image.resize((max(1, image.width // 2), max(1, image.height // 2)),
                             Image.Resampling.LANCZOS)
    return bytes(data)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--pc-game', required=True, type=Path)
    p.add_argument('--arcade-data', required=True, type=Path)
    p.add_argument('--runtime', required=True, type=Path)
    p.add_argument('--stage', required=True)
    p.add_argument('--part', default='cs_cs', choices=('cs_cs', 'cs_env'))
    p.add_argument('--target-set', choices=('pc', 'arcade'), default='arcade')
    p.add_argument('--target-slot', required=True, type=int)
    p.add_argument('--source-set', choices=('pc', 'arcade'), default='arcade')
    source = p.add_mutually_exclusive_group(required=True)
    source.add_argument('--source-slot', type=int)
    source.add_argument('--image', type=Path)
    p.add_argument('--name', required=True)
    p.add_argument('--tile-x', type=int, default=1, choices=range(1, 17))
    p.add_argument('--tile-y', type=int, default=1, choices=range(1, 17))
    p.add_argument('--crop', help='Upright source rectangle: left,top,width,height')
    a = p.parse_args()
    if not re.fullmatch(r'[a-z0-9-]+', a.name) or not re.fullmatch(r'[a-z0-9]+', a.stage):
        p.error('Use lowercase English letters, digits and hyphens for the pack name')
    target = pmt_textures(bank(a.pc_game, a.arcade_data, a.stage, a.part, a.target_set))[a.target_slot]
    if not target or struct.unpack_from('<I', target, 112)[0] & 0x200:
        p.error('Select a decodable 2D target texture')
    if a.image:
        raw_source = a.image.read_bytes()
        image = Image.open(a.image).convert('RGBA')
        source_label = str(a.image)
    elif a.source_set == 'pc':
        raw_source = pmt_textures(bank(a.pc_game, a.arcade_data, a.stage, a.part, 'pc'))[a.source_slot]
        image = dds_png(raw_source)
        source_label = f'PC {a.part}_{a.stage} slot {a.source_slot}'
    else:
        archive = find_case(a.arcade_data, f'{a.part}_{a.stage}_xmt.gz')
        raw_source = next(row[4] for row in arcade_textures_all(str(archive)) if row[0] == a.source_slot)
        image = dds_png(raw_source)
        source_label = f'Arcade {a.part}_{a.stage} original slot {a.source_slot}'
    if image is None:
        p.error('The selected source cannot be decoded')
    image = image.convert('RGBA')
    source_size = image.size
    crop = None
    if a.crop:
        try:
            left, top, w, h = map(int, a.crop.split(','))
            if min(left, top) < 0 or min(w, h) <= 0 or left+w > image.width or top+h > image.height:
                raise ValueError()
        except ValueError:
            p.error('Crop must be a positive rectangle within the source image')
        crop = [left, top, w, h]
        image = image.crop((left, top, left+w, top+h))
    original = dds_png(target)
    tiled = Image.new('RGBA', image.size)
    tile = image.resize((max(1, image.width // a.tile_x), max(1, image.height // a.tile_y)), Image.Resampling.LANCZOS)
    for y in range(0, image.height, tile.height):
        for x in range(0, image.width, tile.width):
            tiled.paste(tile, (x, y))
    width, height = struct.unpack_from('<II', target, 12)[::-1]
    name = f'{xxh32(target):08X}_{width}x{height}.dds'
    folder = a.runtime.resolve() / 'packs' / a.name
    folder.mkdir(parents=True, exist_ok=True)
    output = encode_dds(tiled.transpose(Image.Transpose.FLIP_TOP_BOTTOM))
    (folder / name).write_bytes(output)
    for filename, preview in [('original.png', original), ('replacement.png', tiled),
                              (name[:-4]+'-original.png', original),
                              (name[:-4]+'-replacement.png', tiled)]:
        preview.save(folder / filename)
    manifest = {'scope': 'Optional artwork trial; not a claim of reference-image equality',
                'stage': a.stage, 'target_set': a.target_set, 'target_slot': a.target_slot,
                'target_dds_sha256': hashlib.sha256(target).hexdigest(),
                'source': source_label, 'source_sha256': hashlib.sha256(raw_source).hexdigest(),
                'source_size': source_size, 'crop': crop, 'output_size': image.size,
                'tiles': [a.tile_x, a.tile_y],
                'orientation': 'Upright editing/preview, original bottom-up DDS row order',
                'pack_file': name, 'output_sha256': hashlib.sha256(output).hexdigest(),
                'enable': 'hd_pack=' + a.name, 'restore': 'hd_pack=off'}
    manifest.update(original_preview=name[:-4]+'-original.png',
                    replacement_preview=name[:-4]+'-replacement.png')
    prior = folder / 'trial.json'
    entries = []
    if prior.exists():
        previous = json.loads(prior.read_text(encoding='utf-8'))
        entries = previous.get('textures', [previous])
    entries = [entry for entry in entries if entry.get('pack_file') != name]
    entries.append(dict(manifest))
    manifest['textures'] = entries
    (folder / 'trial.json').write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(manifest))


if __name__ == '__main__':
    main()
