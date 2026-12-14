"""Ray probes against the exported UCX colliders (Enfusion coords). usage: blender -b -P ucx_probe.py -- <SK222.fbx>"""
import bpy, sys
from mathutils import Vector
from mathutils.bvhtree import BVHTree
fbx = sys.argv[sys.argv.index('--') + 1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=fbx)
trees = {}
for o in bpy.context.scene.objects:
    if o.type == 'MESH' and o.name.upper().startswith('UCX_VS'):
        m = o.data
        trees[o.name] = BVHTree.FromPolygons([o.matrix_world @ v.co for v in m.vertices], [list(p.vertices) for p in m.polygons])
        vs = [o.matrix_world @ v.co for v in m.vertices]
        print('PIECE %-30s x %.2f..%.2f fwd %.2f..%.2f up %.2f..%.2f' % (o.name, min(v.x for v in vs), max(v.x for v in vs),
              min(v.y for v in vs), max(v.y for v in vs), min(v.z for v in vs), max(v.z for v in vs)))
        if o.name == 'UCX_VS_Body_mid': print('MIDTOP', sorted(set(round(v.z,4) for v in vs))[-6:])
B = lambda x, y, z: Vector((x, z, y))
def first(o, d):
    best = None
    for n, t in trees.items():
        loc, nn, i, dist = t.ray_cast(o, d, 20)
        if loc and (best is None or dist < best[1]):
            best = (n, dist)
    return best
for h in (1.52, 1.525, 1.53, 1.535, 1.54):
    for z in (-0.6, -0.44, -0.2):
        r = first(B(-3, h, z), Vector((1, 0, 0)))
        print('LEFT ray h %.2f fwd %.2f -> %s' % (h, z, (r[0], round(-3 + r[1], 3)) if r else None))
