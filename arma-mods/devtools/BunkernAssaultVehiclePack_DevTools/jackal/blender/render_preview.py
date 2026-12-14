# Textured 3/4 preview of the assembled Jackal for the Game Master / spawn menu image (_UI texture).
# blender -b --factory-startup --python render_preview.py -- <model dir> <info.json> <out.png> [w h]
import bpy, sys, os, json, math, mathutils
from mathutils import Vector as V

argv = sys.argv[sys.argv.index("--") + 1:]
MD, INFO, OUT = argv[0], argv[1], argv[2]
W, H = (int(argv[3]), int(argv[4])) if len(argv) > 4 else (1024, 576)
info = json.load(open(INFO))
bpy.ops.wm.read_factory_settings(use_empty=True)


def e2b(p):
    return V((p[0], p[2], p[1]))


def load(fname, place, yaw=0.0):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=os.path.join(MD, fname))
    M = mathutils.Matrix.Translation(place) @ mathutils.Matrix.Rotation(math.radians(yaw), 4, 'Z')
    for o in [o for o in bpy.data.objects if o not in before]:
        if o.parent is None:
            o.matrix_world = M @ o.matrix_world
        if o.type == 'MESH' and (o.name.startswith('UCX_') or o.name.endswith('_anchor')):
            o.hide_render = True


load('Jackal.fbx', V((0, 0, 0)))
for k in ('L01', 'R01', 'L02', 'R02'):
    load('Jackal_Wheel.fbx', e2b(info['points']['wheel_' + k]), 180 if k.startswith('R') else 0)
rp = e2b(info['config']['ring_pivot'])
load('Jackal_Ring.fbx', rp)
pb = e2b(info['config']['pintle_base'])
load('Jackal_Pintle.fbx', pb)
load('Jackal_PintleYoke.fbx', pb + e2b(info['config']['pintle_pivot_rel']))

for m in bpy.data.materials:
    m.use_nodes = True
    nt = m.node_tree; nt.nodes.clear()
    out = nt.nodes.new('ShaderNodeOutputMaterial'); bsdf = nt.nodes.new('ShaderNodeBsdfPrincipled')
    nt.links.new(bsdf.outputs[0], out.inputs[0])
    tex = os.path.join(MD, 'Data', m.name + '_BCR.png')
    if os.path.exists(tex):
        t = nt.nodes.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(tex)
        nt.links.new(t.outputs['Color'], bsdf.inputs['Base Color'])
        bsdf.inputs['Roughness'].default_value = 0.6
    else:
        bsdf.inputs['Base Color'].default_value = (0.03, 0.03, 0.03, 1)

sc = bpy.context.scene
engines = [e.identifier for e in bpy.types.RenderSettings.bl_rna.properties['engine'].enum_items]
sc.render.engine = 'BLENDER_EEVEE_NEXT' if 'BLENDER_EEVEE_NEXT' in engines else 'BLENDER_EEVEE'
sc.render.resolution_x, sc.render.resolution_y = W, H
world = bpy.data.worlds.new('W'); sc.world = world; world.use_nodes = True
world.node_tree.nodes['Background'].inputs[0].default_value = (0.32, 0.34, 0.36, 1)
world.node_tree.nodes['Background'].inputs[1].default_value = 0.9
sun_d = bpy.data.lights.new('sun', 'SUN'); sun_d.energy = 4.0
sun = bpy.data.objects.new('sun', sun_d); sc.collection.objects.link(sun)
sun.rotation_euler = (math.radians(50), 0, math.radians(140))
cam_d = bpy.data.cameras.new('C'); cam_d.lens = 50
cam = bpy.data.objects.new('C', cam_d); sc.collection.objects.link(cam); sc.camera = cam
tgt = V((0, -0.1, 1.15))
a, e = math.radians(325), math.radians(16)
cam.location = tgt + V((math.sin(a) * math.cos(e), math.cos(a) * math.cos(e), math.sin(e))) * 9.5
cam.rotation_euler = (tgt - cam.location).to_track_quat('-Z', 'Y').to_euler()
sc.render.filepath = OUT
sc.render.image_settings.color_mode = 'RGB'
bpy.ops.render.render(write_still=True)
