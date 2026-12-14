"""Height map of the built SK222 body (Enfusion coords: X right, Y up, Z forward) to find rider spots.
usage: blender -b -P riders_heightmap.py -- <SK222.fbx>
Prints the top surface height (visual meshes, not UCX) on a 10 cm grid; '.' = nothing hit.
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
    m = o.evaluated_get(dg).to_mesh()
    base = len(verts)
    verts += [o.matrix_world @ v.co for v in m.vertices]
    polys += [[base + i for i in p.vertices] for p in m.polygons]
bvh = BVHTree.FromPolygons(verts, polys)
# Blender (x, y, z) = Enfusion (x, z, y)
xs = [round(-1.3 + 0.1 * i, 2) for i in range(27)]
print('HEIGHTMAP rows = Enfusion Z (front at top), cols = X from', xs[0], 'to', xs[-1])
print('      ' + ''.join('%5.1f' % x for x in xs))
for k in range(26, -27, -1):
    z = round(0.1 * k, 2)
    row = []
    for x in xs:
        hit = bvh.ray_cast(Vector((x, z, 5)), Vector((0, 0, -1)))
        row.append('%5.2f' % hit[0].z if hit[0] else '    .')
    print('%5.1f ' % z + ''.join(row))
