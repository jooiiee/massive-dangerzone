"""List every mesh of the DCL-120 Collada with world bbox (inches), tris, materials.
usage: blender -b -P list_parts.py -- <model.dae>"""
import bpy, sys
from mathutils import Vector
dae = sys.argv[sys.argv.index('--') + 1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.wm.collada_import(filepath=dae)
root = bpy.data.objects.get("SketchUp")
if root: root.scale = (1, 1, 1)  # keep SketchUp inches; real scale comes from the rails
bpy.context.view_layer.update()
for o in sorted([o for o in bpy.context.scene.objects if o.type == 'MESH'], key=lambda o: o.name):
    ws = [o.matrix_world @ Vector(c) for c in o.bound_box]
    lo = Vector([min(w[i] for w in ws) for i in range(3)]); hi = Vector([max(w[i] for w in ws) for i in range(3)])
    t = sum(len(p.vertices) - 2 for p in o.data.polygons)
    m = ','.join(sorted({s.material.name for s in o.material_slots if s.material}))
    print('PART %-28s lo %7.3f %7.3f %7.3f  sz %6.3f %6.3f %6.3f  tris %5d  %s' % (o.name[:28], *lo, *(hi - lo), t, m))
