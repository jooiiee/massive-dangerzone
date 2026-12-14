# Re-imports the exported Jackal FBXs and places each part where its prefab slot puts it, then renders
# views: body grey, wheels blue, ring orange, pintle red, colliders green wire. Also prints bones found.
# blender -b --factory-startup --python check_assembly.py -- <model dir> <info.json> <outdir> [ring_yaw_deg]
import bpy, sys, os, json, math, mathutils
from mathutils import Vector as V

argv = sys.argv[sys.argv.index("--") + 1:]
MD, INFO, OUT = argv[0], argv[1], argv[2]
RING_YAW = float(argv[3]) if len(argv) > 3 else 0.0
os.makedirs(OUT, exist_ok=True)
info = json.load(open(INFO))
bpy.ops.wm.read_factory_settings(use_empty=True)


def e2b(p):  # enfusion (x, y up, z fwd) -> blender
    return V((p[0], p[2], p[1]))


def load(fname, place, color, yaw_deg=0.0):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=os.path.join(MD, fname))
    new = [o for o in bpy.data.objects if o not in before]
    M = mathutils.Matrix.Translation(place) @ mathutils.Matrix.Rotation(math.radians(yaw_deg), 4, 'Z')
    for o in new:
        if o.parent is None:
            o.matrix_world = M @ o.matrix_world
        if o.type == 'MESH':
            o.color = (0.2, 0.9, 0.2, 1) if o.name.startswith('UCX_') else color
            if o.name.startswith('UCX_'):
                o.display_type = 'WIRE'
    print('LOADED', fname, sorted(o.name for o in new if o.type == 'EMPTY'))
    return new


load('Jackal.fbx', V((0, 0, 0)), (0.7, 0.7, 0.7, 1))
for k in ('L01', 'R01', 'L02', 'R02'):
    load('Jackal_Wheel.fbx', e2b(info['points']['wheel_' + k]), (0.25, 0.45, 1, 1), 180 if k.startswith('R') else 0)
rp = e2b(info['config']['ring_pivot'])
load('Jackal_RingTurret.fbx', rp, (1, 0.5, 0, 1), RING_YAW)
load('Jackal_Ring.fbx', rp, (1, 0.6, 0.1, 1), RING_YAW)
pb = e2b(info['config']['pintle_base'])
load('Jackal_Pintle.fbx', pb, (1, 0.1, 0.1, 1))
load('Jackal_PintleYoke.fbx', pb + e2b(info['config']['pintle_pivot_rel']), (1, 0.1, 0.1, 1))

sc = bpy.context.scene
sc.render.engine = 'BLENDER_WORKBENCH'
sh = sc.display.shading
sh.light = 'STUDIO'; sh.color_type = 'OBJECT'; sh.show_cavity = True
sc.render.resolution_x, sc.render.resolution_y = 1200, 800
cam_d = bpy.data.cameras.new('C'); cam = bpy.data.objects.new('C', cam_d); sc.collection.objects.link(cam); sc.camera = cam
ctr = V((0, 0, 1.2))
for name, (az, el, dist) in {'front34': (35, 25, 9), 'rear34': (215, 30, 9), 'left': (270, 0, 9), 'top': (0, 89, 10),
                             'ring_close': (200, 35, 3.5), 'pintle_close': (320, 20, 3.0)}.items():
    a, e = math.radians(az), math.radians(el)
    tgt = ctr
    if name == 'ring_close':
        tgt = rp
    if name == 'pintle_close':
        tgt = pb + V((0, 0, 0.2))
    d = V((math.sin(a) * math.cos(e), math.cos(a) * math.cos(e), math.sin(e)))
    cam.location = tgt + d * dist
    cam.rotation_euler = (tgt - cam.location).to_track_quat('-Z', 'Y').to_euler()
    for col in (False, True):
        for o in bpy.data.objects:
            if o.type == 'MESH':
                o.hide_render = o.name.startswith('UCX_') != col and o.name.startswith('UCX_')
        sh.show_xray = col
        sc.render.filepath = os.path.join(OUT, f'asm_{name}{"_col" if col else ""}.png')
        bpy.ops.render.render(write_still=True)
