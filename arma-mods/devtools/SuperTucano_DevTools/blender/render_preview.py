"""Render a 3/4 preview of the prepped A-29 (a29_prepped.blend) for the Game Master / catalog image.
usage: blender -b a29_prepped.blend --python render_preview.py -- <tex_dir> <out_png> <w> <h>
"""
import bpy, sys, math, mathutils, os

argv = sys.argv[sys.argv.index('--') + 1:]
TEX, OUT, W, H = argv[0], argv[1], int(argv[2]), int(argv[3])

tex_for = {'A29_Body': 'A29_Body_BCR.png', 'A29_Wheels': 'A29_Wheels_BCR.png', 'A29_Cockpit': 'A29_Cockpit_BCR.png',
           'A29_Panels': 'A29_Panels_BCR.png', 'A29_Dash': 'A29_Dash_BCR.png'}
for m in bpy.data.materials:
    m.use_nodes = True
    nt = m.node_tree
    nt.nodes.clear()
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    bsdf = nt.nodes.new('ShaderNodeBsdfPrincipled')
    nt.links.new(bsdf.outputs[0], out.inputs[0])
    if m.name in tex_for:
        img = bpy.data.images.load(os.path.join(TEX, tex_for[m.name]))
        t = nt.nodes.new('ShaderNodeTexImage'); t.image = img
        nt.links.new(t.outputs['Color'], bsdf.inputs['Base Color'])
        bsdf.inputs['Roughness'].default_value = 0.45
    elif m.name == 'A29_Glass':
        bsdf.inputs['Base Color'].default_value = (0.05, 0.07, 0.08, 1)
        bsdf.inputs['Roughness'].default_value = 0.05
        bsdf.inputs['Alpha'].default_value = 0.35
        m.blend_method = 'BLEND' if hasattr(m, 'blend_method') else m.blend_method
    elif m.name == 'A29_PropBlur':
        bsdf.inputs['Alpha'].default_value = 0.0
    else:
        bsdf.inputs['Base Color'].default_value = (0.03, 0.03, 0.03, 1)

for o in bpy.data.objects:
    if o.name.startswith('UCX_') or o.name == 'prop_blur':
        o.hide_render = True

scene = bpy.context.scene
scene.render.engine = 'BLENDER_EEVEE_NEXT' if 'BLENDER_EEVEE_NEXT' in [e.identifier for e in bpy.types.RenderSettings.bl_rna.properties['engine'].enum_items] else 'BLENDER_EEVEE'
scene.render.resolution_x, scene.render.resolution_y = W, H
scene.render.film_transparent = True
world = scene.world or bpy.data.worlds.new('W')
scene.world = world
world.use_nodes = True
bg = world.node_tree.nodes.get('Background')
bg.inputs[0].default_value = (0.55, 0.6, 0.68, 1)
bg.inputs[1].default_value = 1.2

sun = bpy.data.objects.new('Sun', bpy.data.lights.new('Sun', 'SUN'))
sun.data.energy = 4
sun.rotation_euler = (math.radians(50), math.radians(10), math.radians(-30))
scene.collection.objects.link(sun)

cam = bpy.data.objects.new('Cam', bpy.data.cameras.new('Cam'))
cam.data.lens = 50
scene.collection.objects.link(cam)
target = mathutils.Vector((0, -0.6, 1.4))
cam.location = target + mathutils.Vector((11.5, 13.5, 6.5))
d = target - cam.location
cam.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
scene.camera = cam
scene.render.filepath = OUT
bpy.ops.render.render(write_still=True)
print('[preview] done')
