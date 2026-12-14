"""Chenowth FAV/DPV (Gulf War) - procedural model, iteration 1 (proportions / frame).

All dimensions in metres, final Blender space: front faces +Y, Z up, X right,
origin on the ground midway between the axles.
Sources: refs/REFS.md (photos 15 + 17 measured: wheelbase 2.70, wheel dia 0.76, length 4.07,
height 2.05, width 2.11, ground clearance 0.41).

usage: blender -b --factory-startup --python build_fav.py -- <out.blend>
"""
import bpy, bmesh, math, sys
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
OUT_BLEND = argv[0] if argv else None

# ------------------------------------------------------------------ key dimensions
FA, RA = 1.35, -1.35          # front / rear axle Y
WR, TW = 0.38, 0.27           # wheel radius, tyre width
WX = 0.92                     # wheel centre |X| (track 1.84 -> overall width 2.11)
TUBE = 0.024                  # main cage tube radius (~1.9 in)
TUBE_S = 0.016                # secondary tube radius

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene

def mat(name, rgb, rough=0.6):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.diffuse_color = (*rgb, 1.0)
    m.roughness = rough
    return m

M_FRAME = mat('FAV_Frame', (0.06, 0.065, 0.06))
M_BODY = mat('FAV_Body', (0.09, 0.095, 0.085))
M_TYRE = mat('FAV_Tyre', (0.025, 0.025, 0.025), 0.9)
M_RIM = mat('FAV_Rim', (0.05, 0.05, 0.05))
M_SEAT = mat('FAV_Seat', (0.16, 0.17, 0.12))
M_ENGINE = mat('FAV_Engine', (0.20, 0.20, 0.20))
M_LIGHT = mat('FAV_Light', (0.85, 0.85, 0.80), 0.2)
M_MOUNT = mat('FAV_Mount', (0.35, 0.10, 0.10))   # weapon mounts - highlighted for review
M_MESH = mat('FAV_Mesh', (0.12, 0.12, 0.12))     # expanded-metal skirts (alpha-tested in game)

# ------------------------------------------------------------------ tube builder
_tubes = {}   # material name -> curve object (all tubes of one material share one curve)

def bend(pts, radius, steps=4):
    """Round every interior corner of a polyline (quadratic Bezier through the corner), like a tube bender."""
    if radius <= 0 or len(pts) < 3:
        return pts
    P = [Vector(p) for p in pts]
    out = [P[0]]
    for i in range(1, len(P) - 1):
        a, c, b = P[i - 1], P[i], P[i + 1]
        u, w = (a - c), (b - c)
        if u.length < 1e-6 or w.length < 1e-6 or u.normalized().dot(w.normalized()) < -0.995:
            out.append(c)
            continue
        ang = u.angle(w)
        t = min(radius / math.tan(ang / 2), 0.4 * u.length, 0.4 * w.length)
        t1, t2 = c + u.normalized() * t, c + w.normalized() * t
        for k in range(steps + 1):
            f = k / steps
            out.append((1 - f) ** 2 * t1 + 2 * (1 - f) * f * c + f ** 2 * t2)
    out.append(P[-1])
    return [tuple(v) for v in out]

def tube(pts, r=TUBE, m=M_FRAME, mirror=False, radius=None):
    """Polyline tube through pts with bent corners (radius None = 3x tube diameter, 0 = welded sharp joint).
    mirror=True also adds the copy at -X."""
    pts = bend(pts, 6 * r if radius is None else radius)
    sets = [pts]
    if mirror:
        sets.append([(-p[0], p[1], p[2]) for p in pts])
    res = 2 if r >= TUBE * 0.99 else 1          # 12 sides on main tubes, 8 on small ones
    key = (m.name, round(r, 4))
    cu = _tubes.get(key)
    if cu is None:
        cd = bpy.data.curves.new('tubes_%s_%d' % (m.name, int(r * 1000)), 'CURVE')
        cd.dimensions = '3D'
        cd.bevel_depth = r
        cd.bevel_resolution = res
        cd.use_fill_caps = True
        cu = bpy.data.objects.new(cd.name, cd)
        scene.collection.objects.link(cu)
        cd.materials.append(m)
        _tubes[key] = cu
    for s in sets:
        sp = cu.data.splines.new('POLY')
        sp.points.add(len(s) - 1)
        for i, p in enumerate(s):
            sp.points[i].co = (*p, 1.0)

def mirror_x(p):
    return (-p[0], p[1], p[2])

# ------------------------------------------------------------------ mesh helpers
def mesh_obj(name, bm, m):
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me); bm.free()
    o = bpy.data.objects.new(name, me)
    scene.collection.objects.link(o)
    me.materials.append(m)
    return o

def box(name, centre, size, m, rot=None):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    bmesh.ops.scale(bm, vec=size, verts=bm.verts)
    if rot:
        bmesh.ops.rotate(bm, cent=(0, 0, 0), matrix=rot, verts=bm.verts)
    bmesh.ops.translate(bm, vec=centre, verts=bm.verts)
    return mesh_obj(name, bm, m)

def panel(name, outline, thick, m, mirror=False):
    """Flat panel from a planar outline polygon, extruded along its normal by thick."""
    bm = bmesh.new()
    polys = [outline] + ([[mirror_x(p) for p in outline][::-1]] if mirror else [])
    for poly in polys:
        vs = [bm.verts.new(p) for p in poly]
        f = bm.faces.new(vs)
        f.normal_update()
        r = bmesh.ops.extrude_face_region(bm, geom=[f])
        nv = [e for e in r['geom'] if isinstance(e, bmesh.types.BMVert)]
        bmesh.ops.translate(bm, vec=f.normal * thick, verts=nv)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    return mesh_obj(name, bm, m)

def cylinder(name, a, b, r, m, seg=12):
    a, b = Vector(a), Vector(b)
    d = b - a
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, segments=seg, radius1=r, radius2=r, depth=d.length)
    rot = d.to_track_quat('Z', 'Y').to_matrix().to_4x4()
    bmesh.ops.transform(bm, matrix=Matrix.Translation((a + b) / 2) @ rot, verts=bm.verts)
    return mesh_obj(name, bm, m)

def sphere(name, c, r, m, seg=8):
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=seg, v_segments=max(4, seg // 2 + 1), radius=r)
    bmesh.ops.translate(bm, vec=c, verts=bm.verts)
    return mesh_obj(name, bm, m)

def coilover(name, a, b, spring_r=0.05, turns=7):
    """Shock body (lower), shaft (upper), eyes and a real spring helix between a (lower eye) and b (upper eye)."""
    a, b = Vector(a), Vector(b)
    d = b - a
    cylinder(name + '_body', a + d * 0.06, a + d * 0.55, 0.026, M_ENGINE)
    cylinder(name + '_shaft', a + d * 0.55, b - d * 0.04, 0.011, M_LIGHT)
    for e, p in (('lo', a), ('hi', b)):
        sphere(name + '_eye' + e, p, 0.022, M_FRAME, seg=6)
    q = d.to_track_quat('Z', 'Y').to_matrix()
    s0, s1 = 0.12, 0.92
    pts = []
    n = turns * 10
    for i in range(n + 1):
        f = i / n
        ang = 2 * math.pi * turns * f
        local = Vector((spring_r * math.cos(ang), spring_r * math.sin(ang), (s0 + (s1 - s0) * f) * d.length))
        pts.append(tuple(a + q @ local))
    tube(pts, r=0.008, m=M_FRAME, radius=0)
    cylinder(name + '_seat', a + d * 0.11, a + d * 0.13, spring_r + 0.012, M_FRAME)
    cylinder(name + '_cap', a + d * 0.91, a + d * 0.93, spring_r + 0.012, M_FRAME)

def join(name, objs):
    for o in bpy.context.selected_objects:
        o.select_set(False)
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.object.join()
    objs[0].name = name
    return objs[0]

# ------------------------------------------------------------------ wheel (one mesh, axis along X, centre at origin)
def make_wheel(name):
    """Tyre with staggered tread lugs + 8-hole steel rim with bead-lock ring and wheel nuts.
    Axis along X, hub cap at +X, centre at the origin."""
    seg = 32
    prof = [(0.215, -0.115), (0.255, -0.130), (0.335, -0.137), (0.362, -0.128), (0.372, -0.105),
            (0.372, 0.105), (0.362, 0.128), (0.335, 0.137), (0.255, 0.130), (0.215, 0.115)]
    bm = bmesh.new()
    rings = []
    for i in range(seg):
        a = 2 * math.pi * i / seg
        rings.append([bm.verts.new((x, r * math.cos(a), r * math.sin(a))) for r, x in prof])
    for i in range(seg):
        r0, r1 = rings[i], rings[(i + 1) % seg]
        for j in range(len(prof) - 1):
            bm.faces.new((r0[j], r0[j + 1], r1[j + 1], r1[j]))
    # tread: two staggered rows of angled lugs standing 16 mm off the 0.372 m carcass (outer radius 0.38)
    lugs = 26
    for row, x0, off in ((0, -0.055, 0.0), (1, 0.055, 0.5)):
        for i in range(lugs):
            ang = 2 * math.pi * (i + off) / lugs
            lb = bmesh.new()
            bmesh.ops.create_cube(lb, size=1.0)
            bmesh.ops.scale(lb, vec=(0.095, 0.050, 0.016), verts=lb.verts)
            bmesh.ops.rotate(lb, cent=(0, 0, 0), matrix=Matrix.Rotation(math.radians(18 if row else -18), 3, 'Z'), verts=lb.verts)
            bmesh.ops.translate(lb, vec=(x0, 0, 0.372 + 0.006), verts=lb.verts)
            bmesh.ops.rotate(lb, cent=(0, 0, 0), matrix=Matrix.Rotation(ang, 3, 'X'), verts=lb.verts)
            me = bpy.data.meshes.new('lug'); lb.to_mesh(me); lb.free()
            bm.from_mesh(me); bpy.data.meshes.remove(me)
    tyre = mesh_obj(name + '_tyre', bm, M_TYRE)
    parts = [tyre]
    # rim barrel + dished centre disc
    rb = bmesh.new()
    bmesh.ops.create_cone(rb, cap_ends=False, segments=seg, radius1=0.215, radius2=0.215, depth=0.22)
    bmesh.ops.rotate(rb, cent=(0, 0, 0), matrix=Matrix.Rotation(math.radians(90), 3, 'Y'), verts=rb.verts)
    parts.append(mesh_obj(name + '_barrel', rb, M_RIM))
    parts.append(cylinder(name + '_disc', (0.035, 0, 0), (0.045, 0, 0), 0.212, M_RIM, seg=seg))
    # 8 holes: dark recessed discs on the face
    for i in range(8):
        a = 2 * math.pi * (i + 0.5) / 8
        c = (0.047, 0.145 * math.cos(a), 0.145 * math.sin(a))
        parts.append(cylinder(name + '_hole%d' % i, c, (c[0] + 0.002, c[1], c[2]), 0.032, M_TYRE, seg=10))
    # bead-lock ring with 16 bolts
    rb = bmesh.new()                                  # bead-lock ring: annulus 0.20-0.236 m, 15 mm thick
    loops = []
    for x, r in ((0.105, 0.200), (0.105, 0.236), (0.120, 0.236), (0.120, 0.200)):
        loops.append([rb.verts.new((x, r * math.cos(2 * math.pi * i / seg), r * math.sin(2 * math.pi * i / seg))) for i in range(seg)])
    for k in range(4):
        l0, l1 = loops[k], loops[(k + 1) % 4]
        for i in range(seg):
            j = (i + 1) % seg
            rb.faces.new((l0[i], l0[j], l1[j], l1[i]))
    bmesh.ops.recalc_face_normals(rb, faces=rb.faces)
    parts.append(mesh_obj(name + '_bead', rb, M_RIM))
    for i in range(16):
        a = 2 * math.pi * i / 16
        c = (0.120, 0.225 * math.cos(a), 0.225 * math.sin(a))
        parts.append(cylinder(name + '_bb%d' % i, c, (c[0] + 0.010, c[1], c[2]), 0.007, M_RIM, seg=6))
    # hub, cap and 6 wheel nuts
    parts.append(cylinder(name + '_hub', (0.045, 0, 0), (0.085, 0, 0), 0.075, M_RIM, seg=16))
    parts.append(cylinder(name + '_cap', (0.085, 0, 0), (0.105, 0, 0), 0.040, M_RIM, seg=12))
    for i in range(6):
        a = 2 * math.pi * i / 6
        c = (0.085, 0.058 * math.cos(a), 0.058 * math.sin(a))
        parts.append(cylinder(name + '_nut%d' % i, c, (c[0] + 0.014, c[1], c[2]), 0.010, M_RIM, seg=6))
    return join(name, parts)

wheel_proto = make_wheel('wheel_proto')
wheels = {}
for key, x, y in (('wheel_l01', -WX, FA), ('wheel_r01', WX, FA), ('wheel_l02', -WX, RA), ('wheel_r02', WX, RA)):
    o = bpy.data.objects.new(key, wheel_proto.data)   # linked data = one mesh in memory
    scene.collection.objects.link(o)
    o.location = (x, y, WR)
    if x < 0:
        o.rotation_euler = (0, 0, math.pi)              # hub cap faces outward on both sides
    wheels[key] = o
bpy.data.objects.remove(wheel_proto)

# ------------------------------------------------------------------ chassis frame (lower)
Z_FLOOR = 0.44
Z_TUB = 0.78
# main floor rails: rear bumper -> rear axle -> tub -> nose -> front bumper
tube([(0.45, -2.04, 0.58), (0.50, -1.35, 0.50), (0.62, -0.95, Z_FLOOR), (0.62, 0.90, Z_FLOOR),
      (0.36, 1.55, 0.55), (0.30, 1.90, 0.62)], mirror=True)
# tub top rails
tube([(0.66, -0.95, Z_TUB), (0.66, 0.72, Z_TUB), (0.62, 0.92, 0.70), (0.62, 0.90, Z_FLOOR)], mirror=True)
# floor cross members
for y in (-0.95, -0.35, 0.30, 0.90):
    tube([(-0.62, y, Z_FLOOR), (0.62, y, Z_FLOOR)])
tube([(-0.30, 1.90, 0.62), (0.30, 1.90, 0.62)])
tube([(-0.45, -2.04, 0.58), (0.45, -2.04, 0.58)])
tube([(-0.50, -1.35, 0.50), (0.50, -1.35, 0.50)])

# ------------------------------------------------------------------ body panels
Y_COWL = 0.60
# floor pan
panel('floor', [(-0.62, -0.95, Z_FLOOR - 0.02), (0.62, -0.95, Z_FLOOR - 0.02),
                (0.62, 0.90, Z_FLOOR - 0.02), (-0.62, 0.90, Z_FLOOR - 0.02)], -0.006, M_BODY)
# tub sides (lower part is expanded-metal mesh in reality - texture later)
panel('tub_side_r', [(0.66, -0.95, 0.62), (0.66, 0.78, 0.62), (0.66, 0.72, Z_TUB), (0.66, -0.95, Z_TUB)],
      0.006, M_BODY, mirror=True)
panel('tub_skirt_r', [(0.645, -0.95, 0.42), (0.645, 0.85, 0.42), (0.645, 0.78, 0.62), (0.645, -0.95, 0.62)],
      0.004, M_MESH, mirror=True)                     # expanded-metal mesh (alpha-tested vanilla net texture)
tube([(0.66, -0.95, 0.62), (0.66, 0.80, 0.62)], r=0.012, mirror=True)
for y in (-0.50, -0.05, 0.40):
    tube([(0.66, y, 0.42), (0.66, y, 0.62)], r=0.010, mirror=True)
# firewall behind the seats
panel('firewall', [(-0.62, -0.95, Z_FLOOR), (0.62, -0.95, Z_FLOOR), (0.62, -0.95, 0.95), (-0.62, -0.95, 0.95)],
      -0.006, M_BODY)
# hood: sloped top + side skirts, from the cowl to the front bumper
HOOD = [(-0.40, 1.88, 0.80), (0.40, 1.88, 0.80), (0.62, Y_COWL, 0.93), (-0.62, Y_COWL, 0.93)]
panel('hood_top', HOOD, 0.006, M_BODY)
panel('hood_side_r', [(0.40, 1.88, 0.62), (0.62, Y_COWL, Z_FLOOR + 0.02), (0.62, Y_COWL, 0.93), (0.40, 1.88, 0.80)],
      0.006, M_BODY, mirror=True)
panel('hood_front', [(-0.40, 1.88, 0.62), (0.40, 1.88, 0.62), (0.40, 1.88, 0.80), (-0.40, 1.88, 0.80)],
      0.006, M_BODY)
# dash panel (cowl) the steering column goes through
panel('dash', [(-0.62, Y_COWL, 0.55), (0.62, Y_COWL, 0.55), (0.62, Y_COWL, 0.93), (-0.62, Y_COWL, 0.93)],
      -0.006, M_BODY)

# ------------------------------------------------------------------ roll cage
Z_GUN = 1.48      # gun platform (top gunner's weapon over the front seats)
Z_TOP = 2.02      # cage roof
# front (windshield) hoop: cowl -> gun platform front corners
tube([(0.62, Y_COWL, 0.93), (0.55, 0.12, Z_GUN)], mirror=True)
tube([(-0.62, Y_COWL, 0.93), (0.62, Y_COWL, 0.93)], r=TUBE_S)
# B-pillars: tub top behind the seats -> gun platform rear corner -> cage roof
tube([(0.66, -0.58, Z_TUB), (0.55, -0.48, Z_GUN), (0.52, -0.62, Z_TOP)], mirror=True)
# gun platform frame
tube([(0.55, 0.12, Z_GUN), (0.55, -0.48, Z_GUN)], mirror=True)
for y in (0.12, -0.18, -0.48):
    tube([(-0.55, y, Z_GUN), (0.55, y, Z_GUN)])
# cage roof
tube([(0.52, -0.62, Z_TOP), (0.52, -1.55, Z_TOP)], mirror=True)
# roof: front + rear crossbar (user 2026-10-12: the top gunner sits low enough for his head to stay below them)
for y in (-0.62, -1.55):
    tube([(-0.52, y, Z_TOP), (0.52, y, Z_TOP)])
# rear ladder legs (two parallel rails per side + rungs) down to the rear frame
for side in (1, -1):
    outer = [(0.52 * side, -1.55, Z_TOP), (0.48 * side, -2.04, 0.58)]
    inner = [(0.38 * side, -1.55, Z_TOP), (0.36 * side, -2.04, 0.58)]
    tube(outer); tube(inner, r=TUBE_S)
    for t in [i / 7 for i in range(1, 7)]:
        a = Vector(outer[0]).lerp(Vector(outer[1]), t)
        b = Vector(inner[0]).lerp(Vector(inner[1]), t)
        tube([tuple(a), tuple(b)], r=TUBE_S)
# mid verticals (engine bay / gunner seat support) and diagonals
tube([(0.62, -0.95, Z_FLOOR), (0.55, -1.00, 1.05), (0.52, -1.10, Z_TOP)], mirror=True)
tube([(0.50, -1.35, 0.50), (0.55, -1.00, 1.05)], r=TUBE_S, mirror=True)
tube([(-0.565, -1.00, 0.90), (0.565, -1.00, 0.90)])   # top gunner seat support
tube([(0.66, -0.95, Z_TUB), (0.55, -0.48, Z_GUN)], r=TUBE_S, mirror=True)
tube([(0.52, -0.62, Z_TOP), (0.55, -0.18, Z_GUN)], r=TUBE_S, mirror=True)

# ------------------------------------------------------------------ suspension
# front: double A-arms + coilovers on towers beside the hood
for side in (1, -1):
    s = side
    hub = (0.74 * s, FA, WR)
    tube([(0.32 * s, FA - 0.18, 0.50), (0.68 * s, FA, 0.28), (0.32 * s, FA + 0.18, 0.50)], r=TUBE_S, radius=0)
    tube([(0.36 * s, FA - 0.14, 0.66), (0.66 * s, FA, 0.50), (0.36 * s, FA + 0.14, 0.66)], r=TUBE_S, radius=0)
    sphere('balljoint_lo_%d' % s, (0.68 * s, FA, 0.28), 0.022, M_FRAME)
    sphere('balljoint_hi_%d' % s, (0.66 * s, FA, 0.50), 0.022, M_FRAME)
    box('upright_%d' % s, (0.69 * s, FA, WR), (0.05, 0.09, 0.26), M_FRAME)
    tube([(0.26 * s, FA - 0.13, 0.56), (0.69 * s, FA - 0.10, 0.44)], r=0.011, radius=0)   # tie rod
    cylinder('hub_f_%d' % s, (0.70 * s, FA, WR), (0.80 * s, FA, WR), 0.07, M_RIM)
    # tower: hoop rising above the hood edge
    tube([(0.36 * s, FA - 0.20, 0.62), (0.44 * s, FA - 0.08, 1.02), (0.44 * s, FA + 0.10, 1.02),
          (0.36 * s, FA + 0.22, 0.62)])
    coilover('coil_f_%d' % s, (0.62 * s, FA, 0.33), (0.45 * s, FA, 1.00))
# steering rack across the front frame
box('steering_rack', (0, FA - 0.13, 0.56), (0.52, 0.06, 0.06), M_FRAME)
# rear: trailing arms + coilovers
for side in (1, -1):
    s = side
    tube([(0.60 * s, -0.80, 0.46), (0.72 * s, RA, WR), (0.55 * s, -1.20, 0.50)], r=TUBE_S, radius=0)
    panel('trailing_plate_%d' % s, [(0.60 * s, -0.84, 0.44), (0.72 * s, RA + 0.06, WR - 0.06),
                                    (0.72 * s, RA + 0.06, WR + 0.06), (0.60 * s, -0.84, 0.52)], 0.008, M_FRAME)
    cylinder('cv_axle_%d' % s, (0.20 * s, RA, WR + 0.03), (0.70 * s, RA, WR), 0.022, M_FRAME)
    for e, x in (('in', 0.24), ('out', 0.64)):
        cylinder('cv_boot_%s_%d' % (e, s), (x * s - 0.04 * s, RA, WR + 0.02), (x * s + 0.04 * s, RA, WR + 0.02), 0.045, M_TYRE)
    cylinder('hub_r_%d' % s, (0.70 * s, RA, WR), (0.80 * s, RA, WR), 0.07, M_RIM)
    coilover('coil_r_%d' % s, (0.72 * s, -1.26, 0.42), (0.55 * s, -1.05, 1.08))

# ------------------------------------------------------------------ engine (VW air-cooled, rear) - placeholder for a fal part
box('engine', (0, -1.70, 0.78), (0.70, 0.50, 0.42), M_ENGINE)
box('transaxle', (0, -1.30, 0.50), (0.42, 0.30, 0.22), M_ENGINE)

# ------------------------------------------------------------------ seats (placeholders for fal parts)
def bucket(name, x, y, z, back_h=0.62, lean=18):
    pan = box(name + '_pan', (x, y, z + 0.05), (0.46, 0.46, 0.10), M_SEAT)
    rot = Matrix.Rotation(math.radians(lean), 3, 'X')    # +lean about X tips the top towards -Y (backwards)
    back = box(name + '_back', (0, 0, 0), (0.46, 0.10, back_h), M_SEAT, rot=rot)
    back.location = (x, y - 0.25 - math.sin(math.radians(lean)) * back_h / 2, z + 0.10 + back_h / 2 * math.cos(math.radians(lean)))
    return join(name, [pan, back])

bucket('seat_driver', -0.36, -0.30, Z_FLOOR + 0.04)
bucket('seat_passenger', 0.36, -0.30, Z_FLOOR + 0.04)
bucket('seat_gunner', 0.0, -1.00, 1.08, back_h=0.55, lean=10)
box('gunner_footrest', (0, -0.62, 0.70), (0.40, 0.18, 0.03), M_FRAME)

# steering wheel
bpy.ops.mesh.primitive_torus_add(major_radius=0.17, minor_radius=0.014, major_segments=24, minor_segments=6,
                                 location=(-0.36, 0.06, 1.04), rotation=(math.radians(65), 0, 0))   # face towards the driver, 25 deg off vertical
sw = bpy.context.active_object; sw.name = 'steering_wheel'; sw.data.materials.append(M_FRAME)
cylinder('steering_column', (-0.36, 0.06, 1.04), (-0.36, Y_COWL + 0.02, 0.80), 0.02, M_FRAME)  # vanilla pose: wheel ~0.45 above / 0.35 ahead of the seat

# ------------------------------------------------------------------ front bumper + light bar (4 square lamps)
tube([(-0.48, 1.93, 0.70), (0.48, 1.93, 0.70)])
tube([(0.48, 1.93, 0.70), (0.46, 1.91, 1.00), (-0.46, 1.91, 1.00), (-0.48, 1.93, 0.70)])
tube([(-0.46, 1.91, 0.80), (0.46, 1.91, 0.80)], r=TUBE_S)
for x in (-0.30, -0.10, 0.10, 0.30):
    box('lamp_%+.2f' % x, (x, 1.93, 0.90), (0.15, 0.10, 0.13), M_FRAME)
    box('lamp_lens_%+.2f' % x, (x, 1.985, 0.90), (0.12, 0.01, 0.10), M_LIGHT)

# ------------------------------------------------------------------ weapon mounts (no weapons yet - Jackal Mk19 / M249 later)
# Mk19: 6T5-style pintle (Jackal model) as a turret slot on this plate at (0, -0.247, 1.51)
box('mk19_mount_plate', (0, -0.25, 1.384), (0.30, 0.32, 0.012), M_MOUNT)   # hung 0.1 below the gun bar (user: gun closer to the mount)
for sx in (1, -1):
    tube([(0.12 * sx, -0.18, Z_GUN), (0.12 * sx, -0.11, 1.39)], r=TUBE_S, m=M_MOUNT, radius=0)
    tube([(0.12 * sx, -0.48, Z_GUN), (0.12 * sx, -0.39, 1.39)], r=TUBE_S, m=M_MOUNT, radius=0)
# M249: the pintle (post, swivel, yoke - copied from the Jackal) is a turret slot on the right front hoop; a clamp here
box('m249_pintle_plate', (0.48, 0.70, 0.918), (0.12, 0.12, 0.012), M_MOUNT)   # on the hood in front of the cowl (user mark 2026-10-12)

# ------------------------------------------------------------------ body details (detail phase 1)
# skid plate under the tub, rising to the nose
panel('skid_plate', [(-0.55, -0.95, 0.405), (0.55, -0.95, 0.405), (0.55, 0.95, 0.405), (0.42, 1.35, 0.50),
                     (-0.42, 1.35, 0.50), (-0.55, 0.95, 0.405)], -0.005, M_FRAME)
# floor ribs
for x in (-0.36, 0.0, 0.36):
    box('floor_rib_%+.2f' % x, (x, -0.02, Z_FLOOR - 0.008), (0.03, 1.70, 0.012), M_BODY)
# rolled hood edges + seam
tube([(-0.40, 1.885, 0.80), (0.40, 1.885, 0.80)], r=0.014)
tube([(0.40, 1.885, 0.80), (0.62, Y_COWL, 0.93)], r=0.012, mirror=True)
box('hood_seam', (0, 1.25, 0.873), (0.80, 0.012, 0.006), M_FRAME, rot=Matrix.Rotation(math.atan2(0.13, 1.28), 3, 'X'))
# gussets: B-pillar feet and gun-bar corners
def gusset(name, a, b, c):
    panel(name, [a, b, c], 0.006, M_FRAME)
for sx in (1, -1):
    gusset('gus_b_%d' % sx, (0.66 * sx, -0.66, Z_TUB), (0.66 * sx, -0.50, Z_TUB), (0.64 * sx, -0.56, Z_TUB + 0.14))
    for y0, dy in ((0.12, -1), (-0.48, 1)):
        gusset('gus_g_%d_%d' % (sx, dy), (0.55 * sx, y0, Z_GUN), (0.55 * sx, y0 + 0.12 * dy, Z_GUN),
               (0.43 * sx, y0, Z_GUN))
# CHENOWTH nameplate on the bumper (lettering comes with the textures)
box('nameplate', (0, 1.945, 0.735), (0.42, 0.008, 0.075), M_BODY)
# dash: instrument panel with 4 gauges + switch panel
panel('instrument_panel', [(-0.58, Y_COWL - 0.01, 0.78), (0.10, Y_COWL - 0.01, 0.78), (0.10, Y_COWL - 0.04, 0.92),
                           (-0.58, Y_COWL - 0.04, 0.92)], 0.006, M_BODY)
for i, x in enumerate((-0.52, -0.20, -0.09, 0.02)):
    cylinder('gauge_bezel_%d' % i, (x, Y_COWL - 0.03, 0.85), (x, Y_COWL - 0.05, 0.85), 0.036, M_FRAME, seg=12)
    cylinder('gauge_face_%d' % i, (x, Y_COWL - 0.05, 0.85), (x, Y_COWL - 0.052, 0.85), 0.029, M_LIGHT, seg=12)
box('switch_panel', (0.30, Y_COWL - 0.03, 0.84), (0.22, 0.03, 0.09), M_FRAME)
for i in range(4):
    cylinder('switch_%d' % i, (0.22 + i * 0.055, Y_COWL - 0.045, 0.84), (0.22 + i * 0.055, Y_COWL - 0.075, 0.845), 0.006, M_LIGHT, seg=6)
# pedals, gear lever, handbrake
for i, x in enumerate((-0.46, -0.37, -0.27)):
    tube([(x, 0.55, 0.78), (x, 0.47, 0.56)], r=0.008, radius=0)
    box('pedal_%d' % i, (x, 0.465, 0.56), (0.06 if i else 0.09, 0.015, 0.08), M_TYRE, rot=Matrix.Rotation(math.radians(25), 3, 'X'))
tube([(-0.06, 0.05, Z_FLOOR + 0.02), (-0.06, -0.02, 0.80)], r=0.010, radius=0)
sphere('gear_knob', (-0.06, -0.02, 0.81), 0.025, M_TYRE)
box('gear_boot', (-0.06, 0.05, Z_FLOOR + 0.03), (0.08, 0.08, 0.04), M_TYRE)
tube([(-0.14, 0.02, Z_FLOOR + 0.02), (-0.14, -0.14, 0.66)], r=0.010, radius=0)
box('handbrake_grip', (-0.14, -0.15, 0.67), (0.03, 0.08, 0.03), M_TYRE, rot=Matrix.Rotation(math.radians(-60), 3, 'X'))
# side shelves behind the seats for the radio (right) and ammo cans (left)
panel('shelf_r', [(0.31, -1.22, 0.80), (0.62, -1.22, 0.80), (0.62, -0.97, 0.80), (0.31, -0.97, 0.80)], 0.008, M_FRAME, mirror=True)
# fuel tank behind the seats (hit zone FuelTank_01), filler cap on top
box('fuel_tank', (0, -1.09, 0.66), (0.60, 0.20, 0.38), M_BODY)
cylinder('fuel_cap', (0.20, -1.09, 0.85), (0.20, -1.09, 0.88), 0.035, M_FRAME)
# rear: bumper, engine guard hoop, muffler + tail pipe, air cleaner, oil cooler
tube([(-0.50, -2.10, 0.55), (0.50, -2.10, 0.55)])
tube([(-0.45, -2.06, 0.58), (-0.42, -2.12, 1.02), (0.42, -2.12, 1.02), (0.45, -2.06, 0.58)])
cylinder('muffler', (0.42, -1.82, 0.62), (0.42, -2.06, 0.62), 0.065, M_ENGINE)   # beside the engine, right
cylinder('muffler_cap', (0.42, -2.06, 0.62), (0.42, -2.075, 0.62), 0.068, M_FRAME)
tube([(0.30, -1.80, 0.70), (0.42, -1.80, 0.64)], r=0.022, m=M_ENGINE, radius=0)
cylinder('tail_pipe', (0.42, -2.07, 0.62), (0.42, -2.14, 0.64), 0.022, M_ENGINE)
cylinder('air_cleaner', (0.38, -1.66, 0.92), (0.50, -1.66, 0.92), 0.10, M_FRAME)
tube([(0.38, -1.66, 0.92), (0.26, -1.66, 0.95)], r=0.03, m=M_TYRE, radius=0)
box('oil_cooler', (-0.43, -1.66, 0.90), (0.06, 0.24, 0.20), M_FRAME)
for i in range(6):
    box('oil_fin_%d' % i, (-0.465, -1.76 + i * 0.04, 0.90), (0.012, 0.004, 0.18), M_ENGINE)

# ------------------------------------------------------------------ memory points (Blender space; exported in Enfusion space later)
POINTS = {
    'eye_driver': (-0.36, -0.30, 1.18),
    'eye_passenger': (0.36, -0.30, 1.18),
    'eye_gunner': (0.0, -0.95, 1.85),
    'slot_mk19': (0, -0.15, Z_GUN + 0.12),
    'slot_m249': (0.42, 0.52, 1.18),
}
for n, p in POINTS.items():
    e = bpy.data.objects.new(n, None)
    e.empty_display_size = 0.08
    e.location = p
    scene.collection.objects.link(e)

# ------------------------------------------------------------------ convert tube curves to meshes
for key, cu in _tubes.items():
    dg = bpy.context.evaluated_depsgraph_get()
    me = bpy.data.meshes.new_from_object(cu.evaluated_get(dg))
    o = bpy.data.objects.new('frame_' + cu.name, me)
    scene.collection.objects.link(o)
    bpy.data.objects.remove(cu, do_unlink=True)

tris = 0
for o in scene.objects:
    if o.type == 'MESH':
        o.data.calc_loop_triangles()
        tris += len(o.data.loop_triangles)
print('[fav] objects', len(scene.objects), 'tris', tris)
mn = [min((o.matrix_world @ Vector(c))[i] for o in scene.objects if o.type == 'MESH' for c in o.bound_box) for i in range(3)]
mx = [max((o.matrix_world @ Vector(c))[i] for o in scene.objects if o.type == 'MESH' for c in o.bound_box) for i in range(3)]
print('[fav] bbox min', [round(v, 3) for v in mn], 'max', [round(v, 3) for v in mx])
print('[fav] size L %.2f W %.2f H %.2f' % (mx[1] - mn[1], mx[0] - mn[0], mx[2] - mn[2]))
if OUT_BLEND:
    bpy.ops.wm.save_as_mainfile(filepath=OUT_BLEND)
