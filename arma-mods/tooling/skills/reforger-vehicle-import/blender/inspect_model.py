# Generic model inspection for Reforger import evaluation.
# blender -b --factory-startup --python inspect_model.py -- <model file> <textures dir> <out dir>
# Writes <out>/info.json and renders: textured views, random-colour (separation) views, cutaways.
import bpy, bmesh, sys, os, json, math, mathutils
from mathutils import Vector as V

argv = sys.argv[sys.argv.index("--") + 1:]
SRC, TEXDIR, OUT = argv[0], argv[1], argv[2]
os.makedirs(OUT, exist_ok=True)
ext = os.path.splitext(SRC)[1].lower()

if ext == ".blend":
    bpy.ops.wm.open_mainfile(filepath=SRC, load_ui=False)
else:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    if ext == ".fbx":
        bpy.ops.import_scene.fbx(filepath=SRC)
    elif ext in (".glb", ".gltf"):
        bpy.ops.import_scene.gltf(filepath=SRC)
    elif ext == ".obj":
        bpy.ops.wm.obj_import(filepath=SRC)
    elif ext == ".dae":
        bpy.ops.wm.collada_import(filepath=SRC)

sc = bpy.context.scene
# texture relink by basename (any extension)
texfiles = {}


def norm(n):
    return n.lower().replace(" ", "").replace("_", "")


if os.path.isdir(TEXDIR):
    for f in os.listdir(TEXDIR):
        texfiles.setdefault(norm(os.path.splitext(f)[0]), os.path.join(TEXDIR, f))
        texfiles.setdefault(norm(f), os.path.join(TEXDIR, f))
imgs = []
for im in bpy.data.images:
    if im.source not in ("FILE", "TILED"):
        continue
    p = bpy.path.abspath(im.filepath)
    base = os.path.basename(p.replace("\\", "/"))
    found = os.path.exists(p)
    if not found:
        b = norm(base).replace("<udim>", "1001")
        cand = texfiles.get(b) or texfiles.get(os.path.splitext(b)[0])
        if not cand and any(k in b for k in ("basecolor", "albedo", "diffuse")):
            # renamed texture set: accept the folder's only base-colour file
            alb = sorted({v for k, v in texfiles.items() if any(t in k for t in ("basecolor", "albedo", "diffuse"))})
            cand = alb[0] if len(alb) == 1 else None
        if cand:
            if im.source == "TILED":
                im.filepath = cand.replace(".1001.", ".<UDIM>.")
            else:
                im.filepath = cand
            found = True
            try:
                im.reload()
            except Exception:
                pass
    try:
        size = list(im.size)
    except Exception:
        size = None
    imgs.append({"name": im.name, "file": base, "source": im.source, "found": found, "size": size,
                 "tiles": [t.number for t in im.tiles] if im.source == "TILED" else None})

dg = bpy.context.evaluated_depsgraph_get()
objs = []
tot_tris = 0
allpts_min = V((1e9, 1e9, 1e9)); allpts_max = V((-1e9, -1e9, -1e9))
for o in sc.objects:
    d = {"name": o.name, "type": o.type, "parent": o.parent.name if o.parent else None,
         "parent_type": o.parent_type if o.parent else None, "parent_bone": o.parent_bone or None,
         "visible": o.visible_get(), "hide_render": o.hide_render,
         "loc": [round(x, 3) for x in o.matrix_world.translation],
         "rot_deg": [round(math.degrees(x), 1) for x in o.matrix_world.to_euler()],
         "scale": [round(x, 3) for x in o.matrix_world.to_scale()]}
    if o.type == "MESH":
        d["modifiers"] = [f"{m.type}:{m.name}" for m in o.modifiers]
        me = o.data
        d["verts_raw"] = len(me.vertices)
        d["tris_raw"] = sum(len(p.vertices) - 2 for p in me.polygons)
        ev = o.evaluated_get(dg)
        try:
            em = ev.to_mesh()
            d["tris_eval"] = sum(len(p.vertices) - 2 for p in em.polygons)
            pts = [o.matrix_world @ v.co for v in em.vertices]
            # loose parts on evaluated mesh
            bm = bmesh.new(); bm.from_mesh(em); bm.verts.ensure_lookup_table()
            seen = set(); parts = 0
            for v in bm.verts:
                if v.index in seen:
                    continue
                parts += 1
                st = [v]
                while st:
                    x = st.pop()
                    if x.index in seen:
                        continue
                    seen.add(x.index)
                    st.extend(e.other_vert(x) for e in x.link_edges)
            bm.free()
            d["loose_parts"] = parts
            ev.to_mesh_clear()
        except Exception as ex:
            d["err"] = str(ex); pts = []
        if pts and o.visible_get():
            mn = V((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
            mx = V((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
            d["bb_min"] = [round(x, 3) for x in mn]; d["bb_max"] = [round(x, 3) for x in mx]
            allpts_min = V(map(min, allpts_min, mn)); allpts_max = V(map(max, allpts_max, mx))
            tot_tris += d.get("tris_eval", 0)
        d["materials"] = [m.name if m else None for m in me.materials]
        d["uv_layers"] = [u.name for u in me.uv_layers]
        d["color_attrs"] = [c.name for c in getattr(me, "color_attributes", [])]
        d["shape_keys"] = len(me.shape_keys.key_blocks) if me.shape_keys else 0
        # UV tile usage
        if me.uv_layers:
            uv = me.uv_layers.active.data
            tiles = {}
            for l in uv:
                t = (int(math.floor(l.uv.x)), int(math.floor(l.uv.y)))
                tiles[t] = tiles.get(t, 0) + 1
            d["uv_tiles"] = {f"{k[0]},{k[1]}": n for k, n in sorted(tiles.items())}
    elif o.type == "ARMATURE":
        d["bones"] = [b.name for b in o.data.bones]
    objs.append(d)

mats = []
# Workbench TEXTURE mode shows the *active* image node: make it the base colour one
for m in bpy.data.materials:
    if m.use_nodes and m.node_tree:
        for l in m.node_tree.links:
            if l.from_node.type == "TEX_IMAGE" and l.to_socket.name in ("Base Color", "Color") and \
                    l.to_node.type == "BSDF_PRINCIPLED":
                m.node_tree.nodes.active = l.from_node
                break
for m in bpy.data.materials:
    if m.users == 0:
        continue
    texs = []
    if m.use_nodes and m.node_tree:
        for n in m.node_tree.nodes:
            if n.type == "TEX_IMAGE" and n.image:
                link = [l.to_socket.name + "@" + l.to_node.name for l in m.node_tree.links if l.from_node == n]
                texs.append({"img": n.image.name, "to": link})
    mats.append({"name": m.name, "users": m.users, "tex": texs})

info = {"file": SRC, "objects": objs, "materials": mats, "images": imgs,
        "total_tris_visible": tot_tris,
        "bbox_min": [round(x, 3) for x in allpts_min], "bbox_max": [round(x, 3) for x in allpts_max],
        "dims": [round(x, 3) for x in (allpts_max - allpts_min)],
        "actions": [a.name for a in bpy.data.actions],
        "unit_scale": sc.unit_settings.scale_length}
json.dump(info, open(os.path.join(OUT, "info.json"), "w", encoding="utf-8"), indent=1, ensure_ascii=False)
print("INSPECT tris", tot_tris, "dims", info["dims"])

# ---------- renders ----------
if "--norender" in argv:
    sys.exit(0)
for o in list(sc.objects):
    if o.type in ("CAMERA", "LIGHT"):
        o.hide_render = True
sc.render.engine = "BLENDER_WORKBENCH"
sc.render.resolution_x, sc.render.resolution_y = 1200, 800
sc.render.film_transparent = False
sh = sc.display.shading
sh.light = "STUDIO"
sh.show_cavity = True
sh.cavity_type = "BOTH"
sh.show_object_outline = True
sh.background_type = "VIEWPORT"
sh.background_color = (0.45, 0.47, 0.5)
sc.render.image_settings.file_format = "PNG"
sc.render.image_settings.color_mode = "RGB"
ctr = (allpts_min + allpts_max) / 2
size = (allpts_max - allpts_min)
R = max(size) * 1.0
cam_d = bpy.data.cameras.new("InspCam"); cam_d.type = "ORTHO"
cam = bpy.data.objects.new("InspCam", cam_d); sc.collection.objects.link(cam); sc.camera = cam
cam_d.clip_end = R * 20


def shoot(name, direction, ortho_scale, clip_start=0.01, persp=False, up=(0, 0, 1)):
    dv = V(direction).normalized()
    dist = R * 3
    cam.location = ctr + dv * dist
    cam.rotation_euler = (ctr - cam.location).to_track_quat("-Z", "Y").to_euler()
    if abs(dv.z) > 0.99:
        cam.rotation_euler = (0, 0, 0) if dv.z > 0 else (math.pi, 0, 0)
    cam_d.type = "PERSP" if persp else "ORTHO"
    cam_d.ortho_scale = ortho_scale
    cam_d.lens = 50
    cam_d.clip_start = clip_start
    sc.render.filepath = os.path.join(OUT, name + ".png")
    bpy.ops.render.render(write_still=True)


views = {
    "front": (0, 1, 0), "back": (0, -1, 0), "left": (-1, 0, 0), "right": (1, 0, 0),
    "top": (0, 0, 1), "q34fl": (-0.7, 0.8, 0.45), "q34br": (0.7, -0.8, 0.5),
}
os_full = max(size) * 1.15
for mode in ("tex", "col"):
    sh.color_type = "TEXTURE" if mode == "tex" else "RANDOM"
    for k, v in views.items():
        shoot(f"{mode}_{k}", v, os_full)
# cutaways: clip half the model away
sh.color_type = "TEXTURE"
dist = R * 3
shoot("cut_side_center", (-1, 0, 0), os_full, clip_start=dist - 0.0)  # left camera clipped at centre plane
shoot("cut_y_center", (0, -1, 0), os_full, clip_start=dist)
shoot("cut_persp_x", (-0.5, 0.5, 0.45), os_full, clip_start=dist)
shoot("cut_top_mid", (0, 0, 1), os_full, clip_start=dist - (size.z * 0.15))  # remove top 35% (centre +15%)
sh.color_type = "RANDOM"
shoot("colcut_side_center", (-1, 0, 0), os_full, clip_start=dist)
shoot("colcut_top_mid", (0, 0, 1), os_full, clip_start=dist - (size.z * 0.15))
print("INSPECT done")
