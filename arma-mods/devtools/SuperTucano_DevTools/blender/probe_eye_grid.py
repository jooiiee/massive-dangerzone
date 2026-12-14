"""Find eye points with the most all-round clearance near a seat (Enfusion coords).
usage: blender ... --python probe_eye_grid.py -- x y0 y1 z0 z1 step"""
import bpy, mathutils, math, sys
x, y0, y1, z0, z1, st = [float(v) for v in sys.argv[sys.argv.index('--') + 1:]]
for o in bpy.data.objects:
    if o.name.startswith('UCX_'): o.hide_set(True)
dg = bpy.context.evaluated_depsgraph_get(); sc = bpy.context.scene
def clearance(eye):
    best = 9
    for yaw in range(0, 360, 20):
        r = math.radians(yaw); d = mathutils.Vector((math.sin(r), math.cos(r), 0))
        o = eye.copy(); dist = 9
        for _ in range(10):
            ok, loc, n, idx, obj, m = sc.ray_cast(dg, o, d)
            if not ok: break
            if obj.name.startswith('UCX_'): o = loc + d * 0.001; continue
            dist = (loc - eye).length; break
        if 60 < yaw < 300 and not (150 < yaw < 210):   # sides and rear quarter matter for head turning
            best = min(best, dist)
        if 150 <= yaw <= 210:
            best = min(best, dist + 0.05)              # straight back may be closer (headrest behind)
    # also check the eye is not inside geometry: a ray up must hit glass, not cockpit
    return best
res = []
y = y0
while y <= y1 + 1e-6:
    z = z0
    while z <= z1 + 1e-6:
        res.append((clearance(mathutils.Vector((x, z, y))), y, z)); z += st
    y += st
res.sort(reverse=True)
for c, y, z in res[:8]:
    print('GRID clearance %.2f m at y %.2f z %.2f' % (c, y, z))
