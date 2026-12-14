"""Close-up review renders of FAV details (FIXLIST F3-F13 work): engine, coil-overs, steering wheel, mounts, rack.
Workbench renderer, perspective camera. The steering wheel (built in bone-local space) is shown at its bone.

usage: blender -b <fav_it1.blend> --factory-startup --python render_details.py -- <outdir>
"""
import bpy, math, os, sys
from mathutils import Vector, Matrix

OUT = sys.argv[sys.argv.index('--') + 1]
os.makedirs(OUT, exist_ok=True)
scene = bpy.context.scene
scene.render.engine = 'BLENDER_WORKBENCH'
sh = scene.display.shading
sh.light = 'STUDIO'
sh.color_type = 'MATERIAL'
sh.show_object_outline = True
sh.show_cavity = True
world = bpy.data.worlds.new('w'); scene.world = world
world.color = (0.85, 0.88, 0.92)
scene.render.resolution_x, scene.render.resolution_y = 1200, 900
for o in scene.objects:
    if o.name.startswith('UCX_') or '_LOD1' in o.name or '_LOD2' in o.name:
        o.hide_render = True
# readable colours for the review (game materials are near-black)
cols = {'FAV_Frame': (0.25, 0.27, 0.25), 'FAV_Body': (0.35, 0.37, 0.33), 'FAV_Steel': (0.70, 0.70, 0.72),
        'FAV_Engine': (0.25, 0.27, 0.25), 'FAV_Mount': (0.75, 0.15, 0.12), 'FAV_Tyre': (0.08, 0.08, 0.08),
        'FAV_Mesh': (0.45, 0.45, 0.40), 'FAV_Seat': (0.42, 0.45, 0.28), 'FAV_Rim': (0.3, 0.3, 0.3)}
for m in bpy.data.materials:
    if m.name in cols:
        m.diffuse_color = (*cols[m.name], 1)

steer = bpy.data.objects.get('steer_wheel') or bpy.data.objects.get('steer_wheel_LOD0')
if steer:
    b = lambda v: Vector((v[0], v[2], v[1]))
    X, Y, Z = Vector((1, 0, 0)), Vector((0, 0.57, -0.82)), Vector((0, 0.82, 0.57))
    M = Matrix((b(X), b(Z), b(Y))).transposed().to_4x4()
    steer.matrix_world = Matrix.Translation((-0.355, 0.038, 0.998)) @ M

cam_d = bpy.data.cameras.new('cam'); cam_d.lens = 28
cam = bpy.data.objects.new('cam', cam_d); scene.collection.objects.link(cam); scene.camera = cam

VIEWS = {   # name: (eye, target) in Blender space (x right, y fwd, z up)
    'engine_rear_left': ((-1.4, -3.0, 1.2), (0, -1.72, 0.72)),
    'engine_right': ((1.6, -1.75, 0.9), (0, -1.72, 0.70)),
    'rack_top': ((0.9, -2.6, 2.2), (0, -1.55, 1.05)),
    'front_coil_right': ((1.5, 2.1, 1.3), (0.58, 1.35, 0.65)),
    'front_coil_driver_side': ((-0.2, 0.3, 1.5), (0.58, 1.35, 0.75)),
    'rear_coil_right_top': ((1.2, -0.6, 1.8), (0.62, -1.10, 0.85)),
    'steering_driver': ((-0.36, -0.55, 1.35), (-0.36, 0.30, 0.90)),
    'steering_side': ((-1.4, 0.1, 1.15), (-0.36, 0.25, 0.92)),
    'mounts_front': ((0.6, 2.4, 1.9), (0.2, 0.2, 1.1)),
    'mk19_plate': ((-1.1, 0.4, 1.9), (0, -0.25, 1.50)),
}
for name, (eye, tgt) in VIEWS.items():
    cam.location = eye
    d = Vector(tgt) - Vector(eye)
    cam.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
    scene.render.filepath = os.path.join(OUT, name + '.png')
    bpy.ops.render.render(write_still=True)
    print('[details]', name)
