"""Import authored emoji cells without regenerating or overwriting their edited sheet."""
from pathlib import Path
import argparse
import hashlib
import json
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
ASSETS = ROOT / 'assets/enhancements/fonts'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('sheet', type=Path)
    parser.add_argument('--slots', nargs='+', type=lambda s: int(s, 0),
                        default=list(range(190, 196)))
    args = parser.parse_args()
    source = Image.open(args.sheet).convert('RGB')
    if source.size != (4096, 2048):
        raise ValueError('Expected the 4096x2048 original-grid inspection sheet')
    info = json.loads((ASSETS / 'symbols.json').read_text())
    symbols = Image.open(ASSETS / 'symbols.png').convert('RGBA')
    for slot in args.slots:
        if slot not in info['slots']:
            raise ValueError(f'Unregistered authored symbol slot: {slot}')
        index = slot - 32
        x, y = 8 + index % 16 * 144, 8 + index // 16 * 144
        cell = source.crop((x, y, x + 136, y + 136))
        alpha = Image.new('L', (136, 144))
        # Ignore blue inspection guides. Neutral black-on-white pixels carry
        # the authored antialiasing and the emoji's white facial cutouts.
        mask = Image.new('L', cell.size)
        mask.putdata([255 - r if max(r, g, b) - min(r, g, b) < 8 else 0
                      for r, g, b in cell.getdata()])
        alpha.paste(mask, (0, 0))
        if not alpha.getbbox():
            raise ValueError(f'Empty authored symbol slot: {slot}')
        tile = Image.new('RGBA', alpha.size, 'white')
        tile.putalpha(alpha)
        symbols.paste(tile, (info['slots'].index(slot) * 136, 0))
    symbols.save(ASSETS / 'symbols.png')
    info['sourceSheetSha256'] = hashlib.sha256(args.sheet.read_bytes()).hexdigest()
    info['updatedSlots'] = args.slots
    (ASSETS / 'symbols.json').write_text(json.dumps(info, indent=2) + '\n')
    print(f'Imported {len(args.slots)} authored symbols; source sheet preserved.')


if __name__ == '__main__':
    main()
