# Textured 3/4 preview of the assembled Sd.Kfz. 222 for the Game Master / spawn menu image (_UI texture).
# blender -b <sk222_prep.blend> --python render_preview.py -- <addon Data dir> <out.png> [w h]
import bpy, sys, os, math
from mathutils import Vector as V

argv = sys.argv[sys.argv.index("--") + 1:]
DATA, OUT = argv[0], argv[1]
W, H = (int(argv[2]), int(argv[3])) if len(argv) > 3 else (1024, 576)
sc = bpy.context.scene
for o in sc.objects:
    if ":UC" in o.name or ":UB" in o.name or o.type == "EMPTY" or o.name.endswith("_anchor"):
        o.hide_render = True
TEX = {"SK222_Body": "SK222_Body_BCR.png", "SK222_Dash": "SK222_Dash_BCR.png"}
COL = {"SK222_Interior": (0.6, 0.57, 0.48), "SK222_Seat": (0.08, 0.06, 0.04), "SK222_Metal": (0.04, 0.04, 0.04)}
for m in bpy.data.materials:
    m.use_nodes = True
    nt = m.node_tree
    bsdf = [n for n in nt.nodes if n.type == "BSDF_PRINCIPLED"]
    if not bsdf:
        continue
    bsdf = bsdf[0]
    if m.name in TEX:
        t = nt.nodes.new("ShaderNodeTexImage"); t.image = bpy.data.images.load(os.path.join(DATA, TEX[m.name]))
        t.image.alpha_mode = "NONE"
        nt.links.new(t.outputs["Color"], bsdf.inputs["Base Color"])
        bsdf.inputs["Roughness"].default_value = 0.65
        bsdf.inputs["Metallic"].default_value = 0.3
    elif m.name in COL:
        bsdf.inputs["Base Color"].default_value = (*COL[m.name], 1)
engines = [e.identifier for e in bpy.types.RenderSettings.bl_rna.properties["engine"].enum_items]
sc.render.engine = "BLENDER_EEVEE_NEXT" if "BLENDER_EEVEE_NEXT" in engines else "BLENDER_EEVEE"
sc.render.resolution_x, sc.render.resolution_y = W, H
world = bpy.data.worlds.new("W"); sc.world = world; world.use_nodes = True
world.node_tree.nodes["Background"].inputs[0].default_value = (0.32, 0.34, 0.36, 1)
world.node_tree.nodes["Background"].inputs[1].default_value = 1.0
sun_d = bpy.data.lights.new("sun", "SUN"); sun_d.energy = 4.0
sun = bpy.data.objects.new("sun", sun_d); sc.collection.objects.link(sun)
sun.rotation_euler = (math.radians(50), 0, math.radians(140))
cam_d = bpy.data.cameras.new("C"); cam_d.lens = 50
cam = bpy.data.objects.new("C", cam_d); sc.collection.objects.link(cam); sc.camera = cam
tgt = V((0, 0.1, 0.95))
a, e = math.radians(35), math.radians(16)     # front-right 3/4 (gun forward = +Y)
cam.location = tgt + V((math.sin(a) * math.cos(e), math.cos(a) * math.cos(e), math.sin(e))) * 9.0
cam.rotation_euler = (tgt - cam.location).to_track_quat("-Z", "Y").to_euler()
sc.render.filepath = OUT
sc.render.image_settings.color_mode = "RGB"
bpy.ops.render.render(write_still=True)
print("PREVIEW done")
