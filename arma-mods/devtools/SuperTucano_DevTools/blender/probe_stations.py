"""Ray-cast upward under each weapon station of the prepared A-29 (Enfusion coords in/out).
usage: blender -b a29_prepped.blend --factory-startup --python probe_stations.py"""
import bpy, mathutils
dg = bpy.context.evaluated_depsgraph_get()
sc = bpy.context.scene
for o in bpy.data.objects:
    if o.name.startswith('UCX_'):
        o.hide_set(True); o.hide_viewport = True
stations = {'out_l': (-3.641, 0.121), 'in_l': (-2.585, 0.352), 'out_r': (3.641, 0.121), 'in_r': (2.585, 0.352)}
for name, (ex, ez) in stations.items():
    for dz in (-0.4, 0.0, 0.4):
        org = mathutils.Vector((ex, ez + dz, -1.0))   # blender (x, y, z) = enfusion (x, z, y)
        hits = []
        o2 = org.copy()
        for _ in range(6):
            ok, loc, nrm, idx, obj, mat = sc.ray_cast(dg, o2, mathutils.Vector((0, 0, 1)))
            if not ok:
                break
            if not obj.name.startswith('UCX_'):
                hits.append('%s@%.3f' % (obj.name, loc.z))
            o2 = loc + mathutils.Vector((0, 0, 0.002))
        print('PROBE', name, 'z_e %.2f' % (ez + dz), ' '.join(hits))
