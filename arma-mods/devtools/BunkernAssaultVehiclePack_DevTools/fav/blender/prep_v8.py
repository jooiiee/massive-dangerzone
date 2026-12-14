"""FAV engine G5c (user 2026-10-15: "I like the looks of the V8, feel free to lower it a little bit" + exhaust: "add a
plate with a small opening and a 45 degree downwards turned pipe to pretend the big cone is the muffler"):
"Animated Engine V8" (Sketchfab b0dbf778b81e4afba4edf11336e2a099, CC Attribution), an Alembic file animated
assembled -> exploded -> assembled (frames 1-32 assembled). Frame 1 is frozen into static meshes, the crank (source X)
turned fore-aft with the fan / belt end at the rear (-Y), scaled to the bay width and placed at the old engine's rear
point, 4 cm lower than the Porsche's bottom (rack tube underside 1.074, trumpets now ~1.01); source Z is up.
Each bank's exhaust collector cone ('Plane_005' right, 'Plane_007' left) opens forward (+Y): it gets a cap plate and a
small pipe that runs 3 cm straight on and then turns 45 deg down (the cone reads as the muffler).
No materials in the file -> our two engine materials (exhaust, caps, pipes, gears steel; the rest engine metal), box
UVs in metres (the materials tile a 1 m NMO map). Decimated to ENGINE_TRIS like the old engine.
Writes <out.blend> with the object 'engine_v8' in FINAL vehicle Blender space (prep_fav.py joins it into the body).

usage: blender -b --factory-startup --python prep_v8.py -- <engine.abc> <out.blend>
"""
import bpy, bmesh, sys, math
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index('--') + 1:]
SRC, OUT = argv[0], argv[1]
WIDTH = 0.78                 # across the banks incl. the side tanks (Porsche: 0.70 crankcase/tins, 0.84 with cables)
REAR_Y, BOTTOM_Z = -1.985, 0.402
ENGINE_TRIS = 70000
EXHAUST = ('Plane_005', 'Plane_007')
STEEL_PARTS = ('NurbsPath', 'Gear') + EXHAUST
PIPE_R, PIPE_STRAIGHT, PIPE_DOWN = 0.018, 0.03, 0.09     # tail pipe radius, straight run, 45-deg run (metres)


def log(*a):
    print('[v8]', *a)


bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.wm.alembic_import(filepath=SRC)
sc = bpy.context.scene
sc.frame_set(1)
dg = bpy.context.evaluated_depsgraph_get()
steel = bpy.data.materials.new('FAV_Steel')
metal = bpy.data.materials.new('FAV_EngineMetal')
ROT = Matrix.Rotation(math.radians(90), 4, 'Z')       # source +X (fan end) -> -Y (rear)
statics, exhaust = [], {}
for o in [o for o in sc.objects if o.type == 'MESH']:
    e = o.evaluated_get(dg)
    me = bpy.data.meshes.new_from_object(e)
    me.transform(ROT @ e.matrix_world)
    me.materials.clear()
    me.materials.append(steel if o.name.startswith(STEEL_PARTS) else metal)
    s = bpy.data.objects.new(o.name + '_f1', me)
    sc.collection.objects.link(s)
    statics.append(s)
    if o.name in EXHAUST:
        exhaust[o.name] = s
for o in [o for o in sc.objects if o not in statics]:
    bpy.data.objects.remove(o, do_unlink=True)
allv = [v.co for s in statics for v in s.data.vertices]
mn = Vector([min(v[i] for v in allv) for i in range(3)]); mx = Vector([max(v[i] for v in allv) for i in range(3)])
scale = WIDTH / (mx.x - mn.x)
T = Matrix.Translation((-(mn.x + mx.x) / 2 * scale, REAR_Y - mn.y * scale, BOTTOM_Z - mn.z * scale)) @ Matrix.Scale(scale, 4)
for s in statics:
    s.data.transform(T)
log('frame 1 scaled', round(scale, 4), 'size', [round(v * scale, 3) for v in mx - mn])


def tube(bm, pts, r, segs=12):
    """Open tube through pts (rings oriented along the local path direction) + end caps."""
    rings = []
    for i, p in enumerate(pts):
        d = (pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)]).normalized()
        q = Vector((0, 0, 1)).rotation_difference(d)
        rings.append([bm.verts.new(p + q @ Vector((math.cos(a) * r, math.sin(a) * r, 0)))
                      for a in [2 * math.pi * k / segs for k in range(segs)]])
    for a, b in zip(rings, rings[1:]):
        for k in range(segs):
            bm.faces.new((a[k], a[(k + 1) % segs], b[(k + 1) % segs], b[k]))
    bm.faces.new(list(reversed(rings[0])))
    bm.faces.new(rings[-1])


# exhaust caps: the cone's open ring = its vertices within 5 mm of its forward end
for name, s in exhaust.items():
    vs = [v.co.copy() for v in s.data.vertices]
    ymax = max(v.y for v in vs)
    ring = [v for v in vs if v.y > ymax - 0.005]
    c = sum(ring, Vector()) / len(ring)
    rad = max((Vector((v.x, 0, v.z)) - Vector((c.x, 0, c.z))).length for v in ring)
    bm = bmesh.new()
    # cap plate: a disc 4 mm thick just covering the opening
    cap = bmesh.ops.create_cone(bm, cap_ends=True, segments=16, radius1=rad + 0.004, radius2=rad + 0.004, depth=0.004)
    bmesh.ops.rotate(bm, verts=cap['verts'], cent=Vector(), matrix=Matrix.Rotation(math.radians(-90), 3, 'X'))
    bmesh.ops.translate(bm, verts=cap['verts'], vec=Vector((c.x, ymax + 0.002, c.z)))
    # tail pipe from the cap centre: straight forward, then 45 deg down
    p0 = Vector((c.x, ymax, c.z))
    p1 = p0 + Vector((0, PIPE_STRAIGHT, 0))
    d45 = Vector((0, math.cos(math.radians(45)), -math.sin(math.radians(45))))
    bend = [p1 + (Vector((0, 1, 0)).lerp(d45, t).normalized()) * 0.012 * t for t in (0.33, 0.66, 1.0)]
    tube(bm, [p0, p1] + bend + [bend[-1] + d45 * PIPE_DOWN], PIPE_R)
    me = bpy.data.meshes.new(name + '_muffler')
    bm.to_mesh(me); bm.free()
    me.materials.append(steel)
    mo = bpy.data.objects.new(name + '_muffler', me)
    sc.collection.objects.link(mo)
    statics.append(mo)
    log('exhaust', name, 'opening centre', [round(v, 3) for v in c], 'radius', round(rad, 3), '-> cap + 45 deg pipe')

bpy.ops.object.select_all(action='DESELECT')
for s in statics:
    s.select_set(True)
bpy.context.view_layer.objects.active = statics[0]
bpy.ops.object.join()
eng = bpy.context.view_layer.objects.active
eng.name = 'engine_v8'
eng.data.calc_loop_triangles()
n = len(eng.data.loop_triangles)
if n > ENGINE_TRIS:
    mod = eng.modifiers.new('dec', 'DECIMATE')
    mod.ratio = ENGINE_TRIS / n
    bpy.ops.object.modifier_apply(modifier='dec')
# one UV map named UVMap, box-projected in metres (the engine materials tile a 1 m NMO map)
while eng.data.uv_layers:
    eng.data.uv_layers.remove(eng.data.uv_layers[0])
for ca in list(eng.data.color_attributes):
    eng.data.color_attributes.remove(ca)
bm = bmesh.new(); bm.from_mesh(eng.data)
uv = bm.loops.layers.uv.new('UVMap')
for f in bm.faces:
    nrm = f.normal
    ax = max(range(3), key=lambda i: abs(nrm[i]))
    u, w = [(1, 2), (0, 2), (0, 1)][ax]
    for lp in f.loops:
        lp[uv].uv = (lp.vert.co[u], lp.vert.co[w])
bm.to_mesh(eng.data); bm.free()
vs = [v.co for v in eng.data.vertices]
mn = Vector([min(v[i] for v in vs) for i in range(3)]); mx = Vector([max(v[i] for v in vs) for i in range(3)])
eng.data.calc_loop_triangles()
log('engine_v8 tris', len(eng.data.loop_triangles), 'bbox', [round(v, 3) for v in mn], [round(v, 3) for v in mx],
    'materials', [m.name for m in eng.data.materials])
bpy.ops.wm.save_as_mainfile(filepath=OUT)
log('saved', OUT)
