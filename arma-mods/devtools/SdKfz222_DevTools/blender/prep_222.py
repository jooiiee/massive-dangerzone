"""Prepare the Sd.Kfz. 222 (Arbuzz747, Sketchfab e44b183694e042a6b78ff8b57f8701f4, CC BY) for Enfusion.

usage: blender -b --factory-startup --python prep_222.py -- <out model dir> <info.json> [--blend <out.blend>]
       [--renders <dir>] [--no-export]

Coordinates: final Blender space = source scaled to 4.80 m, turned 180 deg (gun forward = +Y), tyres on z=0,
centred on the wheel track (X) and between the axles (Y). Enfusion model space = (x, z, y).
Models written to <out model dir> (Assets/Vehicles/Wheeled/SdKfz222):
  SK222.fbx           hull (+ interior), wheel bone chains (sk_* names), UCX colliders, memory bones
  SK222_Wheel_<k>.fbx one per wheel (tyre, hub cap, nuts), origin at the wheel centre
  SK222_Turret.fbx    turret shell, grille, antenna + crew/gun bones; origin = turret ring centre on the roof
  SK222_Gun.fbx       2 cm gun + coax MG barrel; origin = trunnion (pitch pivot)
Moving parts are separate models in slots (the FBX importer merges meshes parented to bones - A-29 lesson);
every bone keeps a tiny '<bone>_anchor' triangle so it survives import.
"""
import bpy, bmesh, mathutils, math, sys, json, os
from mathutils import Vector as V

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common222 as C

argv = sys.argv[sys.argv.index('--') + 1:]
OUT_DIR, INFO = argv[0], argv[1]
opt = lambda k: argv[argv.index(k) + 1] if k in argv else None
OUT_BLEND, RENDERS = opt('--blend'), opt('--renders')
os.makedirs(OUT_DIR, exist_ok=True)


def log(*a):
    print('[prep]', *a)


# ------------------------------------------------------------------ CONFIG
# part indices from list_parts.py (deterministic import order), checked against their triangle counts below
HULL_PART = 0
TURRET_PARTS = {146: 166, 150: 178, 151: 26, 152: 26, 153: 26}
REMOVED_PARTS = {147: 266}                                   # anti-grenade grille frame (user: remove it)
GUN_PARTS = {148: 428, 149: 90}
TYRES = {'L01': 3, 'R01': 87, 'L02': 54, 'R02': 71}       # L = -X, 01 = front axle
DRIVER_VISOR = 53                                          # front plate, driver side (left)
# seated crew: pivot = character root on the seat; eye = pivot + EYE_OFS (estimate from the BRDM-2 driver pose,
# checked in game later). Blender axes (x, fwd, up).
EYE_OFS = V((0, 0.10, 0.68))
BRDM_WHEEL_FROM_DRIVER = V((0.046, 0.367, 0.447))         # BRDM-2 v_steering_wheel - driver_idle
STEER_FROM_DRIVER = V((0.046, 0.27, 0.42))                # near the BRDM-2 grip height; 2 cm lower than first built (user 2026-10-13: rim clipped the glacis)
STEER_R, STEER_TILT = 0.15, 60                             # wheel radius (was 0.17: rim top 1 cm inside the plate, blender/steer_clearance.py), rim tilt from vertical
VISOR_OPEN_DEG = 70
VISOR_OPEN_H = 0.24                                        # opening height (real flap 0.11); 0.15 -> 0.24 down for the lower, leaned-back driver (2026-10-14)
RING_APOTHEM = 0.60                                        # octagonal opening in the roof under the turret
GM = {'hull': 'metal_5mm_1950188BB10D20EA', 'inner': 'metal_3mm_EDB153DC99889624',
      'tyre': 'rubber_tire_8mm_min_FF2E0B286EC56463',
      # armour (user 2026-10-13: the driver was shot through the plate - the hull was generic metal_5mm). Vanilla
      # armour game materials like the BRDM-2 (armor_7mm/10mm). User: "better than the real WW2 armour, AK bullets must
      # not get through, but it should not stop everything". Bullet PenetrationDepth (mm armour steel): AK 7.62x39 up to
      # 5.4, 5.45x39 AP 7N39 9, 5.56 AP 12, 7.62x51/54 AP 10, 12.7 AP 19-21, 14.5 API 20 -> front 20 mm, rest 14 mm:
      # every rifle round stops, HMG/14.5 and AT weapons still go through (real 222: 14.5 front, 8 sides).
      'armor_front': 'armor_20mm_33CE4B76B338E44F', 'armor_side': 'armor_14mm_clamp_436E9BE1E8BD1D53'}
G_BODY, G_HULL, G_FLAP, G_TURRET, G_GUN, G_REMOVED, G_WHEEL = 0, 1, 2, 3, 4, 5, 10   # face groups (wheels 10..13)
WKEYS = list(TYRES)

# ------------------------------------------------------------------ load + transform
body, scale = C.import_source()
me = body.data
for ca in list(me.color_attributes):
    me.color_attributes.remove(ca)
me.uv_layers[0].name = 'UVMap'
me.materials[0].name = 'SK222_Body'
parts = C.loose_parts(body)
for idx, tris in list(TURRET_PARTS.items()) + list(GUN_PARTS.items()) + list(REMOVED_PARTS.items()):
    assert parts[idx][3] == tris, ('part order changed', idx, parts[idx][3], tris)
for k, i in TYRES.items():
    assert parts[i][3] == 680, ('tyre', k, parts[i][3])


def ctr(i):
    return (parts[i][1] + parts[i][2]) / 2


# centre on the track and between the axles
wc = {k: ctr(i) for k, i in TYRES.items()}
shift = V((-(wc['L01'].x + wc['R01'].x) / 2, -(wc['L01'].y + wc['L02'].y) / 2, 0))
me.transform(mathutils.Matrix.Translation(shift))
parts = [(c, mn + shift, mx + shift, t) for c, mn, mx, t in parts]
wc = {k: ctr(i) for k, i in TYRES.items()}
WHEEL_R = max((parts[i][2].z - parts[i][1].z) / 2 for i in TYRES.values())
log('scale', round(scale, 5), 'shift', tuple(round(x, 3) for x in shift), 'wheel radius', round(WHEEL_R, 3))
log('wheels', {k: tuple(round(x, 3) for x in v) for k, v in wc.items()})

# ------------------------------------------------------------------ classify parts -> per-face group layer
pgroup = {HULL_PART: G_HULL, DRIVER_VISOR: G_FLAP}
for i in TURRET_PARTS:
    pgroup[i] = G_TURRET
for i in GUN_PARTS:
    pgroup[i] = G_GUN
for i in REMOVED_PARTS:
    pgroup[i] = G_REMOVED
for n, k in enumerate(WKEYS):
    c = wc[k]
    for i, (comp, mn, mx, t) in enumerate(parts):
        pc = (mn + mx) / 2
        # tyre, hub cap and wheel nuts: outboard, within the tyre disc
        if i not in pgroup and abs(pc.x - c.x) < 0.16 and math.hypot(pc.y - c.y, pc.z - c.z) < WHEEL_R \
                and max(mx - mn) < 0.95:
            pgroup[i] = G_WHEEL + n
    log('wheel', k, 'parts', sorted(i for i, g in pgroup.items() if g == G_WHEEL + n))
vgroup = {}
for i, p in enumerate(parts):
    for v in p[0]:
        vgroup[v] = pgroup.get(i, G_BODY)
bm = bmesh.new(); bm.from_mesh(me)
glay = bm.faces.layers.int.new('grp')
for f in bm.faces:
    f[glay] = vgroup[f.verts[0].index]

# ------------------------------------------------------------------ pivots and crew points
tur_mn, tur_mx = parts[146][1], parts[146][2]
TURRET_PIVOT = V(((tur_mn.x + tur_mx.x) / 2, (tur_mn.y + tur_mx.y) / 2, tur_mn.z))
gun_v = [me.vertices[v].co.copy() for v in parts[148][0]]
barrel = [p for p in gun_v if p.y > tur_mx.y + 0.05]
bx = sum(p.x for p in barrel) / len(barrel); bz = sum(p.z for p in barrel) / len(barrel)
TRUNNION = V((bx, tur_mx.y - 0.12, bz))          # 12 cm behind the turret front face, on the barrel axis
MUZZLE = V((bx, max(p.y for p in gun_v), bz))
mg_v = [me.vertices[v].co.copy() for v in parts[149][0]]
MG_MUZZLE = V((sum(p.x for p in mg_v) / len(mg_v), max(p.y for p in mg_v), sum(p.z for p in mg_v) / len(mg_v)))
vis_mn, vis_mx = parts[DRIVER_VISOR][1], parts[DRIVER_VISOR][2]
VISOR_C = (vis_mn + vis_mx) / 2
DRIVER_EYE = V((VISOR_C.x, VISOR_C.y - 0.20, VISOR_C.z - 0.04))   # head clear of the sloped front plate
DRIVER = DRIVER_EYE - EYE_OFS
STEERING = DRIVER + STEER_FROM_DRIVER
GUNNER_EYE = TURRET_PIVOT + V((-0.30, 0.05, 0.27))     # left of the gun, eyes level with the turret rim
GUNNER = GUNNER_EYE - EYE_OFS
fmt = lambda v: tuple(round(x, 3) for x in v)
log('turret pivot', fmt(TURRET_PIVOT), 'trunnion', fmt(TRUNNION), 'muzzle', fmt(MUZZLE), 'mg muzzle', fmt(MG_MUZZLE))
log('driver', fmt(DRIVER), 'eye', fmt(DRIVER_EYE), 'steering', fmt(STEERING), 'visor', fmt(VISOR_C))
log('gunner', fmt(GUNNER), 'eye', fmt(GUNNER_EYE))

# ------------------------------------------------------------------ open the driver's visor
# cut a rectangular opening into the front plate behind the flap, then swing the flap up about its top edge
# larger than the real slit on purpose: the driver's only view out (user priority: driver can see well)
OPEN_W, OPEN_H = (vis_mx.x - vis_mn.x) * 0.95, VISOR_OPEN_H
ox0, ox1 = VISOR_C.x - OPEN_W / 2, VISOR_C.x + OPEN_W / 2
oz1 = min(VISOR_C.z + OPEN_H / 2, vis_mx.z + 0.01)
oz0 = oz1 - OPEN_H


def near_plate(f):
    c = f.calc_center_median()
    return f[glay] == G_HULL and c.y > VISOR_C.y - 0.35 and ox0 - 0.4 < c.x < ox1 + 0.4 and oz0 - 0.4 < c.z < oz1 + 0.4


for co, no in (((ox0, 0, 0), (1, 0, 0)), ((ox1, 0, 0), (1, 0, 0)), ((0, 0, oz0), (0, 0, 1)), ((0, 0, oz1), (0, 0, 1))):
    fs = [f for f in bm.faces if near_plate(f)]
    geom = fs + list({e for f in fs for e in f.edges}) + list({v for f in fs for v in f.verts})
    bmesh.ops.bisect_plane(bm, geom=geom, plane_co=V(co), plane_no=V(no))
hole = [f for f in bm.faces if near_plate(f) and ox0 < f.calc_center_median().x < ox1
        and oz0 < f.calc_center_median().z < oz1 and abs(f.normal.y) > 0.2]
log('visor opening faces', len(hole), 'size', round(OPEN_W, 3), 'x', round(OPEN_H, 3))
bmesh.ops.delete(bm, geom=hole, context='FACES_ONLY')
hinge = V((VISOR_C.x, vis_mn.y, vis_mx.z))
Mflap = mathutils.Matrix.Translation(hinge) @ mathutils.Matrix.Rotation(math.radians(VISOR_OPEN_DEG), 4, 'X') \
    @ mathutils.Matrix.Translation(-hinge)
for v in {v for f in bm.faces if f[glay] == G_FLAP for v in f.verts}:
    v.co = Mflap @ v.co

# ------------------------------------------------------------------ turret ring opening in the hull roof
# octagon (apothem RING_APOTHEM) around the turret axis, hidden under the turret walls
def in_ring(c, slack=0.0):
    d = c - TURRET_PIVOT
    a = RING_APOTHEM + slack
    return abs(d.x) < a and abs(d.y) < a and abs(d.x + d.y) / math.sqrt(2) < a and abs(d.x - d.y) / math.sqrt(2) < a


def roof_face(f, slack):
    c = f.calc_center_median()
    return f[glay] == G_HULL and abs(c.z - TURRET_PIVOT.z) < 0.08 and in_ring(c, slack)


s2 = 1 / math.sqrt(2)
for no in ((1, 0, 0), (0, 1, 0), (s2, s2, 0), (s2, -s2, 0)):
    for sgn in (1, -1):
        fs = [f for f in bm.faces if roof_face(f, 0.6)]
        geom = fs + list({e for f in fs for e in f.edges}) + list({v for f in fs for v in f.verts})
        bmesh.ops.bisect_plane(bm, geom=geom, plane_co=TURRET_PIVOT + V(no) * RING_APOTHEM * sgn, plane_no=V(no))
roof_hole = [f for f in bm.faces if roof_face(f, -0.005) and abs(f.normal.z) > 0.7]
log('turret ring opening faces', len(roof_hole))
bmesh.ops.delete(bm, geom=roof_hole, context='FACES_ONLY')
bm.to_mesh(me); bm.free(); me.update()


# ------------------------------------------------------------------ split into models
def extract(name, groups, origin=V((0, 0, 0))):
    """Copy of body keeping only faces whose group is in groups, moved so origin becomes (0,0,0)."""
    m2 = me.copy(); m2.name = name
    o = bpy.data.objects.new(name, m2)
    bpy.context.scene.collection.objects.link(o)
    b = bmesh.new(); b.from_mesh(m2)
    lay = b.faces.layers.int['grp']
    drop = [f for f in b.faces if f[lay] not in groups]
    bmesh.ops.delete(b, geom=drop, context='FACES')
    bmesh.ops.delete(b, geom=[v for v in b.verts if not v.link_faces], context='VERTS')
    b.to_mesh(m2); b.free()
    m2.transform(mathutils.Matrix.Translation(-origin))
    return o


turret = extract('SK222_Turret', {G_TURRET}, TURRET_PIVOT)
gun = extract('SK222_Gun', {G_GUN}, TRUNNION)
wheels = {k: extract('SK222_Wheel_' + k, {G_WHEEL + n}, wc[k]) for n, k in enumerate(WKEYS)}
hull_obj = extract('SK222', {G_BODY, G_HULL, G_FLAP})
bpy.data.objects.remove(body, do_unlink=True)
for o in [turret, gun, hull_obj] + list(wheels.values()):
    log('model', o.name, 'tris', sum(len(p.vertices) - 2 for p in o.data.polygons))

info = {'scale': scale, 'shift': list(shift), 'bones': {}, 'points': {}, 'models': {}}


def to_e(v):
    return [round(v.x, 4), round(v.z, 4), round(v.y, 4)]


def point(name, v):
    info['points'][name] = to_e(v)


for k, v in (('turret_pivot', TURRET_PIVOT), ('trunnion', TRUNNION), ('muzzle', MUZZLE), ('mg_muzzle', MG_MUZZLE),
             ('driver', DRIVER), ('driver_eye', DRIVER_EYE), ('steering', STEERING), ('gunner', GUNNER),
             ('gunner_eye', GUNNER_EYE),
             ('visor', VISOR_C)):
    point(k, v)
for k in WKEYS:
    point('wheel_' + k, wc[k])
info['wheel_radius'] = round(WHEEL_R, 4)
info['steering_r'], info['steering_tilt'] = STEER_R, STEER_TILT


# ------------------------------------------------------------------ clearance probes (ray casts against the hull)
def clearances(p):
    dg = bpy.context.evaluated_depsgraph_get()
    out = {}
    for name, d in (('up', (0, 0, 1)), ('fwd', (0, 1, 0)), ('back', (0, -1, 0)), ('left', (-1, 0, 0)),
                    ('right', (1, 0, 0)), ('down', (0, 0, -1))):
        hit, loc, *_ = bpy.context.scene.ray_cast(dg, p, V(d))
        out[name] = round((loc - p).length, 3) if hit else None
    return out


# turret at its place for the probes
turret.location = TURRET_PIVOT; gun.location = TRUNNION
bpy.context.view_layer.update()
for n, p in (('driver_eye', DRIVER_EYE), ('gunner_eye', GUNNER_EYE),
             ('steering', STEERING), ('driver_seat', DRIVER)):
    info.setdefault('clearance', {})[n] = clearances(p)
    log('clearance', n, info['clearance'][n])

turret.location = (0, 0, 0); gun.location = (0, 0, 0)
bpy.context.view_layer.update()


# steering wheel: lower it until every rim point is >= 2.5 cm under the hull plate above it (the glacis is shallow)
def rim_points(c):
    t_ = math.radians(STEER_TILT)
    return [c + V((STEER_R * math.cos(a), STEER_R * math.sin(a) * math.sin(t_), STEER_R * math.sin(a) * math.cos(t_)))
            for a in [2 * math.pi * i / 24 for i in range(24)]]


dg_ = bpy.context.evaluated_depsgraph_get()
for step in range(30):
    worst = 9.0
    for q in rim_points(STEERING):
        hit, loc, *_ = bpy.context.scene.ray_cast(dg_, q, V((0, 0, 1)))
        if hit:                             # a miss = straight up through the open visor slot: nothing to hit
            worst = min(worst, (loc - q).length)
    if worst >= 0.025 + 0.013:          # rim tube radius 13 mm
        break
    STEERING = STEERING - V((0, 0, 0.01))
log('steering wheel centre', fmt(STEERING), 'rim clearance to the plate above', round(worst, 3))
info['points']['steering'] = to_e(STEERING)

# ================================================================== interior (functional, low-poly)
FLOOR_Z = DRIVER.z - 0.085            # just above the chassis plate (driver seat probe hit 0.097 below)
Y_BULK = TURRET_PIVOT.y - 0.90        # engine bulkhead behind the turret crew
MATS = {}
for n, rgb in (('SK222_Interior', (0.31, 0.33, 0.24)), ('SK222_Seat', (0.09, 0.07, 0.05)),
               ('SK222_Metal', (0.05, 0.05, 0.048)), ('SK222_Dash', (1, 1, 1))):
    m = bpy.data.materials.new(n); m.diffuse_color = (*rgb, 1); MATS[n] = m
INTERIOR_OBJS, TURRET_OBJS = [], []


def box_uv(me_, scale_m=1.0):
    """Box-projected UVs, 1 UV unit = scale_m metres (tileable 1 m vanilla paint textures)."""
    uv = me_.uv_layers.get('UVMap') or me_.uv_layers.new(name='UVMap')
    for p in me_.polygons:
        n = p.normal
        ax = max(range(3), key=lambda i: abs(n[i]))
        for li in p.loop_indices:
            co = me_.vertices[me_.loops[li].vertex_index].co
            u, v = [(co.y, co.z), (co.x, co.z), (co.x, co.y)][ax]
            uv.data[li].uv = (u / scale_m, v / scale_m)


def new_obj(name, b, mat, uv=True, into=INTERIOR_OBJS):
    m_ = bpy.data.meshes.new(name)
    b.to_mesh(m_); b.free()
    m_.materials.append(MATS[mat])
    if uv:
        box_uv(m_)
    o = bpy.data.objects.new(name, m_)
    bpy.context.scene.collection.objects.link(o)
    into.append(o)
    return o


def add_box(name, c, size, mat, rot=None, into=INTERIOR_OBJS):
    b = bmesh.new()
    bmesh.ops.create_cube(b, size=1.0)
    for v in b.verts:
        p = V((v.co.x * size[0], v.co.y * size[1], v.co.z * size[2]))
        v.co = (rot @ p if rot else p) + c
    return new_obj(name, b, mat, into=into)


def add_cyl(name, a, bpt, r, mat, n=10, into=INTERIOR_OBJS):
    """Cylinder from point a to point bpt."""
    b = bmesh.new()
    d = (bpt - a); L = d.length
    q = V((0, 0, 1)).rotation_difference(d.normalized())
    bmesh.ops.create_cone(b, cap_ends=True, segments=n, radius1=r, radius2=r, depth=L)
    for v in b.verts:
        v.co = q @ (v.co + V((0, 0, L / 2))) + a
    return new_obj(name, b, mat, into=into)


def convex2d(pts):
    pts = sorted(set((round(p[0], 4), round(p[1], 4)) for p in pts))
    if len(pts) < 3:
        return pts
    cross = lambda o, a, b: (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0])
    lo, hi = [], []
    for p in pts:
        while len(lo) >= 2 and cross(lo[-2], lo[-1], p) <= 0:
            lo.pop()
        lo.append(p)
    for p in reversed(pts):
        while len(hi) >= 2 and cross(hi[-2], hi[-1], p) <= 0:
            hi.pop()
        hi.append(p)
    return lo[:-1] + hi[:-1]


def clip_poly(poly, keep):
    """Sutherland-Hodgman against a half plane keep(p) -> signed distance (>= 0 kept)."""
    out = []
    for i in range(len(poly)):
        a, b = poly[i], poly[(i + 1) % len(poly)]
        da, db = keep(a), keep(b)
        if da >= 0:
            out.append(a)
        if (da >= 0) != (db >= 0):
            t = da / (da - db)
            out.append((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t))
    return out


def hull_section(plane_co, plane_no):
    """Points where the hull shell (G_HULL faces of the body model) crosses a plane."""
    b = bmesh.new(); b.from_mesh(hull_obj.data)
    lay = b.faces.layers.int['grp']
    bmesh.ops.delete(b, geom=[f for f in b.faces if f[lay] != G_HULL], context='FACES')
    res = bmesh.ops.bisect_plane(b, geom=b.verts[:] + b.edges[:] + b.faces[:], plane_co=plane_co, plane_no=plane_no)
    pts = [g.co.copy() for g in res['geom_cut'] if isinstance(g, bmesh.types.BMVert)]
    b.free()
    return pts


def poly_face(name, pts3, mat, normal):
    """One polygon whose normal points along `normal` (Enfusion materials are one-sided)."""
    b = bmesh.new()
    f = b.faces.new([b.verts.new(p) for p in pts3])
    b.normal_update()
    if f.normal.dot(V(normal)) < 0:
        f.normal_flip()
    return new_obj(name, b, mat)


# --- inner skin: hull shell duplicated 12 mm inward, reversed, painted ivory (box-projected tileable paint)
b = bmesh.new(); b.from_mesh(hull_obj.data)
lay = b.faces.layers.int['grp']
bmesh.ops.delete(b, geom=[f for f in b.faces if f[lay] != G_HULL], context='FACES')
bmesh.ops.delete(b, geom=[v for v in b.verts if not v.link_faces], context='VERTS')
b.normal_update()
# the hull's normals point outwards (it renders correctly from outside): move against them. (A "towards the centre
# axis" rule pushed the sloped lower front plate outwards - the ivory skin showed on the nose.)
for v in b.verts:
    v.co -= v.normal * 0.012
bmesh.ops.reverse_faces(b, faces=b.faces[:])
skin = new_obj('int_skin', b, 'SK222_Interior')
# turret walls: same inner skin (one-sided materials would let the gunner see through the walls)
b = bmesh.new(); b.from_mesh(turret.data)
bmesh.ops.delete(b, geom=[f for f in b.faces if f.calc_center_median().z > 0.30 or
                          math.hypot(*f.calc_center_median().xy) < 0.45], context='FACES')
bmesh.ops.delete(b, geom=[v for v in b.verts if not v.link_faces], context='VERTS')
for v in b.verts:
    r = V((v.co.x, v.co.y, 0))
    v.co -= r.normalized() * 0.012 if r.length > 0 else V((0, 0, 0))
bmesh.ops.reverse_faces(b, faces=b.faces[:])
new_obj('tur_skin', b, 'SK222_Interior', into=TURRET_OBJS)

# --- floor (hull section at FLOOR_Z, from the bulkhead forward)
sec = hull_section(V((0, 0, FLOOR_Z)), V((0, 0, 1)))
poly = convex2d([(p.x, p.y) for p in sec])
poly = clip_poly(poly, lambda p: p[1] - Y_BULK)
# the convex section overshoots the narrowing nose (stuck out of the lower front plate): stop ahead of the pedals
poly = clip_poly(poly, lambda p: (DRIVER.y + 0.72) - p[1])
poly = [(x * 0.985, y) for x, y in poly]
poly_face('int_floor', [V((x, y, FLOOR_Z)) for x, y in poly], 'SK222_Interior', (0, 0, 1))
# --- engine bulkhead (hull section at Y_BULK, above the floor)
sec = hull_section(V((0, Y_BULK, 0)), V((0, 1, 0)))
poly = convex2d([(p.x, p.z) for p in sec])
poly = clip_poly(poly, lambda p: p[1] - FLOOR_Z)
poly = clip_poly(poly, lambda p: TURRET_PIVOT.z - 0.005 - p[1])
poly = [(x * 0.985, z) for x, z in poly]
poly_face('int_bulkhead', [V((x, Y_BULK, z)) for x, z in poly], 'SK222_Interior', (0, 1, 0))
log('floor/bulkhead built', FLOOR_Z, Y_BULK)

# --- driver station
seat_top = DRIVER.z - 0.02
add_box('int_drv_cushion', V((DRIVER.x, DRIVER.y + 0.04, seat_top - 0.04)), (0.40, 0.40, 0.08), 'SK222_Seat')
add_box('int_drv_seatframe', V((DRIVER.x, DRIVER.y + 0.04, (FLOOR_Z + seat_top - 0.08) / 2)),
        (0.30, 0.30, max(0.02, seat_top - 0.08 - FLOOR_Z)), 'SK222_Metal')
back_rot = mathutils.Matrix.Rotation(math.radians(-10), 3, 'X')
add_box('int_drv_back', DRIVER + V((0, -0.19, 0.25)), (0.40, 0.06, 0.42), 'SK222_Seat', rot=back_rot)
# steering column: from the hub forward/down along the wheel axis
STEER_AXIS = V((0, math.cos(math.radians(STEER_TILT)), -math.sin(math.radians(STEER_TILT))))  # hub -> dash
col_end = STEERING + STEER_AXIS * 0.40
add_cyl('int_steer_column', STEERING + STEER_AXIS * 0.03, col_end, 0.022, 'SK222_Metal')
# dashboard panel to the right of the column, facing the driver's eye
dash_c = DRIVER + V((0.23, 0.50, 0.45))       # fixed under the glacis (0.507 high poked through), right of the column
dn = (DRIVER_EYE - dash_c).normalized()
dash_rot = V((0, -1, 0)).rotation_difference(dn).to_matrix()
add_box('int_dash_box', dash_c - dn * 0.04, (0.34, 0.07, 0.14), 'SK222_Metal', rot=dash_rot)
# gauge face: a quad on the panel front with the generated gauge texture (UV 0..1)
b = bmesh.new()
hw, hh = 0.16, 0.06
corners = [V((-hw, 0, -hh)), V((hw, 0, -hh)), V((hw, 0, hh)), V((-hw, 0, hh))]
vs = [b.verts.new(dash_rot @ c + dash_c - dn * 0.004) for c in corners]
f = b.faces.new(vs)
dash_face = new_obj('int_dash_face', b, 'SK222_Dash', uv=False)
uvl = dash_face.data.uv_layers.new(name='UVMap')
for li, uvv in zip(dash_face.data.polygons[0].loop_indices, ((0, 0), (1, 0), (1, 1), (0, 1))):
    uvl.data[li].uv = uvv
if dash_face.data.polygons[0].normal.dot(dn) < 0:
    dash_face.data.flip_normals()
# pedals and levers
for i, dx in enumerate((-0.11, 0.0, 0.12)):
    c = V((DRIVER.x + dx, DRIVER.y + 0.56, FLOOR_Z + 0.12))
    add_box('int_pedal%d' % i, c, (0.05, 0.02, 0.10), 'SK222_Metal', rot=mathutils.Matrix.Rotation(math.radians(30), 3, 'X'))
    add_cyl('int_pedal_arm%d' % i, c + V((0, 0.02, -0.05)), c + V((0, 0.10, -0.11)), 0.008, 'SK222_Metal', n=6)
gear = V((DRIVER.x + 0.26, DRIVER.y + 0.22, FLOOR_Z))
add_cyl('int_gear_lever', gear, gear + V((0, -0.05, 0.42)), 0.011, 'SK222_Metal', n=6)
add_box('int_gear_knob', gear + V((0, -0.05, 0.44)), (0.04, 0.04, 0.04), 'SK222_Seat')
hb = V((DRIVER.x - 0.26, DRIVER.y + 0.15, FLOOR_Z))
add_cyl('int_handbrake', hb, hb + V((0, 0.06, 0.36)), 0.011, 'SK222_Metal', n=6)

# --- turret crew seats (in the turret model: they turn with the turret), hung from the ring
for name, piv in (('gunner', GUNNER),):
    lp = piv - TURRET_PIVOT
    top = lp.z - 0.02
    add_box('tur_%s_cushion' % name, V((lp.x, lp.y + 0.03, top - 0.03)), (0.30, 0.30, 0.06), 'SK222_Seat', into=TURRET_OBJS)
    add_cyl('tur_%s_post' % name, V((lp.x, lp.y - 0.08, top - 0.06)), V((lp.x * 1.25, (lp.y - 0.08) * 1.0, -0.02)),
            0.018, 'SK222_Metal', into=TURRET_OBJS)
    add_box('tur_%s_back' % name, V((lp.x, lp.y - 0.15, top + 0.16)), (0.28, 0.04, 0.22), 'SK222_Seat',
            rot=mathutils.Matrix.Rotation(math.radians(-8), 3, 'X'), into=TURRET_OBJS)
# turret ring (inner face of the ring opening) so the cut roof edge is not paper thin
ring = bmesh.new()
nseg = 24
ra = RING_APOTHEM / math.cos(math.pi / 8) * 0.98
for i in range(nseg):
    a0, a1 = 2 * math.pi * i / nseg, 2 * math.pi * (i + 1) / nseg
    p = [V((ra * math.cos(a0), ra * math.sin(a0), 0.0)), V((ra * math.cos(a1), ra * math.sin(a1), 0.0)),
         V((ra * math.cos(a1), ra * math.sin(a1), -0.06)), V((ra * math.cos(a0), ra * math.sin(a0), -0.06))]
    ring.faces.new([ring.verts.new(q) for q in p])
bmesh.ops.remove_doubles(ring, verts=ring.verts, dist=1e-4)
new_obj('tur_ring', ring, 'SK222_Metal', into=TURRET_OBJS)


# --- steering wheel model (own model in a slot on sk_steering_wheel; spin axis = local Y = Blender Z, the vanilla
# convention: vanilla steering_wheel_placeholder.pap turns the bone about local Y, M998 v_steering_wheel frame)
def steering_wheel_model():
    b = bmesh.new()
    R, r, n, m = STEER_R, 0.013, 20, 6
    rings = []
    for i in range(n):
        a = 2 * math.pi * i / n
        cen = V((R * math.cos(a), R * math.sin(a), 0))
        rad = V((math.cos(a), math.sin(a), 0))
        rings.append([b.verts.new(cen + (rad * math.cos(2 * math.pi * j / m) + V((0, 0, 1)) * math.sin(2 * math.pi * j / m)) * r)
                      for j in range(m)])
    for i in range(n):
        for j in range(m):
            b.faces.new((rings[i][j], rings[i][(j + 1) % m], rings[(i + 1) % n][(j + 1) % m], rings[(i + 1) % n][j]))
    o = new_obj('SK222_SteeringWheel', b, 'SK222_Metal', into=[])
    parts_ = [o]
    for k in range(3):
        a = 2 * math.pi * k / 3 - math.pi / 2
        parts_.append(add_cyl('sw_spoke%d' % k, V((0, 0, 0)), V((R * math.cos(a), R * math.sin(a), 0)), 0.008,
                              'SK222_Metal', n=6, into=[]))
    parts_.append(add_cyl('sw_hub', V((0, 0, -0.02)), V((0, 0, 0.03)), 0.03, 'SK222_Metal', n=10, into=[]))
    bpy.ops.object.select_all(action='DESELECT')
    for p in parts_:
        p.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.join()
    return o


steer_wheel = steering_wheel_model()


# --- iron sight on top of the KwK (FIXLIST 9, user 2026-10-13: "a simple ironsight on top of the main gun", like the
# Integrity SPG-9: first turret sight = plain 3D sight through it, "change sights" goes to the 4x20 scope).
# Gun-local Blender coords (x right, y forward, z up; origin = trunnion on the bore). Sight line IRON_H above the bore:
# low enough that the front blade stays below the 2.6x scope view (scope camera 0.20 above the bore).
IRON_H, IRON_REAR_Y, IRON_FRONT_Y = 0.09, -0.30, 0.60     # user 2026-10-13: 1 cm lower than the first 0.10
JACKET_TOP, BARREL_TOP = 0.0455, 0.025                     # measured radii (gun-local) at the rear post / front clamp


def torus_arc(name, centre, R, r, a0, a1, n=24, m=6, closed=False):
    """Tube along an arc in the gun's x/z plane (normal = bore axis, Blender Y), angles in radians."""
    b = bmesh.new()
    rings = []
    steps = n if closed else n + 1
    for i in range(steps):
        a = a0 + (a1 - a0) * i / n
        cen = centre + V((R * math.cos(a), 0, R * math.sin(a)))
        rad = V((math.cos(a), 0, math.sin(a)))
        rings.append([b.verts.new(cen + (rad * math.cos(2 * math.pi * j / m) + V((0, 1, 0)) * math.sin(2 * math.pi * j / m)) * r)
                      for j in range(m)])
    for i in range(n if closed else n):
        i2 = (i + 1) % len(rings)
        for j in range(m):
            b.faces.new((rings[i][j], rings[i][(j + 1) % m], rings[i2][(j + 1) % m], rings[i2][j]))
    return new_obj(name, b, 'SK222_Metal', into=[])


def iron_sight_parts():
    """Front sight only (user 2026-10-13, after trying an M2-style rear ring with/without cross: "remove the rear ring
    entirely, keep only the front sight"): post with protective ears (AR style). The sight camera sits on the line
    from the post tip back along the bore (IRON_REAR_Y only sets the camera distance now)."""
    parts_ = []
    # front: clamp on the barrel, neck, U-shaped ears open at the top, post whose tip is the sight line
    c_front = V((0, IRON_FRONT_Y, IRON_H))
    RE, ear_up = 0.014, 0.012
    parts_.append(add_box('iron_front_clamp', V((0, IRON_FRONT_Y, BARREL_TOP)), (0.03, 0.03, 0.016), 'SK222_Metal', into=[]))
    neck_top = IRON_H - RE
    parts_.append(add_box('iron_front_neck', V((0, IRON_FRONT_Y, (BARREL_TOP + neck_top) / 2)), (0.014, 0.01, neck_top - BARREL_TOP + 0.004),
                          'SK222_Metal', into=[]))
    parts_.append(torus_arc('iron_front_ears', c_front, RE, 0.0025, math.pi, 2 * math.pi, n=16))
    for sx in (-1, 1):
        parts_.append(add_cyl('iron_front_horn', c_front + V((sx * RE, 0, 0)), c_front + V((sx * RE, 0, ear_up)), 0.0025,
                              'SK222_Metal', n=6, into=[]))
    parts_.append(add_box('iron_front_post', V((0, IRON_FRONT_Y, (neck_top + IRON_H) / 2)), (0.0035, 0.004, IRON_H - neck_top),
                          'SK222_Metal', into=[]))
    return parts_


iron_parts = iron_sight_parts()
bpy.ops.object.select_all(action='DESELECT')
for p in iron_parts:
    p.select_set(True)
gun.select_set(True)
bpy.context.view_layer.objects.active = gun
bpy.ops.object.join()
log('iron sight on the gun: line', IRON_H, 'above the bore, rear ring at', IRON_REAR_Y, 'front blade at', IRON_FRONT_Y)
info['iron_sight'] = {'height': IRON_H, 'rear': IRON_REAR_Y, 'front': IRON_FRONT_Y}


def e_frame(fwd_e, up_e):
    """Blender 3x3 for a bone whose Enfusion axes are Z=fwd_e, Y=up_e (X = Y x Z); Blender columns = (B(X), B(Z), B(Y))."""
    z = V(fwd_e).normalized(); y = V(up_e).normalized(); x = y.cross(z).normalized(); y = z.cross(x)
    bb = lambda v: V((v.x, v.z, v.y))
    return mathutils.Matrix((bb(x), bb(z), bb(y))).transposed()


t = math.radians(STEER_TILT)
# FIXLIST 6 (user 2026-10-12: wheel tilted wrong when turning): the BRDM-2 vehicle graph drives any bone named
# v_steering_wheel with ITS pose (it flipped ours 180 deg at rest and turned it about a tilted axis). The wheel model now
# hangs on sk_steering_wheel (unknown to the BRDM-2 graph), turned by the vanilla steering_wheel_placeholder.pap about
# local Y. Frame like the M998 wheel bone: X = vehicle right, Y = rim normal towards the driver and up, Z in the rim
# plane (up/forward). v_steering_wheel stays (old frame, no mesh) for the inherited horn context / driver IK.
STEER_FRAME_OLD = ((1, 0, 0), (0, math.sin(t), math.cos(t)))
STEER_FRAME = ((0, math.sin(t), math.cos(t)), (0, math.cos(t), -math.sin(t)))

# ================================================================== bones
GM_HULL, GM_INNER, GM_TYRE = GM['hull'], GM['inner'], GM['tyre']


def tri_mesh(name, mat):
    m_ = bpy.data.meshes.new(name)
    b = bmesh.new()
    vs = [b.verts.new(V(d)) for d in ((0, 0, 0), (0.001, 0, 0), (0, 0.001, 0))]
    b.faces.new(vs); b.to_mesh(m_); b.free()
    m_.materials.append(mat)
    o = bpy.data.objects.new(name, m_)
    bpy.context.scene.collection.objects.link(o)
    return o


BONES = {}


def make_bone(name, pivot, model, parent=None, frame=None):
    """EMPTY bone (pivot in the model's local space) with a tiny anchor triangle so the importer keeps it."""
    key = model + ':' + name
    e = bpy.data.objects.new(key, None)
    bpy.context.scene.collection.objects.link(e)
    e.empty_display_size = 0.1
    if parent:
        e.parent = BONES[model + ':' + parent]
    m = mathutils.Matrix.Translation(pivot)
    if frame:
        m = m @ e_frame(*frame).to_4x4()
    e.matrix_world = m
    bpy.context.view_layer.update()
    a = tri_mesh(key + '_anchor', MATS['SK222_Metal'])
    a.parent = e
    a.matrix_parent_inverse = mathutils.Matrix.Identity(4)
    BONES[key] = e
    info['bones'].setdefault(model, {})[name] = {'pivot': to_e(pivot), 'parent': parent, 'frame': frame}
    return e


# body: wheel bone chains named sk_* (vanilla vehicle graphs drive v_wheel_*; CarProcAnimComponent
# wheel_suspension.pap drives [wheel, suspension, rotator] - Jackal pattern)
for k in WKEYS:
    c = wc[k]
    make_bone('sk_susp_' + k, c, 'body')
    if k.endswith('01'):
        make_bone('sk_rot_' + k, c, 'body', parent='sk_susp_' + k)
        make_bone('sk_wheel_' + k, c, 'body', parent='sk_rot_' + k)
    else:
        make_bone('sk_wheel_' + k, c, 'body', parent='sk_susp_' + k)
make_bone('Socket_turret', TURRET_PIVOT, 'body')
make_bone('v_steering_wheel', STEERING, 'body', frame=STEER_FRAME_OLD)
make_bone('sk_steering_wheel', STEERING, 'body', frame=STEER_FRAME)
make_bone('driver_idle', DRIVER, 'body')
make_bone('driver_get_in', V((-1.25, DRIVER.y - 0.3, 0.0)), 'body')
make_bone('codriver_getin', V((1.25, TURRET_PIVOT.y, 0.0)), 'body')       # gunner entry (right side)
make_bone('codriver_idle', V((1.25, TURRET_PIVOT.y, 0.0)), 'body')
# hidden spare seat of the inherited BRDM-2 cargo compartment (unreachable; AI fallback only): right of the driver
make_bone('passenger_idle', V((0.30, DRIVER.y - 0.05, FLOOR_Z + 0.10)), 'body')
# lights / exhaust / sound points (positions of the model's lamps, see list_parts)
make_bone('Light_Front_L', V((-0.53, 2.02, 0.99)), 'body')
make_bone('Light_Front_R', V((0.53, 2.02, 0.99)), 'body')
make_bone('Indicator_Front_L', V((-0.50, 1.93, 0.83)), 'body')
make_bone('Indicator_Front_R', V((0.50, 1.93, 0.83)), 'body')
make_bone('Light_back_L', V((-0.40, -2.20, 1.02)), 'body')
make_bone('Light_back_R', V((0.42, -2.20, 1.02)), 'body')
make_bone('v_exhaust_L', V((-0.57, -1.95, 0.68)), 'body')
make_bone('v_exhaust_R', V((0.57, -1.95, 0.68)), 'body')
make_bone('v_handbrake', hb + V((0, 0.06, 0.36)), 'body')
make_bone('v_starter_button', dash_c, 'body')
make_bone('v_starter_switch', dash_c, 'body')
make_bone('v_gearshift', gear + V((0, -0.05, 0.44)), 'body')
make_bone('int_Light_socket', V((0.0, TURRET_PIVOT.y + 0.95, TURRET_PIVOT.z - 0.03)), 'body')
make_bone('v_dashboard_lights_switch', dash_c, 'body')
make_bone('v_light_switch', dash_c + V((0.12, 0, 0)), 'body')
# turret (origin = ring centre on the roof)
make_bone('v_turret_01', V((0, 0, 0)), 'turret')
make_bone('v_gun_01', TRUNNION - TURRET_PIVOT, 'turret')
make_bone('gunner_idle', GUNNER - TURRET_PIVOT, 'turret')
# gunner's hands: traverse/elevation handwheels left of the gun breech, at seated chest height
# gunner's hands: the vanilla BTR-70 handle offsets from gunner_idle (the BRDM-2/BTR gunner poses reach for them);
# handwheels drawn there. Blender axes (x, fwd, up).
H1 = GUNNER + V((0.19, 0.42, 0.48)) - TURRET_PIVOT     # v_turret_controler_handle_01 (right hand)
H2 = GUNNER + V((-0.26, 0.20, 0.63)) - TURRET_PIVOT    # v_turret_controler_handle_02 (left hand)
make_bone('v_turret_controler_handle_01', H1, 'turret')
make_bone('v_turret_controler_handle_02', H2, 'turret')
for n_, h in (('r', H1), ('l', H2)):
    add_cyl('tur_handwheel_' + n_, h + V((0.03, 0, 0)), h + V((0.06, 0, 0)), 0.07, 'SK222_Metal', n=12, into=TURRET_OBJS)
    add_cyl('tur_handwheel_shaft_' + n_, h + V((0.06, 0, 0)), V((TRUNNION.x - TURRET_PIVOT.x - 0.08, h.y, h.z)), 0.012,
            'SK222_Metal', n=6, into=TURRET_OBJS)
# gun (origin = trunnion): KPVT stand-in bones (projectiles leave from barrel_muzzle; the vanilla 50-round box hangs
# on slot_magazine - placed left of the breech like the 2 cm gun's 10-round magazine)
breech_y = min(p.y for p in gun_v) - TRUNNION.y
make_bone('barrel_muzzle', MUZZLE - TRUNNION, 'gun')
make_bone('barrel_chamber', V((0, breech_y + 0.35, 0)), 'gun')
make_bone('slot_magazine', V((-0.05, -0.10, -0.45)), 'gun')   # 50-rnd box (SKZ_KwK30_KPVT MagazinePosition) under the ring, below the gunner's sight line
make_bone('eye', V((-0.15, breech_y + 0.15, 0.08)), 'gun')
# coax MG (MG 34 / PKT stand-in): invisible model, only its bones (barrel part is in the gun model)
# The PKT model has no slot_magazine: its 250-round box hangs at the weapon origin. The coax weapon is attached
# COAX_ROOT below/behind the trunnion (inside the turret) and its bones are shifted back by the same amount.
COAX_ROOT = V((0, -0.25, -0.30))
make_bone('barrel_muzzle', (MG_MUZZLE - TRUNNION) - COAX_ROOT, 'coax')
make_bone('barrel_chamber', (V((MG_MUZZLE.x - TRUNNION.x, breech_y + 0.45, MG_MUZZLE.z - TRUNNION.z))) - COAX_ROOT, 'coax')
make_bone('slot_magazine', (V((MG_MUZZLE.x - TRUNNION.x, breech_y + 0.30, MG_MUZZLE.z - TRUNNION.z - 0.28))) - COAX_ROOT, 'coax')   # PKT box hangs below the gun, inside the turret
make_bone('eye', (V((MG_MUZZLE.x - TRUNNION.x, breech_y + 0.2, MG_MUZZLE.z - TRUNNION.z + 0.08))) - COAX_ROOT, 'coax')
for k, v in (('handle_01', H1 + TURRET_PIVOT), ('handle_02', H2 + TURRET_PIVOT), ('dash', dash_c), ('gear', gear),
             ('handbrake', hb)):
    point(k, v)
info['floor_z'], info['y_bulk'] = FLOOR_Z, Y_BULK


# ================================================================== colliders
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


def _hull_volume(points):
    b = _hull_bm(points)
    vol = b.calc_volume()
    b.free()
    return vol


def _bad_faces(b, tol=0.002):
    """Faces that make _is_convex fail (slivers, non-manifold edges, a vertex above the face)."""
    b.normal_update()
    bad = []
    for f in b.faces:
        c = f.calc_center_median(); n = f.normal
        if (f.calc_area() < 1e-4 or min(e.calc_length() for e in f.edges) < 0.005
                or any(l.calc_angle() < 0.01 for l in f.loops) or any(len(e.link_faces) != 2 for e in f.edges)
                or any((v.co - c).dot(n) > tol for v in b.verts)):
            bad.append(f)
    return bad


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


COLLIDERS = {'body': [], 'turret': [], 'gun': [], 'wheel': [], 'coax': []}


# max 32 vertices: in game a 62-vertex hull piece lost its whole top (in-game ray scan: covered only up to 1.22 m of
# 1.53 m, 2026-10-14) - the engine seems to keep only part of a big hull
def hull(name, pts, usage='VehicleFireView', gamemat=GM_HULL, max_verts=32, model='body'):
    grid = 0.02
    # merge near-coplanar hull faces first: dense shell sections on a flat plate give sliver triangles that failed the
    # convexity check, and the grid then grew until whole corners were lost (gunner open from the side, 2026-10-14)
    b0 = _hull_bm(pts)
    bmesh.ops.dissolve_limit(b0, angle_limit=math.radians(2), verts=b0.verts[:], edges=b0.edges[:])
    pts = [v.co.copy() for v in b0.verts if len(v.link_edges) >= 3]
    b0.free()
    # then drop, one at a time, a vertex of a degenerate (sliver) face - the one whose removal loses the least volume.
    # A global snap grid that grew on every failure lost whole corners of the big pieces.
    cells = {}
    for p in pts:
        cells.setdefault((round(p.x / 0.01), round(p.y / 0.01), round(p.z / 0.01)), p)
    pts = list(cells.values())
    removed = 0
    while True:
        b = _hull_bm(pts)
        pts = [v.co.copy() for v in b.verts]
        if len(b.verts) <= max_verts and _is_convex(b):
            break
        if len(pts) <= 4 or removed > 400:
            log('WARNING: hull still invalid', name)
            break
        cand = sorted({v.index for f in _bad_faces(b) for v in f.verts}) or list(range(len(pts)))
        b.free()
        full = _hull_volume(pts)
        best = min(cand, key=lambda i: full - _hull_volume(pts[:i] + pts[i + 1:]))
        pts = pts[:best] + pts[best + 1:]
        removed += 1
    grid = removed
    m_ = bpy.data.meshes.new(name)
    b.to_mesh(m_); b.free()
    o = bpy.data.objects.new(model + ':' + name, m_)
    bpy.context.scene.collection.objects.link(o)
    o.data.materials.append(bpy.data.materials.get(gamemat) or bpy.data.materials.new(gamemat))
    o['usage'] = usage
    COLLIDERS[model].append(o)
    info['models'].setdefault(model, {}).setdefault('colliders', []).append(name)
    log('collider', model, name, 'verts', len(m_.vertices), 'dropped', grid)
    return o


def box_pts(mn, mx):
    return [V((x, y, z)) for x in (mn[0], mx[0]) for y in (mn[1], mx[1]) for z in (mn[2], mx[2])]


def cyl_pts(c, r, a0, a1, n=12, axis='z'):
    out = []
    for i in range(n):
        a = 2 * math.pi * i / n
        for h in (a0, a1):
            if axis == 'z':
                out.append(V((c.x + r * math.cos(a), c.y + r * math.sin(a), h)))
            elif axis == 'x':
                out.append(V((h, c.y + r * math.cos(a), c.z + r * math.sin(a))))
            else:
                out.append(V((c.x + r * math.cos(a), h, c.z + r * math.sin(a))))
    return out


hv = [v.co.copy() for v in hull_obj.data.vertices]
# hull shell split along the length (convex pieces); wheels are separate entities
# Each piece = its vertices + cross-sections of the shell every 20 cm (and at both cuts): the long side plates are
# single faces with corners only at the ends, so vertices alone left the middle piece without sides - side rays reached
# the driver (`-skztest=armor`, 2026-10-13).
hy = [v.y for v in hv]


# The driver's visor slot must stay open to fire (user 2026-10-14: "should be able to shoot through"): a convex piece
# cannot have a hole, so the part of the front/mid pieces ahead of the driver's face is cut into below / above / left /
# right of the slot opening (ox0..ox1, oz0..oz1), leaving a free tunnel from the opening back to SLOT_BACK_Y.
# Each part = shell points inside its box + shell cross-sections on its box faces (same idea as the pieces themselves).
SLOT_BACK_Y = DRIVER_EYE.y - 0.25          # behind the driver's face
BIG = 9.0
SLOT_BOXES = (('lo', (-BIG, BIG), (-BIG, oz0)), ('hi', (-BIG, BIG), (oz1, BIG)),
              ('l', (-BIG, ox0), (oz0, oz1)), ('r', (ox1, BIG), (oz0, oz1)))


def box_points(pts, xr, yr, zr):
    """Points whose convex hull = (convex hull of the piece) cut to the box xr/yr/zr: piece points in the box, shell
    cross-sections on the box faces and samples along the box edges that lie inside the piece (the corners of an
    interior cut face are not shell points - without them the pieces shrank away from the cuts, 2026-10-14)."""
    inside = lambda p: xr[0] - 0.001 <= p.x <= xr[1] + 0.001 and yr[0] - 0.001 <= p.y <= yr[1] + 0.001         and zr[0] - 0.001 <= p.z <= zr[1] + 0.001
    out = [p for p in pts if inside(p)]
    for axis, rng in ((0, xr), (1, yr), (2, zr)):
        for lim in rng:
            if abs(lim) < BIG:
                no = V([1.0 if k == axis else 0.0 for k in range(3)])
                out += [p for p in hull_section(no * lim, no) if inside(p)]
    b = _hull_bm(pts)
    b.normal_update()
    planes = [(f.calc_center_median().copy(), f.normal.copy()) for f in b.faces]
    b.free()
    in_piece = lambda p: all((p - c).dot(n) <= 1e-4 for c, n in planes)
    lims = [(max(r[0], min(p[k] for p in pts)), min(r[1], max(p[k] for p in pts))) for k, r in enumerate((xr, yr, zr))]
    for k in range(3):                      # 12 box edges: 4 along each axis
        a, c = [j for j in range(3) if j != k]
        n = max(2, int((lims[k][1] - lims[k][0]) / 0.02) + 1)
        for va in lims[a]:
            for vc in lims[c]:
                for i in range(n):
                    q = [0.0, 0.0, 0.0]
                    q[k] = lims[k][0] + (lims[k][1] - lims[k][0]) * i / (n - 1)
                    q[a], q[c] = va, vc
                    q = V(q)
                    if in_piece(q):
                        out.append(q)
    return out


for name, y0, y1, gm in (('UCX_VS_Body_front', 1.05, 9, GM['armor_front']), ('UCX_VS_Body_mid', -0.95, 1.10, GM['armor_side']),
                         ('UCX_VS_Body_rear', -9, -0.90, GM['armor_side'])):
    lo, hi = max(y0, min(hy) + 0.01), min(y1, max(hy) - 0.01)
    planes = [lo + (hi - lo) * k / max(1, int((hi - lo) / 0.2)) for k in range(int((hi - lo) / 0.2) + 1)]
    sec = [p for y in planes for p in hull_section(V((0, y, 0)), V((0, 1, 0)))]
    pts = [p for p in list(hv) + sec if y0 - 0.001 <= p.y <= y1 + 0.001 and 0.38 <= p.z <= TURRET_PIVOT.z + 0.01 and abs(p.x) <= 1.0]
    log('hull piece', name, 'points', len(pts), 'from sections', len(sec), 'x span', round(min(p.x for p in pts), 2), round(max(p.x for p in pts), 2))
    if y1 <= SLOT_BACK_Y:
        hull(name, pts, gamemat=gm)
        continue
    zr = (0.38, TURRET_PIVOT.z + 0.01)
    if y0 < SLOT_BACK_Y:                    # part behind the slot tunnel stays whole
        hull(name, box_points(pts, (-1.0, 1.0), (y0, SLOT_BACK_Y), zr), gamemat=gm)
    yr = (max(y0, SLOT_BACK_Y), y1)
    for suffix, xr, zr2 in SLOT_BOXES:
        zz = (max(zr[0], zr2[0]), min(zr[1], zr2[1]))
        part = box_points(pts, (max(-1.0, xr[0]), min(1.0, xr[1])), yr, zz) if zz[1] > zz[0] else []
        if len(part) >= 4 and max(p.z for p in part) - min(p.z for p in part) > 0.01                 and max(p.x for p in part) - min(p.x for p in part) > 0.01 and max(p.y for p in part) - min(p.y for p in part) > 0.01:
            hull('%s_slot_%s' % (name, suffix), part, gamemat=gm)
        else:
            log('hull piece', name, suffix, 'empty')
# hit-zone colliders (bullets only), names referenced by the BRDM-2 hit zones
hull('UCX_FG_Engine', box_pts((-0.42, -2.05, 0.65), (0.42, -1.40, 1.30)), usage='FireGeo', gamemat=GM_INNER)
hull('UCX_FG_FuelTank_L', box_pts((-0.70, -1.38, 0.66), (-0.40, -1.05, 1.05)), usage='FireGeo', gamemat=GM_INNER)
hull('UCX_FG_FuelTank_R', box_pts((0.40, -1.38, 0.66), (0.70, -1.05, 1.05)), usage='FireGeo', gamemat=GM_INNER)
hull('UCX_FG_Gearbox', box_pts((-0.20, -1.38, 0.62), (0.20, -1.00, 0.95)), usage='FireGeo', gamemat=GM_INNER)
hull('UBX_FG_Battery', box_pts((0.45, 1.25, 0.65), (0.70, 1.55, 0.90)), usage='FireGeo', gamemat=GM_INNER)
hull('UCX_FG_differential_01', box_pts((-0.15, 1.30, 0.32), (0.15, 1.58, 0.58)), usage='FireGeo', gamemat=GM_INNER)
hull('UCX_FG_differential_02', box_pts((-0.15, -1.58, 0.32), (0.15, -1.30, 0.58)), usage='FireGeo', gamemat=GM_INNER)
for i, (y0, y1) in enumerate(((-1.30, -0.40), (-0.40, 0.50), (0.50, 1.30))):
    hull('UCL_FG_driveshaft_0%d' % (i + 1), cyl_pts(V((0, 0, 0.48)), 0.045, y0, y1, n=8, axis='y'), usage='FireGeo',
         gamemat=GM_INNER)
# turret: wall slabs by sector (open top, crew visible/vulnerable from above like the real 222)
tv = [v.co.copy() for v in turret.data.vertices]
for i in range(8):
    a0 = -math.pi + 2 * math.pi * i / 8
    a1 = a0 + 2 * math.pi / 8
    # 0.35 rad (20 deg) overlap: a long flat wall face has its corners outside a 45 deg slice (sector 2 got no collider
    # = a hole in the turret armour, 2026-10-13; with 0.15 rad the lower left/right faces, corners at -9/26 and 154/189
    # deg, were still in no slab - gunner's chest open from the sides, 2026-10-14); overlapping colliders are harmless
    sec_pts = [p for p in tv if p.z <= 0.24 and math.hypot(p.x, p.y) > 0.45
               and any(a0 - 0.35 <= math.atan2(p.y, p.x) + k * 2 * math.pi <= a1 + 0.35 for k in (-1, 0, 1))]
    # inward copies 3 cm towards the axis: a single flat wall face (sector 2: 5 coplanar vertices) still gives a slab
    sec_pts += [p - V((p.x, p.y, 0)).normalized() * 0.03 for p in list(sec_pts)]
    if len(sec_pts) >= 6:
        hull('UCX_turret_wall_%d' % i, sec_pts, model='turret', gamemat=GM['armor_side'])
gvv = [v.co.copy() for v in gun.data.vertices]
hull('UCX_gun', gvv, usage='FireGeo', gamemat=GM_INNER, model='gun')
WR = WHEEL_R
hull('UCX_wheel', cyl_pts(V((0, 0, 0)), WR, -0.12, 0.12, n=16, axis='x'), usage='FireGeo', gamemat=GM_TYRE,
     model='wheel')

# ================================================================== review renders hook
if OUT_BLEND:
    steer_wheel.matrix_world = mathutils.Matrix.Translation(STEERING) @ e_frame(*STEER_FRAME).to_4x4()
    for o in TURRET_OBJS:
        o.parent = turret
    turret.location = TURRET_PIVOT; gun.location = TRUNNION
    for k in WKEYS:
        wheels[k].location = wc[k]
    bpy.context.view_layer.update()
    bpy.ops.wm.save_as_mainfile(filepath=OUT_BLEND)
    turret.location = (0, 0, 0); gun.location = (0, 0, 0); steer_wheel.matrix_world = mathutils.Matrix.Identity(4)
    for o in TURRET_OBJS:
        o.parent = None
    for k in WKEYS:
        wheels[k].location = (0, 0, 0)
    bpy.context.view_layer.update()

# ================================================================== export
if '--no-export' not in argv:
    EXPORT = dict(object_types={'MESH', 'EMPTY'}, use_custom_props=True, add_leaf_bones=False, bake_anim=False,
                  mesh_smooth_type='OFF', use_mesh_modifiers=True, colors_type='NONE', path_mode='STRIP',
                  apply_unit_scale=True, global_scale=1.0)
    USED_MATS = {}

    def strip_unused_materials(o):
        used = {p.material_index for p in o.data.polygons}
        for i in reversed(range(len(o.data.materials))):
            if i not in used:
                o.data.materials.pop(index=i)

    def export(fname, objs, model):
        """Export objs (+ children); model-prefixed object names ('body:Socket_turret') are renamed to the
        bare bone name for the export and restored afterwards (several models share bone names)."""
        sel = set()
        for o in objs:
            sel.add(o); sel.update(o.children_recursive)
        renamed = []
        for o in sel:
            if o.name.startswith(model + ':'):
                bare = o.name.split(':', 1)[1]
                clash = bpy.data.objects.get(bare)
                if clash:
                    clash.name = bare + '__tmp'
                    renamed.append((clash, bare))
                old = o.name; o.name = bare
                renamed.append((o, old))
        bpy.ops.object.select_all(action='DESELECT')
        mats = set()
        for o in sel:
            o.select_set(True)
            if o.type == 'MESH' and not o.name.startswith(('UCX_', 'UBX_', 'UCL_')):
                strip_unused_materials(o)
                mats.update(m.name for m in o.data.materials if m)
        USED_MATS[fname] = sorted(mats)
        bpy.ops.export_scene.fbx(filepath=os.path.join(OUT_DIR, fname), use_selection=True, **EXPORT)
        for o, n in reversed(renamed):
            o.name = n
        log('exported', fname, len(sel), 'objects', 'materials', USED_MATS[fname])

    roots = lambda model: [o for k, o in BONES.items() if k.startswith(model + ':') and o.parent is None]
    export('SK222.fbx', [hull_obj] + INTERIOR_OBJS + roots('body') + COLLIDERS['body'], 'body')
    export('SK222_Turret.fbx', [turret] + TURRET_OBJS + roots('turret') + COLLIDERS['turret'], 'turret')
    export('SK222_Gun.fbx', [gun] + roots('gun') + COLLIDERS['gun'], 'gun')
    export('SK222_SteeringWheel.fbx', [steer_wheel], 'steer')
    export('SK222_Coax.fbx', roots('coax'), 'coax')
    for k in WKEYS:
        export('SK222_Wheel_%s.fbx' % k, [wheels[k]] + COLLIDERS['wheel'], 'wheel')
    info['model_materials'] = USED_MATS

json.dump(info, open(INFO, 'w'), indent=1)
log('done')
