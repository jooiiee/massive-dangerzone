# Colour-coded render of part groups (classification check).
# blender -b --factory-startup --python render_groups.py -- <outdir> <json groups {name: [rgb, [part idx...]]}>
import bpy, sys, os, json, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common222 as C
from mathutils import Vector as V

argv = sys.argv[sys.argv.index("--") + 1:]
OUT, groups = argv[0], json.loads(open(argv[1]).read())
os.makedirs(OUT, exist_ok=True)
obj, s = C.import_source()
parts = C.loose_parts(obj)
me = obj.data
me.materials.clear()
base = bpy.data.materials.new("grey"); base.diffuse_color = (0.55, 0.55, 0.55, 1); me.materials.append(base)
vert_mat = {}
for gi, (name, (rgb, idx)) in enumerate(groups.items()):
    m = bpy.data.materials.new(name); m.diffuse_color = (*rgb, 1); me.materials.append(m)
    for i in idx:
        for v in parts[i][0]:
            vert_mat[v] = gi + 1
for p in me.polygons:
    p.material_index = vert_mat.get(p.vertices[0], 0)
sc = bpy.context.scene
sc.render.engine = "BLENDER_WORKBENCH"
sc.display.shading.color_type = "MATERIAL"
sc.display.shading.show_cavity = True
sc.display.shading.show_object_outline = True
sc.render.resolution_x, sc.render.resolution_y = 1200, 900
world = bpy.data.worlds.new("w"); sc.world = world; world.color = (0.2, 0.22, 0.25)
cam_d = bpy.data.cameras.new("c"); cam = bpy.data.objects.new("c", cam_d); sc.collection.objects.link(cam); sc.camera = cam
views = {"front34": ((1.0, 1.3, 0.8), V((0, 0.4, 1.0)), 4.8, False), "side": ((-1, 0, 0), V((0, 0, 1.0)), 5.3, True),
         "top": ((0, 0, 1), V((0, 0, 1)), 5.3, True), "front": ((0, 1, 0), V((0, 0, 1.0)), 3.0, True),
         "turret34": ((0.8, 1.0, 0.9), V((0.05, -0.2, 1.6)), 2.4, False)}
for k, (d, tgt, size, ortho) in views.items():
    d = V(d).normalized()
    cam.location = tgt + d * 12
    cam.rotation_euler = (tgt - cam.location).to_track_quat("-Z", "Y").to_euler()
    if k == "top":
        cam.rotation_euler = (0, 0, 0)
    cam_d.type = "ORTHO" if ortho else "PERSP"
    cam_d.ortho_scale = size
    cam_d.lens = 50 * 12 / (size * 1.5) if not ortho else 50
    sc.render.filepath = os.path.join(OUT, k + ".png")
    bpy.ops.render.render(write_still=True)
print("RENDER done")
