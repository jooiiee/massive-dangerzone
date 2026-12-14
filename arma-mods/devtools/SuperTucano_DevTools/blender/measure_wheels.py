"""Print the world bounding box of every wheel/gear mesh in a29_prepped.blend (Blender Z up = Enfusion Y).

usage: blender -b a29_prepped.blend --python measure_wheels.py
"""
import bpy
from mathutils import Vector

for ob in sorted(bpy.data.objects, key=lambda o: o.name):
    name = ob.name.lower()
    if ob.type != 'MESH' or not any(k in name for k in ('wheel', 'tyre', 'tire', 'gear')):
        continue
    pts = [ob.matrix_world @ Vector(c) for c in ob.bound_box]
    mn = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    mx = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    c = (mn + mx) / 2
    print('WHEEL %-34s x %7.3f..%7.3f  fwd(y) %7.3f..%7.3f  up(z) %7.3f..%7.3f  centre up %6.3f  half-height %6.3f  half-length %6.3f'
          % (ob.name, mn.x, mx.x, mn.y, mx.y, mn.z, mx.z, c.z, (mx.z - mn.z) / 2, (mx.y - mn.y) / 2))
