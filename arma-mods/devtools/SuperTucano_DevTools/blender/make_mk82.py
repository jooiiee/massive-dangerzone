"""Procedural Mk 82 low-drag bomb + bomb rack adapter for Enfusion.
usage: blender -b --factory-startup --python make_mk82.py -- <out_dir> <metal_gamemat_name>

Bomb axis: nose toward -Y in Blender (=> +Z forward in Enfusion). Origin at the bomb's centre of mass.
Rack: origin at the pylon attach point (top), bomb hangs below it.
"""
import bpy, bmesh, math, sys, mathutils

argv = sys.argv[sys.argv.index('--') + 1:]

def face_plus_y():
    """Enfusion maps blender +Y to model forward (+Z): rotate the -Y authored parts by 180 deg about Z."""
    R = mathutils.Matrix.Rotation(math.pi, 4, 'Z')
    for o in bpy.data.objects:
        if o.parent is None:
            o.matrix_world = R @ o.matrix_world
    bpy.context.view_layer.update()
OUT, GM = argv[0], argv[1]

for o in list(bpy.data.objects):
    bpy.data.objects.remove(o, do_unlink=True)

R = 0.1365       # radius (273 mm)
SEG = 24
# profile: (y from nose tip toward tail, radius) - nose at y=0, tail at y=2.21
profile = [(0.0, 0.0), (0.02, 0.025), (0.08, 0.055), (0.18, 0.085), (0.32, 0.112), (0.48, 0.128),
           (0.66, R), (1.40, R), (1.58, 0.128), (1.74, 0.105), (1.86, 0.085), (1.88, 0.07), (2.21, 0.05), (2.21, 0.0)]
L = 2.21
CG = 0.95       # centre of mass from the nose

def mat(name, col):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.diffuse_color = col
    return m

bm = bmesh.new()
uvl = bm.loops.layers.uv.new('UVMap')
rings = []
for (y, r) in profile:
    ring = []
    for i in range(SEG):
        a = 2 * math.pi * i / SEG
        ring.append(bm.verts.new((r * math.cos(a), y - CG, r * math.sin(a))))
    rings.append(ring)
for k in range(len(rings) - 1):
    for i in range(SEG):
        j = (i + 1) % SEG
        f = bm.faces.new((rings[k][i], rings[k][j], rings[k + 1][j], rings[k + 1][i]))
        # u: around (0..0.5 of texture), v: along length (0..1)
        for l, (ii, kk) in zip(f.loops, ((i, k), (i + 1, k), (i + 1, k + 1), (i, k + 1))):
            l[uvl].uv = (0.5 * ii / SEG, 1.0 - profile[kk][0] / L)
bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
# fins (MAU-93 style cruciform, 4 trapezoids) - mapped to the right half of the texture
FIN_ROOT_Y0, FIN_ROOT_Y1, FIN_TIP_Y0, FIN_TIP_Y1, SPAN = 1.80, 2.21, 2.02, 2.21, 0.20
for q in range(4):
    a = math.pi / 4 + q * math.pi / 2
    d = mathutils.Vector((math.cos(a), 0, math.sin(a)))
    r0 = 0.09
    p = [d * r0 + mathutils.Vector((0, FIN_ROOT_Y0 - CG, 0)), d * r0 + mathutils.Vector((0, FIN_ROOT_Y1 - CG, 0)),
         d * (r0 + SPAN) + mathutils.Vector((0, FIN_TIP_Y1 - CG, 0)), d * (r0 + SPAN) + mathutils.Vector((0, FIN_TIP_Y0 - CG, 0))]
    for flip in (False, True):  # double sided: separate verts per side
        vs = [bm.verts.new(v) for v in p]
        f = bm.faces.new(list(reversed(vs)) if flip else vs)
        for l, uv in zip(f.loops, ((0.6, 0.1), (0.9, 0.1), (0.9, 0.3), (0.6, 0.3))):
            l[uvl].uv = uv
# suspension lugs on top (z+) - small boxes 14 in apart
for ly in (-0.178, 0.178):
    c = mathutils.Vector((0, ly + (0.95 - CG), R + 0.02))
    res = bmesh.ops.create_cube(bm, size=1.0)
    for v in res['verts']:
        v.co = mathutils.Vector((v.co.x * 0.03, v.co.y * 0.05, v.co.z * 0.04)) + c
    for f in {f for v in res['verts'] for f in v.link_faces}:
        for l in f.loops:
            l[uvl].uv = (0.75, 0.6)
me = bpy.data.meshes.new('Mk82')
bm.to_mesh(me); bm.free()
for p in me.polygons: p.use_smooth = True
bomb = bpy.data.objects.new('Mk82', me)
bpy.context.scene.collection.objects.link(bomb)
bomb.data.materials.append(mat('Mk82_Body', (0.3, 0.33, 0.22, 1)))
# collider
bm = bmesh.new()
for v in me.vertices:
    bm.verts.new(v.co)
bmesh.ops.convex_hull(bm, input=bm.verts)
used = {v for f in bm.faces for v in f.verts}
for v in [v for v in bm.verts if v not in used]:
    bm.verts.remove(v)
cme = bpy.data.meshes.new('UCX_Mk82'); bm.to_mesh(cme); bm.free()
col = bpy.data.objects.new('UCX_Mk82', cme)
bpy.context.scene.collection.objects.link(col)
col.data.materials.append(mat(GM, (1, 0, 1, 1)))
col['usage'] = 'Projectile'

# nose/tail inward (Enfusion +Z forward = blender -Y) : nose is at y=-CG already (y=0 - CG) -> faces -Y. good.
face_plus_y()
bpy.ops.export_scene.fbx(filepath=OUT + '/Mk82.fbx', object_types={'MESH', 'EMPTY'}, use_custom_props=True,
                         add_leaf_bones=False, bake_anim=False, mesh_smooth_type='FACE', path_mode='STRIP', colors_type='NONE')

# ---------------- rack adapter (BRU-style)
for o in list(bpy.data.objects):
    bpy.data.objects.remove(o, do_unlink=True)
bm = bmesh.new()
uvl = bm.loops.layers.uv.new('UVMap')
res = bmesh.ops.create_cube(bm, size=1.0)
for v in res['verts']:
    v.co = mathutils.Vector((v.co.x * 0.09, v.co.y * 0.70, v.co.z * 0.10 - 0.05))
# sway braces
for sy in (-0.2, 0.2):
    for sx in (-1, 1):
        r2 = bmesh.ops.create_cube(bm, size=1.0)
        for v in r2['verts']:
            v.co = mathutils.Vector((v.co.x * 0.02 + sx * 0.07, v.co.y * 0.03 + sy, v.co.z * 0.06 - 0.12))
for f in bm.faces:
    for l in f.loops:
        l[uvl].uv = (0.5, 0.5)
me = bpy.data.meshes.new('Mk82_Rack'); bm.to_mesh(me); bm.free()
rack = bpy.data.objects.new('Mk82_Rack', me)
bpy.context.scene.collection.objects.link(rack)
rack.data.materials.append(mat('A29_Dark', (0.05, 0.05, 0.05, 1)))
face_plus_y()
bpy.ops.export_scene.fbx(filepath=OUT + '/Mk82_Rack.fbx', object_types={'MESH', 'EMPTY'}, use_custom_props=True,
                         add_leaf_bones=False, bake_anim=False, mesh_smooth_type='FACE', path_mode='STRIP', colors_type='NONE')
print('[mk82] done')
