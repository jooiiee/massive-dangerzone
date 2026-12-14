"""Prepare the downloaded CC BY models (fav/downloads, credits in its README.md) for the FAV (FIXLIST F3, F6).

engine  : "Car Engine | Detailed - Low Poly" by Mikesmax_3 (air-cooled Porsche flat-six). The transmission (object
          'Tnsms') is dropped (the FAV keeps its procedural transaxle) after it told us which way is forward; thin
          loose parts (wires, fuel lines) go; the rest is collapse-decimated, coloured with our materials by the source
          colour, scaled into the engine bay and written to work/engine_dl.fbx in FINAL vehicle Blender space
          (prep_fav.py joins it into the body).
extinguisher : "Fire Extinguisher - Game ready" by Risen. Texture links repaired (file names use underscores), all
          materials baked (Cycles, diffuse colour) into one texture on a fresh UV map, scaled to EXT_HEIGHT, origin at
          the bottom centre -> <addon model dir>/FAV_Extinguisher.fbx + Data/FAV_Extinguisher_BCR.png (roughness in A).

usage: blender -b --factory-startup --python prep_downloads.py -- <downloads dir> <work dir> <addon model dir> [render dir]
"""
import bpy, bmesh, os, sys, math
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index('--') + 1:]
DL, WORK, ADDON = argv[:3]
RENDER = argv[3] if len(argv) > 3 else None

ENGINE_TRIS = 70000            # G5: all parts (206 k) at the E6 ratio (36 k of 105 k was clean, 16 k tore the shells)
ENGINE_SCALE = 0.701          # E6: the D2 result (ENGINE_WIDTH / width at that time), frozen
ENGINE_WIDTH = 0.85            # x extent in the bay (D2, DEV test 2026-10-12: 0.68 looked very small)
ENGINE_REAR_Y = -1.985         # rearmost point (inside the ladder legs; rear frame cross tube at -2.04)
ENGINE_BOTTOM_Z = 0.42
THIN = 0.022                   # loose parts thinner than this (2nd largest bbox side, real metres) are wires/lines
THICK = 0.012                  # min 2*volume/area (real metres): tube radius / half plate thickness
MIN_PART = 0.06               # parts whose largest side is shorter (clamps, bolts) go
BIG_PART = 99.0               # E6: tried 0.15 (keep long thin parts) - it only added a loose bracket + dangling hoses; off
EXT_HEIGHT = 0.45              # vehicle fire extinguisher (2-3 kg) incl. the valve head
EXT_TEX = 512
EXT_ROUGH = 0.45


def log(*a):
    print('[dl]', *a)


def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def import_fbx(path):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=path)
    objs = [o for o in bpy.data.objects if o not in before]
    for o in objs:
        if o.type == 'MESH':
            o.data.transform(o.matrix_world)
            o.parent = None
            o.matrix_world = Matrix.Identity(4)
    for o in [o for o in objs if o.type != 'MESH']:
        bpy.data.objects.remove(o, do_unlink=True)
    return [o for o in bpy.context.scene.objects if o.type == 'MESH']


def bbox(objs):
    vs = [v.co for o in objs for v in o.data.vertices]
    return (Vector([min(v[i] for v in vs) for i in range(3)]), Vector([max(v[i] for v in vs) for i in range(3)]))


def tris(objs):
    n = 0
    for o in objs:
        o.data.calc_loop_triangles()
        n += len(o.data.loop_triangles)
    return n


def transform_all(objs, m):
    for o in objs:
        o.data.transform(m)


def base_colour(mat):
    if mat and mat.use_nodes:
        for nd in mat.node_tree.nodes:
            if nd.type == 'BSDF_PRINCIPLED':
                return Vector(nd.inputs['Base Color'].default_value[:3])
    return Vector(mat.diffuse_color[:3]) if mat else Vector((0.5, 0.5, 0.5))


def select_only(objs):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]


# ------------------------------------------------------------------------------------------------------------ engine
reset()
objs = import_fbx(os.path.join(DL, 'engine_mikesmax', 'source', 'Engine Mesh.fbx'))
mn, mx = bbox(objs)
size = mx - mn
if max(size) > 10:                          # centimetres
    transform_all(objs, Matrix.Scale(0.01, 4))
mn, mx = bbox(objs)
log('engine raw size (m)', [round(v, 3) for v in (mx - mn)], 'tris', tris(objs))
# G5 (user DEV 2026-10-14: "FAV engine is still missing a lot of parts and misaligned"): the downloaded model is modelled
# square to its own axes - crank along Y, exhaust symmetric about x 0, fan + muffler at -Y (= the rear of a VW/Porsche
# rear engine; our vehicle faces +Y). No turn; scale + placement frozen at the approved values (vehicle space =
# raw metres x ENGINE_SCALE + ENGINE_T).
# G5b (user 2026-10-15, red marks on review/dev_round_G/G5_render_engine_rear.png: "remove the marked parts, they are
# flying and look out of place; if the cables need to go, remove them as well" + "find the missing cylinder block"):
# the source object 'Tnsms' is NOT only the transmission - it also holds the crankcase and both finned cylinder banks
# (removing it whole left the engine hollow, E6 "missing pieces in the middle"). Every source object is split into
# loose parts and classified:
#   gearbox  - 'Tnsms' parts reaching forward of the crankcase flange (ENGINE_FRONT_Y): bell housing + gearbox
#   marked   - parts (not 'Tnsms') whose bounding box projects entirely into one of the user's ellipses in the review
#              camera (left coil bracket + coils, right canister, right cable connector)
#   cables   - thin parts (2nd bbox side < 2 cm) touching a marked part, grown along touching thin parts
#   forward  - parts (not 'Tnsms') lying entirely in front of the engine: cables to the car body, pedal/shifter
#              linkage, the transmission mount bar
#   loose    - thin wires (2*volume/area < 6 mm, longer than 10 cm) that run forward of the engine, and wires that
#              hang out past the engine's sides (|x| > ENGINE_SIDE_X)
# A colour-coded copy is saved to work/engine_dl_classified.blend (render it to check what went).
from bpy_extras.object_utils import world_to_camera_view
ENGINE_T = (0.0, -0.5533, 0.3384)
ENGINE_FRONT_Y = -1.415
ENGINE_SIDE_X = 0.35             # crankcase / cylinder tins reach +-0.346
transform_all(objs, Matrix.Translation(ENGINE_T) @ Matrix.Scale(ENGINE_SCALE, 4))
src_of, parts = {}, []
for o in list(objs):
    src = o.name
    select_only([o])
    bpy.ops.mesh.separate(type='LOOSE')
    for p in bpy.context.selected_objects:
        src_of[p.name] = src
        parts.append(p)
sc = bpy.context.scene
sc.render.resolution_x, sc.render.resolution_y = 1600, 1000
rcam = bpy.data.objects.new('review_cam', bpy.data.cameras.new('review_cam'))
sc.collection.objects.link(rcam)
rcam.data.lens = 35
eye, tgt = Vector((0, -3.3, 0.95)), Vector((0, -1.6, 0.68))       # G5_render_engine_rear.png
rcam.location = eye
rcam.rotation_euler = (tgt - eye).to_track_quat('-Z', 'Y').to_euler()
bpy.context.view_layer.update()
# the user's ellipses (centre, half axes) on the 1280x795 copy of that render -> 1600x1000, +10 %
ELLIPSES = [((410, 315), (90, 120)), ((865, 260), (40, 70)), ((945, 400), (50, 80))]
ELL = [((cx * 1.25, cy * 1.258), (ax * 1.375, ay * 1.384)) for (cx, cy), (ax, ay) in ELLIPSES]
info = {}
for p in parts:
    pmn, pmx = bbox([p])
    b = bmesh.new(); b.from_mesh(p.data)
    area = sum(f.calc_area() for f in b.faces)
    vol = abs(b.calc_volume(signed=True))
    b.free()
    info[p.name] = (pmn, pmx, sorted(pmx - pmn), 2 * vol / area if area > 0 else 0)


def in_ellipse(name):
    pmn, pmx = info[name][:2]
    px = []
    for c in [Vector((x, y, z)) for x in (pmn.x, pmx.x) for y in (pmn.y, pmx.y) for z in (pmn.z, pmx.z)]:
        q = world_to_camera_view(sc, rcam, c)
        px.append((q.x * 1600, (1 - q.y) * 1000))
    return any(all(((x - cx) / ax) ** 2 + ((y - cy) / ay) ** 2 <= 1 for x, y in px) for (cx, cy), (ax, ay) in ELL)


def touch(a, b, m=0.01):
    (amn, amx), (bmn, bmx) = info[a][:2], info[b][:2]
    return all(amn[i] - m <= bmx[i] and bmn[i] - m <= amx[i] for i in range(3))


cat = {}
for n in info:
    tn = src_of[n].startswith('Tnsms')
    if tn and info[n][1].y > ENGINE_FRONT_Y:
        cat[n] = 'gearbox'
    elif not tn and in_ellipse(n):
        cat[n] = 'marked'
# wires: thin bbox, or (bent ones) a real thickness 2*volume/area under 6 mm
thin = {n for n, v in info.items() if n not in cat and ((v[2][1] < 0.02 and v[2][2] > 0.04) or (v[3] < 0.006 and v[2][2] > 0.05))}
todo = [n for n, c in cat.items() if c == 'marked']
while todo:
    cur = todo.pop()
    for n in list(thin):
        if touch(cur, n):
            thin.discard(n); cat[n] = 'cables'; todo.append(n)
for n, v in info.items():
    if n in cat or src_of[n].startswith('Tnsms'):
        continue
    if v[0].y > ENGINE_FRONT_Y + 0.03:
        cat[n] = 'forward'
    elif v[3] < 0.006 and v[2][2] > 0.10 and v[1].y > ENGINE_FRONT_Y + 0.05:
        cat[n] = 'loose'
    elif n in thin and (v[0].x < -ENGINE_SIDE_X or v[1].x > ENGINE_SIDE_X):
        cat[n] = 'loose'          # wires hanging out past the engine's sides (car-body connections)
counts = {}
for c in cat.values():
    counts[c] = counts.get(c, 0) + 1
log('engine parts', len(parts), 'removed by rule', counts, 'kept', len(parts) - len(cat))
# colour-coded copy for review (kept grey), then delete
COL = {'gearbox': (0.2, 0.8, 0.2, 1), 'marked': (1, 0.1, 0.1, 1), 'cables': (1, 0.8, 0, 1), 'forward': (0.1, 0.35, 1, 1),
       'loose': (0.9, 0.3, 0.9, 1)}
for p in parts:
    p.color = COL.get(cat.get(p.name), (0.6, 0.6, 0.62, 1))
bpy.data.objects.remove(rcam, do_unlink=True)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(WORK, 'engine_dl_classified.blend'), copy=True)
kept = []
for p in parts:
    if p.name in cat:
        bpy.data.objects.remove(p, do_unlink=True)
    else:
        kept.append(p)
log('engine kept tris', tris(kept))
targets = {}
for name in ('FAV_Steel', 'FAV_EngineMetal', 'FAV_Tyre'):   # FAV_EngineMetal: dark metal NOT repainted by the tan variant
    targets[name] = bpy.data.materials.new(name)
for p in kept:
    for i, m in enumerate(p.data.materials):
        c = base_colour(m)
        lum = 0.2126 * c.x + 0.7152 * c.y + 0.0722 * c.z
        t = 'FAV_Tyre' if lum < 0.04 else 'FAV_EngineMetal' if lum < 0.18 else 'FAV_Steel'
        p.data.materials[i] = targets[t]
select_only(kept)
bpy.ops.object.join()
eng = bpy.context.view_layer.objects.active
eng.name = 'engine_dl'
n = tris([eng])
if n > ENGINE_TRIS:
    mod = eng.modifiers.new('dec', 'DECIMATE')
    mod.ratio = ENGINE_TRIS / n
    bpy.ops.object.modifier_apply(modifier='dec')
# G5: no squaring turn and no bbox placement - scale + position applied before the split (ENGINE_SCALE, ENGINE_T)
s = ENGINE_SCALE
mn, mx = bbox([eng])
log('engine final tris', tris([eng]), 'scale', round(s, 3), 'bbox', [round(v, 3) for v in mn], [round(v, 3) for v in mx])
# strip unused material slots (a "Deleted materials" dialog otherwise)
used = {pl.material_index for pl in eng.data.polygons}
for i in reversed(range(len(eng.data.materials))):
    if i not in used:
        eng.data.materials.pop(index=i)
for ca in list(eng.data.color_attributes):
    eng.data.color_attributes.remove(ca)
while len(eng.data.uv_layers) > 1:
    eng.data.uv_layers.remove(eng.data.uv_layers[-1])
if eng.data.uv_layers:
    eng.data.uv_layers[0].name = 'UVMap'
select_only([eng])
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(WORK, 'engine_dl.blend'))
log('engine materials', [m.name for m in eng.data.materials])

# ------------------------------------------------------------------------------------------------------ extinguisher
reset()
EXT = os.path.join(DL, 'extinguisher_game_ready')
objs = import_fbx(os.path.join(EXT, 'source', 'Fire Extinguisher.fbx'))
texdir = os.path.join(EXT, 'textures')
files = {f.lower().replace(' ', '_'): os.path.join(texdir, f) for f in os.listdir(texdir)}
for img in bpy.data.images:
    key = os.path.basename(img.filepath).lower().replace(' ', '_')
    if key in files:
        img.filepath = files[key]
        img.reload()
    else:
        log('texture not found', img.filepath)
select_only(objs)
bpy.ops.object.join()
ext = bpy.context.view_layer.objects.active
ext.name = 'extinguisher'
mn, mx = bbox([ext])
s = EXT_HEIGHT / (mx.z - mn.z)
ext.data.transform(Matrix.Scale(s, 4))
mn, mx = bbox([ext])
# origin: bottom centre of the cylinder (lower half of the vertices = the bottle, not the hose/handle)
low = [v.co for v in ext.data.vertices if v.co.z < mn.z + 0.25 * (mx.z - mn.z)]
cx = (min(v.x for v in low) + max(v.x for v in low)) / 2
cy = (min(v.y for v in low) + max(v.y for v in low)) / 2
ext.data.transform(Matrix.Translation((-cx, -cy, -mn.z)))
log('extinguisher tris', tris([ext]), 'scale', round(s, 4), 'size', [round(v, 3) for v in (mx - mn)])
# bake all materials' base colour into one texture on a new UV map
bake_uv = ext.data.uv_layers.new(name='bake')
ext.data.uv_layers.active = bake_uv
select_only([ext])
bpy.ops.object.mode_set(mode='EDIT')
bpy.ops.mesh.select_all(action='SELECT')
bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0.01)
bpy.ops.object.mode_set(mode='OBJECT')
img = bpy.data.images.new('FAV_Extinguisher_bake', EXT_TEX, EXT_TEX)
for m in ext.data.materials:
    if not m.use_nodes:
        m.use_nodes = True
    nd = m.node_tree.nodes.new('ShaderNodeTexImage')
    nd.image = img
    m.node_tree.nodes.active = nd
scene = bpy.context.scene
scene.render.engine = 'CYCLES'
scene.cycles.device = 'CPU'
scene.cycles.samples = 16
scene.render.bake.use_pass_direct = False
scene.render.bake.use_pass_indirect = False
scene.render.bake.use_pass_color = True
scene.render.bake.margin = 4
bpy.ops.object.bake(type='DIFFUSE')
# BCR = baked colour + roughness in alpha
px = list(img.pixels)
for i in range(3, len(px), 4):
    px[i] = EXT_ROUGH
img.pixels = px
out_png = os.path.join(ADDON, 'Data', 'FAV_Extinguisher_BCR.png')
img.filepath_raw = out_png
img.file_format = 'PNG'
img.save()
log('baked', out_png)
# one material named like the emat, only the bake UV map (renamed UVMap)
m_out = bpy.data.materials.new('FAV_Extinguisher')
ext.data.materials.clear()
ext.data.materials.append(m_out)
for uv in [u for u in ext.data.uv_layers if u.name != 'bake']:
    ext.data.uv_layers.remove(uv)
ext.data.uv_layers[0].name = 'UVMap'
for ca in list(ext.data.color_attributes):
    ext.data.color_attributes.remove(ca)
# collider: a box around the bottle (bullets only)
mn, mx = bbox([ext])
ucx_me = bpy.data.meshes.new('UCX_extinguisher')
b = bmesh.new()
for x in (mn.x, mx.x):
    for y in (mn.y, mx.y):
        for z in (mn.z, mx.z):
            b.verts.new((x, y, z))
bmesh.ops.convex_hull(b, input=list(b.verts))
b.to_mesh(ucx_me); b.free()
ucx = bpy.data.objects.new('UCX_extinguisher', ucx_me)
scene.collection.objects.link(ucx)
gm = bpy.data.materials.new('metal_3mm_EDB153DC99889624')
ucx.data.materials.append(gm)
ucx['usage'] = 'FireGeo'
ext.name = 'extinguisher_LOD0'
EXPORT = dict(object_types={'MESH', 'EMPTY'}, use_custom_props=True, add_leaf_bones=False, bake_anim=False,
              mesh_smooth_type='OFF', use_mesh_modifiers=True, colors_type='NONE', path_mode='STRIP',
              apply_unit_scale=True, global_scale=1.0)
select_only([ext, ucx])
bpy.ops.export_scene.fbx(filepath=os.path.join(ADDON, 'FAV_Extinguisher.fbx'), use_selection=True, **EXPORT)
log('exported FAV_Extinguisher.fbx')

if RENDER:
    os.makedirs(RENDER, exist_ok=True)
    scene.render.engine = 'BLENDER_WORKBENCH'
    scene.display.shading.light = 'STUDIO'
    scene.display.shading.color_type = 'TEXTURE'
    tex = m_out.node_tree.nodes.new('ShaderNodeTexImage') if m_out.use_nodes else None
    m_out.use_nodes = True
    tex = m_out.node_tree.nodes.new('ShaderNodeTexImage')
    tex.image = img
    m_out.node_tree.links.new(tex.outputs['Color'], m_out.node_tree.nodes['Principled BSDF'].inputs['Base Color'])
    ucx.hide_render = True
    w = bpy.data.worlds.new('w'); scene.world = w; w.color = (0.8, 0.82, 0.85)
    scene.render.resolution_x, scene.render.resolution_y = 600, 800
    cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); scene.collection.objects.link(cam); scene.camera = cam
    for name, d in (('ext_front', (0, -1, 0.15)), ('ext_side', (1, 0, 0.15))):
        cam.location = Vector((0, 0, 0.22)) + Vector(d).normalized() * 1.1
        cam.rotation_euler = (Vector((0, 0, 0.22)) - cam.location).to_track_quat('-Z', 'Y').to_euler()
        scene.render.filepath = os.path.join(RENDER, name + '.png')
        bpy.ops.render.render(write_still=True)
log('done')
