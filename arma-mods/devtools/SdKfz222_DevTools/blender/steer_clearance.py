"""Clearance of the steering wheel rim to the hull (incl. interior) for different radius / position options.
usage: blender -b -P steer_clearance.py -- <SK222.fbx>
Enfusion coords: wheel centre STEER_C, rim plane spanned by U (vehicle right) and V (up/forward), normal N to the driver.
Prints the minimum gap (m) between the rim tube surface and any hull surface, and where (clock position) it occurs.
"""
import bpy, sys, math
from mathutils import Vector
from mathutils.bvhtree import BVHTree

argv = sys.argv[sys.argv.index('--') + 1:]
fbx = argv[0]
info = None
if len(argv) > 1:                                  # optional sk222_info.json: check the built wheel only
    import json
    info = json.load(open(argv[1]))
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=fbx)
dg = bpy.context.evaluated_depsgraph_get()
vs, ps = [], []
for o in bpy.context.scene.objects:
    if o.type != 'MESH' or o.name.upper().startswith('UCX'):
        continue
    m = o.evaluated_get(dg).to_mesh(); b = len(vs)
    vs += [o.matrix_world @ v.co for v in m.vertices]; ps += [[b + i for i in p.vertices] for p in m.polygons]
tree = BVHTree.FromPolygons(vs, ps)
B = lambda e: Vector((e[0], e[2], e[1]))          # Enfusion -> Blender
STEER_C = Vector((-0.1951, 1.153, 1.0261))
t = math.radians(60)
U = Vector((1, 0, 0)); V = Vector((0, math.sin(t), math.cos(t))); N = Vector((0, math.cos(t), -math.sin(t)))
TUBE = 0.013
radii, downs, backs = (0.17, 0.16, 0.15, 0.14), (0.0, 0.02, 0.04), (0.0, 0.03)
if info:
    STEER_C = Vector(info['points']['steering'])
    radii, downs, backs = (info['steering_r'],), (0.0,), (0.0,)
for R in radii:
    for down in downs:
        for back in backs:
            c = STEER_C - Vector((0, down, 0)) + N * back
            best = (9, None)
            for k in range(72):
                a = 2 * math.pi * k / 72
                p = c + (U * math.cos(a) + V * math.sin(a)) * R
                hit = tree.find_nearest(B(p))
                if hit[0] is not None:
                    gap = hit[3] - TUBE
                    if gap < best[0]:
                        clock = (3 - math.degrees(a) / 30) % 12 or 12
                        best = (gap, clock)
            print('CLEAR R %.2f down %.2f back %.2f  min gap %+.3f at %.1f o\'clock' % (R, down, back, best[0], best[1]))
