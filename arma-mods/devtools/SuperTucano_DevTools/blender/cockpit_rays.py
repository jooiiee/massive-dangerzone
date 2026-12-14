"""Cast rays from an in-game seat camera into the A-29 model (placement of cockpit items).

usage: blender -b a29_prepped.blend --factory-startup --python cockpit_rays.py -- <camera.json> [<render.png>]
camera.json: {"pos": [x,y,z], "fwd": [..], "up": [..], "right": [..], "vfov": deg, "w": px, "h": px,
              "points": {"name": [u, v], ...}}   (Enfusion model space; u, v = 0..1 from the top left)
Prints "HIT name: pos (Enfusion) normal object material" for every point; optionally renders the view
(compare it with the game screenshot to confirm the camera matches).
"""
import bpy, mathutils, math, sys, json

argv = sys.argv[sys.argv.index('--') + 1:]
cam = json.load(open(argv[0]))
render = argv[1] if len(argv) > 1 else None


def e2b(v):
    """Enfusion (x, y, z) -> Blender (x, z, y)."""
    return mathutils.Vector((v[0], v[2], v[1]))


def b2e(v):
    return (round(v.x, 4), round(v.z, 4), round(v.y, 4))


for o in bpy.data.objects:
    if o.name.startswith('UCX_'):
        o.hide_set(True)
        o.hide_render = True

pos, fwd, up, right = e2b(cam['pos']), e2b(cam['fwd']).normalized(), e2b(cam['up']).normalized(), e2b(cam['right']).normalized()
vfov = math.radians(cam['vfov'])
aspect = cam['w'] / cam['h']
th = math.tan(vfov / 2)
dg = bpy.context.evaluated_depsgraph_get()
sc = bpy.context.scene
for name, (u, v) in cam.get('points', {}).items():
    x = (2 * u - 1) * th * aspect
    y = (1 - 2 * v) * th
    d = (fwd + right * x + up * y).normalized()
    o = pos.copy()
    hit = None
    for _ in range(20):
        ok, loc, nrm, idx, obj, m = sc.ray_cast(dg, o, d)
        if not ok:
            break
        if obj.name.startswith('UCX_'):
            o = loc + d * 0.001
            continue
        mat = obj.material_slots[obj.data.polygons[idx].material_index].name if obj.material_slots else '-'
        hit = (loc, nrm, obj.name, mat)
        break
    if hit:
        print('HIT %s: pos %s normal %s %s %s dist %.3f' % (name, b2e(hit[0]), b2e(hit[1]), hit[2], hit[3], (hit[0] - pos).length))
    else:
        print('HIT %s: nothing' % name)

if render:
    c = bpy.data.cameras.new('cam')
    c.sensor_fit = 'VERTICAL'
    c.angle = vfov
    co = bpy.data.objects.new('cam', c)
    sc.collection.objects.link(co)
    m = mathutils.Matrix((right, up, -fwd)).transposed().to_4x4()
    m.translation = pos
    co.matrix_world = m
    sc.camera = co
    sc.render.resolution_x, sc.render.resolution_y = 800, int(800 / aspect)
    sc.render.engine = 'BLENDER_WORKBENCH'
    sc.display.shading.light = 'STUDIO'
    sc.display.shading.color_type = 'MATERIAL'
    sc.render.filepath = render
    bpy.ops.render.render(write_still=True)
    print('rendered', render)
