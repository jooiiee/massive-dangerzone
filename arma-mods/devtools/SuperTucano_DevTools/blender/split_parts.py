"""Split every moving part of the prepared A-29 into its own model (run after prep_a29.py, on its blend).

usage: blender -b a29_prepped.blend --factory-startup --python split_parts.py -- <out_dir>
writes into <out_dir>: A29.fbx (airframe), A29_Prop.fbx (blades + spinner), A29_PropBlur.fbx (blur disc)
and A29_Part_<bone>.fbx for each moving part; prints a JSON line "PARTS {...}" with pivots / radii.

Why: the Enfusion FBX importer merges meshes; parts parented to a bone did not follow it in game (the
propeller blades and the landing gear stayed static). Each part model is attached to the aircraft in a
slot on its bone (PivotID), so it follows the bone the scripts animate. Every bone keeps a tiny anchor
mesh in the airframe model, otherwise the importer drops childless bones.
Coordinates: Blender (x, y, z) = Enfusion (x, z, y). Part models have their origin at the bone pivot.
"""
import bpy, bmesh, mathutils, math, sys, os, json

argv = sys.argv[sys.argv.index('--') + 1:]
OUT = argv[0]

EXPORT = dict(object_types={'MESH', 'EMPTY'}, use_custom_props=True, add_leaf_bones=False, bake_anim=False,
              mesh_smooth_type='OFF', use_mesh_modifiers=True, colors_type='NONE', path_mode='STRIP',
              apply_unit_scale=True, global_scale=1.0)

# bone -> meshes that move with it (canopy is static now: the opening canopy was removed)
PARTS = {
    'aileron_l_bone': ['aileron_l'], 'aileron_r_bone': ['aileron_r'],
    'elevator_l_bone': ['elevator_l'], 'elevator_r_bone': ['elevator_r'],
    'rudder_bone': ['rudder'], 'airbrake_bone': ['airbrake_l'], 'stick': ['steeringwheel'],
    'gear_nose': ['gear_f', 'gear_f.001'],
    # nose-gear bay door (single door on the left, modelled OPEN, hanging below the bay): own hinge bone on its
    # top edge, closed by +92 deg about the forward axis when the gear is up (checked with pose_preview.py)
    'gear_door_nose': ['gear_door_fl'],
    'gear_main_l': ['gear_rl'], 'gear_main_r': ['gear_rr'],
    # the source objects named gear_door_rl2 / rr2 are the inboard FLAPS (root to aileron, trailing edge)
    'flap_l_bone': ['gear_door_rl2'], 'flap_r_bone': ['gear_door_rr2'],
    'wheel_nose': ['wheel_lf'], 'wheel_main_l': ['wheel_lr'], 'wheel_main_r': ['wheel_rr'],
}
info = {}

# belly (centreline) fuel tank removed (user 2026-10-11: it collided with the airbrake and is not needed)
for n in ('break_extra_4', 'UCX_tank_center'):
    if n in bpy.data.objects:
        bpy.data.objects.remove(bpy.data.objects[n], do_unlink=True)


def world_bake(obj):
    """Unparent keeping the world transform and bake it into the mesh (identity object transform)."""
    mw = obj.matrix_world.copy()
    obj.parent = None
    obj.data.transform(mw)
    obj.matrix_world = mathutils.Matrix.Identity(4)


def export_only(objs, path):
    for o in bpy.data.objects:
        o.select_set(o in objs)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, **EXPORT)


def joined_copy(names, pivot, new_name):
    """Copy of the named meshes baked to world space, joined, origin moved to pivot."""
    bm = bmesh.new()
    mats = []
    for n in names:
        src = bpy.data.objects[n]
        me = src.data.copy()
        me.transform(src.matrix_world)
        # remap material indices into the joined material list
        remap = []
        for slot in src.material_slots:
            if slot.material not in mats:
                mats.append(slot.material)
            remap.append(mats.index(slot.material))
        for p in me.polygons:
            p.material_index = remap[p.material_index] if remap else 0
        bm.from_mesh(me)
        bpy.data.meshes.remove(me)
    bmesh.ops.translate(bm, verts=bm.verts, vec=-pivot)
    me = bpy.data.meshes.new(new_name)
    bm.to_mesh(me)
    bm.free()
    for m in mats:
        me.materials.append(m)
    obj = bpy.data.objects.new(new_name, me)
    bpy.context.scene.collection.objects.link(obj)
    return obj


def anchor(bone, mat):
    """Tiny triangle under the bone so the importer keeps it."""
    b = bpy.data.objects[bone]
    p = b.matrix_world.translation
    me = bpy.data.meshes.new(bone + '_anchor')
    s = 0.001
    me.from_pydata([p + mathutils.Vector((0, 0, 0)), p + mathutils.Vector((s, 0, 0)), p + mathutils.Vector((0, s, 0))], [], [(0, 1, 2)])
    me.uv_layers.new(name='UVMap')
    me.materials.append(mat)
    o = bpy.data.objects.new(bone + '_anchor', me)
    bpy.context.scene.collection.objects.link(o)
    bpy.context.view_layer.update()
    o.parent = b
    o.matrix_parent_inverse = b.matrix_world.inverted()


# hinge bones not in the source rig (Enfusion coordinates): flaps = midpoint of each flap's leading edge
# (probe_flap.py); nose-gear door = its top edge at the left edge of the bay
NEW_BONES = {'flap_l_bone': (-2.015, 1.4375, -0.516), 'flap_r_bone': (2.015, 1.429, -0.516),
             'gear_door_nose': (-0.10, 1.115, 2.40)}
for name, (ex, ey, ez) in NEW_BONES.items():
    e = bpy.data.objects.new(name, None)
    bpy.context.scene.collection.objects.link(e)
    e.location = mathutils.Vector((ex, ez, ey))
bpy.context.view_layer.update()

body_mat = bpy.data.materials['A29_Body']
blur_mat = bpy.data.materials['A29_PropBlur']

# ------------------------------------------------------------------ propeller on the spinner axis
prop_bone = bpy.data.objects['prop']
blades = bpy.data.objects['prop_1_slow']
vs = [blades.matrix_world @ v.co for v in blades.data.vertices]
ymin, ymax = min(v.y for v in vs), max(v.y for v in vs)
bx = (min(v.x for v in vs) + max(v.x for v in vs)) / 2
bz = (min(v.z for v in vs) + max(v.z for v in vs)) / 2
spinner = [v for v in vs if v.y > ymin + 0.6 * (ymax - ymin) and ((v.x - bx) ** 2 + (v.z - bz) ** 2) ** 0.5 < 0.3]
ax = (min(v.x for v in spinner) + max(v.x for v in spinner)) / 2
az = (min(v.z for v in spinner) + max(v.z for v in spinner)) / 2
hub = mathutils.Vector((ax, prop_bone.matrix_world.translation.y, az))
tip_r = max(((v.x - ax) ** 2 + (v.z - az) ** 2) ** 0.5 for v in vs)
tips = [v for v in vs if ((v.x - ax) ** 2 + (v.z - az) ** 2) ** 0.5 > tip_r - 0.05]
blade_plane_y = sum(v.y for v in tips) / len(tips)
for c in list(prop_bone.children):
    world_bake(c)
prop_bone.matrix_world = mathutils.Matrix.Translation(hub)
info['prop'] = {'hub_e': [round(hub.x, 4), round(hub.z, 4), round(hub.y, 4)], 'tip_radius': round(tip_r, 4),
                'blade_plane_dz_e': round(blade_plane_y - hub.y, 4)}

prop = joined_copy(['prop_1_slow'], hub, 'prop_blades')
export_only([prop], os.path.join(OUT, 'A29_Prop.fbx'))
bpy.data.objects.remove(prop, do_unlink=True)
bpy.data.objects.remove(blades, do_unlink=True)

# ------------------------------------------------------------------ blur disc: own model, true tip radius
for n in ('prop_blur', 'prop_blur_bone'):
    if n in bpy.data.objects:
        bpy.data.objects.remove(bpy.data.objects[n], do_unlink=True)
rings, segs = 10, 64
bm = bmesh.new()
uv = bm.loops.layers.uv.new('UVMap')
grid = []
for i in range(rings + 1):
    r = tip_r * i / rings
    row = []
    for j in range(segs):
        a = 2 * math.pi * j / segs
        # disc in the blade plane (Blender XZ plane, normal along Y = Enfusion forward)
        row.append(bm.verts.new((r * math.cos(a), blade_plane_y - hub.y, r * math.sin(a))))
    grid.append(row)
for i in range(rings):
    for j in range(segs):
        a, b = grid[i][j], grid[i][(j + 1) % segs]
        c, d = grid[i + 1][(j + 1) % segs], grid[i + 1][j]
        f = bm.faces.new((a, b, c, d)) if i > 0 else bm.faces.new((a, c, d))
        for l in f.loops:
            rr = math.hypot(l.vert.co.x, l.vert.co.z) / tip_r
            l[uv].uv = (min(rr, 0.999), 0.5)          # radial texture coordinate
bm.normal_update()
me = bpy.data.meshes.new('prop_blur')
bm.to_mesh(me)
bm.free()
me.materials.append(blur_mat)
blur = bpy.data.objects.new('prop_blur', me)
bpy.context.scene.collection.objects.link(blur)
export_only([blur], os.path.join(OUT, 'A29_PropBlur.fbx'))
bpy.data.objects.remove(blur, do_unlink=True)

# ------------------------------------------------------------------ moving parts
for bone, names in PARTS.items():
    b = bpy.data.objects[bone]
    pivot = b.matrix_world.translation.copy()
    part = joined_copy(names, pivot, bone + '_part')
    export_only([part], os.path.join(OUT, 'A29_Part_%s.fbx' % bone))
    bpy.data.objects.remove(part, do_unlink=True)
    for n in names:
        bpy.data.objects.remove(bpy.data.objects[n], do_unlink=True)
    info[bone] = {'pivot_e': [round(pivot.x, 4), round(pivot.z, 4), round(pivot.y, 4)]}

# ------------------------------------------------------------------ standby compasses
# pilot: card in the round instrument right of the up-front control panel (measured with cockpit_rays.py: face
# centre (0.1484, 2.2307, 1.2292) Enfusion, facing the pilot (-Z)); rear seat: round instrument top right of
# the rear panel (face (0.0545, 2.339, -0.102), from a rear-seat screenshot ray). Rotated by the heading in game.
compass_mat = bpy.data.materials.get('A29_Compass') or bpy.data.materials.new('A29_Compass')
COMPASSES = [('compass', (0.1484, 2.2307, 1.2292 - 0.004), 0.026),
             ('compass_rear', (0.0545, 2.339, -0.102 - 0.004), 0.027)]


def make_compass(bone, centre_e, radius):
    cb = bpy.data.objects.new(bone, None)
    bpy.context.scene.collection.objects.link(cb)
    cb.location = mathutils.Vector((centre_e[0], centre_e[2], centre_e[1]))
    bpy.context.view_layer.update()
    bm = bmesh.new()
    uv = bm.loops.layers.uv.new('UVMap')
    segs = 48
    centre = bm.verts.new((0, 0, 0))
    ring = [bm.verts.new((radius * math.cos(2 * math.pi * i / segs), 0, radius * math.sin(2 * math.pi * i / segs))) for i in range(segs)]
    for i in range(segs):
        f = bm.faces.new((centre, ring[i], ring[(i + 1) % segs]))     # normal towards -Y (the viewer)
        for l in f.loops:
            l[uv].uv = (0.5 + 0.5 * l.vert.co.x / radius, 0.5 + 0.5 * l.vert.co.z / radius)
    me = bpy.data.meshes.new(bone + '_card')
    bm.to_mesh(me)
    bm.free()
    me.materials.append(compass_mat)
    card = bpy.data.objects.new(bone + '_card', me)
    bpy.context.scene.collection.objects.link(card)
    export_only([card], os.path.join(OUT, 'A29_Part_%s.fbx' % bone))
    bpy.data.objects.remove(card, do_unlink=True)
    info[bone] = {'pivot_e': list(centre_e), 'radius': radius}

    # fixed lubber mark above the card (static, in the airframe model)
    p = cb.location
    s = 0.006
    lm = bpy.data.meshes.new(bone + '_lubber')
    lm.from_pydata([p + mathutils.Vector((-s, -0.002, radius + 0.008)), p + mathutils.Vector((s, -0.002, radius + 0.008)),
                    p + mathutils.Vector((0, -0.002, radius - 0.002))], [], [(0, 2, 1)])
    lm.uv_layers.new(name='UVMap')
    for loop_uv in lm.uv_layers[0].data:
        loop_uv.uv = (0.98, 0.98)          # white block of the compass texture
    lm.materials.append(compass_mat)
    lub = bpy.data.objects.new(bone + '_lubber', lm)
    bpy.context.scene.collection.objects.link(lub)


for bone, centre_e, radius in COMPASSES:
    make_compass(bone, centre_e, radius)

# ------------------------------------------------------------------ standby attitude indicator (ADI ball)
# The centre display of the main panel shows a static ADI picture (face at z 1.240, 9.1 x 6.9 cm, centre
# (0.0145, 2.1035), measured by rays from the pilot camera). A black plate covers it; a textured ball (r 4.5 cm,
# centre 3.4 cm behind the face) shows its front cap as a 5.8 cm round instrument and is rotated by pitch and
# bank in game; a fixed aircraft symbol sits in front of it.
ADI_FACE_Z, ADI_C, ADI_R, ADI_BACK = 1.240, (0.0145, 2.1035), 0.045, 0.0344
adi_mat = bpy.data.materials.get('A29_ADI') or bpy.data.materials.new('A29_ADI')
dark_mat = bpy.data.materials['A29_Dark']
ab = bpy.data.objects.new('adi', None)
bpy.context.scene.collection.objects.link(ab)
ab.location = mathutils.Vector((ADI_C[0], ADI_FACE_Z + ADI_BACK, ADI_C[1]))
bpy.context.view_layer.update()
bm = bmesh.new()
uv = bm.loops.layers.uv.new('UVMap')
nlat, nlon = 24, 48
rows = []
for i in range(nlat + 1):
    lat = -90 + 180 * i / nlat
    row = []
    for j in range(nlon + 1):
        lon = -180 + 360 * j / nlon
        cl, sl = math.cos(math.radians(lat)), math.sin(math.radians(lat))
        # Enfusion (x, y, z) = (R cos lat sin lon, R sin lat, -R cos lat cos lon) -> Blender (x, z, y)
        row.append((bm.verts.new((ADI_R * cl * math.sin(math.radians(lon)), -ADI_R * cl * math.cos(math.radians(lon)), ADI_R * sl)),
                    ((lon + 180) / 360, (lat + 90) / 180)))
    rows.append(row)
for i in range(nlat):
    for j in range(nlon):
        quad = [rows[i][j], rows[i][j + 1], rows[i + 1][j + 1], rows[i + 1][j]]
        try:
            f = bm.faces.new([q[0] for q in quad])
        except ValueError:
            continue
        for l, q in zip(f.loops, quad):
            l[uv].uv = q[1]
bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-7)
bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
me = bpy.data.meshes.new('adi_ball')
bm.to_mesh(me)
bm.free()
me.materials.append(adi_mat)
ball = bpy.data.objects.new('adi_ball', me)
bpy.context.scene.collection.objects.link(ball)
export_only([ball], os.path.join(OUT, 'A29_Part_adi.fbx'))
bpy.data.objects.remove(ball, do_unlink=True)
info['adi'] = {'pivot_e': [ADI_C[0], ADI_C[1], ADI_FACE_Z + ADI_BACK], 'radius': ADI_R}

# black plate over the static picture (1.5 mm in front of the face), static in the airframe
pz = ADI_FACE_Z - 0.0015
pm = bpy.data.meshes.new('adi_plate')
pm.from_pydata([(-0.033, pz, 2.067), (0.062, pz, 2.067), (0.062, pz, 2.140), (-0.033, pz, 2.140)], [], [(0, 1, 2, 3)])
pm.uv_layers.new(name='UVMap')
pm.materials.append(dark_mat)
bpy.context.scene.collection.objects.link(bpy.data.objects.new('adi_plate', pm))

# fixed aircraft symbol in front of the ball cap: two wing bars and a centre dot (orange block of the texture)
sz = ADI_FACE_Z + ADI_BACK - ADI_R - 0.003
sm = bpy.data.meshes.new('adi_symbol')
verts, faces = [], []
for x0, x1, y0, y1 in [(-0.022, -0.007, -0.001, 0.001), (0.007, 0.022, -0.001, 0.001), (-0.0015, 0.0015, -0.0015, 0.0015)]:
    b = len(verts)
    verts += [(ADI_C[0] + x0, sz, ADI_C[1] + y0), (ADI_C[0] + x1, sz, ADI_C[1] + y0), (ADI_C[0] + x1, sz, ADI_C[1] + y1), (ADI_C[0] + x0, sz, ADI_C[1] + y1)]
    faces.append((b, b + 1, b + 2, b + 3))
sm.from_pydata(verts, [], faces)
sm.uv_layers.new(name='UVMap')
for loop_uv in sm.uv_layers[0].data:
    loop_uv.uv = (0.01, 0.98)          # orange block (top-left corner)
sm.materials.append(adi_mat)
bpy.context.scene.collection.objects.link(bpy.data.objects.new('adi_symbol', sm))

# ------------------------------------------------------------------ right display: airspeed dial + annunciators
# Replaces the static TQ % / T C gauges of the right-hand display (user 2026-10-12). Panel face measured by rays
# from the pilot camera: z(y) = 1.2429 - 0.029 * (y - 2.0925) (tilted back ~1.7 deg), facing the pilot (-Z).
def face_z(y, ahead):
    return 1.2429 - 0.029 * (y - 2.0925) - ahead


def quad(name, corners_e, uvs, mat):
    """corners_e: 4 Enfusion points (counter-clockwise seen by the pilot), uvs in the same order."""
    me = bpy.data.meshes.new(name)
    me.from_pydata([(x, z, y) for x, y, z in corners_e], [], [(0, 1, 2, 3)])
    me.uv_layers.new(name='UVMap')
    for i, loop in enumerate(me.loops):
        me.uv_layers[0].data[i].uv = uvs[loop.vertex_index]
    me.materials.append(mat)
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    return o


asi_mat = bpy.data.materials.get('A29_ASI') or bpy.data.materials.new('A29_ASI')
ann_mat = bpy.data.materials.get('A29_Annunciator') or bpy.data.materials.new('A29_Annunciator')
lit_mat = bpy.data.materials.get('A29_AnnunciatorLit') or bpy.data.materials.new('A29_AnnunciatorLit')
ASI_C, ASI_R = (0.152, 2.0925), 0.0285     # inside the display frame (r 0.031 at x 0.1495 was clipped by the bezel)
# dial face (static), square quad over the old gauge; the texture draws the round dial
# round dial face (a disc, so the colour blocks in the texture corners never show)
bm = bmesh.new()
uvl = bm.loops.layers.uv.new('UVMap')
segs = 48
cv = bm.verts.new((ASI_C[0], face_z(ASI_C[1], 0.0025), ASI_C[1]))
ring = []
for k in range(segs):
    a = 2 * math.pi * k / segs
    x, y = ASI_C[0] + ASI_R * math.cos(a), ASI_C[1] + ASI_R * math.sin(a)
    ring.append((bm.verts.new((x, face_z(y, 0.0025), y)), (0.5 + 0.5 * math.cos(a) * 0.985, 0.5 + 0.5 * math.sin(a) * 0.985)))
for k in range(segs):
    (v1, uv1), (v2, uv2) = ring[k], ring[(k + 1) % segs]
    f = bm.faces.new((cv, v2, v1))
    for l, uv in zip(f.loops, ((0.5, 0.5), uv2, uv1)):
        l[uvl].uv = uv
bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
me = bpy.data.meshes.new('asi_dial')
bm.to_mesh(me)
bm.free()
me.materials.append(asi_mat)
bpy.context.scene.collection.objects.link(bpy.data.objects.new('asi_dial', me))
# needle on bone "asi" (dial centre), pointing to 12 o'clock in the bind pose (= 200 km/h); script turns it
nb = bpy.data.objects.new('asi', None)
bpy.context.scene.collection.objects.link(nb)
nz = face_z(ASI_C[1], 0.004)
nb.location = mathutils.Vector((ASI_C[0], nz, ASI_C[1]))
bpy.context.view_layer.update()
bm = bmesh.new()
uvl = bm.loops.layers.uv.new('UVMap')
def add_face(pts, uv):
    f = bm.faces.new([bm.verts.new((x, 0, y)) for x, y in pts])
    for l in f.loops:
        l[uvl].uv = uv
add_face([(-0.0012, -0.004), (0.0012, -0.004), (0.0005, ASI_R * 0.85), (-0.0005, ASI_R * 0.85)], (0.02, 0.98))   # needle (white)
hub = [(0.003 * math.cos(2 * math.pi * k / 12), 0.003 * math.sin(2 * math.pi * k / 12)) for k in range(12)]
f = bm.faces.new([bm.verts.new((x, -0.0005, y)) for x, y in hub])
for l in f.loops:
    l[uvl].uv = (0.07, 0.98)                                                                                       # hub (grey)
me = bpy.data.meshes.new('asi_needle')
bm.to_mesh(me)
bm.free()
me.materials.append(asi_mat)
needle = bpy.data.objects.new('asi_needle', me)
bpy.context.scene.collection.objects.link(needle)
export_only([needle], os.path.join(OUT, 'A29_Part_asi.fbx'))
bpy.data.objects.remove(needle, do_unlink=True)
info['asi'] = {'pivot_e': [ASI_C[0], ASI_C[1], nz]}
# dark strip over the old gauge's "TQ %" label just above the dial (seen at x ~0.155, y ~2.127 in game)
TQ_X0, TQ_X1, TQ_BOT, TQ_TOP = 0.140, 0.169, 2.1222, 2.1335
quad('tq_label_cover', [(TQ_X0, TQ_BOT, face_z(TQ_BOT, 0.0012)), (TQ_X1, TQ_BOT, face_z(TQ_BOT, 0.0012)),
                        (TQ_X1, TQ_TOP, face_z(TQ_TOP, 0.0012)), (TQ_X0, TQ_TOP, face_z(TQ_TOP, 0.0012))],
     [(0.01, 0.01)] * 4, dark_mat)

# annunciator lamps: 10 lamps in LAMP_COLS columns (filled top to bottom, left column first - same order as
# make_cluster_textures.py), unlit labels static, lit overlays as separate models (A29_Lamp_n)
LAMPS = 10
LAMP_COLS = int(os.environ.get('A29_LAMP_COLS', '2'))
LAMP_ROWS = -(-LAMPS // LAMP_COLS)
CELL_H_PX = 96 if LAMP_COLS == 1 else 160                  # atlas cell height (atlas 1024 px tall)
REG_X0, REG_X1, REG_TOP, REG_BOT, GAP = 0.186, 0.246, 2.136, 2.040, 0.0012
cw = (REG_X1 - REG_X0 + GAP) / LAMP_COLS
rh = (REG_TOP - REG_BOT + GAP) / LAMP_ROWS
quad('ann_backplate', [(REG_X0 - 0.002, REG_BOT - 0.002, face_z(REG_BOT, 0.0012)), (REG_X1 + 0.002, REG_BOT - 0.002, face_z(REG_BOT, 0.0012)),
                       (REG_X1 + 0.002, REG_TOP + 0.002, face_z(REG_TOP, 0.0012)), (REG_X0 - 0.002, REG_TOP + 0.002, face_z(REG_TOP, 0.0012))],
     [(0.01, 0.01)] * 4, dark_mat)
for n in range(LAMPS):
    col, row = n // LAMP_ROWS, n % LAMP_ROWS
    lx0, lx1 = REG_X0 + col * cw, REG_X0 + (col + 1) * cw - GAP
    top, bot = REG_TOP - row * rh, REG_TOP - (row + 1) * rh + GAP
    u0, u1 = col / LAMP_COLS, (col + 1) / LAMP_COLS
    v1, v0 = 1 - row * CELL_H_PX / 1024, 1 - (row + 1) * CELL_H_PX / 1024
    uvs = [(u0, v0), (u1, v0), (u1, v1), (u0, v1)]
    quad('ann_unlit_%d' % (n + 1), [(lx0, bot, face_z(bot, 0.0016)), (lx1, bot, face_z(bot, 0.0016)), (lx1, top, face_z(top, 0.0016)), (lx0, top, face_z(top, 0.0016))], uvs, ann_mat)
    lit = quad('lamp_%d' % (n + 1), [(lx0, bot, face_z(bot, 0.0023)), (lx1, bot, face_z(bot, 0.0023)), (lx1, top, face_z(top, 0.0023)), (lx0, top, face_z(top, 0.0023))], uvs, lit_mat)
    export_only([lit], os.path.join(OUT, 'A29_Lamp_%d.fbx' % (n + 1)))
    bpy.data.objects.remove(lit, do_unlink=True)

# ------------------------------------------------------------------ up-front panel LCD (weapon / ammo readout)
# Covers the green nav text screen under the HUD (user 2026-10-12). Face measured by rays from the pilot camera:
# x -0.0386..0.0686, y 2.2744..2.3052, plane -0.0287 y - 0.9996 z = -1.24674 (faces the pilot). Separate model
# A29_Part_lcd: its material samples "$rendertarget", which A29_VisualsComponent fills with an RTTextureWidget.
def lcd_z(y, ahead):
    return (1.24674 - 0.0287 * y) / 0.9996 - ahead


lcd_mat = bpy.data.materials.get('A29_Lcd') or bpy.data.materials.new('A29_Lcd')
LCD_X0, LCD_X1, LCD_BOT, LCD_TOP = -0.0375, 0.0675, 2.2755, 2.3045
lcd = quad('lcd', [(LCD_X0, LCD_BOT, lcd_z(LCD_BOT, 0.0008)), (LCD_X1, LCD_BOT, lcd_z(LCD_BOT, 0.0008)),
                   (LCD_X1, LCD_TOP, lcd_z(LCD_TOP, 0.0008)), (LCD_X0, LCD_TOP, lcd_z(LCD_TOP, 0.0008))],
           [(0, 0), (1, 0), (1, 1), (0, 1)], lcd_mat)
export_only([lcd], os.path.join(OUT, 'A29_Part_lcd.fbx'))
bpy.data.objects.remove(lcd, do_unlink=True)
info['lcd'] = {'size_m': [round(LCD_X1 - LCD_X0, 4), round(LCD_TOP - LCD_BOT, 4)]}

# ------------------------------------------------------------------ wing-root walkways (FIXLIST #39)
# UCX_wing_*_inner is the hull of the wing mesh only; the visible wing root beside the cockpit (fuselage fillet) had
# no collider forward of z ~0, and the hull top sat 4-8 cm under the visible skin: characters stood with their feet
# in the wing and fell through when they stepped forward. Hull of the visible top surface (ray cast from above,
# UCX hidden) + the same points 12 cm lower, per side.
ref_ucx = bpy.data.objects.get('UCX_wing_l_inner')
for o in bpy.data.objects:
    if o.name.startswith('UCX_'):
        o.hide_viewport = True
dg = bpy.context.evaluated_depsgraph_get()
for side, sgn in (('l', -1),):          # the right one is a mirror (its own hull had sliver faces: rejected)
    pts = []
    for ix in range(15):
        ax = 0.72 + ix * 0.1                       # |x| 0.72 .. 2.12
        for iz in range(19):
            fz = -0.95 + iz * 0.1                  # Enfusion forward -0.95 .. 0.85
            ok, loc, nrm, idx, obj, m = bpy.context.scene.ray_cast(dg, mathutils.Vector((sgn * ax, fz, 3.0)), mathutils.Vector((0, 0, -1)))
            if ok and 1.1 < loc.z < 1.62:
                pts.append(mathutils.Vector((loc.x, loc.y, loc.z + 0.005)))
                pts.append(mathutils.Vector((loc.x, loc.y, loc.z - 0.12)))
    bm = bmesh.new()
    for p in pts:
        bm.verts.new(p)
    bmesh.ops.convex_hull(bm, input=bm.verts)
    loose = [v for v in bm.verts if not v.link_faces]
    bmesh.ops.delete(bm, geom=loose, context='VERTS')
    me = bpy.data.meshes.new('UCX_wingwalk_' + side)
    bm.to_mesh(me)
    bm.free()
    walk = bpy.data.objects.new('UCX_wingwalk_' + side, me)
    bpy.context.scene.collection.objects.link(walk)
    if ref_ucx:
        for mat in ref_ucx.data.materials:
            me.materials.append(mat)
        walk['usage'] = ref_ucx.get('usage', 'VehicleFireView')
    print('WINGWALK %s: %d samples, %d hull verts' % (side, len(pts) // 2, len(me.vertices)))
    rme = me.copy()
    rme.name = 'UCX_wingwalk_r'
    for v in rme.vertices:
        v.co.x = -v.co.x
    rbm = bmesh.new()
    rbm.from_mesh(rme)
    bmesh.ops.reverse_faces(rbm, faces=rbm.faces)
    rbm.to_mesh(rme)
    rbm.free()
    rwalk = bpy.data.objects.new('UCX_wingwalk_r', rme)
    bpy.context.scene.collection.objects.link(rwalk)
    rwalk['usage'] = walk.get('usage', 'VehicleFireView')
for o in bpy.data.objects:
    if o.name.startswith('UCX_'):
        o.hide_viewport = False

# ------------------------------------------------------------------ anchors + airframe
for bone in list(PARTS) + ['prop', 'adi', 'asi'] + [c[0] for c in COMPASSES]:
    anchor(bone, body_mat)
bpy.context.view_layer.update()
for o in bpy.data.objects:
    o.select_set(True)
bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, 'A29.fbx'), use_selection=False, **EXPORT)
print('PARTS ' + json.dumps(info))
