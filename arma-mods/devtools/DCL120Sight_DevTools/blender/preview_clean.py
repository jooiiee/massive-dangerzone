"""Render the DCL-120 without the SketchUp construction leftovers (group_2*, group_3*, group_34*).
usage: blender -b -P preview_clean.py -- <model.dae> <out.png>"""
import bpy, sys, os, re
from mathutils import Vector
a = sys.argv[sys.argv.index('--') + 1:]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.wm.collada_import(filepath=a[0])
bpy.data.objects['SketchUp'].scale = (1, 1, 1)
gone = [o for o in bpy.context.scene.objects if re.match(r'group_(2|3|34)(\.\d+)?$', o.name)]
for o in gone: bpy.data.objects.remove(o)
print('REMOVED', len(gone))
scn = bpy.context.scene; scn.render.engine = 'BLENDER_WORKBENCH'
scn.display.shading.show_cavity = True; scn.render.resolution_x = 1200; scn.render.resolution_y = 800
cd = bpy.data.cameras.new('c'); cd.type = 'ORTHO'; cd.ortho_scale = 17
cam = bpy.data.objects.new('c', cd); scn.collection.objects.link(cam); scn.camera = cam
c = Vector((9, 4.6, 3.2)); d = Vector((-1, -1, 0.7)).normalized()
cam.location = c + d * 50; cam.rotation_euler = (c - cam.location).to_track_quat('-Z', 'Z').to_euler()
scn.render.filepath = a[1]; bpy.ops.render.render(write_still=True)
