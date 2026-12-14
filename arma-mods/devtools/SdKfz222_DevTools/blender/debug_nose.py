# Which object shows the white patch on the lower front plate? Ray-casts from in front of the nose towards the hull.
# blender -b <sk222_prep.blend> --python debug_nose.py
import bpy
from mathutils import Vector as V

dg = bpy.context.evaluated_depsgraph_get()
hits = {}
for iz in range(0, 14):
    for ix in range(-9, 10):
        o = V((ix * 0.1, 4.0, 0.45 + iz * 0.06))
        ok, loc, nrm, idx, obj, mtx = bpy.context.scene.ray_cast(dg, o, V((0, -1, -0.15)).normalized())
        if ok and not (":UC" in obj.name or ":UB" in obj.name):
            hits.setdefault(obj.name, []).append((round(loc.x, 2), round(loc.y, 2), round(loc.z, 2)))
for k, v in sorted(hits.items(), key=lambda kv: -len(kv[1])):
    print("HIT %-24s %3d e.g. %s" % (k, len(v), v[:4]))
