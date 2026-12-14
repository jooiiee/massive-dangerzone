"""Small helper meshes for the A-29 weapons.
 - A29_M3P.fbx        : internal FN M3P barrel stub (weapon mesh) with barrel_muzzle / barrel_chamber / eye pivots.
                        Origin = barrel root, barrel points forward (-Y blender = +Z enfusion).
 - A29_Hardpoints.fbx : mesh of the hardpoint 'turret' entity (attached at the vehicle origin): two gun-port
                        fairings + small collider so the kinematic turret body has geometry.
usage: blender -b --factory-startup --python make_guns.py -- <out_dir> <gamemat> <gun_x> <gun_y_e> <gun_z_e>
"""
import bpy, bmesh, sys, mathutils, math

argv = sys.argv[sys.argv.index('--') + 1:]

def face_plus_y():
    """Enfusion maps blender +Y to model forward (+Z): rotate the -Y authored parts by 180 deg about Z."""
    R = mathutils.Matrix.Rotation(math.pi, 4, 'Z')
    for o in bpy.data.objects:
        if o.parent is None:
            o.matrix_world = R @ o.matrix_world
    bpy.context.view_layer.update()
OUT, GM = argv[0], argv[1]
GX, GY, GZ = float(argv[2]), float(argv[3]), float(argv[4])   # enfusion coords of the right muzzle (x>0)

def reset():
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o, do_unlink=True)

def mat(name, col=(0.05, 0.05, 0.05, 1)):
    m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    m.diffuse_color = col
    return m

def cylinder(name, radius, length, centre, segs=12):
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, segments=segs, radius1=radius, radius2=radius, depth=length)
    # create_cone builds along Z; rotate so the axis is Y
    bmesh.ops.rotate(bm, verts=bm.verts, cent=(0, 0, 0), matrix=mathutils.Matrix.Rotation(math.radians(90), 3, 'X'))
    bmesh.ops.translate(bm, verts=bm.verts, vec=centre)
    uv = bm.loops.layers.uv.new('UVMap')
    for f in bm.faces:
        for l in f.loops:
            l[uv].uv = (0.5, 0.5)
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    o.data.materials.append(mat('A29_Dark'))
    return o

def box_collider(name, centre, size, usage='FireGeo'):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        v.co = mathutils.Vector((v.co.x * size[0], v.co.y * size[1], v.co.z * size[2])) + mathutils.Vector(centre)
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    o.data.materials.append(bpy.data.materials.get(GM) or bpy.data.materials.new(GM))
    o['usage'] = usage
    return o

def empty(name, loc):
    e = bpy.data.objects.new(name, None)
    e.location = loc
    bpy.context.scene.collection.objects.link(e)
    return e

def export(path, hierarchy=True):
    face_plus_y()
    bpy.ops.export_scene.fbx(filepath=path, object_types={'MESH', 'EMPTY'}, use_custom_props=True,
                             add_leaf_bones=False, bake_anim=False, mesh_smooth_type='FACE', path_mode='STRIP', colors_type='NONE')

# --- weapon: 0.35 m barrel stub, origin at the barrel root, muzzle 0.35 m forward (-Y)
reset()
cylinder('M3P_barrel', 0.006, 0.05, (0, -0.33, 0))
box_collider('UCX_M3P', (0, -0.175, 0), (0.06, 0.36, 0.06), usage='Weapon')
empty('barrel_muzzle', (0, -0.36, 0))
empty('barrel_chamber', (0, 0, 0))
empty('eye', (0, 0.4, 0.15))
export(OUT + '/A29_M3P.fbx')

# --- hardpoint entity mesh: gun port fairings in the wing leading edge
reset()
for sx in (1, -1):
    # enfusion (x, y, z) -> blender final (-x, -z, y)
    bx, by, bz = -sx * GX, -GZ, GY
    side = 'r' if sx > 0 else 'l'
    cylinder(f'gunport_{side}', 0.006, 0.04, (bx, by + 0.3, bz), segs=6)
    box_collider(f'UCX_gunport_{side}', (bx, by + 0.12, bz), (0.1, 0.14, 0.1), usage='FireGeo')
export(OUT + '/A29_Hardpoints.fbx')
print('[guns] done')
