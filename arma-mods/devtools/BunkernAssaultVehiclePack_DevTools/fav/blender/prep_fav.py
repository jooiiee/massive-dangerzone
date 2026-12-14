"""Turn the procedural FAV (build_fav.py output) + the fal parts into Enfusion-ready FBX files.
Pattern copied from JackalMWMIK_DevTools/blender/prep_jackal.py (bones with anchor triangles, UCX hulls, info json).

usage: blender -b <work/fav.blend> --factory-startup --python prep_fav.py -- <fal models dir> <addon model dir>
                                                                          <info.json> <tex out dir> [<out.blend>]
Writes into <addon model dir> (Assets/Vehicles/Wheeled/ChenowthFAV):
  ChenowthFAV.fbx        body (frame, panels, seats, engine, cargo, hood spare), wheel bone chains, UCX colliders
  ChenowthFAV_Wheel.fbx  one wheel (front-left, hub cap at -X), origin at the hub; right wheels turn it 180 deg
and into <tex out dir> the fal textures (<part>_base.png, <part>_orm.png) for tex_fav.py.
Final Blender space: front +Y, Z up, origin on the ground midway between the axles (Enfusion = (x, z, y)).
"""
import bpy, bmesh, mathutils, math, sys, json, os
from mathutils import Vector as V, Matrix

argv = sys.argv[sys.argv.index('--') + 1:]
FAL, OUT_DIR, INFO, TEX = argv[:4]
OUT_BLEND = argv[4] if len(argv) > 4 else None
os.makedirs(OUT_DIR, exist_ok=True); os.makedirs(TEX, exist_ok=True)

GM_HULL = 'metal_3mm_EDB153DC99889624'
GM_TYRE = 'rubber_tire_8mm_min_FF2E0B286EC56463'
WHEELS = {'L01': V((-0.92, 1.35, 0.38)), 'R01': V((0.92, 1.35, 0.38)),
          'L02': V((-0.92, -1.35, 0.38)), 'R02': V((0.92, -1.35, 0.38))}
# (x, y, z_base, z_scale, recline deg). Mk19 gunner (seated car pose): seat point 1.10, hips ~1.18, head below the roof
# bars (user 2026-10-12). F11 (user 2026-10-12): front seats back to the 12 deg recline (feet were through the floor);
# the top gunner seat stays level.
# D20 (user 2026-10-13): the M249 gunner (passenger seat) 5 cm higher, together with his gun (the UH-1H pose hangs him
# from the gun)
# E4 (user DEV 2026-10-13: M249 gunner gets the Mk19 gunner's seated pose; head + first-person view must go well below the
# gun-platform front crossbar at 1.48): seated car pose eye ~0.83 above the seat point -> passenger seat base 0.39
# (point ~0.55, eye ~1.38; the seat rails sink 5 cm into the floor, out of sight). E5 (user): the top gunner seat
# reclined like the front seats (12 deg).
SEATS = {'driver': (-0.36, -0.33, 0.44, 0, 12), 'passenger': (0.36, -0.33, 0.39, 0, 12), 'gunner': (0.0, -1.0, 0.916, 0, 12)}
SEAT_WIDTH = 0.50


def log(*a):
    print('[prep]', *a)


scene = bpy.context.scene
info = {'bones': {}, 'points': {}, 'models': {}}


def to_e(v):
    return [round(v[0], 4), round(v[2], 4), round(v[1], 4)]


def point(name, v):
    info['points'][name] = to_e(V(v))


# ------------------------------------------------------------------ memory points from build_fav.py, then drop empties
for o in list(scene.objects):
    if o.type == 'EMPTY':
        point(o.name, o.location)
        bpy.data.objects.remove(o, do_unlink=True)
for n in ('seat_driver', 'seat_passenger', 'seat_gunner'):      # placeholders (the engine is procedural now, F3)
    bpy.data.objects.remove(bpy.data.objects[n], do_unlink=True)
# F5: the steering wheel is its own model (built in bone-local space by build_fav.py), not part of the body
steer = bpy.data.objects['steer_wheel']
STEER_C = V((-0.355, 0.038, 0.998))             # = build_fav.py STEER_C (Blender)

# material names = the import plugin's SourceMaterial names; one dark metal for all procedural steel
mats = bpy.data.materials
mats['FAV_Mount'].user_remap(mats['FAV_Frame'])
mats['FAV_Engine'].user_remap(mats['FAV_Frame'])   # shock bodies, sheet metal
mats['FAV_Rim'].user_remap(mats['FAV_Frame'])
for m in ('FAV_Mount', 'FAV_Engine', 'FAV_Rim'):
    mats.remove(mats[m])


# ------------------------------------------------------------------ fal parts
FAL2 = os.path.join(os.path.dirname(os.path.normpath(FAL)), 'models2')   # second fal pass (detail phase 3)
# one 4096x2048 texture atlas for all textured fal parts (tex_fav.py builds it in the same slot order)
ATLAS = ['engine', 'jerrycan', 'bag', 'radio', 'ammocans', 'extinguisher']
M_PROPS = bpy.data.materials.new('FAV_Props')


def import_glb(name, folder=None):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=os.path.join(folder or FAL, name + '.glb'))
    new = [o for o in bpy.data.objects if o not in before]
    meshes = [o for o in new if o.type == 'MESH']
    for o in meshes:
        o.data.transform(o.matrix_world)
        o.parent = None
        o.matrix_world = Matrix.Identity(4)
    for o in new:
        if o.type != 'MESH':
            bpy.data.objects.remove(o, do_unlink=True)
    bpy.ops.object.select_all(action='DESELECT')
    for o in meshes:
        o.select_set(True)
    bpy.context.view_layer.objects.active = meshes[0]
    if len(meshes) > 1:
        bpy.ops.object.join()
    o = bpy.context.view_layer.objects.active
    o.name = 'fal_' + name
    # textures: base colour + metallic/roughness images, saved for tex_fav.py
    m = o.data.materials[0]
    for node in m.node_tree.nodes:
        if node.type == 'TEX_IMAGE' and node.image:
            links = [l.to_socket.name for l in node.outputs['Color'].links]
            kind = 'base' if 'Base Color' in links else 'orm'
            node.image.filepath_raw = os.path.join(TEX, '%s_%s.png' % (name, kind))
            node.image.file_format = 'PNG'
            node.image.save()
    m.name = 'FAV_' + name.capitalize()
    return o


def decimate(o, tris):
    """collapse-decimate to about `tris` triangles (keeps UVs)"""
    o.data.calc_loop_triangles()
    n = len(o.data.loop_triangles)
    if n <= tris:
        return
    mod = o.modifiers.new('dec', 'DECIMATE')
    mod.ratio = tris / n
    bpy.ops.object.select_all(action='DESELECT')
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.modifier_apply(modifier='dec')
    o.data.calc_loop_triangles()
    log('decimated', o.name, n, '->', len(o.data.loop_triangles))


def to_atlas(o, name):
    """move the part's UVs into its 1024 slot of the 4x2 atlas and switch it to the shared FAV_Props material"""
    i = ATLAS.index(name)
    col, row = i % 4, i // 4
    uv = o.data.uv_layers[0].data
    for l in uv:
        u, v = l.uv
        u = min(max(u, 0.0), 1.0); v = min(max(v, 0.0), 1.0)
        l.uv = ((col + u) / 4.0, ((1 - row) + v) / 2.0)
    old = o.data.materials[0]
    o.data.materials[0] = M_PROPS
    if old and old.users == 0:
        bpy.data.materials.remove(old)


def bbox(o):
    vs = [v.co for v in o.data.vertices]
    return V([min(v[i] for v in vs) for i in range(3)]), V([max(v[i] for v in vs) for i in range(3)])


def xform(o, mat):
    o.data.transform(mat)


def fit(o, scale, rot_z=0.0, rot_x=0.0):
    """scale about the bbox centre, rotate (z then x), result centred on the origin in x/y with z min = 0"""
    mn, mx = bbox(o)
    c = (mn + mx) / 2
    xform(o, Matrix.Rotation(math.radians(rot_x), 4, 'X') @ Matrix.Rotation(math.radians(rot_z), 4, 'Z') @
          Matrix.Scale(scale, 4) @ Matrix.Translation(-c))
    mn, mx = bbox(o)
    xform(o, Matrix.Translation((-(mn.x + mx.x) / 2, -(mn.y + mx.y) / 2, -mn.z)))


# seat: backrest = the side where the tall vertices are; turn it so the seat faces +Y
# D13 (user 2026-10-13): the downloaded Bride Low Max bucket seat (DarkAir3D, CC BY), recoloured black; prep_seat.py joined
# it into 'seat_dl' with the materials FAV_SeatBride (texture Data/FAV_SeatBride_BCR) and FAV_SeatFrame (stand, black, D5).
# The old fal seat ('seat2', olive canvas) is in prep_fav_before_D13.py.
SEAT_BLEND = os.path.join(os.path.dirname(os.path.abspath(INFO)), 'seat_dl.blend')
with bpy.data.libraries.load(SEAT_BLEND) as (src, dst):
    dst.objects = ['seat_dl']
seat = dst.objects[0]
scene.collection.objects.link(seat)
for i, m in enumerate(seat.data.materials):      # a loaded name clash comes in as 'FAV_SeatFrame.001'
    seat.data.materials[i] = mats.get(m.name.split('.')[0]) or m
log('seat materials', [m.name for m in seat.data.materials], 'faces', len(seat.data.polygons))
mn, mx = bbox(seat)
hi = [v.co for v in seat.data.vertices if v.co.z > mn.z + 0.75 * (mx.z - mn.z)]
hc = sum(hi, V()) / len(hi) - (mn + mx) / 2
rot = -90 - math.degrees(math.atan2(hc.y, hc.x))         # rotate the backrest direction (angle a) onto -Y (-90 deg)
rot = round(rot / 90) * 90
fit(seat, 1.0, rot_z=rot)
mn, mx = bbox(seat)
fit(seat, SEAT_WIDTH / (mx.x - mn.x))            # recline handled per instance below
mn, mx = bbox(seat)
log('seat rot', rot, 'size', [round(a, 3) for a in (mx - mn)])
# cushion top: highest vertex in the front third (above the seat frame) -> passenger position height
front = [v.co for v in seat.data.vertices if v.co.y > mn.y + 0.66 * (mx.y - mn.y) and abs(v.co.x) < 0.12]
cushion_z = max(v.z for v in front) if front else 0.2 * (mx.z - mn.z)
cushion_y = (mn.y + mx.y) / 2 + 0.05
seat_objs = []
for n, (x, y, z, zs, recline) in SEATS.items():
    o = bpy.data.objects.new('seat_' + n, seat.data.copy())
    scene.collection.objects.link(o)
    rec = Matrix.Rotation(math.radians(recline), 4, 'X')   # + tips the backrest back (-Y)
    sz = Matrix.Diagonal((1, 1, zs or 1.0, 1))
    o.data.transform(Matrix.Translation((x, y, z)) @ rec @ sz)
    seat_objs.append(o)
    c = rec @ V((0, cushion_y, cushion_z * (zs or 1.0)))
    point('seat_' + n, (x, y + c.y, z + c.z))
bpy.data.objects.remove(seat, do_unlink=True)

# F1/F2/F3/F6 (user 2026-10-12): the fal engine, jerrycans, duffel bag, rucksack and fire extinguisher are gone - the
# engine is procedural (build_fav.py), the props are vanilla models in prefab slots (gen_prefabs.py PROPS).


def prop(name, height, rot_z, pos, tris, atlas=True, material=None):
    """import a second-pass fal prop, scale to its real height, turn, put its bottom centre at pos"""
    o = import_glb(name, FAL2)
    decimate(o, tris)
    if atlas:
        to_atlas(o, name)
    else:
        old = o.data.materials[0]
        o.data.materials[0] = material
        bpy.data.materials.remove(old)
    mn, mx = bbox(o)
    fit(o, height / (mx.z - mn.z), rot_z=rot_z)
    xform(o, Matrix.Translation(pos))
    mn, mx = bbox(o)
    log('prop', name, 'size', [round(a, 2) for a in (mx - mn)])
    return o


# radio (PRC-77) behind the passenger seat, beside the fuel tank; .50 ammo cans opposite
# D12 (user 2026-10-12): the fal radio is replaced by the vanilla AN/PRC-77 (gen_prefabs.py PROPS)
# D8 (DEV test 2026-10-12): the fal ammo cans are replaced by vanilla closed .50 cans (gen_prefabs.py PROPS)

# F3: the downloaded air-cooled flat-six (CC BY, Mikesmax_3), already placed in vehicle space by prep_downloads.py;
# its material slots are renamed copies of ours (FAV_Steel / FAV_Frame) -> point them at the real ones
# G5c (user 2026-10-15: "I like the looks of the V8"): the engine is now the CC BY "Animated Engine V8" (frame 1,
# prep_v8.py -> work/engine_v8.blend, object 'engine_v8'); the cleaned Porsche stays available ('porsche')
ENGINE_CHOICE = 'v8'
DL_ENGINE_FILE, DL_ENGINE_OBJ = {'v8': ('engine_v8.blend', 'engine_v8'), 'porsche': ('engine_dl.blend', 'engine_dl')}[ENGINE_CHOICE]
DL_ENGINE_BLEND = os.path.join(os.path.dirname(os.path.abspath(INFO)), DL_ENGINE_FILE)
if os.path.exists(DL_ENGINE_BLEND):
    with bpy.data.libraries.load(DL_ENGINE_BLEND) as (src, dst):
        dst.objects = [n for n in src.objects if n == DL_ENGINE_OBJ]
    for o in dst.objects:
        scene.collection.objects.link(o)
        for i, m in enumerate(o.data.materials):
            base = m.name.split('.')[0]
            o.data.materials[i] = mats.get(base) or m
        log('downloaded engine joined', len(o.data.polygons), 'faces, materials', [m.name for m in o.data.materials])

# ------------------------------------------------------------------ wheel: separate model, front-left (hub cap -X)
src_wheel = bpy.data.objects['wheel_l01']
wheel = bpy.data.objects.new('wheel', src_wheel.data.copy())
scene.collection.objects.link(wheel)
wheel.data.transform(Matrix.Rotation(math.pi, 4, 'Z'))
wv = [v.co for v in wheel.data.vertices]
info['models']['wheel'] = {'radius': round(max(math.hypot(v.y, v.z) for v in wv), 4),
                           'half_width': round(max(abs(v.x) for v in wv), 4)}
for k in ('wheel_l01', 'wheel_r01', 'wheel_l02', 'wheel_r02'):
    bpy.data.objects.remove(bpy.data.objects[k], do_unlink=True)

# ------------------------------------------------------------------ one UV map named UVMap everywhere, apply transforms
for o in scene.objects:
    if o.type != 'MESH':
        continue
    if o.matrix_world != Matrix.Identity(4):
        o.data.transform(o.matrix_world)
        o.matrix_world = Matrix.Identity(4)
    me = o.data
    for ca in list(me.color_attributes):
        me.color_attributes.remove(ca)
    while len(me.uv_layers) > 1:
        me.uv_layers.remove(me.uv_layers[-1])
    if not me.uv_layers:
        me.uv_layers.new(name='UVMap')
    me.uv_layers[0].name = 'UVMap'

# procedural parts: box-projected UVs in metres for the vanilla 1 m tiling materials (fal parts keep their UVs)
FAL_PARTS = ('seat_', 'fal_', 'jerrycan_')


def box_uv(o):
    b = bmesh.new(); b.from_mesh(o.data)
    uv = b.loops.layers.uv.verify()
    for f in b.faces:
        n = f.normal
        ax = max(range(3), key=lambda i: abs(n[i]))
        for l in f.loops:
            c = l.vert.co
            l[uv].uv = (c.y, c.z) if ax == 0 else (c.x, c.z) if ax == 1 else (c.x, c.y)
    b.to_mesh(o.data); b.free()


for o in scene.objects:
    if o.type == 'MESH' and not o.name.startswith(FAL_PARTS):
        box_uv(o)

# join everything except the wheel into the body
bpy.ops.object.select_all(action='DESELECT')
parts = [o for o in scene.objects if o.type == 'MESH' and o not in (wheel, steer)]
for o in parts:
    o.select_set(True)
bpy.context.view_layer.objects.active = parts[0]
bpy.ops.object.join()
body = bpy.context.view_layer.objects.active
body.name = 'body'
bm = bmesh.new(); bm.from_mesh(body.data)
bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.0005)
bm.to_mesh(body.data); bm.free()


# ------------------------------------------------------------------ bones, colliders
def tri_mesh(name, mat):
    me = bpy.data.meshes.new(name)
    b = bmesh.new()
    vs = [b.verts.new(d) for d in ((0, 0, 0), (0.001, 0, 0), (0, 0.001, 0))]
    b.faces.new(vs); b.to_mesh(me); b.free()
    me.materials.append(mat)
    me.uv_layers.new(name='UVMap')
    o = bpy.data.objects.new(name, me)
    scene.collection.objects.link(o)
    return o


def e_frame(fwd_e, up_e):
    """Blender 3x3 for a bone whose Enfusion axes are Z=fwd_e, Y=up_e (X = Y x Z) - same as prep_jackal.py: Enfusion
    (x, y, z) maps to Blender (x, z, y), so Blender columns = (B(X), B(Z), B(Y))."""
    z = V(fwd_e).normalized(); y = V(up_e).normalized(); x = y.cross(z).normalized(); y = z.cross(x)
    b = lambda v: V((v.x, v.z, v.y))
    return Matrix((b(x), b(z), b(y))).transposed()


def make_bone(name, pivot, parent=None, model='body', frame=None):
    e = bpy.data.objects.new(name, None)
    scene.collection.objects.link(e)
    e.empty_display_size = 0.1
    if parent:
        e.parent = bpy.data.objects[parent]
    m = Matrix.Translation(pivot)
    if frame:
        m = m @ e_frame(*frame).to_4x4()
    e.matrix_world = m
    bpy.context.view_layer.update()
    a = tri_mesh(name + '_anchor', mats['FAV_Frame'])
    a.parent = e
    a.matrix_parent_inverse = Matrix.Identity(4)
    info['bones'].setdefault(model, {})[name] = {'pivot': to_e(pivot), 'parent': parent}
    return e


def _hull_bm(points):
    b = bmesh.new()
    for p in points:
        b.verts.new(p)
    bmesh.ops.convex_hull(b, input=list(b.verts), use_existing_faces=False)
    used = {v for f in b.faces for v in f.verts}
    for v in [v for v in b.verts if v not in used]:
        b.verts.remove(v)
    for e in [e for e in b.edges if not e.link_faces]:
        b.edges.remove(e)
    return b


def hull(name, pts, usage='VehicleFireView', gamemat=GM_HULL, model='body'):
    b = _hull_bm(pts)
    me = bpy.data.meshes.new(name)
    b.to_mesh(me); b.free()
    o = bpy.data.objects.new(name, me)
    scene.collection.objects.link(o)
    o.data.materials.append(mats.get(gamemat) or mats.new(gamemat))
    o['usage'] = usage
    info['models'].setdefault(model, {}).setdefault('colliders', []).append(name)
    return o


def box_pts(mn, mx):
    return [V((x, y, z)) for x in (mn[0], mx[0]) for y in (mn[1], mx[1]) for z in (mn[2], mx[2])]


def cyl_pts_x(r, x0, x1, n=16):
    return [V((x, r * math.cos(2 * math.pi * i / n), r * math.sin(2 * math.pi * i / n))) for i in range(n) for x in (x0, x1)]


for k, c in WHEELS.items():
    make_bone('v_susp_' + k, c)
    if k.endswith('01'):
        make_bone('v_rot_' + k, c, parent='v_susp_' + k)
        make_bone('v_wheel_' + k, c, parent='v_rot_' + k)
    else:
        make_bone('v_wheel_' + k, c, parent='v_susp_' + k)
    point('wheel_' + k, c)

# F5: steering wheel bone with the vanilla M151A2 frame (Enfusion Z fwd (0,0.82,0.57), Y up (0,0.57,-0.82)); the M151
# vehicle graph turns it by name, the FAV_SteeringWheel model hangs in a slot on it
# D6 (DEV test 2026-10-13): under the name v_steering_wheel the M151A2 graph also MOVED the bone to the M151's own spot
# (-0.401 0.852 0.120, 15 cm below / 8 cm ahead of our column end) -> a name the graph does not know; the vanilla
# steering_wheel_placeholder.pap proc anim turns it about local Y (gen_prefabs.py), like the Sd.Kfz. 222
make_bone('sk_steering_wheel', STEER_C, frame=((0, 0.82, 0.57), (0, 0.57, -0.82)))
point('steering_wheel', STEER_C)
sd = V(info['points']['seat_driver']) + V((0, 0.02, 0))       # SD in gen_prefabs.py (passenger position)
log('steering wheel from the driver position (Enfusion)', [round(a, 3) for a in (V(to_e(STEER_C)) - sd)],
    '- M151A2: (0.005, 0.374, 0.352)')

# body: simple boxes around the solid parts (the open cage stays open; roof + gun bar catch roll-overs)
hull('UCX_floor', box_pts((-0.66, -0.97, 0.38), (0.66, 0.92, 0.50)))
hull('UCX_side_l', box_pts((-0.69, -0.97, 0.40), (-0.62, 0.90, 0.80)))
hull('UCX_side_r', box_pts((0.62, -0.97, 0.40), (0.69, 0.90, 0.80)))
hull('UCX_nose', [V(p) for p in ((-0.62, 0.60, 0.46), (0.62, 0.60, 0.46), (-0.62, 0.60, 0.95), (0.62, 0.60, 0.95),
                                 (-0.40, 1.90, 0.60), (0.40, 1.90, 0.60), (-0.40, 1.90, 0.82), (0.40, 1.90, 0.82))])
hull('UCX_bumper', box_pts((-0.50, 1.86, 0.66), (0.50, 2.00, 1.03)))
hull('UCX_rear', box_pts((-0.52, -2.08, 0.45), (0.52, -0.97, 1.10)))
hull('UCX_gunbar', box_pts((-0.58, -0.50, 1.45), (0.58, 0.14, 1.52)))
hull('UCX_roof', box_pts((-0.55, -1.58, 1.98), (0.55, -0.60, 2.06)))
# hit zones (bullets only)
GM_INNER = GM_HULL
hull('UCX_FG_Engine', box_pts((-0.34, -2.02, 0.48), (0.34, -1.55, 1.02)), usage='FireGeo')
hull('UCX_FG_Gearbox', box_pts((-0.22, -1.55, 0.42), (0.22, -1.15, 0.70)), usage='FireGeo')
hull('UCX_FG_Fueltank', box_pts((-0.30, -1.20, 0.46), (0.30, -0.98, 0.95)), usage='FireGeo')
hull('UCX_FG_Battery', box_pts((-0.30, 1.00, 0.58), (-0.10, 1.20, 0.75)), usage='FireGeo')
# bullet collider only: keep it 4 cm inside the tyre - wheel slots merge physics, so a collider reaching the ground
# drags like a brake (seen in test 6: wheels spun at 4000 rpm for 5 km/h)
hull('UCX_wheel', cyl_pts_x(info['models']['wheel']['radius'] - 0.04, -0.12, 0.12), usage='FireGeo', gamemat=GM_TYRE,
     model='wheel')

# memory points for the prefab templates
for n, v in (('getin_driver', (-1.25, -0.30, 0.05)), ('getin_passenger', (1.25, -0.30, 0.05)),
             ('getin_gunner_l', (-1.25, -1.05, 0.05)), ('getin_gunner_r', (1.25, -1.05, 0.05)),
             ('exhaust', (0.42, -2.14, 0.64)),
             ('lamp_l_in', (-0.10, 1.99, 0.90)), ('lamp_r_in', (0.10, 1.99, 0.90)),
             ('lamp_l_out', (-0.30, 1.99, 0.90)), ('lamp_r_out', (0.30, 1.99, 0.90)),
             ('rear_l', (-0.46, -2.07, 0.72)), ('rear_r', (0.46, -2.07, 0.72))):
    point(n, v)

# ------------------------------------------------------------------ export
EXPORT = dict(object_types={'MESH', 'EMPTY'}, use_custom_props=True, add_leaf_bones=False, bake_anim=False,
              mesh_smooth_type='OFF', use_mesh_modifiers=True, colors_type='NONE', path_mode='STRIP',
              apply_unit_scale=True, global_scale=1.0)
USED = {}


def strip_unused_materials(o):
    used = {p.material_index for p in o.data.polygons}
    for i in reversed(range(len(o.data.materials))):
        if i not in used:
            o.data.materials.pop(index=i)


def export(fname, objs):
    sel = set()
    for o in objs:
        sel.add(o); sel.update(o.children_recursive)
    bpy.ops.object.select_all(action='DESELECT')
    ms = set()
    for o in sel:
        o.select_set(True)
        if o.type == 'MESH' and not o.name.startswith('UCX_'):
            strip_unused_materials(o)
            ms.update(m.name for m in o.data.materials if m)
    USED[fname] = sorted(ms)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT_DIR, fname), use_selection=True, **EXPORT)
    log('exported', fname, len(sel), 'objects, materials', USED[fname])


# LODs (named _LOD0/_LOD1/_LOD2 for the Enfusion FBX importer): collapse-decimated copies of body and wheel
def lod_copy(o, ratio, suffix):
    c = bpy.data.objects.new(o.name + suffix, o.data.copy())
    scene.collection.objects.link(c)
    mod = c.modifiers.new('dec', 'DECIMATE')
    mod.ratio = ratio
    bpy.ops.object.select_all(action='DESELECT')
    c.select_set(True)
    bpy.context.view_layer.objects.active = c
    bpy.ops.object.modifier_apply(modifier='dec')
    c.data.calc_loop_triangles()
    log('lod', c.name, len(c.data.loop_triangles), 'tris')
    return c


body_lods = [lod_copy(body, 0.45, '_LOD1'), lod_copy(body, 0.15, '_LOD2')]
wheel_lods = [lod_copy(wheel, 0.4, '_LOD1'), lod_copy(wheel, 0.12, '_LOD2')]
body.name = 'body_LOD0'
wheel.name = 'wheel_LOD0'

cols = info['models']['body']['colliders']
export('ChenowthFAV.fbx', [body] + body_lods + [o for o in scene.objects if o.name.startswith('v_susp_')] +
       [bpy.data.objects['sk_steering_wheel']] + [bpy.data.objects[c] for c in cols])
export('ChenowthFAV_Wheel.fbx', [wheel] + wheel_lods + [bpy.data.objects['UCX_wheel']])
steer.name = 'steer_wheel_LOD0'
export('FAV_SteeringWheel.fbx', [steer])

body.data.calc_loop_triangles()
mn, mx = bbox(body)
info['bbox_enfusion'] = [to_e(mn), to_e(mx)]
info['tris'] = {'body': len(body.data.loop_triangles)}
info['model_materials'] = USED
json.dump(info, open(INFO, 'w'), indent=1)
log('body tris', info['tris'], 'bbox', [round(a, 2) for a in mn], [round(a, 2) for a in mx])
if OUT_BLEND:
    bpy.ops.wm.save_as_mainfile(filepath=OUT_BLEND)
log('done')
