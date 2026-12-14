"""Import the DCL-120 Collada and report size, parts and polycount; render overview views.
usage: blender -b -P inspect_dae.py -- <model.dae> <outdir>
"""
import bpy, sys, os, math
from mathutils import Vector

argv = sys.argv[sys.argv.index('--') + 1:]
dae, outdir = argv[0], argv[1]
os.makedirs(outdir, exist_ok=True)

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.wm.collada_import(filepath=dae)
root = bpy.data.objects.get("SketchUp")
if root: root.scale = (1, 1, 1)  # keep SketchUp inches; real scale comes from the rails
bpy.context.view_layer.update()

meshes = [o for o in bpy.context.scene.objects if o.type == 'MESH']
dg = bpy.context.evaluated_depsgraph_get()

def world_bbox(objs):
    lo = Vector((1e9, 1e9, 1e9)); hi = -lo
    for o in objs:
        for c in o.bound_box:
            w = o.matrix_world @ Vector(c)
            lo = Vector(map(min, lo, w)); hi = Vector(map(max, hi, w))
    return lo, hi

tris = 0
for o in meshes:
    me = o.data
    tris += sum(len(p.vertices) - 2 for p in me.polygons)
lo, hi = world_bbox(meshes)
print('UNITS scale_length', bpy.context.scene.unit_settings.scale_length)
print('OBJECTS', len(bpy.context.scene.objects), 'MESHES', len(meshes), 'TRIS', tris)
print('BBOX lo', tuple(round(v, 4) for v in lo), 'hi', tuple(round(v, 4) for v in hi),
      'size', tuple(round(v, 4) for v in (hi - lo)))
mats = sorted({s.material.name for o in meshes for s in o.material_slots if s.material})
print('MATERIALS', mats)
uv = sum(1 for o in meshes if o.data.uv_layers)
print('MESHES_WITH_UV', uv)

# top-level parents
tops = [o for o in bpy.context.scene.objects if o.parent is None]
for t in tops:
    kids = [t] + list(t.children_recursive)
    km = [k for k in kids if k.type == 'MESH']
    if not km:
        continue
    a, b = world_bbox(km)
    print('TOP', t.name, 'meshes', len(km), 'size', tuple(round(v, 4) for v in (b - a)),
          'centre', tuple(round(v, 4) for v in ((a + b) / 2)))

# renders
centre = (lo + hi) / 2
size = max(hi - lo)
scn = bpy.context.scene
scn.render.engine = 'BLENDER_WORKBENCH'
scn.display.shading.light = 'STUDIO'
scn.display.shading.color_type = 'MATERIAL'
scn.display.shading.show_cavity = True
scn.render.resolution_x = 1200; scn.render.resolution_y = 800
cam_data = bpy.data.cameras.new('cam'); cam_data.type = 'ORTHO'; cam_data.ortho_scale = size * 1.15
cam = bpy.data.objects.new('cam', cam_data); scn.collection.objects.link(cam); scn.camera = cam
views = {'front': Vector((0, -1, 0)), 'back': Vector((0, 1, 0)), 'left': Vector((-1, 0, 0)),
         'right': Vector((1, 0, 0)), 'top': Vector((0, 0, 1)), 'iso': Vector((-1, -1, 0.7)).normalized()}
for name, d in views.items():
    cam.location = centre + d * size * 3
    cam.rotation_euler = (centre - cam.location).to_track_quat('-Z', 'Z' if abs(d.z) < 0.99 else 'Y').to_euler()
    scn.render.filepath = os.path.join(outdir, f'view_{name}.png')
    bpy.ops.render.render(write_still=True)
print('DONE')
