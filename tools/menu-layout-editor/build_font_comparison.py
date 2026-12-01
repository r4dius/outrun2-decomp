"""Export paired native menu previews and a local full-resolution comparison page."""
from pathlib import Path
import argparse
import io
import json
import math
import struct
import zlib
import numpy as np
from PIL import Image, ImageChops
import server

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'work/menu-font-comparison'


def scene_title(raw, scene):
    special = {107: 'License card', 110: 'License selection list',
               114: 'License card / create', 117: 'License card / edit',
               129: 'License card / profile'}
    if scene in special:
        return special[scene]
    labels = json.loads((Path(__file__).with_name('sprite_labels.json')).read_text(encoding='utf-8'))
    index = {(e['token'] & 65535, tuple(e['rect'])): e['text'] for e in labels if e['token'] >> 16 == 0x44}
    word = lambda p: struct.unpack_from('<I', raw, p)[0]
    address = word(scene*4)
    names = []
    for i in range(word(address+8)):
        footage = word(address+12)+i*24
        for j in range(word(footage+12)):
            frame = word(footage+16)+j*20
            rect = tuple(struct.unpack_from('<4f', raw, frame+4))
            text = index.get((word(frame), rect))
            if text and text not in names:
                names.append(text)
    title = ' / '.join(n.replace('\n', ' ') for n in names[:3])
    return (title[:110] if title else 'Menu artwork') + f' [{scene:03}]'


def raster(data, cache, output, left_label='RESET'):
    canvas = Image.new('RGBA', (1920, 1080), '#41494c')
    factor, pad = 1080 / 480, 240
    textures, borders = {}, {}
    for quad in data['quads']:
        token = quad['texture']
        if token not in textures:
            raw = (cache / f'{token}.rgba').read_bytes()
            w, h = struct.unpack_from('<II', raw)
            textures[token] = Image.frombytes('RGBA', (w, h), raw[8:])
            borders[token] = Image.fromarray(np.pad(np.asarray(textures[token]), ((2, 2), (2, 2), (0, 0)), mode='edge'))
        texture = textures[token]
        vertices = quad['vertices']
        x0 = max(0, math.floor(min(v[0] for v in vertices) * factor + pad))
        y0 = max(0, math.floor(min(v[1] for v in vertices) * factor))
        x1 = min(1920, math.ceil(max(v[0] for v in vertices) * factor + pad))
        y1 = min(1080, math.ceil(max(v[1] for v in vertices) * factor))
        if x1 <= x0 or y1 <= y0:
            continue
        xy = np.array([[v[0] * factor + pad - x0, v[1] * factor - y0, 1]
                       for v in vertices[:3]])
        uv = np.array([[v[2] * texture.width, v[3] * texture.height]
                       for v in vertices[:3]])
        try:
            coefficients = np.linalg.solve(xy, uv)
        except np.linalg.LinAlgError:
            continue
        # Preserve the native clamped stretch column of window-edge sprites.
        for axis in range(2):
            if np.ptp(uv[:, axis]) < 1e-5:
                coefficients[2, axis] -= .5
        # Replicated border texels reproduce D3D's clamped one-column samples.
        padded = borders[token]
        coefficients[2] += 2
        tile = padded.transform((x1 - x0, y1 - y0), Image.Transform.AFFINE,
                                 tuple(coefficients[:, 0]) + tuple(coefficients[:, 1]),
                                 Image.Resampling.BILINEAR)
        color = vertices[0][4]
        channels = tile.split()
        tile = Image.merge('RGBA', [channel.point(lambda p, c=(color >> shift) & 255: p*c//255)
                                    for channel, shift in zip(channels, (16, 8, 0, 24))])
        canvas.alpha_composite(tile, (x0, y0))
    for x, y, size, left in data.get('icons', []):
        name = ('cross' if left_label in ('SELECT', 'SAVE', 'YES') else 'triangle') if left else 'circle'
        icon = Image.open(ROOT / 'assets/enhancements/buttons/custom/ps' / f'{name}.png').convert('RGBA')
        icon.thumbnail((round(size*factor), round(size*factor)), Image.Resampling.LANCZOS)
        canvas.alpha_composite(icon, (round(x*factor+pad-icon.width/2), round(y*factor-icon.height/2)))
    canvas.convert('RGB').save(output, quality=94)


def export_previews():
    raw = zlib.decompress((ROOT / 'work/enhancements/wingame/Sprani/ani_SPRANI_SUMO_FE_CVT.sz').read_bytes())[4:]
    word = lambda p: struct.unpack_from('<I', raw, p)[0]
    entries = []
    for original in (True, False):
        side = 'before' if original else 'after'
        cache = OUT / side / 'preview-data'
        cache.mkdir(parents=True, exist_ok=True)
        server.CACHE = cache
        native = server.Native(ROOT / 'work/arcade-report/lasv-dev-build/Release/menu_layout_preview.exe',
                               ROOT / 'work/enhancements/wingame',
                               ROOT / 'work/ps5perf/20261112-startup-traffic-distance/runtime/OR2006C2C.cache',
                               original)
        try:
            for ident, menu in native.menus.items():
                profile = server.profile(native.menus)
                result = native.render(dict(menu=ident, profile=profile))
                path = OUT / side / f'preview-{ident}.jpg'
                raster(result, cache, path, menu['left'])
                if original:
                    entries.append(dict(id=f'preview-{ident}', group='Native option previews',
                                        title=menu['title'], before=f'before/{path.name}', after=f'after/{path.name}'))
            # Every authored frontend scene, including licence and network
            # screens, can be inspected independently of navigation/unlocks.
            for scene in range(224):
                address = word(scene*4)
                root = word(address+4) + (word(address)-1)*36
                frames = struct.unpack_from('<f', raw, root+8)[0]
                frame = min(60, max(0, int(frames)-1)//2)
                destination = cache / 'scene.json'
                native.send(f'SCENE\t{0x440000+scene} {frame} {destination}')
                result = json.loads(destination.read_text())
                if not result['quads']:
                    continue
                path = OUT / side / f'scene-{scene:03}.jpg'
                raster(result, cache, path)
                if original:
                    entries.append(dict(id=f'scene-{scene:03}', group='Authored frontend scenes',
                                        title=scene_title(raw, scene),
                                        before=f'before/{path.name}', after=f'after/{path.name}'))
        finally:
            native.close()
    return entries


def page(entries):
    # Actual game captures are registered separately after their navigation
    # routes have been visually checked. Preview scenes are never called runs.
    manifest = OUT / 'game-screens.json'
    if manifest.exists():
        entries = json.loads(manifest.read_text()) + entries
    (OUT / 'comparison-data.json').write_text(json.dumps(entries, indent=2))
    template = (Path(__file__).with_name('font-comparison.html')).read_text(encoding='utf-8')
    (OUT / 'index.html').write_text(template.replace('/*COMPARISON_DATA*/[]', json.dumps(entries)), encoding='utf-8')
    print(f'{len(entries)} paired views: {OUT / "index.html"}')


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--page-only', action='store_true')
    args = parser.parse_args()
    if args.page_only:
        entries = json.loads((OUT / 'comparison-data.json').read_text())
        entries = [e for e in entries if e['group'] != 'Game captures']
    else:
        entries = export_previews()
    page(entries)


if __name__ == '__main__':
    main()
