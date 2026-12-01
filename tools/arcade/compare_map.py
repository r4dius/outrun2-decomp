#!/usr/bin/env python3
"""Make a two-layer Blender comparison from the player's own PC and arcade files.

Example: python tools/arcade/compare_map.py --pc-game GAME --arcade-data DATA
    --stage lasv --blender BLENDER --out comparison.blend

The OBJ exporter exports the course and environment model files, not runtime
placement, section visibility, collision, animation, or node matrices.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import zlib


def find_casefold(directory, name):
    matches = [p for p in directory.iterdir() if p.name.casefold() == name.casefold()]
    if len(matches) != 1:
        raise ValueError(f"Expected exactly one {name!r} in {directory}; found {len(matches)}")
    return matches[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--pc-game', required=True, type=Path)
    parser.add_argument('--arcade-data', required=True, type=Path)
    parser.add_argument('--stage', required=True, help='stage identifier, for example lasv')
    parser.add_argument('--blender', required=True, type=Path)
    parser.add_argument('--out', required=True, type=Path)
    args = parser.parse_args()
    stage = args.stage.lower()
    if not stage.isascii() or not stage.isalnum():
        parser.error('stage must be an ASCII alphanumeric identifier')
    pc_root, arcade, blender, output = (p.expanduser().resolve() for p in
                                      (args.pc_game, args.arcade_data, args.blender, args.out))
    if output.suffix.lower() != '.blend':
        parser.error('output must be a .blend file')
    if output.exists():
        parser.error('output already exists; choose a new file to preserve it')
    if not pc_root.is_dir() or not arcade.is_dir() or not blender.is_file():
        parser.error('PC folder, arcade data folder or Blender executable does not exist')
    pc_stage = find_casefold(find_casefold(pc_root, 'stage'), stage)

    # These modules read the arcade path from the environment when imported.
    os.environ['OR2_PC_GAME'] = str(pc_root)
    os.environ['OR2_ARCADE_DATA'] = str(arcade)
    from arcade_model import convert
    from arcade_model_table import load_table
    from pmt_obj import export

    table = load_table()
    parts = []
    with tempfile.TemporaryDirectory(prefix='outrun-map-') as tmp:
        tmp = Path(tmp)
        for part in ('cs_cs', 'cs_env'):
            stem = f'{part}_{stage}'
            pc_file = find_casefold(pc_stage, f'{stem}_pmt.sz')
            arcade_file = find_casefold(arcade, f'{stem}_xmt.gz')
            rel = f'stage/{stage}/{stem}_pmt.sz'
            entry = table.get(rel)
            if not entry or entry[0] != 'order':
                raise ValueError(f'No supported course conversion in the model table: {rel}')
            pc_bytes = pc_file.read_bytes()
            converted = convert(stem, entry[1], pc_order=zlib.decompress(pc_bytes),
                                pc_objects=entry[2])
            converted_file = tmp / f'{stem}_arcade_pmt.sz'
            converted_file.write_bytes(zlib.compress(converted, 6))
            models = {}
            for side, source in (('PC', pc_file), ('Arcade', converted_file)):
                folder = tmp / side / part
                counts = export(str(source), str(folder), stem)
                models[side] = {'obj': str(folder / f'{stem}.obj'), 'counts': counts}
            parts.append({'part': part, 'models': models,
                          'pc_sha256': hashlib.sha256(pc_bytes).hexdigest(),
                          'arcade_sha256': hashlib.sha256(arcade_file.read_bytes()).hexdigest()})

        manifest = tmp / 'manifest.json'
        manifest.write_text(json.dumps({'stage': stage, 'parts': parts, 'output': str(output)},
                                       ensure_ascii=False), encoding='utf-8')
        output.parent.mkdir(parents=True, exist_ok=True)
        script = Path(__file__).with_name('compare_map_blender.py')
        subprocess.run([str(blender), '--background', '--factory-startup', '--python', str(script),
                        '--', str(manifest)], check=True, timeout=300)
    if not output.is_file() or output.stat().st_size == 0:
        raise RuntimeError('Blender did not create the comparison file')
    print(f'Created {output}')


if __name__ == '__main__':
    main()
