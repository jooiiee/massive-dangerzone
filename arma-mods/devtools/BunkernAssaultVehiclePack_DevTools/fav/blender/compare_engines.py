"""Engine comparison renders (user 2026-10-15): the FAV as exported (work/fav_prepped.blend, Porsche engine joined into the
body) and the same FAV with the Porsche geometry cut out and the V8 candidate (work/engine_v8.blend, prep_v8.py) in its
place, from the same cameras.

usage: blender -b <work/fav_prepped.blend> --factory-startup --python compare_engines.py -- <engine_v8.blend> <out prefix>
"""
import bpy, bmesh, sys
from mathutils import Vector

argv = sys.argv[sys.argv.index('--') + 1:]
V8, OUT = argv[0], argv[1]
sc = bpy.context.scene
COLS = {'FAV_EngineMetal': (0.10, 0.10, 0.11, 1), 'FAV_Steel': (0.55, 0.55, 0.57, 1), 'FAV_Tyre': (0.05, 0.05, 0.05, 1),
        'FAV_Frame': (0.78, 0.68, 0.50, 1), 'FAV_Body': (0.78, 0.68, 0.50, 1), 'FAV_Mesh': (0.70, 0.62, 0.46, 1)}
ENGINE_BOX = (Vector((-0.40, -2.00, 0.43)), Vector((0.48, -1.17, 0.95)))   # Porsche engine incl. its muffler
VIEWS = [('rear', (0, -3.3, 0.95), (0, -1.6, 0.68)), ('rear_close', (0.35, -2.75, 1.05), (0, -1.55, 0.66)),
         ('rear_high', (0.9, -3.0, 2.1), (0, -1.5, 0.8)), ('side_right', (2.6, -1.5, 1.0), (0, -1.5, 0.8))]


def setup():
    sc.render.engine = 'BLENDER_WORKBENCH'
    sc.display.shading.color_type = 'MATERIAL'
    sc.display.shading.light = 'STUDIO'
    sc.display.shading.show_cavity = True
    sc.display.shading.show_shadows = True
    sc.render.resolution_x, sc.render.resolution_y = 1400, 900
    w = bpy.data.worlds.new('w'); sc.world = w; w.color = (0.75, 0.8, 0.85)
    for o in sc.objects:
        if o.type == 'MESH' and (o.name.startswith('UCX') or 'LOD1' in o.name or 'LOD2' in o.name):
            o.hide_render = True
    cam = bpy.data.objects.new('cmp_cam', bpy.data.cameras.new('cmp_cam'))
    sc.collection.objects.link(cam); sc.camera = cam
    cam.data.lens = 35
    return cam


def colour():
    for m in bpy.data.materials:
        m.diffuse_color = COLS.get(m.name.split('.')[0], (0.3, 0.3, 0.3, 1))


def shoot(cam, tag):
    for n, e, t in VIEWS:
        cam.location = Vector(e)
        cam.rotation_euler = (Vector(t) - Vector(e)).to_track_quat('-Z', 'Y').to_euler()
        sc.render.filepath = '%s_%s_%s.png' % (OUT, tag, n)
        bpy.ops.render.render(write_still=True)


cam = setup()
colour()
shoot(cam, 'porsche')
# cut the Porsche engine out of the body: engine-material faces inside the engine box
lo, hi = ENGINE_BOX
cut = 0
for o in [o for o in sc.objects if o.type == 'MESH' and not o.hide_render]:
    names = [m.name.split('.')[0] if m else '' for m in o.data.materials]
    idx = {i for i, n in enumerate(names) if n in ('FAV_EngineMetal', 'FAV_Steel')}
    if not idx:
        continue
    b = bmesh.new(); b.from_mesh(o.data)
    mw = o.matrix_world
    kill = [f for f in b.faces if f.material_index in idx and all(lo[i] <= (mw @ f.calc_center_median())[i] <= hi[i] for i in range(3))]
    cut += len(kill)
    bmesh.ops.delete(b, geom=kill, context='FACES')
    b.to_mesh(o.data); b.free()
print('[cmp] Porsche faces removed', cut)
with bpy.data.libraries.load(V8) as (src, dst):
    dst.objects = ['engine_v8']
for o in dst.objects:
    sc.collection.objects.link(o)
colour()
shoot(cam, 'v8')
print('[cmp] done')
