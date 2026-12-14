"""Convert the A-29 Super Tucano source .blend into an Enfusion-ready FBX.

usage: blender -b A29SUPERTUCANO.blend --factory-startup --python prep_a29.py -- <out_fbx> <out_json> [<out_blend>]

Coordinates: the source faces +Y (Z up). We move the origin to the approximate CG at ground
level, scale by 1.1 (source is GTA-scaled; cockpit too small for Reforger characters) and rotate
180 deg about Z so the nose points to -Y, which is the Enfusion Blender Tools convention
(default FBX export -Z forward / Y up => Enfusion +Z forward).

Enfusion model space from final Blender space: (x_e, y_e, z_e) = (-x_b, z_b, -y_b).
"""
import bpy, bmesh, mathutils, math, sys, json

argv = sys.argv[sys.argv.index('--') + 1:]
OUT_FBX, OUT_JSON = argv[0], argv[1]
OUT_BLEND = argv[2] if len(argv) > 2 else None

SCALE = 1.1
ORIGIN_SHIFT = mathutils.Vector((0.0, -1.3, 0.68))  # applied before scale (source coords)

GM_METAL = 'metal_2mm_BC12BF6AC97F2458'
GM_METAL3 = 'metal_3mm_EDB153DC99889624'
GM_GLASS = None  # resolved from argv json later if provided

def log(*a):
    print('[prep]', *a)

# ------------------------------------------------------------------ cleanup
DELETE = ['a29.col', 'gear_rm1.col', 'gear_rm1', 'dials', 'wing_l.001', 'wing_r.001',
          'break_extra_1', 'break_extra_3']
for o in list(bpy.data.objects):
    if o.name in DELETE or o.name.startswith('mod_'):
        bpy.data.objects.remove(o, do_unlink=True)

# flatten hierarchy (keep world transforms), drop the a29.mesh root empty
for o in bpy.data.objects:
    if o.parent:
        mw = o.matrix_world.copy()
        o.parent = None
        o.matrix_world = mw
for o in list(bpy.data.objects):
    if o.type == 'EMPTY':
        bpy.data.objects.remove(o, do_unlink=True)

# ------------------------------------------------------------------ materials
def new_mat(name, color=(0.5, 0.5, 0.5, 1)):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.diffuse_color = color
    return m

rename = {'a29_1': 'A29_Body', 'a_29b': 'A29_Wheels', 'Cockpit': 'A29_Cockpit',
          'Cockpit02': 'A29_Panels', 'Material.001': 'A29_Dash', 'Glass': 'A29_Glass'}
for old, new in rename.items():
    m = bpy.data.materials.get(old)
    if m:
        m.name = new
dark = new_mat('A29_Dark', (0.05, 0.05, 0.05, 1))

for o in bpy.data.objects:
    if o.type != 'MESH':
        continue
    for slot in o.material_slots:
        if slot.material is None:
            slot.link = 'DATA'
            slot.material = dark
    # keep only first UV map
    me = o.data
    for ca in list(me.color_attributes):
        me.color_attributes.remove(ca)
    while len(me.uv_layers) > 1:
        me.uv_layers.remove(me.uv_layers[-1])
    if len(me.uv_layers):
        me.uv_layers[0].name = 'UVMap'

# ------------------------------------------------------------------ global transform
G = (mathutils.Matrix.Scale(SCALE, 4) @
     mathutils.Matrix.Translation(ORIGIN_SHIFT))
for o in bpy.data.objects:
    o.matrix_world = G @ o.matrix_world
# apply all transforms into mesh data so every object sits at identity
for o in bpy.data.objects:
    if o.type == 'MESH':
        o.data.transform(o.matrix_world)
        # custom normals: transform() handles them in 4.1+ (rotation only => fine)
        o.matrix_world = mathutils.Matrix.Identity(4)

def objverts(name):
    o = bpy.data.objects[name]
    return [v.co.copy() for v in o.data.vertices]

def bbox(vs):
    mn = mathutils.Vector((min(v.x for v in vs), min(v.y for v in vs), min(v.z for v in vs)))
    mx = mathutils.Vector((max(v.x for v in vs), max(v.y for v in vs), max(v.z for v in vs)))
    return mn, mx

def to_e(v):
    """final blender coords -> enfusion model coords (verified in game: x->x, z->y up, y->z forward)"""
    return [round(v.x, 4), round(v.z, 4), round(v.y, 4)]

info = {'bones': {}, 'points': {}}

def hinge(name, span_axis, chord_sign):
    """Hinge line of a control surface = its leading edge.
    span_axis: 0 (x) or 2 (z). chord_sign: +1 if the leading edge lies toward +Y (blender), -1 toward -Y.
    Nose points -Y, so for surfaces behind their hinge the leading edge is toward -Y => chord_sign=-1."""
    vs = objverts(name)
    lo = min(v[span_axis] for v in vs); hi = max(v[span_axis] for v in vs)
    span = hi - lo
    def edge_point(sel):
        best = min(sel, key=lambda v: chord_sign * -v.y)  # most leading
        near = [v for v in sel if abs(v.y - best.y) < 0.03]
        return sum(near, mathutils.Vector()) / len(near)
    a = edge_point([v for v in vs if v[span_axis] < lo + 0.15 * span])
    b = edge_point([v for v in vs if v[span_axis] > hi - 0.15 * span])
    pivot = (a + b) / 2
    axis = (b - a).normalized()
    return pivot, axis

def make_bone(name, pivot, children, axis=None, parent=None):
    e = bpy.data.objects.new(name, None)
    bpy.context.scene.collection.objects.link(e)
    e.empty_display_size = 0.15
    if parent:
        e.parent = bpy.data.objects[parent]
        bpy.context.view_layer.update()
        e.matrix_world = mathutils.Matrix.Translation(pivot)
    else:
        e.location = pivot
    bpy.context.view_layer.update()
    for c in children:
        co = bpy.data.objects[c]
        mw = co.matrix_world.copy()
        co.parent = e
        co.matrix_parent_inverse = e.matrix_world.inverted()
        co.matrix_world = mw
    # Enfusion axis is expressed in model space; bones keep identity orientation
    ax = None
    if axis is not None:
        ae = mathutils.Vector((axis.x, axis.z, axis.y))
        ax = [round(c, 4) for c in ae]
    info['bones'][name] = {'pivot': to_e(pivot), 'axis': ax, 'parent': parent}
    return e

bpy.context.view_layer.update()

# ---- control surfaces (leading edge toward nose = -Y => chord_sign -1)
for n in ('aileron_l', 'aileron_r', 'elevator_l', 'elevator_r'):
    p, a = hinge(n, 0, 1)
    if a.x < 0: a = -a  # consistent +X direction
    make_bone(n + '_bone', p, [n], a)
p, a = hinge('rudder', 2, 1)
if a.z < 0: a = -a
make_bone('rudder_bone', p, ['rudder'], a)

# airbrake: hinge at its front edge, axis along X
vs = objverts('airbrake_l'); mn, mx = bbox(vs)
front = [v for v in vs if v.y > mx.y - 0.03]
p = sum(front, mathutils.Vector()) / len(front)
make_bone('airbrake_bone', p, ['airbrake_l'], mathutils.Vector((1, 0, 0)))

# propeller: hub centre
vs = objverts('prop_1_slow'); mn, mx = bbox(vs)
p = mathutils.Vector(((mn.x + mx.x) / 2, mx.y - 0.1, (mn.z + mx.z) / 2))
make_bone('prop', p, ['prop_1_slow'], mathutils.Vector((0, 1, 0)))
info['points']['prop_radius'] = round(max(mx.x - mn.x, mx.z - mn.z) / 2, 3)

# control stick
vs = objverts('steeringwheel'); mn, mx = bbox(vs)
p = mathutils.Vector(((mn.x + mx.x) / 2, (mn.y + mx.y) / 2, mn.z))
make_bone('stick', p, ['steeringwheel'])

# canopy: hinged on the right-hand side (pilot's right = -X in final blender space)
vs = objverts('door_dside_f'); mn, mx = bbox(vs)
p = mathutils.Vector((mx.x - 0.02, (mn.y + mx.y) / 2, mn.z + 0.05))
make_bone('canopy', p, ['door_dside_f', 'windscreen'], mathutils.Vector((0, 1, 0)))

# landing gear.  Strut top = max z of the strut mesh.
def strut_top(name):
    vs = objverts(name); mn, mx = bbox(vs)
    top = [v for v in vs if v.z > mx.z - 0.04]
    c = sum(top, mathutils.Vector()) / len(top)
    return c

pf = strut_top('gear_f')
make_bone('gear_nose', pf, ['gear_f', 'gear_f.001', 'gear_door_fl'], mathutils.Vector((1, 0, 0)))
for side, strut, wheel, door in (('l', 'gear_rl', 'wheel_lr', 'gear_door_rl2'), ('r', 'gear_rr', 'wheel_rr', 'gear_door_rr2')):
    pm = strut_top(strut)
    make_bone('gear_main_' + side, pm, [strut, door], mathutils.Vector((0, 1, 0)))

# wheel bones (children of gear bones) at wheel centres
for wname, bname, parent in (('wheel_lf', 'wheel_nose', 'gear_nose'), ('wheel_lr', 'wheel_main_l', 'gear_main_l'), ('wheel_rr', 'wheel_main_r', 'gear_main_r')):
    vs = objverts(wname); mn, mx = bbox(vs)
    c = (mn + mx) / 2
    make_bone(bname, c, [wname], mathutils.Vector((1, 0, 0)), parent=parent)
    info['points'][bname + '_radius'] = round((mx.z - mn.z) / 2, 3)
    info['points'][bname + '_bottom'] = to_e(mathutils.Vector((c.x, c.y, mn.z)))

# ------------------------------------------------------------------ prop blur disc
vs = objverts('prop_1_slow'); mn, mx = bbox(vs)
r = max(mx.x - mn.x, mx.z - mn.z) / 2
hub = bpy.data.objects['prop'].location
bm = bmesh.new()
segs = 48
centre = bm.verts.new((0, 0, 0))
ring = [bm.verts.new((r * math.cos(2 * math.pi * i / segs), 0, r * math.sin(2 * math.pi * i / segs))) for i in range(segs)]
uv_faces = []
for i in range(segs):
    f = bm.faces.new((centre, ring[i], ring[(i + 1) % segs]))
uvl = bm.loops.layers.uv.new('UVMap')
for f in bm.faces:
    for l in f.loops:
        co = l.vert.co
        l[uvl].uv = (0.5 + co.x / (2 * r), 0.5 + co.z / (2 * r))
me = bpy.data.meshes.new('prop_blur')
bm.to_mesh(me); bm.free()
blur = bpy.data.objects.new('prop_blur', me)
bpy.context.scene.collection.objects.link(blur)
blur.location = hub + mathutils.Vector((0, 0.12, 0))
blur.data.materials.append(new_mat('A29_PropBlur', (0.1, 0.1, 0.1, 0.3)))
bpy.context.view_layer.update()
blur.data.transform(blur.matrix_world); blur.matrix_world = mathutils.Matrix.Identity(4)
make_bone('prop_blur_bone', hub, ['prop_blur'])
info['points']['prop_blur_radius'] = round(r, 3)

# ------------------------------------------------------------------ colliders
def gm_material(name):
    return bpy.data.materials.get(name) or bpy.data.materials.new(name)

def _hull_bm(points):
    bm = bmesh.new()
    for p in points:
        bm.verts.new(p)
    bmesh.ops.convex_hull(bm, input=list(bm.verts), use_existing_faces=False)
    used = {v for f in bm.faces for v in f.verts}
    for v in [v for v in bm.verts if v not in used]:
        bm.verts.remove(v)
    for e in [e for e in bm.edges if not e.link_faces]:
        bm.edges.remove(e)
    return bm

def _is_convex(bm, tol=0.002):
    bm.normal_update()
    for f in bm.faces:
        if f.calc_area() < 1e-4:
            return False
        if min(e.calc_length() for e in f.edges) < 0.005:
            return False
        # reject slivers: smallest angle below ~2 degrees
        for l in f.loops:
            if l.calc_angle() < 0.01:
                return False
        c = f.calc_center_median(); n = f.normal
        for v in bm.verts:
            if (v.co - c).dot(n) > tol:
                return False
        for e in f.edges:
            if len(e.link_faces) != 2:
                return False
    return True

def hull_from_points(name, pts, usage='VehicleFireView', gamemat=GM_METAL, max_verts=96):
    # snap to a grid to kill the coincident vertices of the triangle soup, then iterate until valid
    grid = 0.02
    for attempt in range(14):
        cells = {}
        for p in pts:
            cells.setdefault((round(p.x / grid), round(p.y / grid), round(p.z / grid)), p)
        cand = list(cells.values())
        bm = _hull_bm(cand)
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=grid * 0.5)
        bmesh.ops.dissolve_degenerate(bm, dist=grid * 0.25, edges=bm.edges)
        hull_pts = [v.co.copy() for v in bm.verts]
        bm.free()
        bm = _hull_bm(hull_pts)  # re-hull the cleaned point set
        if len(bm.verts) <= max_verts and _is_convex(bm):
            break
        if attempt == 13:
            log('WARNING: hull still invalid', name)
            break
        bm.free()
        grid *= 1.3
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me); bm.free()
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    o.data.materials.append(gm_material(gamemat))
    o['usage'] = usage
    log('collider', name, 'verts', len(me.vertices), 'faces', len(me.polygons), 'grid', round(grid, 3))
    info['points'].setdefault('colliders', []).append(name)
    return o

def pts_of(names, cond=lambda v: True, step=1):
    out = []
    for n in names:
        vs = objverts(n)
        out += [v for v in vs[::step] if cond(v)]
    return out

fus = ['bodyshell', 'chassis']
# fuselage split along Y (nose is -Y). Boundaries in final coords.
ys = [v.y for v in objverts('bodyshell')]
ymin, ymax = min(ys), max(ys)
log('fuselage y range', ymin, ymax)
segments = [('UCX_engine', ymax - 1.9, ymax + 1), ('UCX_cockpit', ymax - 4.4, ymax - 1.8),
            ('UCX_fuselage_rear', ymin - 1, ymax - 4.3)]
for name, a, b in segments:
    # exclude the wing roots/fillets: keep |x| < 0.75
    hull_from_points(name, pts_of(fus, lambda v, a=a, b=b: a <= v.y <= b and abs(v.x) < 0.75, 2))
# tail cone + fin + stabilisers
hull_from_points('UCX_tail_fin', pts_of(['tail', 'rudder'], lambda v: abs(v.x) < 0.3 and v.z > 1.6 * SCALE / 1.1))
hull_from_points('UCX_stab_l', pts_of(['tail', 'elevator_l'], lambda v: v.x < -0.25))
hull_from_points('UCX_stab_r', pts_of(['tail', 'elevator_r'], lambda v: v.x > 0.25))
# wings: inner/outer panels per side.  Final coords: left wing (pilot's left) is +X.
for side, sgn, wing, ail in (('l', -1, 'wing_l', 'aileron_l'), ('r', 1, 'wing_r', 'aileron_r')):
    vs = pts_of([wing, ail])
    xs = [abs(v.x) for v in vs]; xmax = max(xs)
    hull_from_points(f'UCX_wing_{side}_inner', [v for v in vs if 0.5 < abs(v.x) < 3.0 and sgn * v.x > 0])
    hull_from_points(f'UCX_wing_{side}_outer', [v for v in vs if abs(v.x) >= 2.9 and sgn * v.x > 0])
hull_from_points('UCX_tank_center', pts_of(['break_extra_4'], step=1))
hull_from_points('UCX_canopy', pts_of(['door_dside_f', 'windscreen', 'windscreen_r']), gamemat=argv[3] if len(argv) > 3 else GM_METAL)

# ------------------------------------------------------------------ memory points (as info only)
# gun muzzles: leading edge of the wing, just outboard of the main gear, under the wing
for side, sgn in (('l', 1), ('r', -1)):
    vs = [v for v in objverts('wing_' + side) if 1.9 < sgn * v.x < 2.2]
    if vs:
        lead = min(vs, key=lambda v: v.y)
        info['points']['gun_' + side] = to_e(mathutils.Vector((lead.x, lead.y - 0.05, lead.z - 0.08)))
# pylons: bottom of pylon structures. inner station was where the drop tanks hung, outer where pods were.
# (source coords, converted) - inner tank lugs top ~z 0.42 at x +-2.35, y ~1.6 ; outer pod lugs z ~0.49 at x +-3.31, y ~1.41
def src_to_final(x, y, z):
    v = G @ mathutils.Vector((x, y, z, 1))
    return mathutils.Vector((v.x, v.y, v.z))
for name, (x, y, z) in {'pylon_l_in': (-2.35, 1.62, 0.42), 'pylon_r_in': (2.35, 1.62, 0.42),
                        'pylon_l_out': (-3.31, 1.41, 0.49), 'pylon_r_out': (3.31, 1.41, 0.49)}.items():
    info['points'][name] = to_e(src_to_final(x, y, z))
for name, (x, y, z) in {'seat_front_src': (0.0, 1.85, 1.0), 'seat_rear_src': (0.0, 0.75, 1.1)}.items():
    info['points'][name] = to_e(src_to_final(x, y, z))

mn = mathutils.Vector((1e9,) * 3); mx = -mn
for o in bpy.data.objects:
    if o.type == 'MESH' and not o.name.startswith('UCX_'):
        for v in o.data.vertices:
            w = o.matrix_world @ v.co
            for i in range(3):
                mn[i] = min(mn[i], w[i]); mx[i] = max(mx[i], w[i])
info['bbox_enfusion'] = [to_e(mn), to_e(mx)]
log('bbox blender', mn, mx)

# ------------------------------------------------------------------ export
bpy.context.view_layer.update()
if OUT_BLEND:
    bpy.ops.wm.save_as_mainfile(filepath=OUT_BLEND)
bpy.ops.export_scene.fbx(filepath=OUT_FBX, use_selection=False, object_types={'MESH', 'EMPTY'},
                         use_custom_props=True, add_leaf_bones=False, bake_anim=False,
                         mesh_smooth_type='OFF', use_mesh_modifiers=True, colors_type='NONE', path_mode='STRIP',
                         apply_unit_scale=True, global_scale=1.0)
json.dump(info, open(OUT_JSON, 'w'), indent=1)
log('exported', OUT_FBX)
