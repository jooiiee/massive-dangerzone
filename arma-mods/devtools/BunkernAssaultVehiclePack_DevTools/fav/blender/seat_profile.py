"""Debug: height profile of a fal seat after the prep_fav.py orientation (front should be +Y, backrest at -Y).
usage: blender -b --factory-startup --python seat_profile.py -- <seat.glb>"""
import bpy, sys, math
from mathutils import Vector as V, Matrix

f = sys.argv[sys.argv.index('--') + 1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=f)
o = [x for x in bpy.data.objects if x.type == 'MESH'][0]
o.data.transform(o.matrix_world)
vs = [v.co for v in o.data.vertices]
mn = V([min(v[i] for v in vs) for i in range(3)]); mx = V([max(v[i] for v in vs) for i in range(3)])
hi = [v for v in vs if v.z > mn.z + 0.75 * (mx.z - mn.z)]
hc = sum(hi, V()) / len(hi) - (mn + mx) / 2
rot = round((-90 - math.degrees(math.atan2(hc.y, hc.x))) / 90) * 90
R = Matrix.Rotation(math.radians(rot), 3, 'Z')
vs = [R @ (v - (mn + mx) / 2) for v in vs]
mn = V([min(v[i] for v in vs) for i in range(3)]); mx = V([max(v[i] for v in vs) for i in range(3)])
print('[seat] rot', rot, 'size', [round(a, 3) for a in (mx - mn)], 'high-vert centroid (raw)', [round(a, 3) for a in hc])
n = 10
for i in range(n):
    y0 = mn.y + (mx.y - mn.y) * i / n; y1 = y0 + (mx.y - mn.y) / n
    col = [v.z - mn.z for v in vs if y0 <= v.y < y1 and abs(v.x) < 0.12 * (mx.x - mn.x) / 0.5]
    print('[seat] y %+.2f..%+.2f  centre-column z max %.3f  min %.3f  n %d' % (y0, y1, max(col) if col else -1, min(col) if col else -1, len(col)))
