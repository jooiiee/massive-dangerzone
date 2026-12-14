# Lists loose parts of the Mayess Jackal mesh (after turning it to face +Y) so wheels, seats,
# steering wheel, ring and pintle can be identified.
# blender -b --factory-startup --python analyze_parts.py -- <Jackal.fbx> <out.json>
import bpy, bmesh, sys, json, math, mathutils

argv = sys.argv[sys.argv.index("--") + 1:]
src, out = argv[0], argv[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=src)
res = []
for o in [o for o in bpy.context.scene.objects if o.type == "MESH"]:
    # source faces -Y: rotate 180 deg about Z
    mw = mathutils.Matrix.Rotation(math.pi, 4, "Z") @ o.matrix_world
    bm = bmesh.new(); bm.from_mesh(o.data); bm.verts.ensure_lookup_table()
    seen = set()
    for v in bm.verts:
        if v.index in seen:
            continue
        stack, comp = [v], []
        while stack:
            x = stack.pop()
            if x.index in seen:
                continue
            seen.add(x.index); comp.append(x.index)
            stack.extend(e.other_vert(x) for e in x.link_edges if e.other_vert(x).index not in seen)
        pts = [mw @ bm.verts[i].co for i in comp]
        mn = [min(p[k] for p in pts) for k in range(3)]
        mx = [max(p[k] for p in pts) for k in range(3)]
        nf = len({f.index for i in comp for f in bm.verts[i].link_faces})
        res.append({"obj": o.name, "verts": len(comp), "faces": nf,
                    "min": [round(a, 3) for a in mn], "max": [round(a, 3) for a in mx]})
    bm.free()
json.dump(res, open(out, "w", encoding="utf-8"), ensure_ascii=False)
print("parts", len(res))
