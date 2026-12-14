"""Lowest hull surface under the driver area (Enfusion coords) - room for lowering the driver floor.
usage: blender -b -P driver_underside.py -- <SK222.fbx>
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
# Blender (x, y, z) = Enfusion (x, z, y); cast up from below, report every surface hit up to 1.0 m
for x in (-0.45, -0.35, -0.24, -0.13, -0.03):
    for z in (0.45, 0.6, 0.76, 0.9, 1.05):
        hits, o = [], Vector((x, z, -1.0))
        while True:
            h = bvh.ray_cast(o, Vector((0, 0, 1)))
            if not h[0] or h[0].z > 1.0:
                break
            hits.append(round(h[0].z, 3))
            o = h[0] + Vector((0, 0, 0.002))
        print('UNDER x %.2f z %.2f hits %s' % (x, z, hits))
