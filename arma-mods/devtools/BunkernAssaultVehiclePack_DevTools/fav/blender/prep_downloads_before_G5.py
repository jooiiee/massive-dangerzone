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

ENGINE_TRIS = 36000            # E6: 16000 tore holes into the thin sheet-metal shells (collapse decimation of 105 k)
ENGINE_SCALE = 0.701          # E6: the D2 result (ENGINE_WIDTH / width at that time), frozen
SQUARE_DEG = 11.75            # E6: the D2 squaring search result, frozen so a different part set cannot turn the engine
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
# forward = from the engine block towards the transmission, horizontally
trans = [o for o in objs if o.name.startswith('Tnsms')]
rest = [o for o in objs if o not in trans]
c_t = sum((Vector(o.matrix_world @ Vector(c)) for o in trans for c in o.bound_box), Vector()) / (8 * len(trans))
c_e = sum((Vector(o.matrix_world @ Vector(c)) for o in rest for c in o.bound_box), Vector()) / (8 * len(rest))
fwd = c_t - c_e
fwd.z = 0
# drive axis = principal horizontal axis of the transmission's vertices; its sign from engine -> transmission
import numpy as np
pts = np.array([(o.matrix_world @ v.co).to_tuple()[:2] for o in trans for v in o.data.vertices])
pts -= pts.mean(axis=0)
w, vec = np.linalg.eigh(np.cov(pts.T))
axis = Vector((vec[0, -1], vec[1, -1], 0))
if axis.dot(fwd) < 0:
    axis = -axis
ang = math.atan2(axis.x, axis.y)            # rotate the drive axis onto +Y
# checked in renders 2026-10-12: with the angle above the fan + muffler ended up at the FRONT (the transmission of this
# model sits on the fan side of its centroid) -> turn round so fan and muffler face the rear like on a VW/Porsche
ang += math.pi
log('transmission direction', [round(v, 3) for v in fwd], 'rotate z by', round(math.degrees(ang), 1))
transform_all(objs, Matrix.Rotation(ang, 4, 'Z'))
for o in trans:
    bpy.data.objects.remove(o, do_unlink=True)
objs = rest

# split into loose parts, drop the thin ones (wires, lines), map materials by colour
parts = []
for o in objs:
    select_only([o])
    bpy.ops.mesh.separate(type='LOOSE')
    parts += [p for p in bpy.context.selected_objects]
kept, dropped, dropped_list = [], 0, []
for p in parts:
    pmn, pmx = bbox([p])
    s = sorted(pmx - pmn)
    # thickness ~ 2 x volume / surface (= radius of a tube): drops bent lines that a bbox test keeps, and open or
    # paper-thin sheets that decimation shreds
    b = bmesh.new(); b.from_mesh(p.data)
    area = sum(f.calc_area() for f in b.faces)
    vol = abs(b.calc_volume(signed=True))
    b.free()
    thick = 2 * vol / area if area > 0 else 0
    # E6 (user DEV 2026-10-13: "engine is missing pieces in the middle"): big open shells (crankcase halves, shroud
    # panels) have ~0 volume, so the thickness test alone threw them away - keep any part whose largest side is big
    big = s[2] > BIG_PART
    if s[1] < THIN or s[2] < MIN_PART or (thick < THICK and not big):
        dropped_list.append((round(s[2], 3), round(s[1], 3), round(thick, 4), p.name))
        bpy.data.objects.remove(p, do_unlink=True)
        dropped += 1
    else:
        kept.append(p)
# parts not attached to the engine (mount brackets of the removed transmission, stray bits): keep the cluster of
# parts whose bounding boxes touch (1 cm margin), grown from the biggest part
def bvol(o):
    a, z = bbox([o])
    d = z - a
    return d.x * d.y * d.z
boxes = {o.name: bbox([o]) for o in kept}
def touch(a, b, m=0.01):
    (amn, amx), (bmn, bmx) = boxes[a.name], boxes[b.name]
    return all(amn[i] - m <= bmx[i] and bmn[i] - m <= amx[i] for i in range(3))
seed = max(kept, key=bvol)
cluster, todo = {seed.name}, [seed]
while todo:
    cur = todo.pop()
    for o in kept:
        if o.name not in cluster and touch(cur, o):
            cluster.add(o.name)
            todo.append(o)
for o in list(kept):
    if o.name not in cluster:
        kept.remove(o)
        bpy.data.objects.remove(o, do_unlink=True)
        dropped += 1
log('engine biggest dropped parts (largest side, 2nd side, thickness, name):', sorted(dropped_list, reverse=True)[:15])
log('engine loose parts kept', len(kept), 'dropped (thin/small/outside)', dropped, 'tris', tris(kept))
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
# D2: square it to the frame - the yaw (within +-12 deg) that gives the smallest XY footprint
import numpy as np
xy = np.array([(v.co.x, v.co.y) for v in eng.data.vertices])
xy -= xy.mean(axis=0)
best = min((np.ptp(xy @ np.array([[math.cos(a), math.sin(a)], [-math.sin(a), math.cos(a)]]), axis=0).prod(), a)
           for a in np.radians(np.arange(-45, 45.01, 0.25)))
log('engine squaring search would turn', round(math.degrees(-best[1]), 2), 'deg - using the frozen', SQUARE_DEG)
eng.data.transform(Matrix.Rotation(math.radians(SQUARE_DEG), 4, 'Z'))
mn, mx = bbox([eng])
s = ENGINE_SCALE   # E6: frozen (the width-based scale depends on which loose parts survive; 0.701 = the approved D2 size)
eng.data.transform(Matrix.Scale(s, 4))
mn, mx = bbox([eng])
eng.data.transform(Matrix.Translation((-(mn.x + mx.x) / 2, ENGINE_REAR_Y - mn.y, ENGINE_BOTTOM_Z - mn.z)))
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
