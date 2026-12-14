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
M_STEEL = mat('FAV_Steel', (0.45, 0.45, 0.45), 0.35)   # bare metal: shock shafts, engine castings (FIXLIST F3/F4)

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

def coilover(name, a, b, spring_r=0.05, turns=7, s0=0.12):
    """Shock body (lower), shaft (upper), eyes and a real spring helix between a (lower eye) and b (upper eye).
    s0 = where the spring starts (fraction of the length; raise it to let the bare shock body pass an A-arm)."""
    a, b = Vector(a), Vector(b)
    d = b - a
    cylinder(name + '_body', a + d * 0.06, a + d * 0.55, 0.026, M_ENGINE)
    cylinder(name + '_shaft', a + d * 0.55, b - d * 0.04, 0.011, M_STEEL)   # F4: was the lamp-lens material (white)
    for e, p in (('lo', a), ('hi', b)):
        sphere(name + '_eye' + e, p, 0.022, M_FRAME, seg=6)
    q = d.to_track_quat('Z', 'Y').to_matrix()
    s1 = 0.92
    turns = max(3, round(turns * (s1 - s0) / 0.80))
    pts = []
    n = turns * 10
    for i in range(n + 1):
        f = i / n
        ang = 2 * math.pi * turns * f
        local = Vector((spring_r * math.cos(ang), spring_r * math.sin(ang), (s0 + (s1 - s0) * f) * d.length))
        pts.append(tuple(a + q @ local))
    tube(pts, r=0.008, m=M_FRAME, radius=0)
    cylinder(name + '_seat', a + d * (s0 - 0.01), a + d * (s0 + 0.01), spring_r + 0.012, M_FRAME)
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
# floor cross members (the one at y 0.30 moved to 0.62: it crossed the driver's footwell)
for y in (-0.95, -0.35, 0.62, 0.90):
    tube([(-0.62, y, Z_FLOOR), (0.62, y, Z_FLOOR)])
tube([(-0.30, 1.90, 0.62), (0.30, 1.90, 0.62)])
tube([(-0.45, -2.04, 0.58), (0.45, -2.04, 0.58)])
tube([(-0.50, -1.35, 0.50), (0.50, -1.35, 0.50)])

# ------------------------------------------------------------------ body panels
Y_COWL = 0.60
# floor pan with a sunken footwell under the driver's feet (F11, test 2026-10-12: the M151 seated pose puts his soles
# at ~0.30, the floor is 0.42): well x WELL_X0..WELL_X1, y WELL_Y0..WELL_Y1, bottom WELL_Z. The M249 gunner (S105 pose)
# keeps his feet above the floor.
# Second well for the M249 gunner (UH-1H door-gunner pose since F10: soles ~0.29 at x 0.02..0.29, y 0.02..0.12).
WELL_Z = 0.27
WELLS = [(-0.62, -0.12, 0.08, 0.58), (-0.035, 0.45, -0.12, 0.34)]     # (x0, x1, y0, y1): driver, M249 gunner
ZF = Z_FLOOR - 0.02


def cut_rects(x0, x1, y0, y1):
    """Rectangles covering x0..x1 / y0..y1 minus the footwells (split into y bands at the well edges)."""
    ys = sorted({y0, y1} | {v for w in WELLS for v in w[2:] if y0 < v < y1})
    out = []
    for a, b in zip(ys, ys[1:]):
        holes = sorted((w[0], w[1]) for w in WELLS if w[2] <= a and w[3] >= b)
        x = x0
        for h0, h1 in holes:
            if h0 > x:
                out.append((x, a, min(h0, x1), b))
            x = max(x, h1)
        if x < x1:
            out.append((x, a, x1, b))
    return out


for i, (x0, y0, x1, y1) in enumerate(cut_rects(-0.62, 0.62, -0.95, 0.90)):
    panel('floor_%d' % i, [(x0, y0, ZF), (x1, y0, ZF), (x1, y1, ZF), (x0, y1, ZF)], -0.006, M_BODY)
for k, (wx0, wx1, wy0, wy1) in enumerate(WELLS):
    panel('well%d_bottom' % k, [(wx0, wy0, WELL_Z), (wx1, wy0, WELL_Z), (wx1, wy1, WELL_Z), (wx0, wy1, WELL_Z)], -0.006, M_BODY)
    for name, a, b in (('back', (wx0, wy0), (wx1, wy0)), ('front', (wx0, wy1), (wx1, wy1)),
                       ('in', (wx1, wy0), (wx1, wy1)), ('out', (wx0, wy0), (wx0, wy1))):
        panel('well%d_%s' % (k, name), [(a[0], a[1], WELL_Z), (b[0], b[1], WELL_Z), (b[0], b[1], ZF), (a[0], a[1], ZF)],
              0.006, M_BODY)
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
# E7 (user DEV 2026-10-13: "gas cans need some kind of mounting bracket, inspired by the ammo can holder on the Mk19"):
# an open cradle per jerrycan (vanilla Jerrycan_01: 0.16 thick x 0.52 tall x 0.37 long, slots JerrycanL/R at
# Enfusion (+-0.595, 0.60, -1.80), yaw 0): tray with lips, four corner posts, top rails at 2/3 can height, an X brace on
# the outer face like the cradle's cut-outs, a strap across the can; the inner rails sit against the ladder legs
JC_X, JC_Y, JC_Z0, JC_TOP = 0.595, -1.80, 0.595, 0.95
JC_HW, JC_HL, BAR = 0.087, 0.197, 0.012
for s_ in (1, -1):
    cx = JC_X * s_
    box('jc_tray_%d' % s_, (cx, JC_Y, JC_Z0), (2 * JC_HW, 2 * JC_HL, 0.008), M_FRAME)
    box('jc_lip_out_%d' % s_, (cx + JC_HW * s_, JC_Y, JC_Z0 + 0.02), (0.008, 2 * JC_HL, 0.04), M_FRAME)
    for dy in (-JC_HL, JC_HL):
        box('jc_lip_end_%d' % s_, (cx, JC_Y + dy, JC_Z0 + 0.02), (2 * JC_HW, 0.008, 0.04), M_FRAME)
        box('jc_topbar_end_%d' % s_, (cx, JC_Y + dy, JC_TOP), (2 * JC_HW, BAR, BAR), M_FRAME)
        for dx in (-JC_HW, JC_HW):
            box('jc_post_%d' % s_, (cx + dx, JC_Y + dy, (JC_Z0 + JC_TOP) / 2), (BAR, BAR, JC_TOP - JC_Z0), M_FRAME)
    for dx in (-JC_HW, JC_HW):
        box('jc_toprail_%d' % s_, (cx + dx, JC_Y, JC_TOP), (BAR, 2 * JC_HL + BAR, BAR), M_FRAME)
    xo = cx + JC_HW * s_
    tube([(xo, JC_Y - JC_HL, JC_Z0 + 0.01), (xo, JC_Y + JC_HL, JC_TOP)], r=0.006, radius=0)
    tube([(xo, JC_Y + JC_HL, JC_Z0 + 0.01), (xo, JC_Y - JC_HL, JC_TOP)], r=0.006, radius=0)
    box('jc_strap_%d' % s_, (cx + (JC_HW + 0.004) * s_, JC_Y, 0.80), (0.004, 2 * JC_HL + 0.01, 0.035), M_FRAME)

# mid verticals (engine bay / gunner seat support) and diagonals
tube([(0.62, -0.95, Z_FLOOR), (0.55, -1.00, 1.05), (0.52, -1.10, Z_TOP)], mirror=True)
tube([(0.50, -1.35, 0.50), (0.55, -1.00, 1.05)], r=TUBE_S, mirror=True)
tube([(-0.565, -1.00, 0.90), (0.565, -1.00, 0.90)])   # top gunner seat support
tube([(0.66, -0.95, Z_TUB), (0.55, -0.48, Z_GUN)], r=TUBE_S, mirror=True)
tube([(0.52, -0.62, Z_TOP), (0.55, -0.18, Z_GUN)], r=TUBE_S, mirror=True)
# E13 (user DEV 2026-10-14, red lines on a screenshot: "the side backpacks are hanging freely, add two cross bars ...
# for extra stability and mounting points"): two side bars per side from the mid vertical tube back to the ladder's outer
# rail, across the ALICE pack's back (pack Enfusion y 1.24-1.73, back panel at x 0.55) at ~1/3 and ~4/5 of its height


def _at_z(a, b, z):
    t = (z - a[2]) / (b[2] - a[2])
    return tuple(a[i] + (b[i] - a[i]) * t for i in range(3))


for zb in (1.35, 1.57):
    front = _at_z((0.55, -1.00, 1.05), (0.52, -1.10, Z_TOP), zb)      # mid vertical, upper leg
    rear = _at_z((0.52, -1.55, Z_TOP), (0.48, -2.04, 0.58), zb)       # ladder outer rail
    tube([front, rear], r=TUBE_S, mirror=True, radius=0)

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
    # tower: hoop rising from the frame and leaning OUT over the hood edge (F4: the hood side is at x 0.49 here), so the
    # coil-over stands outside the bodywork: lower eye on the lower A-arm, upper eye under the hoop top. The spring
    # starts above the upper A-arm; the bare shock body passes between its legs.
    tube([(0.36 * s, FA - 0.20, 0.62), (0.58 * s, FA - 0.08, 1.02), (0.58 * s, FA + 0.10, 1.02),
          (0.36 * s, FA + 0.22, 0.62)])
    coilover('coil_f_%d' % s, (0.58 * s, FA, 0.34), (0.58 * s, FA, 0.995), s0=0.36)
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
    # F4: the top eye sits on a steel tab welded to the mid vertical tube's bend (0.55, -1.00, 1.05)
    top = (0.585 * s, -1.06, 1.03)
    coilover('coil_r_%d' % s, (0.72 * s, -1.26, 0.42), top)
    tube([top, (0.55 * s, -1.00, 1.05)], r=TUBE_S, radius=0)
    panel('shock_tab_%d' % s, [(0.565 * s, -1.08, 1.00), (0.565 * s, -0.99, 1.02), (0.565 * s, -0.99, 1.07),
                               (0.565 * s, -1.08, 1.06)], 0.006 * s, M_FRAME)

# ------------------------------------------------------------------ engine: VW air-cooled flat-four + transaxle (F3)
# Procedural (no game or mod has a standalone engine model): crankcase, 2 finned cylinders per side along X, heads with
# valve covers, sheet-metal fan shroud with the upright fan housing, generator + belt, carburettor and intake, pulley.
DL_ENGINE = True               # F3 (user 2026-10-12): downloaded CC BY air-cooled flat-six (prep_downloads.py ->
                               # work/engine_dl.blend, joined in prep_fav.py); False = the procedural VW four below
EY, EZ = -1.74, 0.62            # crank axis (y, z); cylinders at y = EY +- 0.10
if not DL_ENGINE:
    cylinder('vw_crankcase', (0, EY + 0.20, EZ), (0, EY - 0.22, EZ), 0.12, M_STEEL, seg=16)
    box('vw_case_top', (0, EY, EZ + 0.08), (0.20, 0.40, 0.10), M_STEEL)
    for sx in (1, -1):
        for cy in (EY + 0.10, EY - 0.10):
            cylinder('vw_barrel_%d_%.2f' % (sx, cy), (0.10 * sx, cy, EZ), (0.25 * sx, cy, EZ), 0.050, M_STEEL, seg=12)
            for k in range(6):                     # cooling fins
                x = (0.125 + k * 0.022) * sx
                cylinder('vw_fin_%d_%.2f_%d' % (sx, cy, k), (x, cy, EZ), (x + 0.005 * sx, cy, EZ), 0.068, M_STEEL, seg=12)
        box('vw_head_%d' % sx, (0.275 * sx, EY, EZ), (0.05, 0.36, 0.15), M_STEEL)
        box('vw_valvecover_%d' % sx, (0.315 * sx, EY, EZ - 0.01), (0.035, 0.30, 0.10), M_FRAME)
        tube([(0.27 * sx, EY + 0.10, EZ + 0.08), (0.10 * sx, EY + 0.05, EZ + 0.30), (0.03 * sx, EY, EZ + 0.36)],
             r=0.016, m=M_STEEL, radius=0.04)    # intake manifold to the carburettor
        tube([(0.27 * sx, EY - 0.10, EZ - 0.07), (0.30 * sx, -1.98, EZ - 0.04)], r=0.018, m=M_ENGINE, radius=0)   # exhaust
    # fan shroud (black tin) over the cylinders + upright fan housing with the generator on top
    panel('vw_shroud_top', [(-0.30, -1.52, EZ + 0.15), (0.30, -1.52, EZ + 0.15), (0.30, -1.96, EZ + 0.15),
                            (-0.30, -1.96, EZ + 0.15)], 0.006, M_FRAME)
    for sx in (1, -1):
        panel('vw_shroud_side_%d' % sx, [(0.30 * sx, -1.52, EZ + 0.15), (0.30 * sx, -1.96, EZ + 0.15),
                                         (0.30 * sx, -1.96, EZ + 0.04), (0.30 * sx, -1.52, EZ + 0.04)], 0.006 * sx, M_FRAME)
    cylinder('vw_fan_housing', (0, -1.98, EZ + 0.30), (0, -1.78, EZ + 0.30), 0.15, M_FRAME, seg=20)
    box('vw_fan_base', (0, -1.88, EZ + 0.20), (0.24, 0.20, 0.12), M_FRAME)
    cylinder('vw_generator', (0, -1.98, EZ + 0.30), (0, -2.04, EZ + 0.30), 0.06, M_STEEL, seg=12)
    cylinder('vw_gen_pulley', (0, -2.04, EZ + 0.30), (0, -2.06, EZ + 0.30), 0.055, M_STEEL, seg=16)
    cylinder('vw_crank_pulley', (0, EY - 0.22, EZ), (0, -2.00, EZ), 0.085, M_STEEL, seg=16)
    for sx in (1, -1):                              # fan belt (two straight runs)
        box('vw_belt_%d' % sx, (0.06 * sx, -2.03, EZ + 0.15), (0.012, 0.012, 0.28), M_TYRE,
            rot=Matrix.Rotation(math.radians(-8 * sx), 3, 'Y'))
    cylinder('vw_carb', (0, EY, EZ + 0.33), (0, EY, EZ + 0.42), 0.035, M_STEEL, seg=12)
    cylinder('vw_distributor', (-0.08, EY - 0.18, EZ + 0.10), (-0.08, EY - 0.18, EZ + 0.20), 0.025, M_FRAME, seg=10)
# transaxle ahead of the engine: bell housing + gearbox + diff
if not DL_ENGINE:
    cylinder('vw_bellhousing', (0, EY + 0.22, EZ - 0.02), (0, EY + 0.34, EZ - 0.06), 0.15, M_STEEL, seg=16)
if not DL_ENGINE:                # the bigger downloaded engine fills the space up to the fuel tank (D2)
    box('vw_gearbox', (0, -1.29, 0.50), (0.22, 0.14, 0.18), M_STEEL)
    cylinder('vw_diff', (-0.18, RA, WR + 0.03), (0.18, RA, WR + 0.03), 0.10, M_STEEL, seg=16)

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
# top gunner footrest at his feet (F11, test 2026-10-12, S105 seated pose: soles ~0.94 at y -0.27..-0.31, x -0.13..0.01)
# on a post from the floor between the front seats
# D7 (user 2026-10-12): the footrest read as a shelf between the front seats - dropped entirely (his feet hang free)

# steering wheel (F5): its own model 'steer_' on the bone v_steering_wheel, which the M151A2 vehicle animation graph
# turns with the steering. Placed like the M151A2's wheel relative to its driver seat point (bone dump of m151a2_base.xob:
# wheel = seat + (0.005, 0.374, 0.352) Enfusion) so the M151 hand poses reach the rim. Bone frame = the M151's:
# Enfusion X (1,0,0), Y (0,0.57,-0.82) = column axis towards the driver, Z (0,0.82,0.57) = 12 o'clock; the wheel lies in
# the local XZ plane. Built here in BONE-LOCAL Blender space (local (x,y,z) -> Blender (x,z,y)): rim in the Blender XY
# plane, face normal +Z (towards the driver), 12 o'clock +Y. prep_fav.py exports it alone and adds the bone.
STEER_C = (-0.355, 0.038, 0.998)               # Blender; = SD (front seats reclined 12 deg) + M151 offset
STEER_COL = Vector((0, 0.82, -0.57))           # Blender direction from the wheel down the column to the dash
STEER_SEG = 32
bpy.ops.mesh.primitive_torus_add(major_radius=0.175, minor_radius=0.017, major_segments=STEER_SEG, minor_segments=8)
rim = bpy.context.active_object; rim.name = 'steer_rim'; rim.data.materials.append(M_TYRE)    # black grip
steer = [rim]
for ang in (0, 180, 270):                      # 3 spokes: 3, 9 and 6 o'clock, dished 2.5 cm towards the column
    a = math.radians(ang)
    tip = (0.165 * math.cos(a), 0.165 * math.sin(a), 0.0)
    steer.append(cylinder('steer_spoke_%d' % ang, (0.03 * math.cos(a), 0.03 * math.sin(a), -0.025), tip, 0.011, M_FRAME, seg=8))
steer.append(cylinder('steer_hub', (0, 0, -0.06), (0, 0, -0.015), 0.042, M_FRAME, seg=16))
steer.append(cylinder('steer_cap', (0, 0, -0.015), (0, 0, -0.005), 0.032, M_STEEL, seg=16))
join('steer_wheel', steer)
col_end = Vector(STEER_C) + STEER_COL * ((Y_COWL - STEER_C[1]) / STEER_COL.y)
cylinder('steering_column', Vector(STEER_C) + STEER_COL * 0.06, col_end, 0.02, M_FRAME)

# ------------------------------------------------------------------ front bumper + light bar (4 square lamps)
tube([(-0.48, 1.93, 0.70), (0.48, 1.93, 0.70)])
tube([(0.48, 1.93, 0.70), (0.46, 1.91, 1.00), (-0.46, 1.91, 1.00), (-0.48, 1.93, 0.70)])
tube([(-0.46, 1.91, 0.80), (0.46, 1.91, 0.80)], r=TUBE_S)
for x in (-0.30, -0.10, 0.10, 0.30):
    box('lamp_%+.2f' % x, (x, 1.93, 0.90), (0.15, 0.10, 0.13), M_FRAME)
    box('lamp_lens_%+.2f' % x, (x, 1.985, 0.90), (0.12, 0.01, 0.10), M_LIGHT)

# ------------------------------------------------------------------ weapon mounts (no weapons yet - Jackal Mk19 / M249 later)
# Mk19 (F8, user 2026-10-12): the plate sits ON the gun bar crossbars again (top of the tubes = Z_GUN + 0.024); the
# shorter pintle copy (FAV_PintleMk19: no post, pivots 0.12 lower) keeps the gun at the same height as before.
# E13 (user DEV 2026-10-14: keep the forward pintle = the green post of the source mod's Mk19.xob, drop our rear one, plate
# under the green post): post axis at Blender y 0.022 (between the crossbars y -0.18 and 0.12), foot at z 1.450 = just
# under the tubes -> the plate spans both crossbars from below (top = tube bottom Z_GUN - TUBE), the foot sits in it
# (fav/gen/gen_prefabs.py MK19_POST / MK19_POST_FOOT_Y)
box('mk19_mount_plate', (0, -0.03, Z_GUN - TUBE - 0.006), (0.30, 0.35, 0.012), M_MOUNT)
# M249 (F13, user mark 2026-10-12): pintle straight ahead of the gunner (his seat line x 0.36), on the rear edge of the
# hood just in front of the cowl; hood top there z 0.928
# D20 (user 2026-10-13): gun + gunner 5 cm higher - the plate sits on a 5 cm riser block on the hood
M249_RISE = 0.05
box('m249_pintle_plate', (0.36, 0.665, 0.926 + M249_RISE), (0.12, 0.10, 0.012), M_MOUNT)   # just ahead of the cowl tube
box('m249_pintle_riser', (0.36, 0.665, 0.928 + (M249_RISE - 0.006) / 2), (0.08, 0.07, M249_RISE - 0.004), M_MOUNT)
# E4 (user DEV 2026-10-13): the M249 gunner now uses the seated car pose and his seat went DOWN (prep_fav.py SEATS) -
# the D20 seat-rail risers are gone; the gun keeps its 5 cm riser

# ------------------------------------------------------------------ body details (detail phase 1)
# skid plate under the tub, rising to the nose
# (cut around the footwells, whose bottoms are the skid there)
SK = 0.405
for i, (x0, y0, x1, y1) in enumerate(cut_rects(-0.55, 0.55, -0.95, 0.95)):
    panel('skid_%d' % i, [(x0, y0, SK), (x1, y0, SK), (x1, y1, SK), (x0, y1, SK)], -0.005, M_FRAME)
panel('skid_nose', [(-0.55, 0.95, SK), (0.55, 0.95, SK), (0.42, 1.35, 0.50), (-0.42, 1.35, 0.50)], -0.005, M_FRAME)
# floor ribs, interrupted by the footwells
for x in (-0.36, 0.0, 0.36):
    for i, (rx0, y0, rx1, y1) in enumerate(cut_rects(x - 0.015, x + 0.015, -0.87, 0.83)):
        if rx1 - rx0 > 0.02:
            box('floor_rib_%+.2f_%d' % (x, i), (x, (y0 + y1) / 2, Z_FLOOR - 0.008), (0.03, y1 - y0, 0.012), M_BODY)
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
for i, x in enumerate((-0.46, -0.37, -0.27)):        # pedals hang down into the footwell (F11)
    tube([(x, 0.55, 0.78), (x, 0.47, 0.42)], r=0.008, radius=0)
    box('pedal_%d' % i, (x, 0.465, 0.42), (0.06 if i else 0.09, 0.015, 0.08), M_TYRE, rot=Matrix.Rotation(math.radians(25), 3, 'X'))
# gear lever on the floor strip between the two footwells (x -0.12..-0.035)
tube([(-0.078, 0.05, Z_FLOOR + 0.02), (-0.078, -0.02, 0.80)], r=0.010, radius=0)
sphere('gear_knob', (-0.078, -0.02, 0.81), 0.025, M_TYRE)
box('gear_boot', (-0.078, 0.05, Z_FLOOR + 0.03), (0.08, 0.08, 0.04), M_TYRE)
tube([(-0.14, 0.02, Z_FLOOR + 0.02), (-0.14, -0.14, 0.66)], r=0.010, radius=0)
box('handbrake_grip', (-0.14, -0.15, 0.67), (0.03, 0.08, 0.03), M_TYRE, rot=Matrix.Rotation(math.radians(-60), 3, 'X'))
# side shelves behind the seats for the radio (right) and ammo cans (left)
panel('shelf_r', [(0.31, -1.22, 0.80), (0.62, -1.22, 0.80), (0.62, -0.97, 0.80), (0.31, -0.97, 0.80)], 0.008, M_FRAME, mirror=True)
# fuel tank behind the seats (hit zone FuelTank_01), filler cap on top
box('fuel_tank', (0, -1.045, 0.66), (0.60, 0.18, 0.38), M_BODY)   # D2: slimmer, room for the bigger engine
cylinder('fuel_cap', (0.20, -1.045, 0.85), (0.20, -1.045, 0.88), 0.035, M_FRAME)
# rear: bumper, engine guard hoop, muffler + tail pipe, air cleaner, oil cooler
tube([(-0.50, -2.10, 0.55), (0.50, -2.10, 0.55)])
tube([(-0.45, -2.06, 0.58), (-0.42, -2.12, 1.02), (0.42, -2.12, 1.02), (0.45, -2.06, 0.58)])
if not DL_ENGINE:
    cylinder('muffler', (0.42, -1.82, 0.62), (0.42, -2.06, 0.62), 0.065, M_ENGINE)   # beside the engine, right
if not DL_ENGINE:
    cylinder('muffler_cap', (0.42, -2.06, 0.62), (0.42, -2.075, 0.62), 0.068, M_FRAME)
if not DL_ENGINE:
    tube([(0.30, -1.80, 0.70), (0.42, -1.80, 0.64)], r=0.022, m=M_ENGINE, radius=0)
if not DL_ENGINE:
    cylinder('tail_pipe', (0.42, -2.07, 0.62), (0.42, -2.14, 0.64), 0.022, M_ENGINE)
if not DL_ENGINE:
    cylinder('air_cleaner', (0.38, -1.66, 0.92), (0.50, -1.66, 0.92), 0.10, M_FRAME)
if not DL_ENGINE:
    tube([(0.38, -1.66, 0.92), (0.26, -1.66, 0.95)], r=0.03, m=M_TYRE, radius=0)
# engine-deck cargo rack (expanded metal, see-through) between the gunner seat back and the ladder legs, above the
# fan housing: the vanilla ALICE packs lie on it (F2); the engine stays visible through the mesh and from the sides
RACK_Z, RACK_Y0, RACK_Y1, RACK_X = 1.09, -1.36, -1.86, 0.45
tube([(-RACK_X, RACK_Y0, RACK_Z), (RACK_X, RACK_Y0, RACK_Z), (RACK_X, RACK_Y1, RACK_Z), (-RACK_X, RACK_Y1, RACK_Z),
      (-RACK_X, RACK_Y0, RACK_Z)], r=TUBE_S, radius=0)
panel('rack_mesh', [(-RACK_X, RACK_Y0, RACK_Z), (RACK_X, RACK_Y0, RACK_Z), (RACK_X, RACK_Y1, RACK_Z),
                    (-RACK_X, RACK_Y1, RACK_Z)], 0.004, M_MESH)
for sx in (1, -1):
    tube([(RACK_X * sx, RACK_Y0, RACK_Z), (0.55 * sx, -1.04, 1.06)], r=TUBE_S, radius=0)     # to the mid verticals
    tube([(RACK_X * sx, RACK_Y1, RACK_Z), (0.494 * sx, -1.866, RACK_Z)], r=TUBE_S, radius=0)  # to the ladder legs
if not DL_ENGINE:
    box('oil_cooler', (-0.43, -1.66, 0.90), (0.06, 0.24, 0.20), M_FRAME)
if not DL_ENGINE:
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
