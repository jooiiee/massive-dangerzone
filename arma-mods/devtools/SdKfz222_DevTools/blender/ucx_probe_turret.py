import bpy, sys, math
from mathutils import Vector
from mathutils.bvhtree import BVHTree
fbx = sys.argv[sys.argv.index('--') + 1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=fbx)
trees = {}
for o in bpy.context.scene.objects:
    if o.type == 'MESH' and o.name.upper().startswith('UCX'):
        vs = [o.matrix_world @ v.co for v in o.data.vertices]
        trees[o.name] = BVHTree.FromPolygons(vs, [list(p.vertices) for p in o.data.polygons])
        print('WALL %-18s up %.3f..%.3f r %.2f..%.2f' % (o.name, min(v.z for v in vs), max(v.z for v in vs),
              min(math.hypot(v.x, v.y) for v in vs), max(math.hypot(v.x, v.y) for v in vs)))
tgt = Vector((-0.30, -0.05, 0.0))
for h in (0.0, 0.05, 0.10, 0.15):
    for name, d in (('L', (1, 0, 0)), ('R', (-1, 0, 0)), ('FL', (1, -1, 0)), ('FR', (-1, -1, 0)), ('B', (0, 1, 0))):
        d = Vector(d).normalized(); o = tgt + Vector((0, 0, h)) - d * 3
        best = None
        for n, t in trees.items():
            loc, nn, i, dist = t.ray_cast(o, d, 6)
            if loc and (best is None or dist < best[1]):
                best = (n, round(3 - dist, 3))
        print('TRAY h+%.2f from %s -> %s' % (h, name, best))
