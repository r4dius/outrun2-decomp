# Renders one OBJ (pmt_obj.py) for the arcade / PC report, inside Blender (5.x):
#   blender -b --factory-startup -P report_blender.py -- <model.obj> <out prefix> <views.json> [--res N] [--grid N] [--views overview,iso,tile]
# views.json holds the cameras: written from the first model rendered (the PC's) and read for the
# second (the arcade's), so both sides of a comparison use the same cameras. Views: one top-down
# orthographic overview of the whole model, then oblique close-ups of every grid cell with geometry
# (cells of the overview, camera south of the cell at 50 degrees). Lit by a sun and a bright sky;
# textures with their alpha (clip at 0.5); back faces drawn.
import bpy, json, math, os, sys
from mathutils import Vector

argv = sys.argv[sys.argv.index('--') + 1:]
obj_path, prefix, views_path = argv[0], argv[1], argv[2]
opt = lambda k, d: argv[argv.index(k) + 1] if k in argv else d
res, grid, which = int(opt('--res', '4096')), int(opt('--grid', '5')), opt('--views', 'overview,iso,tile').split(',')

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.wm.obj_import(filepath=obj_path)
objs = [o for o in bpy.context.scene.objects if o.type == 'MESH']
for o in objs:
    for slot in o.material_slots:
        m = slot.material
        if not m or not m.use_nodes:
            continue
        nt = m.node_tree; bsdf = next((n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED'), None)
        tex = next((n for n in nt.nodes if n.type == 'TEX_IMAGE'), None)
        m.use_backface_culling = False
        if bsdf and tex:
            nt.links.new(tex.outputs['Color'], bsdf.inputs['Base Color'])
            nt.links.new(tex.outputs['Alpha'], bsdf.inputs['Alpha'])
            tex.interpolation = 'Linear'
            a = m.name.rsplit('_a', 1)[1][:2] if '_a' in m.name else '11'   # pmt_obj.py: layer 0 address U / V
            tex.extension = 'MIRROR' if '2' in a else 'EXTEND' if a == '33' else 'REPEAT'
            if 'Roughness' in bsdf.inputs: bsdf.inputs['Roughness'].default_value = 0.9
            m.surface_render_method = 'DITHERED'
        elif bsdf:
            bsdf.inputs['Base Color'].default_value = (0.6, 0.6, 0.62, 1)

scene = bpy.context.scene
scene.render.engine = 'BLENDER_EEVEE'
scene.render.film_transparent = False
scene.view_settings.view_transform = 'Standard'
world = bpy.data.worlds.new('w'); scene.world = world; world.use_nodes = True
bg = world.node_tree.nodes['Background']; bg.inputs['Color'].default_value = (0.75, 0.8, 0.88, 1); bg.inputs['Strength'].default_value = 1.0
sun = bpy.data.objects.new('sun', bpy.data.lights.new('sun', 'SUN')); scene.collection.objects.link(sun)
sun.data.energy = 2.5; sun.rotation_euler = (math.radians(40), math.radians(10), math.radians(30))

if os.path.exists(views_path):
    views = json.load(open(views_path))
else:
    lo = Vector((min(v[0] for o in objs for v in o.bound_box), 0, 0))
    pts = [o.matrix_world @ Vector(c) for o in objs for c in o.bound_box]
    lo = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    hi = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    size = max(hi.x - lo.x, hi.y - lo.y)
    views = [{'name': 'overview', 'ortho': True, 'loc': [(lo.x + hi.x) / 2, (lo.y + hi.y) / 2, hi.z + 100],
              'rot': [0, 0, 0], 'scale': size * 1.02, 'aspect': [(hi.x - lo.x) / size, (hi.y - lo.y) / size]}]
    # two orthographic three-quarter views of the whole model (front left, back right)
    from mathutils import Euler
    c = (lo + hi) / 2; r = (hi - lo).length / 2 or 1.0
    for name, yaw in (('iso_a', -35), ('iso_b', 145)):
        rot = Euler((math.radians(60), 0, math.radians(yaw)))
        d = Vector((0, 0, 1)); d.rotate(rot)
        views.append({'name': name, 'ortho': True, 'loc': list(c + d * (r * 3)), 'rot': list(rot), 'scale': 2 * r * 1.02, 'aspect': [1, 1]})
    # cells with geometry: vertex counts per cell of the overview
    import numpy as np
    allv = []
    for o in objs:
        co = np.empty(len(o.data.vertices) * 3, dtype=np.float32); o.data.vertices.foreach_get('co', co)
        co = co.reshape(-1, 3); mw = np.array(o.matrix_world, dtype=np.float32)
        allv.append(co @ mw[:3, :3].T + mw[:3, 3])
    allv = np.concatenate(allv)
    cw, ch = (hi.x - lo.x) / max(grid, 1), (hi.y - lo.y) / max(grid, 1)
    ci = np.clip(((allv[:, 0] - lo.x) / (cw or 1)).astype(int), 0, grid - 1)
    cj = np.clip(((allv[:, 1] - lo.y) / (ch or 1)).astype(int), 0, grid - 1)
    cnt = {}
    for i, j in zip(ci.tolist(), cj.tolist()):
        cnt[(i, j)] = cnt.get((i, j), 0) + 1
    total = sum(cnt.values()) or 1
    for (i, j), n in sorted(cnt.items(), key=lambda x: (-x[0][1], x[0][0])):
        if grid < 2 or n < total * 0.01:
            continue
        cx, cy = lo.x + (i + 0.5) * cw, lo.y + (j + 0.5) * ch
        zs = allv[(ci == i) & (cj == j), 2]
        cz = float(np.median(zs)) if len(zs) else (lo.z + hi.z) / 2
        dist = max(cw, ch) * 0.95; tilt = math.radians(50)
        views.append({'name': 'tile_r%dc%d' % (grid - 1 - j, i), 'ortho': False,
                      'loc': [cx, cy - dist * math.sin(tilt), cz + dist * math.cos(tilt)],
                      'rot': [tilt, 0, 0], 'lens': 24, 'aspect': [16 / 9, 1]})
    json.dump(views, open(views_path, 'w'), indent=1)

cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); scene.collection.objects.link(cam); scene.camera = cam
cam.data.clip_start, cam.data.clip_end = 1.0, 200000.0
scene.render.image_settings.file_format = 'JPEG'; scene.render.image_settings.quality = 92
for vw in views:
    if vw['name'].split('_')[0] not in which:
        continue
    cam.location = vw['loc']; cam.rotation_euler = vw['rot']
    if vw['ortho']:
        cam.data.type = 'ORTHO'; cam.data.ortho_scale = vw['scale']
        ax, ay = vw['aspect']; m = max(ax, ay)
        scene.render.resolution_x, scene.render.resolution_y = int(res * ax / m), int(res * ay / m)
    else:
        cam.data.type = 'PERSP'; cam.data.lens = vw['lens']
        scene.render.resolution_x, scene.render.resolution_y = res, int(res * 9 / 16)
    scene.render.filepath = '%s_%s.jpg' % (prefix, vw['name'])
    bpy.ops.render.render(write_still=True)
    print('rendered', scene.render.filepath)
