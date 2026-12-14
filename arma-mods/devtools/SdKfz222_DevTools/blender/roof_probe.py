"""Hull surfaces straight above the driver's head (Enfusion coords): where a helmet would poke through the roof.
usage: blender -b -P roof_probe.py -- <SK222.fbx>
Casts rays up from y=1.30 at x/z points around the driver's Head bone and prints the first hit height (+ next one).
"""
import bpy, sys
from mathutils import Vector
from mathutils.bvhtree import BVHTree

fbx = sys.argv[sys.argv.index('--') + 1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=fbx)
dg = bpy.context.evaluated_depsgraph_get()
verts, polys = [], []
for o in bpy.context.scene.objects:
    if o.type != 'MESH' or o.name.upper().startswith('UCX'):
        continue
    m = o.evaluated_get(dg).to_mesh(); base = len(verts)
    verts += [o.matrix_world @ v.co for v in m.vertices]
    polys += [[base + i for i in p.vertices] for p in m.polygons]
bvh = BVHTree.FromPolygons(verts, polys)
B = lambda x, y, z: Vector((x, z, y))
for z in (0.45, 0.55, 0.60, 0.65, 0.70, 0.75, 0.80, 0.90):
    row = []
    for x in (-0.36, -0.30, -0.22, -0.14, -0.08):
        loc, n, i, d = bvh.ray_cast(B(x, 1.30, z), Vector((0, 0, 1)), 2)
        row.append('%5.3f' % loc.z if loc else ' none')
    print('ROOF z %.2f: %s' % (z, ' '.join(row)))
