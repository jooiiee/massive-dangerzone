"""D13 review: the black Bride seats in the FAV (fav_prepped.blend from prep_fav.py), textured, Workbench renderer.

usage: blender -b <work/fav_prepped.blend> --factory-startup --python render_seats.py -- <outdir> <FAV_SeatBride_BCR.png>
"""
import bpy, os, sys
from mathutils import Vector

argv = sys.argv[sys.argv.index('--') + 1:]
OUT, TEX = os.path.abspath(argv[0]), argv[1]
os.makedirs(OUT, exist_ok=True)
scene = bpy.context.scene
scene.render.engine = 'BLENDER_WORKBENCH'
sh = scene.display.shading
sh.light = 'STUDIO'
sh.color_type = 'TEXTURE'
sh.show_cavity = True
world = bpy.data.worlds.new('w'); scene.world = world
world.color = (0.85, 0.88, 0.92)
scene.render.resolution_x, scene.render.resolution_y = 1200, 900
for o in scene.objects:
    if o.name.startswith('UCX_') or '_LOD1' in o.name or '_LOD2' in o.name:
        o.hide_render = True
cols = {'FAV_Frame': (0.06, 0.06, 0.06), 'FAV_Body': (0.06, 0.06, 0.06), 'FAV_Steel': (0.55, 0.55, 0.57),
        'FAV_EngineMetal': (0.2, 0.2, 0.2), 'FAV_Tyre': (0.03, 0.03, 0.03), 'FAV_Mesh': (0.3, 0.3, 0.3),
        'FAV_SeatFrame': (0.03, 0.03, 0.03), 'FAV_Light': (0.8, 0.8, 0.7)}
img = bpy.data.images.load(TEX)
for m in bpy.data.materials:
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get('Principled BSDF') or m.node_tree.nodes.new('ShaderNodeBsdfPrincipled')
    if m.name == 'FAV_SeatBride':
        nd = m.node_tree.nodes.new('ShaderNodeTexImage')
        nd.image = img
        m.node_tree.links.new(nd.outputs['Color'], bsdf.inputs['Base Color'])
        m.node_tree.nodes.active = nd
    elif m.name in cols:
        bsdf.inputs['Base Color'].default_value = (*cols[m.name], 1)
        m.diffuse_color = (*cols[m.name], 1)
cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam'))
scene.collection.objects.link(cam)
scene.camera = cam
cam.data.lens = 30
# Blender space: front +Y, Z up. (name, eye, target)
views = [('seats_front_left', (-1.6, 1.4, 1.6), (0, -0.4, 0.75)),
         ('seats_above', (0.9, 0.6, 2.6), (0, -0.55, 0.7)),
         ('seat_driver_side', (-1.7, -0.3, 1.0), (-0.36, -0.33, 0.8)),
         ('seat_gunner_rear', (1.3, -2.6, 2.0), (0, -1.0, 1.2))]
for name, eye, tgt in views:
    cam.location = Vector(eye)
    cam.rotation_euler = (Vector(tgt) - cam.location).to_track_quat('-Z', 'Y').to_euler()
    scene.render.filepath = os.path.join(OUT, name + '.png')
    bpy.ops.render.render(write_still=True)
print('[seats] done')
