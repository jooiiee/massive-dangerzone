"""Views of the DCL-120 underside: the white 'mount' parts in red, the rest grey.
usage: blender -b -P render_mount.py -- <model.dae> <outdir>"""
import bpy, sys, os, re
from mathutils import Vector
a = sys.argv[sys.argv.index('--') + 1:]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.wm.collada_import(filepath=a[0])
bpy.data.objects['SketchUp'].scale = (1, 1, 1)
for o in [o for o in bpy.context.scene.objects if re.match(r'group_(2|3|34)(\.\d+)?$', o.name)]:
    bpy.data.objects.remove(o)
red = bpy.data.materials.new('red'); red.diffuse_color = (1, 0.1, 0.1, 1)
for o in bpy.context.scene.objects:
    if o.type == 'MESH' and o.name.startswith('mount'):
        o.data.materials.clear(); o.data.materials.append(red)
scn = bpy.context.scene; scn.render.engine = 'BLENDER_WORKBENCH'
scn.display.shading.color_type = 'MATERIAL'; scn.display.shading.show_cavity = True
scn.render.resolution_x = 1400; scn.render.resolution_y = 900
cd = bpy.data.cameras.new('c'); cd.type = 'ORTHO'; cd.clip_end = 200
cam = bpy.data.objects.new('c', cd); scn.collection.objects.link(cam); scn.camera = cam
views = {'bottom': (Vector((9, 4.6, 3)), Vector((0, 0, -1)), 17, 'Y'),
         'front_low': (Vector((9, 4.98, 1.0)), Vector((-1, 0, 0)), 7, 'Z'),
         'iso_under': (Vector((9, 4.6, 2)), Vector((-0.6, -1, -0.6)).normalized(), 17, 'Z')}
for n, (c, d, sc, up) in views.items():
    cd.ortho_scale = sc; cam.location = c + d * 60
    cam.rotation_euler = (c - cam.location).to_track_quat('-Z', up).to_euler()
    scn.render.filepath = os.path.join(a[1], 'mount_' + n + '.png'); bpy.ops.render.render(write_still=True)
