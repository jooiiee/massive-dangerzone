"""Review renders of the FAV model: orthographic side/front/top/rear, two 3/4 views, and a side view at
the exact scale of reference photo 17 (193 px/m) for the overlay check (overlay_ref.py).

usage: blender -b <fav.blend> --factory-startup --python render_views.py -- <outdir>
"""
import bpy, math, os, sys
from mathutils import Vector

OUT = sys.argv[sys.argv.index('--') + 1]
os.makedirs(OUT, exist_ok=True)
scene = bpy.context.scene
scene.render.engine = 'BLENDER_WORKBENCH'
sh = scene.display.shading
sh.light = 'STUDIO'
sh.color_type = 'MATERIAL'
sh.show_object_outline = True
sh.show_cavity = True
sh.cavity_type = 'WORLD'
scene.render.film_transparent = False
world = bpy.data.worlds.new('w'); scene.world = world
world.color = (1, 1, 1)
scene.display_settings.display_device = 'sRGB'
scene.view_settings.view_transform = 'Standard'

for o in scene.objects:   # colliders are not visual
    if o.name.startswith('UCX_') or '_LOD1' in o.name or '_LOD2' in o.name:
        o.hide_render = True
# prepped file: the wheel is one model at the origin -> show it on the four wheel bones like the game does
w = bpy.data.objects.get('wheel') or bpy.data.objects.get('wheel_LOD0')
if w and not bpy.data.objects.get('wheel_l01'):
    import mathutils
    for b in [o for o in scene.objects if o.type == 'EMPTY' and o.name.startswith('v_wheel_')]:
        inst = bpy.data.objects.new('show_' + b.name, w.data)
        scene.collection.objects.link(inst)
        rot = mathutils.Matrix.Rotation(math.pi, 4, 'Z') if b.name[8] == 'R' else mathutils.Matrix.Identity(4)
        inst.matrix_world = mathutils.Matrix.Translation(b.matrix_world.translation) @ rot
    w.hide_render = True
cam_data = bpy.data.cameras.new('cam')
cam = bpy.data.objects.new('cam', cam_data)
scene.collection.objects.link(cam)
scene.camera = cam

def shot(name, loc, rot_deg, ortho=None, lens=35, res=(1600, 900)):
    scene.render.resolution_x, scene.render.resolution_y = res
    cam.location = loc
    cam.rotation_euler = [math.radians(a) for a in rot_deg]
    if ortho:
        cam_data.type = 'ORTHO'; cam_data.ortho_scale = ortho
    else:
        cam_data.type = 'PERSP'; cam_data.lens = lens
    scene.render.filepath = os.path.join(OUT, name + '.png')
    bpy.ops.render.render(write_still=True)

shot('side_left', (-10, -0.05, 1.05), (90, 0, -90), ortho=5.2)
shot('side_right', (10, -0.05, 1.05), (90, 0, 90), ortho=5.2)
shot('front', (0, 10, 1.05), (90, 0, 180), ortho=2.9, res=(1200, 1000))
shot('rear', (0, -10, 1.05), (90, 0, 0), ortho=2.9, res=(1200, 1000))
shot('top', (0, -0.05, 10), (0, 0, 0), ortho=4.6, res=(1000, 1200))

def look(name, eye, target=(0, 0, 0.9), lens=32):
    d = Vector(target) - Vector(eye)
    rot = d.to_track_quat('-Z', 'Y').to_euler()
    shot(name, eye, [math.degrees(a) for a in rot], lens=lens)

look('persp_front_left', (-4.6, 5.2, 2.6))
look('persp_rear_right', (4.4, -5.4, 2.9))
look('persp_front_low', (1.8, 5.0, 0.9), target=(0, 0.6, 0.95), lens=24)

# close-ups for detail review
look('close_front_susp', (-1.9, 2.5, 1.0), target=(-0.6, 1.35, 0.6), lens=35)
look('close_wheel', (-2.1, 1.0, 0.6), target=(-0.92, 1.35, 0.38), lens=50)
look('close_dash', (0.05, -0.55, 1.30), target=(-0.15, 0.55, 0.82), lens=28)
look('close_rear', (1.7, -3.4, 1.5), target=(0, -1.8, 0.8), lens=35)
look('close_cabin', (0.9, -2.6, 2.6), target=(0, -0.6, 0.8), lens=28)
look('close_left_inside', (1.3, 0.9, 1.6), target=(-0.5, -0.2, 0.7), lens=28)

# exact-scale side view for the photo-17 overlay: 193 px/m, 1000x600, centre (Y=-0.05, Z=1.10)
shot('overlay_side_193', (-10, -0.05, 1.10), (90, 0, -90), ortho=1000 / 193.0, res=(1000, 600))
print('[render] done', OUT)
