"""Preview hinge poses offline: rotates the parts of a29_prepped.blend exactly like A29_VisualsComponent does in
game (A29_BoneHinge: Rodrigues matrix, Enfusion row-vector convention p' = pivot + (p - pivot) * M) and renders
orthographic close-ups. Use it to check gear/door/flap angles before building models and running the game.

usage: blender -b a29_prepped.blend --factory-startup --python pose_preview.py -- <outdir> <pose.json>
pose.json: {"hinges": [{"objects": [...], "pivot_e": [x, y, z], "axis_e": [x, y, z], "deg": 92}, ...],
            "views": [{"name": "under", "dir_e": [0, 1, 0], "centre_e": [0, 1, 2.4], "scale": 2.5}, ...],
            "hide": ["UCX_"]}
Coordinates are Enfusion (x right, y up, z forward); Blender (x, y, z) = Enfusion (x, z, y).
"""
import bpy, sys, os, math, json, mathutils

argv = sys.argv[sys.argv.index('--') + 1:]
OUT, POSE = argv[0], json.load(open(argv[1]))
os.makedirs(OUT, exist_ok=True)


def e2b(v):
    return mathutils.Vector((v[0], v[2], v[1]))


def axis_angle_rows(axis, deg):
    """Same as A29_VisualsComponent.AxisAngleMatrix (rows = rotated basis)."""
    a = mathutils.Vector(axis).normalized()
    x, y, z = a
    r = math.radians(deg)
    c, s = math.cos(r), math.sin(r)
    t = 1 - c
    return [(t * x * x + c, t * x * y + s * z, t * x * z - s * y),
            (t * x * y - s * z, t * y * y + c, t * y * z + s * x),
            (t * x * z + s * y, t * y * z - s * x, t * z * z + c)]


for h in POSE.get('hinges', []):
    rows = axis_angle_rows(h['axis_e'], h['deg'])
    pv = h['pivot_e']
    for n in h['objects']:
        o = bpy.data.objects[n]
        mw = o.matrix_world.copy()
        o.parent = None
        o.data.transform(mw)
        o.matrix_world = mathutils.Matrix.Identity(4)
        for v in o.data.vertices:
            p = (v.co.x - pv[0], v.co.z - pv[1], v.co.y - pv[2])          # Enfusion, relative to the pivot
            q = [p[0] * rows[0][i] + p[1] * rows[1][i] + p[2] * rows[2][i] for i in range(3)]
            v.co = e2b((q[0] + pv[0], q[1] + pv[1], q[2] + pv[2]))
        o.data.update()
        lo = [min((o.matrix_world @ v.co)[i] for v in o.data.vertices) for i in range(3)]
        print('POSED %-14s up %.3f..%.3f' % (n, lo[2], max((o.matrix_world @ v.co).z for v in o.data.vertices)))

for o in bpy.data.objects:
    if any(o.name.startswith(p) for p in POSE.get('hide', ['UCX_'])):
        o.hide_render = True

scene = bpy.context.scene
scene.render.engine = 'BLENDER_WORKBENCH'
scene.display.shading.light = 'STUDIO'
colors = POSE.get('colors')                      # {"object": [r, g, b]}: highlight parts, the rest grey
if colors:
    scene.display.shading.color_type = 'OBJECT'
    for o in bpy.data.objects:
        o.color = tuple(colors.get(o.name, [0.55, 0.55, 0.55])) + (1,)
else:
    scene.display.shading.color_type = 'RANDOM'  # one colour per object: parts are easy to tell apart
scene.display.shading.show_cavity = True
scene.render.resolution_x, scene.render.resolution_y = 1200, 900
cam_data = bpy.data.cameras.new('PoseCam')
cam_data.type = 'ORTHO'
cam = bpy.data.objects.new('PoseCam', cam_data)
scene.collection.objects.link(cam)
scene.camera = cam
for v in POSE['views']:
    d = e2b(v['dir_e']).normalized()                # direction the camera looks along
    c = e2b(v['centre_e'])
    cam.location = c - d * 20
    up = mathutils.Vector((0, 0, 1)) if abs(d.z) < 0.9 else mathutils.Vector((0, 1, 0))   # image up: world up, or forward
    z = -d
    y = (up - z * up.dot(z)).normalized()
    x = y.cross(z)
    cam.rotation_euler = mathutils.Matrix((x, y, z)).transposed().to_euler()
    cam_data.ortho_scale = v.get('scale', 3)
    cam_data.clip_end = 100
    scene.render.filepath = os.path.join(OUT, v['name'] + '.png')
    bpy.ops.render.render(write_still=True)
    print('RENDERED', scene.render.filepath)
