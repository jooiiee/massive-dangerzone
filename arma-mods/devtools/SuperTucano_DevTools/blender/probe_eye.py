"""Distance from an eye point to the cockpit geometry in many horizontal directions (headrest clearance).
usage: blender -b a29_prepped.blend --factory-startup --python probe_eye.py -- x y z   (Enfusion)"""
import bpy, mathutils, math, sys
a = [float(v) for v in sys.argv[sys.argv.index('--') + 1:]]
eye = mathutils.Vector((a[0], a[2], a[1]))
for o in bpy.data.objects:
    if o.name.startswith('UCX_'):
        o.hide_set(True)
dg = bpy.context.evaluated_depsgraph_get()
sc = bpy.context.scene
for yaw in range(0, 360, 30):          # 0 = forward (+Z Enfusion = +Y Blender), 90 = right
    for pitch in (0, -20):
        r = math.radians(yaw); p = math.radians(pitch)
        d = mathutils.Vector((math.sin(r) * math.cos(p), math.cos(r) * math.cos(p), math.sin(p)))
        o = eye.copy(); res = 'nothing'
        for _ in range(10):
            ok, loc, n, idx, obj, m = sc.ray_cast(dg, o, d)
            if not ok: break
            if obj.name.startswith('UCX_'):
                o = loc + d * 0.001; continue
            mat = obj.material_slots[obj.data.polygons[idx].material_index].name if obj.material_slots else '-'
            res = '%.2f m %s/%s' % ((loc - eye).length, obj.name, mat); break
        print('EYE yaw %3d pitch %3d: %s' % (yaw, pitch, res))
