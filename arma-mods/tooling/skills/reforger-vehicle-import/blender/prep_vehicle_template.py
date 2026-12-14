"""Template: convert a source model (.blend/.fbx/.glb from Sketchfab etc.) into an Enfusion-ready FBX.

Copy to <ModId>_DevTools/blender/prep_<name>.py and fill in the CONFIG section after running
inspect_blend.py on the source. Worked example: SuperTucano_DevTools/blender/prep_a29.py
(its docstring/comments about "-Y" are stale - the in-game-verified rule is: model faces +Y).

usage: blender -b <source.blend> --factory-startup --python prep_<name>.py -- <out.fbx> <out_info.json> [<out.blend>]
       (for .fbx/.glb sources: blender -b --factory-startup --python ... and import in CONFIG/load_source())

Conventions (verified in game):
  * Final Blender space: nose/front faces +Y, Z up, origin at ground level under the centre of mass.
  * Enfusion model space = (x_b, z_b, y_b): X right, Y up, Z forward. to_e() converts.
  * Bones are EMPTY objects with identity rotation; meshes parented to them. A bone needs a child mesh
    to survive import. The importer may MERGE meshes into the body anyway, so parts that must move
    (propeller, gear legs, doors, rotors, compass card) are split into their own FBX (see split_part.py)
    and attached with a slot on the bone.
  * Colliders: UCX_<name> convex hulls, custom property 'usage' (VehicleFireView, FireGeo, ...), one
    material named <gamemat>_<GUID>.
  * No vertex colours (they tint the albedo), one UV map called UVMap, materials named <Prefix>_<Part>
    (these names are the 'SourceMaterial' the import plugin assigns .emat files to).
"""
import bpy, bmesh, mathutils, math, sys, json

argv = sys.argv[sys.argv.index('--') + 1:]
OUT_FBX, OUT_JSON = argv[0], argv[1]
OUT_BLEND = argv[2] if len(argv) > 2 else None

# ------------------------------------------------------------------ CONFIG
SCALE = 1.0                                      # e.g. 1.1 for game-rip models that are too small
ORIGIN_SHIFT = mathutils.Vector((0.0, 0.0, 0.0))  # source coords, applied before SCALE: puts origin at CG/ground
ROT_Z_DEG = 0.0                                  # rotate so the front faces +Y (check with render/inspect!)
DELETE = []                                      # source objects to drop (LODs, old colliders, extras)
RENAME_MATERIALS = {}                            # source material -> <Prefix>_<Part>
DARK = 'CHANGE_ME_Dark'                          # material for slots without one
GM_METAL = 'metal_3mm_EDB153DC99889624'          # collider game materials (path->GUID via rdb.py)
GM_GLASS = 'glass_4mm_979682359EDD197C'

def log(*a):
    print('[prep]', *a)

def load_source():
    # .blend sources are opened by the command line; for other formats import here, e.g.
    # bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=r'...')
    pass

load_source()

# ------------------------------------------------------------------ cleanup
for o in list(bpy.data.objects):
    if o.name in DELETE:
        bpy.data.objects.remove(o, do_unlink=True)

# flatten hierarchy (keep world transforms), drop empties
for o in bpy.data.objects:
    if o.parent:
        mw = o.matrix_world.copy()
        o.parent = None
        o.matrix_world = mw
for o in list(bpy.data.objects):
    if o.type == 'EMPTY':
        bpy.data.objects.remove(o, do_unlink=True)

# ------------------------------------------------------------------ materials, vertex colours, UVs
for old, new in RENAME_MATERIALS.items():
    m = bpy.data.materials.get(old)
    if m:
        m.name = new
dark = bpy.data.materials.get(DARK) or bpy.data.materials.new(DARK)

for o in bpy.data.objects:
    if o.type != 'MESH':
        continue
    for slot in o.material_slots:
        if slot.material is None:
            slot.link = 'DATA'
            slot.material = dark
    me = o.data
    for ca in list(me.color_attributes):
        me.color_attributes.remove(ca)
    while len(me.uv_layers) > 1:
        me.uv_layers.remove(me.uv_layers[-1])
    if len(me.uv_layers):
        me.uv_layers[0].name = 'UVMap'

# ------------------------------------------------------------------ global transform, applied into the meshes
G = (mathutils.Matrix.Rotation(math.radians(ROT_Z_DEG), 4, 'Z') @
     mathutils.Matrix.Scale(SCALE, 4) @
     mathutils.Matrix.Translation(ORIGIN_SHIFT))
for o in bpy.data.objects:
    o.matrix_world = G @ o.matrix_world
for o in bpy.data.objects:
    if o.type == 'MESH':
        o.data.transform(o.matrix_world)
        o.matrix_world = mathutils.Matrix.Identity(4)
bpy.context.view_layer.update()

# ------------------------------------------------------------------ helpers
info = {'bones': {}, 'points': {}}

def objverts(name):
    return [v.co.copy() for v in bpy.data.objects[name].data.vertices]

def bbox(vs):
    mn = mathutils.Vector((min(v.x for v in vs), min(v.y for v in vs), min(v.z for v in vs)))
    mx = mathutils.Vector((max(v.x for v in vs), max(v.y for v in vs), max(v.z for v in vs)))
    return mn, mx

def to_e(v):
    """final blender coords -> enfusion model coords (x, z, y)"""
    return [round(v.x, 4), round(v.z, 4), round(v.y, 4)]

def make_bone(name, pivot, children, axis=None, parent=None):
    """EMPTY 'bone' at pivot (identity rotation) with the given meshes parented; axis (blender) is
    recorded in Enfusion space for hinge setups in the prefab."""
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
    ax = None
    if axis is not None:
        ax = [round(c, 4) for c in mathutils.Vector((axis.x, axis.z, axis.y))]
    info['bones'][name] = {'pivot': to_e(pivot), 'axis': ax, 'parent': parent}
    return e

def point(name, v):
    """Record a memory point (seat, muzzle, pylon, rope anchor, exhaust ...) in Enfusion space."""
    info['points'][name] = to_e(v)

# ------------------------------------------------------------------ colliders (proven on the A-29)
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
    """UCX_ collider from a point cloud: grid-snap, hull, clean, re-hull until valid and convex."""
    grid = 0.02
    for attempt in range(14):
        cells = {}
        for p in pts:
            cells.setdefault((round(p.x / grid), round(p.y / grid), round(p.z / grid)), p)
        bm = _hull_bm(list(cells.values()))
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=grid * 0.5)
        bmesh.ops.dissolve_degenerate(bm, dist=grid * 0.25, edges=bm.edges)
        hull_pts = [v.co.copy() for v in bm.verts]
        bm.free()
        bm = _hull_bm(hull_pts)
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
    o.data.materials.append(bpy.data.materials.get(gamemat) or bpy.data.materials.new(gamemat))
    o['usage'] = usage
    info['points'].setdefault('colliders', []).append(name)
    log('collider', name, 'verts', len(me.vertices), 'grid', round(grid, 3))
    return o

def pts_of(names, cond=lambda v: True, step=1):
    out = []
    for n in names:
        out += [v for v in objverts(n)[::step] if cond(v)]
    return out

# ------------------------------------------------------------------ MODEL-SPECIFIC PART
# bones:      make_bone('wheel_l01', centre, ['wheel_fl_mesh'])  /  make_bone('door_l', hinge_pivot, [...], axis)
# colliders:  split the body into several convex pieces (cabin, nose, tail, wings ...), e.g.
#             hull_from_points('UCX_body', pts_of(['body'], lambda v: abs(v.x) < 0.9))
# points:     point('seat_driver', mathutils.Vector((...)))
# Tip: the hinge line of a control surface/door = its leading edge; a rotor/prop axis = the spinner/hub
# centre, not a bounding-box centre.

# ------------------------------------------------------------------ export
mn = mathutils.Vector((1e9, 1e9, 1e9)); mx = -mn
for o in bpy.data.objects:
    if o.type == 'MESH' and not o.name.startswith('UCX_'):
        for c in o.bound_box:
            w = o.matrix_world @ mathutils.Vector(c)
            for i in range(3):
                mn[i] = min(mn[i], w[i]); mx[i] = max(mx[i], w[i])
info['bbox_enfusion'] = [to_e(mn), to_e(mx)]
log('bbox blender', mn, mx)

bpy.context.view_layer.update()
if OUT_BLEND:
    bpy.ops.wm.save_as_mainfile(filepath=OUT_BLEND)
bpy.ops.export_scene.fbx(filepath=OUT_FBX, use_selection=False, object_types={'MESH', 'EMPTY'},
                         use_custom_props=True, add_leaf_bones=False, bake_anim=False,
                         mesh_smooth_type='OFF', use_mesh_modifiers=True, colors_type='NONE', path_mode='STRIP',
                         apply_unit_scale=True, global_scale=1.0)
json.dump(info, open(OUT_JSON, 'w'), indent=1)
log('exported', OUT_FBX)
