"""Replay the -skztest=armor rays offline against the exported colliders (hull + turret at its pivot, yaw 0).
usage: blender -b -P armor_replay.py -- <model dir> <info.json> "<name>:x,y,z" ...   (targets in Enfusion vehicle space)
"""
import bpy, sys, json
from mathutils import Vector
from mathutils.bvhtree import BVHTree
args = sys.argv[sys.argv.index('--') + 1:]
mdir, info = args[0], json.load(open(args[1]))
piv = info['points']['turret_pivot']
B = lambda e: Vector((e[0], e[2], e[1]))
trees = {}
for f, off in (('SK222.fbx', Vector()), ('SK222_Turret.fbx', B(piv))):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=mdir + '/' + f)
    for o in bpy.context.scene.objects:
        if o.type == 'MESH' and o.name.upper().startswith(('UCX', 'UBX')):
            vs = [o.matrix_world @ v.co + off for v in o.data.vertices]
            trees[f + ':' + o.name] = BVHTree.FromPolygons(vs, [list(p.vertices) for p in o.data.polygons])
dirs = [(0, 0, -1), (1, 0, 0), (-1, 0, 0), (0, 0, 1), (1, 0, -1), (-1, 0, -1), (0, -0.35, -1), (1, -0.2, 1)]
for t in args[2:]:
    name, xyz = t.split(':')
    tgt = B([float(c) for c in xyz.split(',')])
    for d in dirs:
        dv = B(d).normalized()
        o = tgt - dv * 10
        best = None
        for n, tr in trees.items():
            loc, nn, i, dist = tr.ray_cast(o, dv, 10.3)
            if loc and (best is None or dist < best[1]):
                best = (n, dist)
        print('REPLAY %s from %s -> %s' % (name, d, (best[0], round(10 - best[1], 3)) if best else 'NOTHING'))
