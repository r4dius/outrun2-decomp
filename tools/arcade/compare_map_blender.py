# Blender background helper for compare_map.py. Input and output are explicit.
import json
import sys

import bpy
from mathutils import Vector


manifest = json.load(open(sys.argv[sys.argv.index('--') + 1], encoding='utf-8'))
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
collections = {}
for side in ('PC', 'Arcade'):
    group = bpy.data.collections.new(side)
    scene.collection.children.link(group)
    collections[side] = group
    for part in manifest['parts']:
        before = set(bpy.data.objects)
        bpy.ops.wm.obj_import(filepath=part['models'][side]['obj'])
        for obj in set(bpy.data.objects) - before:
            obj.name = f"{side}_{part['part']}_{obj.name}"
            for previous in list(obj.users_collection):
                previous.objects.unlink(obj)
            group.objects.link(obj)

pc = scene.view_layers[0]
pc.name = 'PC'
arcade = scene.view_layers.new('Arcade')
pc.layer_collection.children['Arcade'].exclude = True
arcade.layer_collection.children['PC'].exclude = True

info = bpy.data.texts.new('README')
info.write('''OUTRUN COMPARISON - COURSE MODELS


In the view layer list at the top right, choose PC or Arcade.
The camera and zoom stay the same. On the numeric keypad: 7 top view,
5 perspective/orthographic, . to frame the selection.
Wheel: zoom; middle button: rotate; Shift + middle button: pan.
Each version's objects and materials are in their own collections.

IMPORTANT: this file shows the PC model and the converted arcade model.
It does not reproduce the visibility lists, placements, node matrices,
collisions, animations or the effects applied during a race. Objects
visible here are therefore not necessarily drawn in game.
''')
proof = bpy.data.texts.new('SOURCES_SHA256.json')
proof.write(json.dumps({k: v for k, v in manifest.items() if k != 'output'}, indent=2))

# Set a useful initial overview; both layers keep the same viewport.
points = [obj.matrix_world @ Vector(corner) for obj in bpy.data.objects
          if obj.type == 'MESH' for corner in obj.bound_box]
if not points:
    raise RuntimeError('No model geometry was imported')
lo = Vector(tuple(min(p[i] for p in points) for i in range(3)))
hi = Vector(tuple(max(p[i] for p in points) for i in range(3)))
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type == 'VIEW_3D':
            space = area.spaces.active
            space.clip_end = max(10000.0, (hi - lo).length * 20)
            space.shading.type = 'SOLID'
            space.shading.color_type = 'TEXTURE'
            space.region_3d.view_location = (lo + hi) / 2
            space.region_3d.view_distance = max(10.0, (hi - lo).length * 1.1)
            space.region_3d.view_perspective = 'ORTHO'

bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=manifest['output'])
print('comparison_objects', len(collections['PC'].objects), len(collections['Arcade'].objects))
