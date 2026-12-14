"""Faces per object/material inside an Enfusion-space box of the prepared A-29 (Blender (x,y,z) = Enfusion (x,z,y)).
usage: blender -b a29_prepped.blend --factory-startup --python probe_region.py -- xmin xmax ymin ymax zmin zmax"""
import bpy, sys
a = [float(v) for v in sys.argv[sys.argv.index('--') + 1:]]
x0, x1, y0, y1, z0, z1 = a
for o in bpy.data.objects:
    if o.type != 'MESH' or o.name.startswith('UCX_'):
        continue
    mw = o.matrix_world
    per = {}
    for p in o.data.polygons:
        c = mw @ p.center
        if x0 <= c.x <= x1 and y0 <= c.z <= y1 and z0 <= c.y <= z1:
            m = o.material_slots[p.material_index].name if o.material_slots else '-'
            d = per.setdefault(m, [0, [9, -9], [9, -9], [9, -9]])
            d[0] += 1
            for k, val in enumerate((c.x, c.z, c.y)):
                d[k + 1][0] = min(d[k + 1][0], val); d[k + 1][1] = max(d[k + 1][1], val)
    for m, d in per.items():
        print('REGION %-14s %-12s faces %4d  x %.2f..%.2f  y %.2f..%.2f  z %.2f..%.2f' % (o.name, m, d[0], *d[1], *d[2], *d[3]))
