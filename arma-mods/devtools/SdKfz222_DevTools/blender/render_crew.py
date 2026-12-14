# Crew placement review: assembles the prepped models, adds seated mannequins, eye markers and a steering-wheel
# placeholder, renders cutaways and first-person views from each eye point.
# blender -b <sk222_prep.blend> --python render_crew.py -- <info.json> <outdir>
import bpy, bmesh, sys, os, json, math, mathutils
from mathutils import Vector as V

argv = sys.argv[sys.argv.index("--") + 1:]
info = json.load(open(argv[0])); OUT = argv[1]
os.makedirs(OUT, exist_ok=True)
P = {k: V((v[0], v[2], v[1])) for k, v in info["points"].items()}   # Enfusion -> Blender
sc = bpy.context.scene
ob = bpy.data.objects
for o in ob:
    if ":UC" in o.name or ":UB" in o.name or o.name.startswith(("UCX_", "UBX_", "UCL_")):
        o.hide_render = True
ob["SK222_Turret"].location = P["turret_pivot"]
ob["SK222_Gun"].location = P["trunnion"]
for k in ("L01", "R01", "L02", "R02"):
    ob["SK222_Wheel_" + k].location = P["wheel_" + k]


def mat(name, rgb):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.diffuse_color = (*rgb, 1)
    return m


def box(name, c, size, m):
    me = bpy.data.meshes.new(name); b = bmesh.new()
    bmesh.ops.create_cube(b, size=1.0)
    for v in b.verts:
        v.co = V((v.co.x * size[0], v.co.y * size[1], v.co.z * size[2])) + c
    b.to_mesh(me); b.free(); me.materials.append(m)
    o = bpy.data.objects.new(name, me); sc.collection.objects.link(o); return o


def sphere(name, c, r, m):
    me = bpy.data.meshes.new(name); b = bmesh.new()
    bmesh.ops.create_uvsphere(b, u_segments=16, v_segments=8, radius=r)
    for v in b.verts:
        v.co += c
    b.to_mesh(me); b.free(); me.materials.append(m)
    o = bpy.data.objects.new(name, me); sc.collection.objects.link(o); return o


def mannequin(name, p, m, legs=True):
    """Seated 1.8 m figure, pivot p = hip on the seat, facing +Y."""
    box(name + "_torso", p + V((0, -0.03, 0.32)), (0.36, 0.22, 0.52), m)
    sphere(name + "_head", p + V((0, 0.02, 0.70)), 0.105, m)
    if legs:
        box(name + "_thighs", p + V((0, 0.22, 0.06)), (0.34, 0.46, 0.14), m)
        box(name + "_shins", p + V((0, 0.44, -0.20)), (0.30, 0.12, 0.42), m)


skin = mat("crew", (0.25, 0.55, 0.95)); red = mat("eye", (1, 0.05, 0.05)); yel = mat("wheel", (1, 0.85, 0.0))
mannequin("driver", P["driver"], skin)
mannequin("gunner", P["gunner"], skin)
for k in ("driver_eye", "gunner_eye"):
    sphere("m_" + k, P[k], 0.035, red)
# steering wheel placeholder: torus-like ring of boxes, tilted back 60 deg
sw = P["steering"]
r, t = info["steering_r"], math.radians(info["steering_tilt"])
for i in (range(16) if "SK222_SteeringWheel" not in bpy.data.objects else []):
    a = 2 * math.pi * i / 16
    o = box("sw%d" % i, sw + V((r * math.cos(a), r * math.sin(a) * math.sin(t), r * math.sin(a) * math.cos(t))),
            (0.03, 0.03, 0.03), yel)

sc.render.engine = "BLENDER_WORKBENCH"
sh = sc.display.shading
sh.light = "STUDIO"; sh.color_type = "MATERIAL"; sh.show_cavity = True; sh.show_object_outline = True
sh.show_backface_culling = False
sc.render.resolution_x, sc.render.resolution_y = 1200, 800
world = bpy.data.worlds.new("w"); sc.world = world; world.color = (0.55, 0.62, 0.72)
# body material keeps its texture colour in MATERIAL mode only via diffuse: make it light grey
DATA = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(argv[0])))), "addons", "SdKfz222",
                    "Assets", "Vehicles", "Wheeled", "SdKfz222", "Data")
TEX = {"SK222_Body": "SK222_Body_BCR.png", "SK222_Dash": "SK222_Dash_BCR.png"}
for m in bpy.data.materials:
    if m.name in TEX:
        m.use_nodes = True
        nt = m.node_tree
        img = nt.nodes.new("ShaderNodeTexImage")
        img.image = bpy.data.images.load(os.path.join(DATA, TEX[m.name]))
        img.image.alpha_mode = "NONE"
        bsdf = [n for n in nt.nodes if n.type == "BSDF_PRINCIPLED"][0]
        nt.links.new(img.outputs["Color"], bsdf.inputs["Base Color"])
        nt.nodes.active = img
sh.color_type = "TEXTURE"
cam_d = bpy.data.cameras.new("c"); cam = bpy.data.objects.new("c", cam_d); sc.collection.objects.link(cam)
sc.camera = cam
# ground plane for the eye views
gp = box("ground", V((0, 0, -0.01)), (60, 60, 0.02), mat("ground", (0.35, 0.42, 0.3)))


def shoot(name, loc, look, lens=35, ortho=None, clip=0.01):
    cam.location = loc
    cam.rotation_euler = (look - loc).to_track_quat("-Z", "Y").to_euler()
    if ortho:
        cam_d.type = "ORTHO"; cam_d.ortho_scale = ortho
    else:
        cam_d.type = "PERSP"; cam_d.lens = lens
    cam_d.clip_start = clip; cam_d.clip_end = 200
    sc.render.filepath = os.path.join(OUT, name + ".png")
    bpy.ops.render.render(write_still=True)


d = P["driver"]
# side cutaway through the driver (camera on the left, clipped at the driver's plane)
shoot("cut_driver_side", V((-10, d.y - 0.3, 1.1)), V((0, d.y - 0.3, 1.1)), ortho=3.2, clip=10 + d.x - 0.0)
# side cutaway through the turret crew
g = P["gunner"]
shoot("cut_turret_side", V((-10, g.y - 0.2, 1.4)), V((0, g.y - 0.2, 1.4)), ortho=3.2, clip=10 + g.x)
# section from behind through the driver (camera behind, clipped just behind the seat)
shoot("cut_driver_back", V((d.x, -10, 1.0)), V((d.x, 0, 1.0)), ortho=2.6, clip=10 + d.y - 0.25)
# top cutaway (roof removed above 1.50)
shoot("cut_top", V((0, -0.2, 11.5)), V((0, -0.2, 0)), ortho=5.0, clip=11.5 - 1.50)
# outside: front 3/4 close-up of the open visor and the turret
shoot("ext_front34", P["visor"] + V((1.6, 2.6, 0.9)), P["visor"] + V((0.1, -0.4, 0.1)), lens=40)
shoot("ext_turret34", P["turret_pivot"] + V((-2.2, -2.4, 1.5)), P["turret_pivot"] + V((0, 0, 0.1)), lens=40)
# first-person views from each eye (horizontal FOV ~ 90 deg = lens 18 on 36 mm)
for k, fwd in (("driver_eye", V((0, 1, 0))), ("gunner_eye", V((0, 1, 0))), 
               ("gunner_eye_left", V((-1, 0.2, 0)))):
    ob["m_" + k.split("_eye")[0] + "_eye"].hide_render = True
    for o in ob:
        if o.name.startswith(k.split("_eye")[0] + "_"):
            o.hide_render = True
    e = P[k.split("_eye")[0] + "_eye"]
    shoot("pov_" + k, e, e + fwd * 5 + V((0, 0, -0.25)), lens=18, clip=0.05)
    for o in ob:
        if not (":UC" in o.name or ":UB" in o.name):
            o.hide_render = False
print("RENDER done")
