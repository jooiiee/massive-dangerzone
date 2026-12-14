"""Preview renders of the gun model's iron sight: side view and the view through the rear ring.
usage: blender -b -P render_iron_sight.py -- <SK222_Gun.fbx> <out_dir> [eye_height rear_y]
"""
import bpy, sys, os, math
from mathutils import Vector

argv = sys.argv[sys.argv.index('--') + 1:]
fbx, out = argv[0], argv[1]
eye_h = float(argv[2]) if len(argv) > 2 else 0.10
rear_y = float(argv[3]) if len(argv) > 3 else -0.30
os.makedirs(out, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=fbx)
for o in list(bpy.context.scene.objects):
    if o.name.upper().startswith('UCX'):
        bpy.data.objects.remove(o)
sc = bpy.context.scene
sc.render.engine = 'BLENDER_WORKBENCH'
sc.display.shading.light = 'STUDIO'
sc.display.shading.color_type = 'SINGLE'
sc.display.shading.single_color = (0.45, 0.45, 0.47)
sc.display.shading.show_cavity = True
sc.render.resolution_x, sc.render.resolution_y = 1200, 700
w = bpy.data.worlds.new('w'); sc.world = w
cam_data = bpy.data.cameras.new('cam'); cam = bpy.data.objects.new('cam', cam_data); sc.collection.objects.link(cam)
sc.camera = cam


def shot(name, loc, target, lens=35):
    cam.location = Vector(loc)
    d = Vector(target) - cam.location
    cam.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
    cam_data.lens = lens
    cam_data.clip_start = 0.01
    sc.render.filepath = os.path.join(out, name)
    bpy.ops.render.render(write_still=True)


shot('iron_side.png', (-1.4, 0.15, 0.25), (0, 0.15, 0.06), lens=40)
shot('iron_top_rear.png', (-0.45, -0.85, 0.35), (0, 0.2, 0.08), lens=35)
shot('iron_eye.png', (0, rear_y - 0.12, eye_h), (0, 5, eye_h), lens=30)
