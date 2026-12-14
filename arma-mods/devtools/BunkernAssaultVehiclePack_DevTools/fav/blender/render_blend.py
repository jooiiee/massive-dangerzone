"""Quick review renders of all meshes in a .blend (side, top, 3/4 front, 3/4 rear), material colours.

usage: blender -b <file.blend> --factory-startup --python render_blend.py -- <outdir>
"""
import bpy, os, sys
from mathutils import Vector

OUT = sys.argv[sys.argv.index('--') + 1]
os.makedirs(OUT, exist_ok=True)
scene = bpy.context.scene
scene.render.engine = 'BLENDER_WORKBENCH'
scene.display.shading.light = 'STUDIO'
scene.display.shading.color_type = 'MATERIAL'
scene.display.shading.show_cavity = True
cols = {'FAV_Steel': (0.7, 0.7, 0.72), 'FAV_Frame': (0.22, 0.23, 0.22), 'FAV_Tyre': (0.05, 0.05, 0.05)}
for m in bpy.data.materials:
    if m.name in cols:
        m.diffuse_color = (*cols[m.name], 1)
w = bpy.data.worlds.new('w'); scene.world = w; w.color = (0.85, 0.87, 0.9)
scene.render.resolution_x, scene.render.resolution_y = 900, 700
objs = [o for o in scene.objects if o.type == 'MESH']
vs = [o.matrix_world @ Vector(c) for o in objs for c in o.bound_box]
mn = Vector([min(v[i] for v in vs) for i in range(3)]); mx = Vector([max(v[i] for v in vs) for i in range(3)])
c = (mn + mx) / 2; r = (mx - mn).length
cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); scene.collection.objects.link(cam); scene.camera = cam
for name, d in (('side', (1, 0, 0.15)), ('top', (0.01, -0.01, 1)), ('front34', (0.7, 0.7, 0.5)), ('rear34', (-0.7, -0.7, 0.5))):
    cam.location = c + Vector(d).normalized() * r * 1.5
    cam.rotation_euler = (c - cam.location).to_track_quat('-Z', 'Y').to_euler()
    if name == 'top':                       # straight down, +Y (forward) up in the image
        cam.location = c + Vector((0, 0, r * 1.5)); cam.rotation_euler = (0, 0, 0)
    scene.render.filepath = os.path.join(OUT, name + '.png')
    bpy.ops.render.render(write_still=True)
