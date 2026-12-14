"""List small loose mesh parts of the prepped Jackal body inside a box (Blender coords: x right, y forward, z up).

usage: blender -b <jackal_prepped.blend> --python find_parts.py -- xmin xmax ymin ymax zmin zmax [maxsize]
Prints each loose part (connected vertex island) whose centre is in the box and whose largest extent is below
maxsize (m): centre and size in Blender and in Enfusion axes (x, z, y).
"""
import sys
import bpy
import bmesh

argv = sys.argv[sys.argv.index('--') + 1:]
x0, x1, y0, y1, z0, z1 = (float(a) for a in argv[:6])
maxsize = float(argv[6]) if len(argv) > 6 else 0.3

for ob in bpy.data.objects:
    if ob.type != 'MESH' or ob.name.startswith(('UCX_', 'jk_', 'v_')) or ob.name.endswith('_anchor'):
        continue
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bm.transform(ob.matrix_world)
    bm.verts.ensure_lookup_table()
    seen = set()
    for v in bm.verts:
        if v.index in seen:
            continue
        stack = [v]
        island = []
        seen.add(v.index)
        while stack:
            cur = stack.pop()
            island.append(cur.co.copy())
            for e in cur.link_edges:
                o = e.other_vert(cur)
                if o.index not in seen:
                    seen.add(o.index)
                    stack.append(o)
        mn = [min(p[i] for p in island) for i in range(3)]
        mx = [max(p[i] for p in island) for i in range(3)]
        c = [(a + b) / 2 for a, b in zip(mn, mx)]
        size = [b - a for a, b in zip(mn, mx)]
        if not (x0 <= c[0] <= x1 and y0 <= c[1] <= y1 and z0 <= c[2] <= z1):
            continue
        if max(size) > maxsize:
            continue
        print('PART %s verts %d  centre B(%.3f %.3f %.3f) E(%.3f %.3f %.3f)  size B(%.3f %.3f %.3f)'
              % (ob.name, len(island), c[0], c[1], c[2], c[0], c[2], c[1], size[0], size[1], size[2]))
    bm.free()
