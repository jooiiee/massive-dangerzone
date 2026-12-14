"""DCL-120 sight: SketchUp Collada -> clean, real-scale, Reforger-oriented model with bones, colliders and FBX.

usage: blender -b --factory-startup -P prep_dcl120.py -- <model.dae> <out dir> [--render <review dir>]
                                                       [--keep-hub-labels]

Source facts (inspect/ renders, 2026-10-14):
- SketchUp inches; the Collada root "SketchUp" carries the 0.0254 scale but child matrix_world ignores it -> set it to 1
  and work in inches. Model axes: front window at low X, shooter end at high X, +Y = shooter's right, Z up.
- Every face exists twice (front + back side, ~11k coincident pairs) -> keep one, then recalc normals.
- Leftovers: group_2* (flat copy of the front outline 5 cm ahead), group_3* (guide plane), group_34* (6 stacked
  screws), mount* (the HMG's own rail lying in the base channel - the weapon provides the rail in game).
- group_0* = range dial (3 spokes 400 / 800 / 1200 at 0 / 135 / 225 deg, hub prints 200 / 600 between them),
  turns about the model Y axis through (10.1715, *, 1.1685).
- Real size 330 x 180 x 155 mm (OpticsPlanet) vs 357 x 188 x 161 model-inch-mm, rail width 0.856 in vs 0.835 in
  -> SCALE 0.96.

Output (Blender Z up, model facing +Y = Enfusion +Z): <out>/DCL120.fbx (+ .blend, _info.json).
Materials: DCL_Body, DCL_PrintWhite, DCL_PrintYellow, DCL_Glass, DCL_Collimator (reticle quad), collider gadget_metal.
Origin = top of the weapon rail in the base channel (centre of the channel), = snap_weapon.
"""
import bpy, bmesh, sys, os, re, math, json
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index('--') + 1:]
DAE, OUT = argv[0], argv[1]
REVIEW = argv[argv.index('--render') + 1] if '--render' in argv else None
KEEP_HUB_LABELS = '--keep-hub-labels' in argv
os.makedirs(OUT, exist_ok=True)

INCH = 0.0254
SCALE = 0.96
K = INCH * SCALE
# origin in model inches: channel centre (y), top of the HMG rail = channel ceiling (z), middle of the channel (x)
X0, Y0, Z0 = 8.395, 4.980, 1.189
DIAL_X, DIAL_Z = 10.1715, 1.1685
DIAL_Y_BASE = 8.36            # outer face of the dial housing (model y)
GLASS_PANE_X = 4.407          # rear window pane (the reticle is drawn just behind it)
NAME = 'DCL120'


def log(*a):
    print('[prep]', *a)


def to_b(p):
    """model inches -> Blender metres (x right, y forward, z up)."""
    return Vector(((p[1] - Y0) * K, -(p[0] - X0) * K, (p[2] - Z0) * K))


# ------------------------------------------------------------------ import
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.wm.collada_import(filepath=DAE)
bpy.data.objects['SketchUp'].scale = (1, 1, 1)
bpy.context.view_layer.update()
scene = bpy.context.scene

LEFTOVER = re.compile(r'(group_(2|3|34)(\.\d+)?|mount(\.\d+)?)$')
DIAL = re.compile(r'group_0(\.\d+)?$')

MAT_MAP = {'Color_004': 'DCL_Body', 'material': 'DCL_Body', 'Metal_Corrogated_Shiny': 'DCL_Body',
           'Color_000': 'DCL_PrintWhite', 'Color_E03': 'DCL_PrintYellow', 'Color_E04': 'DCL_PrintYellow',
           'Translucent_Glass_Gray': 'DCL_Glass', 'Color_D02': 'DCL_Glass'}
DROP_MATS = {'Color_A05'}     # red dot painted on the window - the game draws the reticle
OUT_MATS = ['DCL_Body', 'DCL_PrintWhite', 'DCL_PrintYellow', 'DCL_Glass']
# which face of a coincident pair to keep (higher wins)
PRIO = {'DCL_PrintYellow': 3, 'DCL_PrintWhite': 2, 'DCL_Glass': 2, 'DCL_Body': 1}

# collect faces per output part (body / dial) in model inches
parts = {'body': [], 'dial': []}       # list of (verts[], material)
removed = []
for o in list(scene.objects):
    if o.type != 'MESH':
        continue
    if LEFTOVER.match(o.name):
        removed.append(o.name)
        continue
    part = 'dial' if DIAL.match(o.name) else 'body'
    mw = o.matrix_world
    for p in o.data.polygons:
        slot = o.material_slots[p.material_index] if o.material_slots else None
        src = slot.material.name if slot and slot.material else 'material'
        if src in DROP_MATS:
            continue
        verts = [tuple(mw @ o.data.vertices[v].co) for v in p.vertices]
        mat = MAT_MAP.get(src, 'DCL_Body')
        # glass: only the rear pane (where the reticle sits). The front pane and the glass block between the panes
        # made up to 8 see-through layers (all double-sided) - the window looked nearly opaque (user, 2026-10-14)
        if mat == 'DCL_Glass' and any(abs(v[0] - GLASS_PANE_X) > 0.02 for v in verts):
            continue
        parts[part].append((verts, mat))
log('removed leftovers', len(removed), sorted({re.sub(r'\.\d+$', '', n) for n in removed}))


def angle_deg(x, z):
    return math.degrees(math.atan2(z - DIAL_Z, x - DIAL_X))


if not KEEP_HUB_LABELS:
    # printed 200 (about -69 deg) and 600 (about +69 deg) on the dial hub: the dial only shows 400 / 800 / 1200,
    # the gap between 1200 and 400 is the unlabelled 25 m setting (user, 2026-10-14)
    # every glyph face exists twice (yellow front + uncoloured back): drop the twins too, or a grey "200" stays
    def fkey(verts):
        return frozenset(tuple(round(c, 4) for c in v) for v in verts)

    label_keys = set()
    for verts, mat in parts['dial']:
        if mat == 'DCL_PrintYellow':
            cx = sum(v[0] for v in verts) / len(verts); cz = sum(v[2] for v in verts) / len(verts)
            if 55 < abs(angle_deg(cx, cz)) < 85:
                label_keys.add(fkey(verts))
    # the glyphs are cut into the hub rim: deleting them leaves "200"-shaped holes, so paint them body colour
    keep = [(v, 'DCL_Body' if fkey(v) in label_keys else m) for v, m in parts['dial']]
    dropped = sum(1 for v, m in parts['dial'] if fkey(v) in label_keys)
    parts['dial'] = keep
    log('hub label faces painted over', dropped)

# materials
mats = {}
COL = {'DCL_Body': (0.08, 0.08, 0.085, 1), 'DCL_PrintWhite': (0.9, 0.9, 0.9, 1),
       'DCL_PrintYellow': (0.95, 0.8, 0.1, 1), 'DCL_Glass': (0.3, 0.45, 0.4, 0.35)}
for n in OUT_MATS:
    m = bpy.data.materials.new(n)
    m.diffuse_color = COL[n]
    mats[n] = m

# wipe the imported scene
for o in list(scene.objects):
    bpy.data.objects.remove(o)


def orient_islands(bm, faces):
    pool = set(faces)
    closed_n = open_n = open_faces = 0
    to_double = []
    while pool:
        seed = pool.pop()
        island = [seed]; stack = [seed]
        while stack:
            f = stack.pop()
            for e in f.edges:
                for g in e.link_faces:
                    if g in pool:
                        pool.remove(g); island.append(g); stack.append(g)
        iset = set(island)
        closed = all(sum(1 for g in e.link_faces if g in iset) == 2 for f in island for e in f.edges)
        bmesh.ops.recalc_face_normals(bm, faces=island)
        if closed:
            closed_n += 1
        else:
            open_n += 1; open_faces += len(island)
            to_double.extend(island)
    if to_double:
        ret = bmesh.ops.duplicate(bm, geom=to_double)
        bmesh.ops.reverse_faces(bm, faces=[g for g in ret['geom'] if isinstance(g, bmesh.types.BMFace)])
    log('islands closed', closed_n, 'open', open_n, 'open faces doubled', open_faces)


def build(name, faces):
    bm = bmesh.new()
    vmap = {}

    def vert(p):
        k = tuple(round(c, 4) for c in p)
        v = vmap.get(k)
        if v is None:
            v = vmap[k] = bm.verts.new(to_b(p))
        return v

    seen = {}
    dup = 0
    for verts, mat in faces:
        vs = [vert(p) for p in verts]
        if len(set(vs)) < 3:
            continue
        key = frozenset(vs)
        if key in seen:
            dup += 1
            f_old = seen[key]
            if PRIO[mat] > PRIO[OUT_MATS[f_old.material_index]]:
                f_old.material_index = OUT_MATS.index(mat)
            continue
        try:
            f = bm.faces.new(vs)
        except ValueError:
            dup += 1
            continue
        f.material_index = OUT_MATS.index(mat)
        seen[key] = f
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.00005)
    # glass panes are single planes; they get a back face later. Closed islands: recalc normals. Open islands
    # (recalc turned the open base inside out, ray parity failed on the open shell): make them double-sided.
    orient_islands(bm, [f for f in bm.faces if OUT_MATS[f.material_index] != 'DCL_Glass'])
    loose = [v for v in bm.verts if not v.link_faces]
    bmesh.ops.delete(bm, geom=loose, context='VERTS')
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    for n in OUT_MATS:
        me.materials.append(mats[n])
    o = bpy.data.objects.new(name, me)
    scene.collection.objects.link(o)
    log(name, 'faces', len(me.polygons), 'tris', sum(len(p.vertices) - 2 for p in me.polygons), 'duplicates dropped', dup)
    return o


body = build('body', parts['body'])
dial = build('dial', parts['dial'])

# glass stays single-sided geometry: its material (DCL120_Glass.emat) renders both sides (Cull none)
log('glass faces (rear pane only)', sum(1 for f in body.data.polygons if f.material_index == OUT_MATS.index('DCL_Glass')))

# UVs: box projection in metres (materials tile vanilla _1m maps via GlobalMapsUVTransform)
for o in (body, dial):
    me = o.data
    uv = me.uv_layers.new(name='UVMap')
    for p in me.polygons:
        n = p.normal
        ax = max(range(3), key=lambda i: abs(n[i]))
        for li in p.loop_indices:
            co = me.vertices[me.loops[li].vertex_index].co
            u, v = [(co.y, co.z), (co.x, co.z), (co.x, co.y)][ax]
            uv.data[li].uv = (u, v)

# ------------------------------------------------------------------ bones
BONE_LEN = 0.01
arm = bpy.data.armatures.new('w_root')
w_root = bpy.data.objects.new('w_root', arm)
scene.collection.objects.link(w_root)
bpy.context.view_layer.objects.active = w_root

HOOD_RAIL = (5.9595, 4.980, 6.353)
REAR_RAIL = (14.8545, 5.006, 3.134)
LEFT_RAIL = (5.4375, 1.767, 4.183)
RIGHT_RAIL = (5.4375, 8.192, 4.211)
SIGHT_Y, SIGHT_Z = 4.977, 4.022          # window centre = red dot = sight line
WIN_REAR_X = 4.407                      # rear glass plane (dot painted here)
WIN_L, WIN_R, WIN_B, WIN_T = 2.615, 7.339, 2.644, 5.400
REAR_END_X = 16.53

BONES = {
    'snap_weapon': (X0, Y0, Z0),
    'sk_dial': (DIAL_X, DIAL_Y_BASE, DIAL_Z),
    'eye': (REAR_END_X, SIGHT_Y, SIGHT_Z),
    # square reticle area (side = window width) centred on the sight line: the engine maps UV 0..1 onto
    # ref_tl..ref_br with one scale, so a 1.7:1 rectangle drew the 40 MOA circle as an ellipse (game test 1)
    'ref_tl': (WIN_REAR_X, WIN_L, SIGHT_Z + (WIN_R - WIN_L) / 2),
    'ref_br': (WIN_REAR_X, WIN_R, SIGHT_Z - (WIN_R - WIN_L) / 2),
    'slot_rail_top': HOOD_RAIL,
    'slot_rail_rear': REAR_RAIL,
    'slot_rail_left': LEFT_RAIL,
    'slot_rail_right': RIGHT_RAIL,
}
bpy.ops.object.mode_set(mode='EDIT')
for name, p in BONES.items():
    eb = arm.edit_bones.new(name)
    eb.head = to_b(p)
    eb.tail = eb.head + Vector((0, BONE_LEN, 0))     # +Y, roll 0 = identity frame (as SilvaCompass)
    eb.roll = 0
bpy.ops.object.mode_set(mode='OBJECT')


def skin(obj, bone):
    obj.parent = w_root
    if bone:
        vg = obj.vertex_groups.new(name=bone)
        vg.add(list(range(len(obj.data.vertices))), 1.0, 'REPLACE')
        mod = obj.modifiers.new('armature', 'ARMATURE')
        mod.object = w_root


skin(body, None)
skin(dial, 'sk_dial')

# helper bones need a skinned mesh to survive the import: a 0.1 mm triangle each, hidden inside the base
HIDE = to_b((X0, Y0, Z0 + 0.3))
for name in BONES:
    if name == 'sk_dial':
        continue
    me = bpy.data.meshes.new(name + '_dummy')
    me.from_pydata([HIDE + Vector((-0.00005, 0, 0)), HIDE + Vector((0.00005, 0, 0)), HIDE + Vector((0, 0, 0.0001))], [], [(0, 1, 2)])
    me.materials.append(mats['DCL_Body'])
    me.uv_layers.new(name='UVMap')
    d = bpy.data.objects.new(name + '_dummy', me)
    scene.collection.objects.link(d)
    skin(d, name)

# collimator surface: the reticle is drawn on it (vanilla AP2k pattern, material moved by
# SCR_CollimatorControllerComponent UV shift/scale). One quad over the window, 1 mm behind the rear glass; its UVs
# map the square ref_tl..ref_br area (u left->right, v bottom->top as seen by the shooter).
cm = bpy.data.materials.new('DCL_Collimator')
cx = WIN_REAR_X + 0.04
quad = [(cx, WIN_L, WIN_B), (cx, WIN_R, WIN_B), (cx, WIN_R, WIN_T), (cx, WIN_L, WIN_T)]
me = bpy.data.meshes.new('collimator')
me.from_pydata([to_b(p) for p in quad], [], [(0, 1, 2, 3)])
me.materials.append(cm)
uvl = me.uv_layers.new(name='UVMap')
side = WIN_R - WIN_L
for li, p in zip(me.polygons[0].loop_indices, quad):
    uvl.data[li].uv = ((p[1] - WIN_L) / side, (p[2] - (SIGHT_Z - side / 2)) / side)
coll = bpy.data.objects.new('collimator', me)
scene.collection.objects.link(coll)
# face the shooter (-Y in Blender): flip if the normal points forward
coll.data.update()
if coll.data.polygons[0].normal.y > 0:
    coll.data.flip_normals()
skin(coll, None)

# ------------------------------------------------------------------ colliders (convex boxes, model inches)
col_mat = bpy.data.materials.new('gadget_metal_D7AE19B4708E0F3D')   # <gamemat>_<GUID>: vanilla gadget metal


def hull(name, lo, hi):
    bm = bmesh.new()
    for x in (lo[0], hi[0]):
        for y in (lo[1], hi[1]):
            for z in (lo[2], hi[2]):
                bm.verts.new(to_b((x, y, z)))
    bmesh.ops.convex_hull(bm, input=bm.verts)
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    o = bpy.data.objects.new(name, me)
    scene.collection.objects.link(o)
    me.materials.append(col_mat)
    o['usage'] = 'ItemFireView'
    o.parent = w_root
    return o


hull('UCX_base', (2.6, 2.14, 0.586), (15.26, 7.82, 2.2))       # long base under the open top
hull('UCX_hood', (2.47, 2.14, 2.2), (6.6, 7.82, 5.96))         # window hood
hull('UCX_dial', (9.0, 7.55, 0.0), (12.0, 9.17, 2.34))         # range dial on the right

# ------------------------------------------------------------------ report + export
bpy.context.view_layer.update()
lo = Vector((1e9,) * 3); hi = -lo
for o in (body, dial):
    for v in o.data.vertices:
        w = o.matrix_world @ v.co
        lo = Vector(map(min, lo, w)); hi = Vector(map(max, hi, w))
info = {'bbox_m': [list(map(lambda c: round(c, 4), lo)), list(map(lambda c: round(c, 4), hi))],
        'size_mm': [round((hi[i] - lo[i]) * 1000, 1) for i in range(3)],
        'tris': {o.name: sum(len(p.vertices) - 2 for p in o.data.polygons) for o in (body, dial)},
        # bone positions in Enfusion axes (x right, y up, z forward)
        'bones': {n: [round(c, 5) for c in (to_b(p).x, to_b(p).z, to_b(p).y)] for n, p in BONES.items()},
        'scale': SCALE, 'hub_labels_kept': KEEP_HUB_LABELS}
log('size mm (x right, y fwd, z up)', info['size_mm'], 'tris', info['tris'])

bpy.ops.object.select_all(action='DESELECT')
for o in scene.objects:
    o.select_set(True)
bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, NAME + '.fbx'), use_selection=True,
                         object_types={'MESH', 'EMPTY', 'ARMATURE'}, use_custom_props=True, add_leaf_bones=False,
                         bake_anim=False, mesh_smooth_type='OFF', use_mesh_modifiers=True, colors_type='NONE',
                         path_mode='STRIP', apply_unit_scale=True, global_scale=1.0)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, NAME + '.blend'))
json.dump(info, open(os.path.join(OUT, NAME + '_info.json'), 'w'), indent=1)
log('exported', os.path.join(OUT, NAME + '.fbx'))

# ------------------------------------------------------------------ review renders
if REVIEW:
    os.makedirs(REVIEW, exist_ok=True)
    for o in scene.objects:
        if o.name.startswith('UCX_') or o.name.endswith('_dummy') or o.name == 'collimator':
            o.hide_render = True
    scene.render.engine = 'BLENDER_WORKBENCH'
    sh = scene.display.shading
    sh.color_type = 'MATERIAL'; sh.show_cavity = True; sh.show_backface_culling = True
    sh.light = 'STUDIO'
    scene.render.resolution_x = 1400; scene.render.resolution_y = 1000
    scene.world = bpy.data.worlds.new('w')
    cd = bpy.data.cameras.new('cam'); cd.type = 'ORTHO'; cd.clip_end = 50
    cam = bpy.data.objects.new('cam', cd); scene.collection.objects.link(cam); scene.camera = cam
    c = (lo + hi) / 2
    views = {'iso_front_right': Vector((0.8, 1, 0.6)), 'iso_rear_left': Vector((-0.8, -1, 0.6)),
             'side_right': Vector((1, 0, 0)), 'rear': Vector((0, -1, 0)), 'front': Vector((0, 1, 0)),
             'under': Vector((0.4, 0.5, -1))}

    def shoot(tag):
        for n, d in views.items():
            d = d.normalized()
            cd.ortho_scale = 0.42
            cam.location = c + d * 2
            cam.rotation_euler = (c - cam.location).to_track_quat('-Z', 'Y').to_euler()   # camera up = local Y
            scene.render.filepath = os.path.join(REVIEW, f'{tag}_{n}.png')
            bpy.ops.render.render(write_still=True)

    shoot('rest')
    # dial at each range: angle in the model X-Z plane, spoke facing the shooter
    pb = w_root.pose.bones['sk_dial']
    pb.rotation_mode = 'XYZ'
    views = {'side_right': Vector((1, 0, 0)), 'iso_rear_right': Vector((0.8, -1, 0.5))}
    # rotation about Blender +X by t moves a spoke at model angle phi (from the rear toward up) to phi - t,
    # so t = the angle of the spoke (or gap) that must face the shooter
    for rng, ang in ((25, -67.5), (800, 135.0), (1200, 225.0)):
        pb.rotation_euler = (math.radians(ang), 0, 0)
        bpy.context.view_layer.update()
        shoot(f'dial{rng}')
    log('review renders in', REVIEW)
