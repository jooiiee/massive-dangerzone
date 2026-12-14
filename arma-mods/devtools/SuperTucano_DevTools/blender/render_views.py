"""Render orthographic reference views of the open .blend (or an FBX passed after --).
usage: blender -b file.blend --python render_views.py -- outdir [hide_prefixes...]
"""
import bpy, sys, os, math, mathutils

argv = sys.argv[sys.argv.index('--') + 1:]
outdir = argv[0]
hide = argv[1:]
os.makedirs(outdir, exist_ok=True)

scene = bpy.context.scene
for o in bpy.data.objects:
    if any(o.name.startswith(h) for h in hide):
        o.hide_render = True

scene.render.engine = 'BLENDER_WORKBENCH'
scene.display.shading.light = 'STUDIO'
scene.display.shading.color_type = 'TEXTURE'
scene.display.shading.show_cavity = True
scene.render.resolution_x = 1600
scene.render.resolution_y = 900
scene.render.film_transparent = False
scene.world = scene.world or bpy.data.worlds.new('W')

cam_data = bpy.data.cameras.new('RefCam')
cam_data.type = 'ORTHO'
cam = bpy.data.objects.new('RefCam', cam_data)
scene.collection.objects.link(cam)
scene.camera = cam

views = {
    'side_left': ((-30, 0.5, 0.9), (math.radians(90), 0, math.radians(-90)), 12),
    'top': ((0, 0.3, 30), (0, 0, 0), 12),
    'front': ((0, 30, 0.9), (math.radians(90), 0, math.radians(180)), 12),
    'cockpit_side': ((-30, 1.5, 1.2), (math.radians(90), 0, math.radians(-90)), 4),
    'bottom': ((0, 0.3, -30), (math.radians(180), 0, 0), 12),
}
for name, (loc, rot, scale) in views.items():
    cam.location = loc
    cam.rotation_euler = rot
    cam_data.ortho_scale = scale
    cam_data.clip_end = 100
    scene.render.filepath = os.path.join(outdir, name + '.png')
    bpy.ops.render.render(write_still=True)
print('done')
