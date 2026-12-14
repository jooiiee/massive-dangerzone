# Which object blocks a first-person view? Ray-casts a grid from an eye point and counts hit objects.
# blender -b <sk222_prep.blend> --python debug_pov.py -- <info.json> <point name> [dx dy dz]
import bpy, sys, json, math
from mathutils import Vector as V

argv = sys.argv[sys.argv.index("--") + 1:]
info = json.load(open(argv[0]))
p = info["points"][argv[1]]; eye = V((p[0], p[2], p[1]))
fwd = V(tuple(float(x) for x in argv[2:5])) if len(argv) > 4 else V((0, 1, 0))
dg = bpy.context.evaluated_depsgraph_get()
hits = {}
for iy in range(-6, 7):
    for ix in range(-8, 9):
        d = (fwd + V((ix * 0.08, 0, iy * 0.06))).normalized()
        ok, loc, nrm, idx, obj, mtx = bpy.context.scene.ray_cast(dg, eye, d)
        key = (obj.name if ok else "-sky-") + ("" if not ok else " @%.2f" % (loc - eye).length)
        hits.setdefault(obj.name if ok else "-sky-", []).append(round((loc - eye).length, 2) if ok else None)
for k, v in sorted(hits.items(), key=lambda kv: -len(kv[1])):
    ds = [x for x in v if x is not None]
    print("HIT %-28s rays %3d  dist %s" % (k, len(v), (min(ds), max(ds)) if ds else ""))
