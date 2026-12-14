# Orthographic top/side/front/rear renders with a 0.25 m grid overlay (labels in metres, Blender coords
# after the +Y turn) and optional coloured markers, for picking positions of seats, mounts, wheels.
# blender -b <scene.blend or --> --factory-startup --python render_grid.py -- <src.fbx|-> <outdir> <tag> [markers.json] [texdir]
# markers.json: [{"name": "seat", "pos": [x, y, z], "color": [r, g, b]}]
import bpy, sys, os, json, math, mathutils

argv = sys.argv[sys.argv.index("--") + 1:]
src, outdir, tag = argv[0], argv[1], argv[2]
markers = json.load(open(argv[3])) if len(argv) > 3 and argv[3] != "-" else []
texdir = argv[4] if len(argv) > 4 else ""
os.makedirs(outdir, exist_ok=True)
if src != "-":
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=src)
    for o in bpy.context.scene.objects:
        if o.parent is None:
            o.matrix_world = mathutils.Matrix.Rotation(math.pi, 4, "Z") @ o.matrix_world
sc = bpy.context.scene
if texdir:
    for m in bpy.data.materials:
        p = os.path.join(texdir, m.name + "_albedo.jpeg")
        if os.path.exists(p) and m.use_nodes:
            nt = m.node_tree
            bsdf = next((n for n in nt.nodes if n.type == "BSDF_PRINCIPLED"), None)
            if bsdf:
                t = nt.nodes.new("ShaderNodeTexImage"); t.image = bpy.data.images.load(p)
                nt.links.new(t.outputs[0], bsdf.inputs["Base Color"])
for mk in markers:
    bpy.ops.mesh.primitive_uv_sphere_add(radius=mk.get("r", 0.06), location=mk["pos"])
    s = bpy.context.object; s.name = "MK_" + mk["name"]
    s.color = list(mk.get("color", [1, 0, 0])) + [1]
    s.show_in_front = True
sc.render.engine = "BLENDER_WORKBENCH"
sh = sc.display.shading
sh.light = "STUDIO"; sh.show_cavity = True
sh.color_type = "TEXTURE" if texdir else "MATERIAL"
if markers:
    sh.color_type = "TEXTURE" if texdir else "OBJECT"
    for o in sc.objects:
        if o.type == "MESH" and not o.name.startswith("MK_"):
            o.color = (0.75, 0.75, 0.75, 1)
W, H = 1600, 1000
sc.render.resolution_x, sc.render.resolution_y = W, H
cam_d = bpy.data.cameras.new("C"); cam_d.type = "ORTHO"
cam = bpy.data.objects.new("C", cam_d); sc.collection.objects.link(cam); sc.camera = cam
meshes = [o for o in sc.objects if o.type == "MESH" and not o.name.startswith("MK_")]
pts = [o.matrix_world @ v.co for o in meshes for v in o.data.vertices]
mn = mathutils.Vector([min(p[i] for p in pts) for i in range(3)])
mx = mathutils.Vector([max(p[i] for p in pts) for i in range(3)])
ctr = (mn + mx) / 2
# view name -> (camera direction from target, up vector, horizontal axis index, sign, vertical axis index)
views = {
    "top":   (mathutils.Vector((0, 0, 1)), mathutils.Vector((0, 1, 0)), 0, 1, 1),
    "left":  (mathutils.Vector((-1, 0, 0)), mathutils.Vector((0, 0, 1)), 1, -1, 2),
    "front": (mathutils.Vector((0, 1, 0)), mathutils.Vector((0, 0, 1)), 0, -1, 2),
    "right": (mathutils.Vector((1, 0, 0)), mathutils.Vector((0, 0, 1)), 1, 1, 2),
}
info = {}
for name, (d, up, hi, hs, vi) in views.items():
    span_h = (mx[hi] - mn[hi]) * 1.1; span_v = (mx[vi] - mn[vi]) * 1.1
    scale = max(span_h, span_v * W / H)
    cam_d.ortho_scale = scale
    cam.location = ctr + d * 20
    look = (ctr - cam.location).normalized()
    right = look.cross(up).normalized(); up2 = right.cross(look)
    m = mathutils.Matrix((right, up2, -look)).transposed()
    cam.rotation_euler = m.to_euler()
    cam_d.clip_end = 100
    sc.render.filepath = os.path.join(outdir, f"{tag}_{name}.png")
    bpy.ops.render.render(write_still=True)
    info[name] = {"center": [ctr[hi], ctr[vi]], "scale": scale, "W": W, "H": H, "haxis": hi, "hsign": hs, "vaxis": vi,
                  "right": list(right), "up": list(up2), "ctr3": list(ctr)}
json.dump(info, open(os.path.join(outdir, f"{tag}_views.json"), "w"), indent=1)
