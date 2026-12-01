#!/usr/bin/env python3
"""Render authored RobMotion samples on the owned PC flagman mesh in Blender.

Usage: python tools/flagman_preview.py GAME_DIR POSES_JSON OUTPUT_DIR --blender BLENDER
The poses come from test_flagman_animations GAME_DIR POSES_JSON. No game process
or game asset is changed. The preview uses the original mesh and skin palettes;
flag cloth samples use the native simulation. Race lighting and ground shadows
require gameplay validation.
"""
import argparse
import json
from pathlib import Path
import struct
import subprocess
import sys
import zlib


def prepare(game, poses, output, yaw=0, selected=None, start=0, end=None, fps=15):
    from PIL import Image
    sys.path.insert(0, str(Path(__file__).resolve().parent / 'arcade'))
    from pmt_obj import textures, triangles, uv_offset
    variant = json.loads(poses.read_text()).get('variant', 'sp')
    suffix = '_cvt' if variant == 'sp' else ''
    data = zlib.decompress((game / f'Chr/obj_chr_aut04{suffix}_pmt.sz').read_bytes())
    _, _, system_size, video_size = struct.unpack_from('<4I', data)
    s = data[16:16 + system_size]
    v = data[16 + system_size:16 + system_size + video_size]
    u = lambda o: struct.unpack_from('<I', s, o)[0]
    output.mkdir(parents=True, exist_ok=True)
    texture_paths = []
    import io
    for i, dds in enumerate(textures(s, v, u(4), u(8))):
        path = output / f'texture-{i}.png'
        Image.open(io.BytesIO(dds)).convert('RGBA').save(path)
        texture_paths.append(str(path.resolve()))
    objects = []
    for i in range(u(4)):
        o = 24 + i * 60
        info = struct.unpack_from('<13I', s, u(o + 24))
        prims, draws, ranges, groups, mats = (u(o + off) for off in (36, 40, 44, 48, 52))
        meshes = []
        for g in range(info[9]):
            gr = groups + g * 44
            ib, vb, fvf, stride = (u(gr + off) for off in (24, 28, 32, 36))
            vsrc = u(u(u(o + 8) + g * 16) + 4)
            isrc = u(u(u(o + 4) + g * 4) + 4)
            n = vb // stride
            positions = [struct.unpack_from('<3f', v, vsrc + j * stride) for j in range(n)]
            nw = max(0, ((fvf & 14) - 4) // 2)
            weights = [struct.unpack_from('<' + 'f' * nw, v, vsrc + j * stride + 12) if nw else () for j in range(n)]
            uv_at = uv_offset(fvf, stride)
            uv = [struct.unpack_from('<2f', v, vsrc + j * stride + uv_at) for j in range(n)]
            indices = struct.unpack_from('<' + 'H' * (ib // 2), s, isrc)
            faces, materials = [], []
            # Primitive records select group and two draw ranges.
            for pi in range((draws - prims) // 20):
                group, first0, first1, count0, count1 = struct.unpack_from('<5I', s, prims + pi * 20)
                if group != g:
                    continue
                for first, count in ((first0, count0), (first1, count1)):
                    for di in range(first, first + count):
                        base, material, rg = struct.unpack_from('<3I', s, draws + di * 32)
                        kind, range_start, count = struct.unpack_from('<3I', s, ranges + rg * 16)
                        total = count + 2 if kind == 6 else count * (4 if kind == 8 else 3)
                        for tri in triangles(kind, [base + j for j in indices[range_start:range_start + total]]):
                            faces.append(tri)
                            materials.append(u(mats + material * 88 + 24))
            meshes.append(dict(positions=positions, weights=weights, uv=uv, faces=faces, materials=materials))
        objects.append(meshes)
    chr_data = (game / ('Chr/CHR_AUT04_CVT.bin' if variant == 'sp' else 'Chr/CHR_AUT04.bin')).read_bytes()
    h = lambda o: struct.unpack_from('<H', chr_data, o)[0]
    w = lambda o: struct.unpack_from('<I', chr_data, o)[0]
    remap = {h(w(16) + i * 2): i for i in range(h(6))}
    inverse = [struct.unpack_from('<16f', chr_data, w(24) + i * 64) for i in range(h(6))]
    parts = []
    for i in range(h(2)):
        bone, obj = struct.unpack_from('<2I', chr_data, w(8) + i * 8)
        parts.append(dict(object=obj, bones=[bone], inverse=[]))
    for i in range(h(4)):
        at = w(12) + i * 20
        bones = [h(at + 4 + j * 2) for j in range(h(at + 2))]
        parts.append(dict(object=w(at + 16), bones=bones, inverse=[inverse[remap[b]] for b in bones]))
    scene = dict(objects=objects, parts=parts, textures=texture_paths, poses=str(poses.resolve()), variant=variant,
                 yaw=yaw, selected=selected, start=start, end=end, fps=fps)
    path = output / 'scene.json'
    path.write_text(json.dumps(scene), encoding='utf-8')
    return path


def blender_scene(scene_path, output):
    import bpy
    import math
    import numpy as np
    from mathutils import Vector
    scene_data = json.loads(scene_path.read_text())
    pose_data = json.loads(Path(scene_data['poses']).read_text())
    selected = scene_data.get('selected')
    indices = list(range(len(pose_data['clips']))) if selected is None else [selected]
    clips = [pose_data['clips'][i] for i in indices]
    center = (len(clips) - 1) / 2
    fps = scene_data.get('fps', 15)
    sample_stride = max(1, round(pose_data['sample_fps'] / fps))
    first_sample = scene_data.get('start', 0)
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete(use_global=False)
    scene = bpy.context.scene
    scene.render.engine = 'BLENDER_EEVEE'
    scene.render.resolution_x = 1280 if len(clips) > 1 else 640
    scene.render.resolution_y = 560 if len(clips) > 1 else 720
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = 'PNG'
    scene.render.fps = fps
    scene.world.color = (.055, .065, .085)
    scene.view_settings.view_transform = 'Standard'
    materials = []
    for path in scene_data['textures']:
        mat = bpy.data.materials.new(Path(path).stem)
        mat.use_nodes = True
        bsdf = mat.node_tree.nodes.get('Principled BSDF')
        bsdf.inputs['Roughness'].default_value = .8
        tex = mat.node_tree.nodes.new('ShaderNodeTexImage')
        tex.image = bpy.data.images.load(path)
        mat.node_tree.links.new(tex.outputs['Color'], bsdf.inputs['Base Color'])
        materials.append(mat)
    transforms, flags = [], []
    for ci, clip in enumerate(clips):
        for part in scene_data['parts']:
            for gi, mesh_data in enumerate(scene_data['objects'][part['object']]):
                mesh = bpy.data.meshes.new(f'character-{ci}-part-{len(transforms)}')
                mesh.from_pydata(mesh_data['positions'], [], mesh_data['faces'])
                obj = bpy.data.objects.new(mesh.name, mesh)
                scene.collection.objects.link(obj)
                for mat in materials:
                    mesh.materials.append(mat)
                uv = mesh.uv_layers.new()
                for poly, material in zip(mesh.polygons, mesh_data['materials']):
                    poly.material_index = material if material < len(materials) else 0
                    poly.use_smooth = True
                    for li in poly.loop_indices:
                        a, b = mesh_data['uv'][mesh.loops[li].vertex_index]
                        uv.data[li].uv = (a, 1 - b)
                p = np.array(mesh_data['positions'], dtype=float)
                p = np.c_[p, np.ones(len(p))]
                inv = np.array(part['inverse']).reshape((-1, 4, 4)) if part['inverse'] else None
                weights = np.array(mesh_data['weights'])
                if inv is not None:
                    weights = np.c_[weights, 1 - weights.sum(axis=1)]
                    if weights.shape[1] != len(part['bones']):
                        raise ValueError('Skin weight count does not match the original palette')
                transforms.append((ci, obj, part['bones'], inv, p, weights))
        flag_mesh = bpy.data.meshes.new(f'flag-cloth-{ci}')
        faces = [(r * 5 + c, r * 5 + c + 1, (r + 1) * 5 + c + 1, (r + 1) * 5 + c)
                 for r in range(6) for c in range(4)]
        flag_mesh.from_pydata([(0, 0, 0)] * 35, [], faces)
        flag_obj = bpy.data.objects.new(flag_mesh.name, flag_mesh)
        scene.collection.objects.link(flag_obj)
        flag_mesh.materials.append(materials[1])
        uv = flag_mesh.uv_layers.new()
        for poly in flag_mesh.polygons:
            for li in poly.loop_indices:
                vertex = flag_mesh.loops[li].vertex_index
                uv.data[li].uv = (vertex // 5 / 6, 1 - vertex % 5 / 4)
        flags.append(flag_obj)
        bpy.ops.object.text_add(location=((ci - center) * 2.35 - .85, 0, 2.48))
        text = bpy.context.object
        text.data.body = ('01  ROBOT', '02  FRONT SPLIT', '03  FOOTWORK', '04  COSSACK', '05  ROUNDHOUSE')[indices[ci]]
        text.data.size = .17
        text.rotation_euler = (math.pi / 2, 0, 0)
    def update(frame):
        def display(p, ci):
            a = math.radians(scene_data.get('yaw', 0))
            x, y = -p[:, 0], p[:, 2]
            return np.c_[x * math.cos(a) - y * math.sin(a) + (ci - center) * 2.35,
                         x * math.sin(a) + y * math.cos(a), p[:, 1]]
        for ci, obj, bones, inv, p, weights in transforms:
            samples = clips[ci]['matrices']
            matrices = np.array(samples[min(first_sample + frame * sample_stride, len(samples) - 1)]).reshape((39, 4, 4))
            if inv is None:
                coords = p @ matrices[bones[0]]
            else:
                palettes = inv @ matrices[bones]
                coords = sum((p @ mat) * weights[:, i:i + 1] for i, mat in enumerate(palettes))
            coords = display(coords, ci)
            obj.data.vertices.foreach_set('co', coords.ravel())
            obj.data.update()
        for ci, obj in enumerate(flags):
            samples = clips[ci]['cloth']
            p = np.array(samples[min(first_sample + frame * sample_stride, len(samples) - 1)]).reshape((-1, 3))
            coords = display(p, ci)
            obj.data.vertices.foreach_set('co', coords.ravel())
            obj.data.update()
    floor_mat = bpy.data.materials.new('Slate floor')
    floor_mat.diffuse_color = (.055, .07, .095, 1)
    floor_mat.use_nodes = True
    floor_mat.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value = floor_mat.diffuse_color
    bpy.ops.mesh.primitive_plane_add(size=200)
    bpy.context.object.data.materials.append(floor_mat)
    for location, energy, size in (((1, -4, 6), 1700, 6), ((-4, 2, 5), 1100, 5)):
        bpy.ops.object.light_add(type='AREA', location=location)
        light = bpy.context.object
        light.data.energy, light.data.shape, light.data.size = energy, 'DISK', size
        light.rotation_euler = (Vector((0, 0, 1)) - light.location).to_track_quat('-Z', 'Y').to_euler()
    bpy.ops.object.camera_add(location=(0, -9, 3.4))
    camera = bpy.context.object
    camera.rotation_euler = (Vector((0, 0, 1.25)) - camera.location).to_track_quat('-Z', 'Y').to_euler()
    camera.data.type, camera.data.ortho_scale = 'ORTHO', 7.3 if len(clips) > 1 else 3.3
    scene.camera = camera
    end = scene_data.get('end') or max(len(c['matrices']) for c in clips)
    frames = math.ceil((end - first_sample) / sample_stride)
    for frame in range(frames):
        update(frame)
        scene.render.filepath = str(output / f'frame-{frame:04d}.png')
        bpy.ops.render.render(write_still=True)


def audit_scene(scene_path, output):
    """Intersect the actual deformed nonadjacent surfaces at every native frame."""
    import numpy as np
    from mathutils.bvhtree import BVHTree
    data = json.loads(scene_path.read_text())
    samples = json.loads(Path(data['poses']).read_text())
    held = 26 if data['variant'] == 'sp' else 17
    prepared = []
    for part in data['parts']:
        for mesh in data['objects'][part['object']]:
            p = np.c_[np.array(mesh['positions']), np.ones(len(mesh['positions']))]
            weights = np.array(mesh['weights'])
            inverse = np.array(part['inverse']).reshape((-1, 4, 4)) if part['inverse'] else None
            if inverse is not None:
                weights = np.c_[weights, 1 - weights.sum(axis=1)]
            bones = set(part['bones'])
            head = bones == {8}
            arm = bool(bones & {14, 15, 17, 23, 24, 26})
            lower = bool(bones & {15, 17, 24, 26})
            free = bool(bones & ({14, 15, 17} if held == 26 else {23, 24, 26}))
            roles = []
            if head:
                roles.append('head')
            if arm:
                roles.append('arms')
            if lower:
                roles.append('lower-arms')
            if free:
                roles.append('free-arm')
            if lower and bones != {held}:
                roles.append('lower-without-grip')
            if not head and not arm:
                roles.append('body')
            pole = [f for f in mesh['faces'] if all(mesh['positions'][v][1] > .1 for v in f)] if bones == {held} else []
            prepared.append((part, mesh['faces'], p, inverse, weights, roles, pole))
    pairs = [('head', 'arms'), ('lower-arms', 'body'), ('pole', 'body'), ('pole', 'head'),
             ('pole', 'free-arm'), ('cloth', 'body'), ('cloth', 'head'), ('cloth', 'free-arm'),
             ('cloth', 'lower-without-grip')]
    report = {'variant': data['variant'], 'sample_fps': samples['sample_fps'],
              'method': 'BVH triangle intersection on the original deformed meshes at every exported native frame',
              'limits': 'Nonadjacent surface intersections and shoe ground clearance; cloth attachment/grip contact is excluded.',
              'clips': []}
    for clip in samples['clips']:
        failures = []
        hits = {f'{a}/{b}': 0 for a, b in pairs}
        object_hits = {}
        min_sole = float('inf')
        for frame, sample in enumerate(clip['matrices']):
            matrices = np.array(sample).reshape((39, 4, 4))
            groups = {role: ([], []) for role in {r for pair in pairs for r in pair}}
            owners = {role: [] for role in groups}
            def append(role, coords, faces, owner='cloth'):
                vertices, polys = groups[role]
                offset = len(vertices)
                vertices.extend(coords[:, :3].tolist())
                polys.extend(tuple(v + offset for v in f) for f in faces)
                owners[role].extend([owner] * len(faces))
            for part, faces, p, inverse, weights, roles, pole in prepared:
                if inverse is None:
                    coords = p @ matrices[part['bones'][0]]
                else:
                    palettes = inverse @ matrices[part['bones']]
                    coords = sum((p @ mat) * weights[:, i:i + 1] for i, mat in enumerate(palettes))
                for role in roles:
                    append(role, coords, faces, str(part['object']))
                if pole:
                    append('pole', coords, pole, str(part['object']))
                if set(part['bones']) in ({32}, {37}):
                    min_sole = min(min_sole, float(coords[:, 1].min()))
            cloth = np.array(clip['cloth'][frame]).reshape((-1, 3))
            faces = [(r * 5 + c, r * 5 + c + 1, (r + 1) * 5 + c + 1) for r in range(6) for c in range(4)]
            faces += [(r * 5 + c, (r + 1) * 5 + c + 1, (r + 1) * 5 + c) for r in range(6) for c in range(4)]
            append('cloth', cloth, faces)
            trees = {role: BVHTree.FromPolygons(v, f, all_triangles=True, epsilon=0) for role, (v, f) in groups.items() if f}
            for a, b in pairs:
                overlap = trees[a].overlap(trees[b]) if a in trees and b in trees else []
                if overlap:
                    hits[f'{a}/{b}'] += 1
                    involved = sorted({owners[a][ia] + '/' + owners[b][ib] for ia, ib in overlap})
                    for obj in involved:
                        key = f'{a}/{b}: {obj}'
                        object_hits[key] = object_hits.get(key, 0) + 1
                    if len(failures) < 120:
                        failures.append({'native_frame': frame, 'pair': f'{a}/{b}', 'triangle_pairs': len(overlap), 'objects': involved})
        passed = not any(hits.values()) and min_sole >= -.015
        report['clips'].append({'name': clip['name'], 'frames': len(clip['matrices']), 'status': 'pass' if passed else 'fail',
                                'intersecting_frames': hits, 'minimum_shoe_y': min_sole, 'examples': failures})
        report['clips'][-1]['intersecting_objects'] = object_hits
        print(clip['name'], report['clips'][-1]['status'], hits, 'minimum_shoe_y', min_sole, flush=True)
    report['status'] = 'pass' if all(c['status'] == 'pass' for c in report['clips']) else 'fail'
    (output / 'geometry-audit.json').write_text(json.dumps(report, indent=2) + '\n')


def main():
    if '--blender-audit' in sys.argv:
        args = sys.argv[sys.argv.index('--blender-audit') + 1:]
        audit_scene(Path(args[0]), Path(args[1]))
        return
    if '--blender-scene' in sys.argv:
        args = sys.argv[sys.argv.index('--blender-scene') + 1:]
        blender_scene(Path(args[0]), Path(args[1]))
        return
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('game', type=Path)
    parser.add_argument('poses', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--blender', type=Path, required=True)
    parser.add_argument('--yaw', type=float, default=0, help='Character inspection angle in degrees')
    parser.add_argument('--audit-only', action='store_true', help='Check deformed meshes without rendering')
    parser.add_argument('--clip', type=int, help='Preview one clip on its own')
    parser.add_argument('--start-frame', type=int, default=0)
    parser.add_argument('--end-frame', type=int)
    parser.add_argument('--fps', type=int, default=15)
    parser.add_argument('--reference', type=Path, help='Compose a synchronized comparison with the owned GIF')
    args = parser.parse_args()
    scene = prepare(args.game.resolve(), args.poses.resolve(), args.output.resolve(), args.yaw, args.clip,
                    args.start_frame, args.end_frame, args.fps)
    with (args.output / 'render.log').open('w') as log:
        subprocess.run([str(args.blender), '--background', '--factory-startup', '--python', str(Path(__file__).resolve()),
                        '--', '--blender-audit' if args.audit_only else '--blender-scene', str(scene), str(args.output.resolve())], stdout=log, stderr=subprocess.STDOUT, check=True)
    if args.audit_only:
        print(args.output / 'geometry-audit.json')
        return
    from PIL import Image, ImageDraw
    size = (960, 420) if args.clip is None else (480, 540)
    samples = json.loads(args.poses.read_text())
    chosen = samples['clips'] if args.clip is None else [samples['clips'][args.clip]]
    end = args.end_frame or max(len(c['matrices']) for c in chosen)
    count = (end - args.start_frame + round(samples['sample_fps'] / args.fps) - 1) // round(samples['sample_fps'] / args.fps)
    paths = [args.output / f'frame-{i:04d}.png' for i in range(count)]
    frames = [Image.open(p).convert('RGB').resize(size) for p in paths]
    palette = frames[0].quantize(colors=96)
    frames = [im.quantize(palette=palette, dither=Image.Dither.NONE) for im in frames]
    frames[0].save(args.output / 'flagman-preview.gif', save_all=True, append_images=frames[1:], duration=round(1000 / args.fps), loop=0, optimize=True)
    if args.reference:
        reference = Image.open(args.reference)
        comparisons = []
        for i, path in enumerate(paths):
            reference.seek(min(i, reference.n_frames - 1))
            canvas = Image.new('RGB', (720, 490), (30, 34, 42))
            canvas.paste(reference.convert('RGB'), (10, 80))
            canvas.paste(Image.open(path).convert('RGB').crop((80, 230, 560, 660)), (240, 60))
            draw = ImageDraw.Draw(canvas)
            draw.text((10, 16), 'REFERENCE', fill='white')
            draw.text((240, 16), 'FLAGMAN / SAME TIMESTAMPS', fill='white')
            draw.text((10, 40), f'{i / args.fps:.1f}s / frame {i}', fill='white')
            comparisons.append(canvas)
        palette = comparisons[0].quantize(colors=192)
        comparisons = [im.quantize(palette=palette, dither=Image.Dither.NONE) for im in comparisons]
        comparisons[0].save(args.output / 'reference-comparison.gif', save_all=True, append_images=comparisons[1:],
                            duration=round(1000 / args.fps), loop=0, optimize=True)
        print(args.output / 'reference-comparison.gif')
    print(args.output / 'flagman-preview.gif')


if __name__ == '__main__':
    main()
