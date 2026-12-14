"""Prepare the Mayess Jackal MWMIK (Sketchfab a3a24c3cf3254467a365a568e6c3252f, CC BY) for Enfusion.

usage: blender -b --factory-startup --python prep_jackal.py -- <Jackal.fbx source> <addon model dir> <info.json> [<out.blend>]

Writes into <addon model dir> (Assets/Vehicles/Wheeled/Jackal):
  Jackal.fbx              body (static mesh), wheel bone chains, UCX colliders
  Jackal_Wheel.fbx        one wheel (front-left), origin at the hub; right wheels use it turned 180 deg
  Jackal_Ring.fbx         ring visual (rotating ring, gun cradle, gunner pad), origin on the ring axis
  Jackal_RingTurret.fbx   top gunner turret skeleton named like the vanilla M1025 turret (v_turret_01, v_gun_possition,
                          gunner_idle, gunner_getIn) + ring collider; the ring visual sits in a slot on v_turret_01
  Jackal_Pintle.fbx       front-left pintle post + skeleton named like the vanilla UAZ 6T5 mount (v_mount_jaw,
                          v_mount_pitch, snap_weapon, snap_hand_left/right, gunner_idle)
  Jackal_PintleYoke.fbx   yoke visual, sits in a slot on v_mount_pitch
Coordinates: final Blender space = source turned 180 deg about Z (it faced -Y) and raised so the tyres touch z=0.
Scale is 1:1 (tyre 1.046 m = real 335/80 R20). Enfusion model space = (x, z, y).
Moving parts are separate models in slots: the FBX importer merges meshes parented to EMPTY bones (A-29 lesson);
every bone keeps a tiny '<bone>_anchor' triangle so it survives import.
"""
import bpy, bmesh, mathutils, math, sys, json, os
from mathutils import Vector as V

argv = sys.argv[sys.argv.index('--') + 1:]
SRC, OUT_DIR, INFO = argv[0], argv[1], argv[2]
OUT_BLEND = argv[3] if len(argv) > 3 else None
os.makedirs(OUT_DIR, exist_ok=True)

# ------------------------------------------------------------------ CONFIG (final Blender coords, metres)
Z_SHIFT = 0.094                                   # tyre bottom of the source at z=-0.094
WHEELS = {                                        # Enfusion naming: L = -X (left), 01 = front axle
    'L01': V((-0.781, 1.437, 0.523)), 'R01': V((0.781, 1.437, 0.523)),
    'L02': V((-0.781, -1.506, 0.523)), 'R02': V((0.781, -1.506, 0.523)),
}
WHEEL_HALF = V((0.21, 0.56, 0.56))                # part bbox must lie within centre +- this
RING_PIVOT = V((0.0075, 0.157, 2.324))            # ring axis, top of the fixed ring
RING_R = 0.75
RING_ZMIN = 2.219                                 # parts starting above this (inside RING_R) rotate
GUN_POS = V((0.004, 0.749, 2.449))                # top of the ring's gun cradle socket (MK19 pintle point)
RING_GUNNER_Z = 2.324 - 0.931                     # vanilla M1025: gunner_idle 0.931 below v_turret_01 (platform is 1.382)
PINTLE_BASE = V((-0.5385, 2.341, 1.659))          # 4-bolt plate on the dash, front-left
PINTLE_PIVOT_Z = 1.84                             # v_mount_pitch height: grips at seated chest height (seated gunner)
# vanilla UAZ 6T5 mount offsets from v_mount_pitch (probe 2026-10-10, Blender axes x, fwd, up); the M249's grip and
# handguard points match the PKM's within 2 cm, so the PKM pose/IK geometry is reused as is
UAZ_JAW = V((0, 0, -0.0465))
UAZ_SNAP_WEAPON = V((0, -0.279, -0.026))
UAZ_HAND_L = V((-0.0665, -0.488, -0.0153))
UAZ_HAND_R = V((0.0284, -0.427, -0.044))
UAZ_GUNNER = V((0, -0.6995, -1.326))
# bone orientations from the vanilla probe, Enfusion (fwd, up). The UAZ yaw bone is turned (local X = up): turret_uaz.pap
# rotates both mount bones about their local X, so an identity yaw bone would pitch instead of yaw.
JAW_FRAME = ((0, 0, 1), (-1, 0, 0))
HAND_L_FRAME = ((-0.946028, 0.317133, -0.0667821), (0.296286, 0.929811, 0.218324))
HAND_R_FRAME = ((-0.994263, -0.106371, -0.0111624), (0.0142798, -0.0285849, -0.999489))
# MK19 (static mesh, scale 1.3, origin at its pintle point): attached at v_mount_pitch + MK19_OFFSET (Blender x, fwd, up);
# spade grips = vanilla M2 pintle v_hand_*_target (the mod aligns the Mk19 to the M2 pose)
MK19_OFFSET = V((0, 0.30, -0.12))
M2_HAND_L = (V((-0.109873, -0.700487, 0.209857)), ((-0.978597, 0.0168489, 0.205084), (0.205637, 0.0440201, 0.977635)))
M2_HAND_R = (V((0.110043, -0.705804, 0.204606)), ((-0.977265, -0.163911, -0.134502), (0.145466, -0.0567858, -0.987734)))
SEATS = {                                         # cushion top centres, all face +Y
    'driver': V((0.29, 1.58, 1.30)),             # vanilla M998: wheel 0.476 above / 0.327 ahead of driver_idle
    'rear_l': V((-0.231, -0.80, 1.30)),
    'rear_r': V((0.3855, -0.80, 1.30)),
}
GM_HULL = 'metal_5mm_1950188BB10D20EA'
GM_INNER = 'metal_3mm_EDB153DC99889624'
GM_TYRE = 'rubber_tire_8mm_min_FF2E0B286EC56463'
MAT_METAL = 'Jackal_Metal'                        # untextured dark metal for generated parts


def log(*a):
    print('[prep]', *a)


# ------------------------------------------------------------------ load + transform
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=SRC)
G = mathutils.Matrix.Translation((0, 0, Z_SHIFT)) @ mathutils.Matrix.Rotation(math.pi, 4, 'Z')
for o in list(bpy.data.objects):
    if o.type != 'MESH':
        bpy.data.objects.remove(o, do_unlink=True)
for o in bpy.data.objects:
    o.parent = None
    o.data.transform(G @ o.matrix_world)
    o.matrix_world = mathutils.Matrix.Identity(4)
    me = o.data
    for ca in list(me.color_attributes):
        me.color_attributes.remove(ca)
    while len(me.uv_layers) > 1:
        me.uv_layers.remove(me.uv_layers[-1])
    me.uv_layers[0].name = 'UVMap'
for old, new in (('Материал', 'Jackal_A'), ('Материал.001', 'Jackal_B')):
    bpy.data.materials[old].name = new
metal = bpy.data.materials.new(MAT_METAL)

# one source mesh object with both materials
srcs = [o for o in bpy.data.objects if o.type == 'MESH']
bpy.ops.object.select_all(action='DESELECT')
for o in srcs:
    o.select_set(True)
bpy.context.view_layer.objects.active = srcs[0]
bpy.ops.object.join()
src = bpy.context.view_layer.objects.active
src.name = 'src'
log('source faces', len(src.data.polygons))

# ------------------------------------------------------------------ classify loose parts
bm = bmesh.new(); bm.from_mesh(src.data); bm.faces.ensure_lookup_table(); bm.verts.ensure_lookup_table()
seen = set(); cat_faces = {}


def classify(vs):
    mn = V((min(v.co.x for v in vs), min(v.co.y for v in vs), min(v.co.z for v in vs)))
    mx = V((max(v.co.x for v in vs), max(v.co.y for v in vs), max(v.co.z for v in vs)))
    c = (mn + mx) / 2
    for k, wc in WHEELS.items():
        if all(abs(mn[i] - wc[i]) <= WHEEL_HALF[i] and abs(mx[i] - wc[i]) <= WHEEL_HALF[i] for i in range(3)):
            return 'wheel_' + k
    d = math.hypot(c.x - RING_PIVOT.x, c.y - RING_PIVOT.y)
    if d < RING_R and mn.z >= RING_ZMIN:
        return 'ring'
    # gunner back pad behind the ring
    if abs(c.x) < 0.25 and -0.55 < c.y < -0.05 and mn.z >= 1.99 and mx.z <= 2.42:
        return 'ring'
    return 'body'


for v in bm.verts:
    if v.index in seen:
        continue
    stack, comp = [v], []
    while stack:
        x = stack.pop()
        if x.index in seen:
            continue
        seen.add(x.index); comp.append(x)
        stack.extend(e.other_vert(x) for e in x.link_edges if e.other_vert(x).index not in seen)
    cat = classify(comp)
    faces = {f.index for x in comp for f in x.link_faces}
    cat_faces.setdefault(cat, set()).update(faces)
for k, fs in sorted(cat_faces.items()):
    log('category', k, 'faces', len(fs))
bm.free()


def extract(name, faces):
    """Copy of src keeping only the given faces."""
    me = src.data.copy(); me.name = name
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    b = bmesh.new(); b.from_mesh(me); b.faces.ensure_lookup_table()
    keep = {v for f in b.faces if f.index in faces for v in f.verts}
    # deleting the other faces alone leaves their vertices behind as loose points (inflates hulls/bboxes)
    bmesh.ops.delete(b, geom=[v for v in b.verts if v not in keep], context='VERTS')
    b.to_mesh(me); b.free()
    return o


body = extract('body', cat_faces['body'])
ring = extract('ring_visual', cat_faces['ring'])
wheel = extract('wheel', cat_faces['wheel_L01'])
wheel.data.transform(mathutils.Matrix.Translation(-WHEELS['L01']))
ring.data.transform(mathutils.Matrix.Translation(-RING_PIVOT))
bpy.data.objects.remove(src, do_unlink=True)

# ------------------------------------------------------------------ helpers
info = {'bones': {}, 'points': {}, 'models': {}}


def to_e(v):
    return [round(v.x, 4), round(v.z, 4), round(v.y, 4)]


def tri_mesh(name, at, mat):
    me = bpy.data.meshes.new(name)
    b = bmesh.new()
    vs = [b.verts.new(at + V(d)) for d in ((0, 0, 0), (0.001, 0, 0), (0, 0.001, 0))]
    b.faces.new(vs); b.to_mesh(me); b.free()
    me.materials.append(mat)
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    return o


def e_frame(fwd_e, up_e):
    """Blender 3x3 for a bone whose Enfusion axes are Z=fwd_e, Y=up_e (X = Y x Z). Enfusion (x, y, z) maps to
    Blender (x, z, y) for positions; local axes map the same way, so Blender columns = (B(X), B(Z), B(Y))."""
    z = V(fwd_e).normalized(); y = V(up_e).normalized(); x = y.cross(z).normalized(); y = z.cross(x)
    b = lambda v: V((v.x, v.z, v.y))
    return mathutils.Matrix((b(x), b(z), b(y))).transposed()


def make_bone(name, pivot, parent=None, model='body', anchor_mat=None, frame=None):
    """EMPTY bone at pivot (world), identity rotation unless frame=(fwd, up) in Enfusion axes, with a tiny anchor
    triangle so the importer keeps it."""
    e = bpy.data.objects.new(name, None)
    bpy.context.scene.collection.objects.link(e)
    e.empty_display_size = 0.1
    if parent:
        e.parent = bpy.data.objects[parent]
    m = mathutils.Matrix.Translation(pivot)
    if frame:
        m = m @ e_frame(*frame).to_4x4()
    e.matrix_world = m
    bpy.context.view_layer.update()
    a = tri_mesh(name + '_anchor', V((0, 0, 0)), anchor_mat or bpy.data.materials['Jackal_A'])
    a.parent = e
    a.matrix_parent_inverse = mathutils.Matrix.Identity(4)
    info['bones'].setdefault(model, {})[name] = {'pivot': to_e(pivot), 'parent': parent, 'frame': frame}
    return e


def point(name, v):
    info['points'][name] = to_e(v)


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


def _is_convex(b, tol=0.002):
    b.normal_update()
    for f in b.faces:
        if f.calc_area() < 1e-4 or min(e.calc_length() for e in f.edges) < 0.005:
            return False
        for l in f.loops:
            if l.calc_angle() < 0.01:
                return False
        c = f.calc_center_median(); n = f.normal
        for v in b.verts:
            if (v.co - c).dot(n) > tol:
                return False
        for e in f.edges:
            if len(e.link_faces) != 2:
                return False
    return True


def hull(name, pts, usage='VehicleFireView', gamemat=GM_HULL, max_verts=64, model='body'):
    grid = 0.02
    for attempt in range(14):
        cells = {}
        for p in pts:
            cells.setdefault((round(p.x / grid), round(p.y / grid), round(p.z / grid)), p)
        b = _hull_bm(list(cells.values()))
        bmesh.ops.remove_doubles(b, verts=b.verts, dist=grid * 0.5)
        bmesh.ops.dissolve_degenerate(b, dist=grid * 0.25, edges=b.edges)
        hp = [v.co.copy() for v in b.verts]
        b.free()
        b = _hull_bm(hp)
        if len(b.verts) <= max_verts and _is_convex(b):
            break
        if attempt == 13:
            log('WARNING: hull still invalid', name)
            break
        b.free()
        grid *= 1.3
    me = bpy.data.meshes.new(name)
    b.to_mesh(me); b.free()
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    o.data.materials.append(bpy.data.materials.get(gamemat) or bpy.data.materials.new(gamemat))
    o['usage'] = usage
    info['models'].setdefault(model, {}).setdefault('colliders', []).append(name)
    log('collider', model, name, 'verts', len(me.vertices), 'grid', round(grid, 3))
    return o


def box_pts(mn, mx):
    return [V((x, y, z)) for x in (mn[0], mx[0]) for y in (mn[1], mx[1]) for z in (mn[2], mx[2])]


def cyl_pts(c, r, z0, z1, n=12, axis='z'):
    out = []
    for i in range(n):
        a = 2 * math.pi * i / n
        for h in (z0, z1):
            if axis == 'z':
                out.append(V((c.x + r * math.cos(a), c.y + r * math.sin(a), h)))
            else:  # axis x
                out.append(V((h, c.y + r * math.cos(a), c.z + r * math.sin(a))))
    return out


def add_cylinder(name, c, r, z0, z1, mat, n=12):
    me = bpy.data.meshes.new(name)
    b = bmesh.new()
    bot = [b.verts.new(V((c.x + r * math.cos(2 * math.pi * i / n), c.y + r * math.sin(2 * math.pi * i / n), z0))) for i in range(n)]
    top = [b.verts.new(V((v.co.x, v.co.y, z1))) for v in bot]
    for i in range(n):
        j = (i + 1) % n
        b.faces.new((bot[i], bot[j], top[j], top[i]))
    b.faces.new(list(reversed(bot))); b.faces.new(top)
    b.to_mesh(me); b.free()
    me.materials.append(mat)
    uv = me.uv_layers.new(name='UVMap')
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    return o


def add_box(name, mn, mx, mat):
    me = bpy.data.meshes.new(name)
    b = bmesh.new()
    bmesh.ops.create_cube(b, size=1.0)
    for v in b.verts:
        v.co = V(((v.co.x + 0.5) * (mx[0] - mn[0]) + mn[0], (v.co.y + 0.5) * (mx[1] - mn[1]) + mn[1], (v.co.z + 0.5) * (mx[2] - mn[2]) + mn[2]))
    b.to_mesh(me); b.free()
    me.materials.append(mat)
    me.uv_layers.new(name='UVMap')
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    return o


# ------------------------------------------------------------------ body: wheel bone chains, named jk_* so vanilla
# vehicle animation graphs (used for the crew poses) do not animate them (they drive v_wheel_* bones)
# body: wheel bone chains (CarProcAnimComponent
# wheel_suspension.pap drives [wheel, suspension, rotator]); wheels themselves are slot entities on v_wheel_*
for k, c in WHEELS.items():
    make_bone('jk_susp_' + k, c)
    if k.endswith('01'):
        make_bone('jk_rot_' + k, c, parent='jk_susp_' + k)
        make_bone('jk_wheel_' + k, c, parent='jk_rot_' + k)
    else:
        make_bone('jk_wheel_' + k, c, parent='jk_susp_' + k)
    point('wheel_' + k, c)

# body colliders: several convex pieces of the body mesh (wheels are separate entities)
bv = [v.co.copy() for v in body.data.vertices]
hull('UCX_hull_lower', [v for v in bv if 0.45 <= v.z <= 1.12 and abs(v.x) <= 0.98 and -2.62 <= v.y <= 2.85])
hull('UCX_hull_front', [v for v in bv if v.y >= 1.95 and 1.0 <= v.z <= 1.75 and abs(v.x) <= 0.95])
hull('UCX_wall_l', [v for v in bv if v.x <= -0.80 and -0.35 <= v.y <= 1.95 and 1.05 <= v.z <= 1.90])
hull('UCX_wall_r', [v for v in bv if v.x >= 0.80 and -0.35 <= v.y <= 1.95 and 1.05 <= v.z <= 1.90])
hull('UCX_deck_rear', [v for v in bv if v.y <= -0.35 and 1.0 <= v.z <= 1.40 and abs(v.x) <= 0.95])
# hit-zone colliders (bullets only), names referenced by the prefab's hit zones
hull('UCX_FG_Engine', box_pts((-0.45, 2.0, 0.85), (0.45, 2.7, 1.45)), usage='FireGeo', gamemat=GM_INNER)
hull('UCX_FG_Fueltank', box_pts((0.25, -2.1, 0.62), (0.8, -1.45, 0.98)), usage='FireGeo', gamemat=GM_INNER)
hull('UCX_FG_Gearbox', box_pts((-0.22, 0.9, 0.55), (0.22, 1.9, 0.9)), usage='FireGeo', gamemat=GM_INNER)
hull('UCX_FG_Battery', box_pts((-0.75, 2.05, 1.05), (-0.5, 2.35, 1.3)), usage='FireGeo', gamemat=GM_INNER)

# memory points used by the prefab templates
for n, v in SEATS.items():
    point('seat_' + n, v)
point('ring_pivot', RING_PIVOT)
point('pintle_base', PINTLE_BASE)
point('exhaust', V((0.98, -0.6, 0.75)))
point('steering_wheel', V((0.29, 1.944, 1.64)))
# sound source bones the vanilla car sounds (handbrake, starter) expect; without them the game logs "Bone is not
# present" every frame while driving (309 warnings/min, dev beta 2026-10-10). Between the front seats / dash by the wheel.
make_bone('v_handbrake', V((0.0, 1.55, 1.30)))
make_bone('v_starter_switch', V((0.08, 2.10, 1.55)))
for n, v in (('getin_driver', V((1.30, 1.45, 0.05))), ('getin_frontleft', V((-1.30, 1.45, 0.05))),
             ('getin_rear_l', V((-1.30, -0.86, 0.05))), ('getin_rear_r', V((1.30, -0.86, 0.05))),
             ('getin_ring_l', V((-1.30, 0.15, 0.05))), ('getin_ring_r', V((1.30, 0.15, 0.05)))):
    point(n, v)

# ------------------------------------------------------------------ wheel model (origin at hub)
wv = [v.co.copy() for v in wheel.data.vertices]
info['models']['wheel'] = {'radius': round(max(math.hypot(v.y, v.z) for v in wv), 4),
                           'half_width': round(max(abs(v.x) for v in wv), 4)}
hull('UCX_wheel', cyl_pts(V((0, 0, 0)), info['models']['wheel']['radius'], -0.17, 0.17, n=16, axis='x'),
     usage='FireGeo', gamemat=GM_TYRE, model='wheel')
bpy.data.objects['UCX_wheel'].name = 'UCX_wheel'

# ------------------------------------------------------------------ ring turret skeleton (origin = ring pivot)
O = V((0, 0, 0))
make_bone('v_turret_01', O, model='ring_turret')
make_bone('v_gun_possition', GUN_POS - RING_PIVOT, parent='v_turret_01', model='ring_turret')
make_bone('gunner_idle', V((0, 0, RING_GUNNER_Z - RING_PIVOT.z)), model='ring_turret')
make_bone('gunner_getIn', V((0, -0.3, RING_GUNNER_Z - RING_PIVOT.z)), model='ring_turret')
hull('UCX_ring', cyl_pts(O, 0.70, -0.10, 0.05, n=16), model='ring_turret')

# ------------------------------------------------------------------ pintle (origin = dash plate)
pitch = V((0, 0, PINTLE_PIVOT_Z - PINTLE_BASE.z))
piv = pitch + UAZ_JAW
post = add_cylinder('pintle_post', O, 0.028, 0.0, piv.z - 0.03, metal)
add_box('pintle_plate', (-0.06, -0.06, -0.005), (0.06, 0.06, 0.012), metal)
make_bone('v_mount_jaw', piv, model='pintle', anchor_mat=metal, frame=JAW_FRAME)
make_bone('v_mount_pitch', pitch, parent='v_mount_jaw', model='pintle', anchor_mat=metal)
make_bone('snap_weapon', pitch + UAZ_SNAP_WEAPON, parent='v_mount_pitch', model='pintle', anchor_mat=metal)
make_bone('snap_hand_right', pitch + UAZ_HAND_R, parent='v_mount_pitch', model='pintle', anchor_mat=metal, frame=HAND_R_FRAME)
make_bone('snap_hand_left', pitch + UAZ_HAND_L, parent='v_mount_pitch', model='pintle', anchor_mat=metal, frame=HAND_L_FRAME)
make_bone('snap_hand_left_gl', pitch + MK19_OFFSET + M2_HAND_L[0], parent='v_mount_pitch', model='pintle', anchor_mat=metal, frame=M2_HAND_L[1])
make_bone('snap_hand_right_gl', pitch + MK19_OFFSET + M2_HAND_R[0], parent='v_mount_pitch', model='pintle', anchor_mat=metal, frame=M2_HAND_R[1])
make_bone('gunner_idle', pitch + UAZ_GUNNER, model='pintle', anchor_mat=metal)
hull('UCX_post', cyl_pts(O, 0.04, 0.0, piv.z, n=8), model='pintle')
# (the pintle's 'gunner_idle' clashes by name with the ring one inside Blender: swapped before its export)
# swivel sleeve on v_mount_jaw (turns with the gun, not with its pitch): closes the gap between the post top (jaw - 0.03)
# and the yoke base (pitch - 0.03 = jaw + 0.0165) - beta screenshot 2026-10-11: "mount missing a part, MG is flying".
# v_mount_jaw is turned (local X = model up, local Y = -model x, local Z = forward), so the slot model is authored
# with its axis along Blender X: a z-cylinder turned +90 deg about Blender Y ((x, y, z) -> (z, y, -x)).
swivel = add_cylinder('pintle_swivel', O, 0.036, -0.036, 0.026, metal, n=16)
swivel.data.transform(mathutils.Matrix.Rotation(math.radians(90), 4, 'Y'))
yoke_parts = [add_box('yoke_base', (-0.045, -0.045, -0.03), (0.045, 0.045, 0.0), metal),
              add_box('yoke_arm_l', (-0.055, -0.04, 0.0), (-0.04, 0.04, 0.09), metal),
              add_box('yoke_arm_r', (0.04, -0.04, 0.0), (0.055, 0.04, 0.09), metal)]

# ------------------------------------------------------------------ export
EXPORT = dict(object_types={'MESH', 'EMPTY'}, use_custom_props=True, add_leaf_bones=False, bake_anim=False,
              mesh_smooth_type='OFF', use_mesh_modifiers=True, colors_type='NONE', path_mode='STRIP',
              apply_unit_scale=True, global_scale=1.0)


def strip_unused_materials(o):
    """Drop material slots no face uses: an FBX listing an unused material makes Workbench pop a blocking
    'Deleted materials' dialog when the import plugin assigns only the used ones."""
    used = {p.material_index for p in o.data.polygons}
    for i in reversed(range(len(o.data.materials))):
        if i not in used:
            o.data.materials.pop(index=i)


USED_MATS = {}


def export(fname, objs):
    sel = set()
    for o in objs:
        sel.add(o)
        sel.update(o.children_recursive)
    bpy.ops.object.select_all(action='DESELECT')
    mats = set()
    for o in sel:
        o.select_set(True)
        if o.type == 'MESH' and not o.name.startswith('UCX_'):
            strip_unused_materials(o)
            mats.update(m.name for m in o.data.materials if m)
    USED_MATS[fname] = sorted(mats)
    path = os.path.join(OUT_DIR, fname)
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, **EXPORT)
    log('exported', fname, len(sel), 'objects', 'materials', USED_MATS[fname])


def objs(prefixes=(), names=()):
    return [o for o in bpy.data.objects if o.name in names or any(o.name.startswith(p) for p in prefixes)]


body_set = [body] + objs(('jk_susp_',), names=('v_handbrake', 'v_starter_switch')) + [o for o in bpy.data.objects if o.name.startswith('UCX_') and
                                          o.name in info['models']['body']['colliders']]
export('Jackal.fbx', body_set)
export('Jackal_Wheel.fbx', [wheel, bpy.data.objects['UCX_wheel']])
export('Jackal_Ring.fbx', [ring])
# Blender renamed the pintle's gunner_idle to gunner_idle.001: export the ring turret first, then swap names
ring_turret = objs(names=('v_turret_01', 'gunner_idle', 'gunner_getIn', 'UCX_ring'))
export('Jackal_RingTurret.fbx', ring_turret)
gi_ring = bpy.data.objects['gunner_idle']; gi_ring.name = 'gunner_idle_ring'
gi_ring_anchor = bpy.data.objects['gunner_idle_anchor']; gi_ring_anchor.name = 'gunner_idle_ring_anchor'
bpy.data.objects['gunner_idle.001'].name = 'gunner_idle'
bpy.data.objects['gunner_idle_anchor.001'].name = 'gunner_idle_anchor'
export('Jackal_Pintle.fbx', objs(names=('pintle_post', 'pintle_plate', 'v_mount_jaw', 'gunner_idle', 'UCX_post')))
bpy.ops.object.select_all(action='DESELECT')
for p in yoke_parts:
    p.select_set(True)
yoke = yoke_parts[0]
bpy.context.view_layer.objects.active = yoke
bpy.ops.object.join()
yoke.name = 'pintle_yoke'
export('Jackal_PintleYoke.fbx', [yoke])
export('Jackal_PintleSwivel.fbx', [swivel])

mn = V([min(v.co[i] for v in body.data.vertices) for i in range(3)])
mx = V([max(v.co[i] for v in body.data.vertices) for i in range(3)])
info['bbox_enfusion'] = [to_e(mn), to_e(mx)]
info['config'] = {'ring_pivot': to_e(RING_PIVOT), 'gun_pos': to_e(GUN_POS), 'pintle_base': to_e(PINTLE_BASE),
                  'pintle_pivot_rel': to_e(piv), 'ring_gunner_rel': to_e(V((0, 0, RING_GUNNER_Z - RING_PIVOT.z))),
                  'pintle_gunner_rel': to_e(pitch + UAZ_GUNNER), 'pintle_pitch_rel': to_e(pitch),
                  'mk19_offset': to_e(MK19_OFFSET)}
info['model_materials'] = USED_MATS
json.dump(info, open(INFO, 'w'), indent=1)
if OUT_BLEND:
    bpy.ops.wm.save_as_mainfile(filepath=OUT_BLEND)
log('done')
