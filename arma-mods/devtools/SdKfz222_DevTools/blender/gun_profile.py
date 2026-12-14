"""Top profile of the built gun model (gun-local Enfusion coords: x right, y up, z forward; origin = trunnion/bore).
usage: blender -b -P gun_profile.py -- <SK222_Gun.fbx>
Prints per 5 cm along z: max height (y) and width (x min/max) of the visual meshes - where an iron sight can stand.
"""
import bpy, sys
from collections import defaultdict

fbx = sys.argv[sys.argv.index('--') + 1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=fbx)
dg = bpy.context.evaluated_depsgraph_get()
top, xmin, xmax = defaultdict(lambda: -9), defaultdict(lambda: 9), defaultdict(lambda: -9)
for o in bpy.context.scene.objects:
    if o.type != 'MESH' or o.name.upper().startswith('UCX'):
        continue
    m = o.evaluated_get(dg).to_mesh()
    for v in m.vertices:
        p = o.matrix_world @ v.co          # Blender (x, y, z) = Enfusion (x, z, y)
        k = round(p.y / 0.05) * 0.05
        top[k] = max(top[k], p.z); xmin[k] = min(xmin[k], p.x); xmax[k] = max(xmax[k], p.x)
for k in sorted(top):
    print('PROFILE z %+.2f  top y %+.3f  x %+.3f..%+.3f' % (k, top[k], xmin[k], xmax[k]))
