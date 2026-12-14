"""Close-up of the range dial (group_0*) from the shooter's right (+Y), labels in colour.
usage: blender -b -P render_dial.py -- <model.dae> <outdir>"""
import bpy, sys
from mathutils import Vector
a = sys.argv[sys.argv.index('--') + 1:]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.wm.collada_import(filepath=a[0])
bpy.data.objects['SketchUp'].scale = (1, 1, 1)
bpy.context.view_layer.update()
scn = bpy.context.scene; scn.render.engine = 'BLENDER_WORKBENCH'
scn.display.shading.color_type = 'MATERIAL'; scn.display.shading.show_cavity = True
scn.render.resolution_x = 1200; scn.render.resolution_y = 1000
cd = bpy.data.cameras.new('c'); cd.type = 'ORTHO'; cd.ortho_scale = 3.6
cam = bpy.data.objects.new('c', cd); scn.collection.objects.link(cam); scn.camera = cam
cd.clip_end = 100
views = {'side': (Vector((10.5, 8.5, 1.17)), Vector((0, 1, 0)), 3.6),
         'tip_rear': (Vector((12.0, 8.76, 1.17)), Vector((1, 0, 0)), 0.6),
         'tip_up': (Vector((9.13, 8.72, 2.2)), Vector((-0.707, 0, 0.707)), 0.6),
         'tip_down': (Vector((9.13, 8.82, 0.13)), Vector((-0.707, 0, -0.707)), 0.6),
         'hub_low': (Vector((10.53, 8.8, 0.31)), Vector((0.358, 0, -0.934)), 0.6),
         'hub_high': (Vector((10.53, 8.75, 2.03)), Vector((0.358, 0, 0.934)), 0.6)}
for m in bpy.data.materials:
    if m.name in ('Color_E03', 'Color_E04'):
        m.diffuse_color = (1, 0.1, 0.1, 1)
import os
for name, (c, d, sc) in views.items():
    cd.ortho_scale = sc
    cam.location = c + d * 30
    cam.rotation_euler = (c - cam.location).to_track_quat('-Z', 'Y' if abs(d.z) > 0.9 else 'Z').to_euler()
    scn.render.filepath = os.path.join(a[1], 'dial_' + name + '.png'); bpy.ops.render.render(write_still=True)
