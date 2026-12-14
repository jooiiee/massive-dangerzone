# Loose-part and material report for merged meshes.
# blender -b --factory-startup --python parts_report.py -- <model> <out.json>
import bpy, bmesh, sys, os, json
argv = sys.argv[sys.argv.index("--") + 1:]
SRC, OUTF = argv[0], argv[1]
ext = os.path.splitext(SRC)[1].lower()
if ext == ".blend":
    bpy.ops.wm.open_mainfile(filepath=SRC, load_ui=False)
else:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=SRC)
res = {"mat_faces": {}, "parts": []}
for o in [o for o in bpy.context.scene.objects if o.type == "MESH" and o.visible_get()]:
    me = o.data
    for p in me.polygons:
        mn = me.materials[p.material_index].name if me.materials and me.materials[p.material_index] else "None"
        res["mat_faces"][mn] = res["mat_faces"].get(mn, 0) + len(p.vertices) - 2
    bm = bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table(); bm.faces.ensure_lookup_table()
    mw = o.matrix_world
    seen = set()
    for v in bm.verts:
        if v.index in seen:
            continue
        st, comp = [v], []
        while st:
            x = st.pop()
            if x.index in seen:
                continue
            seen.add(x.index); comp.append(x)
            st.extend(e.other_vert(x) for e in x.link_edges)
        pts = [mw @ c.co for c in comp]
        mn = [min(p[k] for p in pts) for k in range(3)]
        mx = [max(p[k] for p in pts) for k in range(3)]
        faces = {f.index for c in comp for f in c.link_faces}
        tris = sum(len(bm.faces[i].verts) - 2 for i in faces)
        mats = sorted({me.materials[bm.faces[i].material_index].name for i in faces if me.materials})
        res["parts"].append({"obj": o.name, "tris": tris, "mats": mats,
                             "min": [round(a, 3) for a in mn], "max": [round(a, 3) for a in mx],
                             "size": [round(b - a, 3) for a, b in zip(mn, mx)]})
    bm.free()
res["parts"].sort(key=lambda p: -p["tris"])
json.dump(res, open(OUTF, "w", encoding="utf-8"), indent=0, ensure_ascii=False)
print("PARTS", len(res["parts"]))
