"""D13 (user 2026-10-13): the FAV seats are the downloaded "Bride low max racing seat" by DarkAir3D (CC BY, credits in
fav/downloads/README.md), recoloured black (tools/recolor_seat.py -> Data/FAV_SeatBride_BCR.png).

All parts are joined into one mesh 'seat_dl': upholstery/shell keep the texture (material FAV_SeatBride, UV map UVMap),
the metal stand, rails and recline knob get FAV_SeatFrame (plain black, like the D5 frames). Collapse-decimated to
SEAT_TRIS, metres, raw orientation (prep_fav.py turns it to face +Y, scales it to SEAT_WIDTH and places 3 copies).

usage: blender -b --factory-startup --python prep_seat.py -- <seat fbx> <work dir> [render dir + BCR png]
"""
import bpy, os, sys, math
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index('--') + 1:]
SRC, WORK = argv[:2]
RENDER = os.path.abspath(argv[2]) if len(argv) > 2 else None
TEX = argv[3] if len(argv) > 3 else None
SEAT_TRIS = 4000
FRAME_PARTS = ('metal', 'bottommetal', 'spin', 'wire')   # object-name prefixes of the stand -> FAV_SeatFrame


def log(*a):
    print('[seat]', *a)


bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=SRC)
scene = bpy.context.scene
objs = [o for o in scene.objects if o.type == 'MESH']
for o in objs:
    o.data.transform(o.matrix_world)
    o.parent = None
    o.matrix_world = Matrix.Identity(4)
for o in [o for o in scene.objects if o.type != 'MESH']:
    bpy.data.objects.remove(o, do_unlink=True)
m_tex = bpy.data.materials.new('FAV_SeatBride')
m_frame = bpy.data.materials.new('FAV_SeatFrame')
for o in objs:
    frame = o.name.lower().startswith(FRAME_PARTS)
    o.data.materials.clear()
    o.data.materials.append(m_frame if frame else m_tex)
    while len(o.data.uv_layers) > 1:
        o.data.uv_layers.remove(o.data.uv_layers[-1])
    o.data.uv_layers[0].name = 'UVMap'
    log('part', o.name, 'frame' if frame else 'textured')
bpy.ops.object.select_all(action='DESELECT')
for o in objs:
    o.select_set(True)
bpy.context.view_layer.objects.active = objs[0]
bpy.ops.object.join()
seat = bpy.context.view_layer.objects.active
seat.name = 'seat_dl'
me = seat.data
mn = Vector([min(v.co[i] for v in me.vertices) for i in range(3)])
if max(Vector([max(v.co[i] for v in me.vertices) for i in range(3)]) - mn) > 10:   # centimetres
    me.transform(Matrix.Scale(0.01, 4))
me.calc_loop_triangles()
n = len(me.loop_triangles)
if n > SEAT_TRIS:
    mod = seat.modifiers.new('dec', 'DECIMATE')
    mod.ratio = SEAT_TRIS / n
    bpy.ops.object.modifier_apply(modifier='dec')
me.calc_loop_triangles()
for ca in list(me.color_attributes):
    me.color_attributes.remove(ca)
# keep the slot order fixed (0 textured, 1 frame), drop an unused one
used = {p.material_index for p in me.polygons}
log('tris', n, '->', len(me.loop_triangles), 'materials', [m.name for m in me.materials], 'used', sorted(used))
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(WORK, 'seat_dl.blend'))
log('saved', os.path.join(WORK, 'seat_dl.blend'))

if RENDER and TEX:
    os.makedirs(RENDER, exist_ok=True)
    m_tex.use_nodes = True
    nd = m_tex.node_tree.nodes.new('ShaderNodeTexImage')
    nd.image = bpy.data.images.load(TEX)
    m_tex.node_tree.links.new(nd.outputs['Color'], m_tex.node_tree.nodes['Principled BSDF'].inputs['Base Color'])
    m_frame.use_nodes = True
    m_frame.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (0.03, 0.03, 0.03, 1)
    m_frame.diffuse_color = (0.03, 0.03, 0.03, 1)
    scene.render.engine = 'BLENDER_WORKBENCH'
    scene.display.shading.light = 'STUDIO'
    scene.display.shading.color_type = 'TEXTURE'
    w = bpy.data.worlds.new('w'); scene.world = w; w.color = (0.8, 0.82, 0.85)
    scene.render.resolution_x, scene.render.resolution_y = 700, 800
    cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); scene.collection.objects.link(cam); scene.camera = cam
    mn = Vector([min(v.co[i] for v in me.vertices) for i in range(3)])
    mx = Vector([max(v.co[i] for v in me.vertices) for i in range(3)])
    c = (mn + mx) / 2
    r = (mx - mn).length * 1.5
    for name, d in (('bride_front', (0, -1, 0.25)), ('bride_three_q', (0.8, -0.8, 0.45)), ('bride_side', (1, 0, 0.15)),
                    ('bride_back', (-0.6, 0.9, 0.3))):
        cam.location = c + Vector(d).normalized() * r
        cam.rotation_euler = (c - cam.location).to_track_quat('-Z', 'Y').to_euler()
        scene.render.filepath = os.path.join(RENDER, name + '.png')
        bpy.ops.render.render(write_still=True)
log('done')
