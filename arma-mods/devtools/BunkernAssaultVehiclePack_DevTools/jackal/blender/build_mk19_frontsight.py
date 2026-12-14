"""E12 (user 2026-10-14): the Mk19 gets the Sd.Kfz. 222 iron sight instead of its leaf sight - "borrow the sight model it
designed (make a copy)". This is a copy of SdKfz222_DevTools/blender/prep_222.py iron_sight_parts() (front post with
protective ears, AR style; the 222's rear ring was dropped there too), scaled 1.3x for the bigger gun and placed on the
FRONT TOP OF THE MK19 RECEIVER like the real Mk19 front sight (not on the barrel).

Geometry is built directly in the space of the Mk19's w_turret_vertical bone (the slot in JMK_HGL_Mk19_Pintle hangs it
there with no offset), Blender = (x, z_enf, y_enf). The post tip is the sight line's front point: TIP below.
The neck runs down into the receiver (hidden), so the receiver's exact top height does not matter.

usage: blender -b --factory-startup --python build_mk19_frontsight.py -- <out.fbx> [render.png]
"""
import bpy, bmesh, math, sys, os
from mathutils import Vector as V

argv = sys.argv[sys.argv.index('--') + 1:]
OUT = argv[0]
RENDER = argv[1] if len(argv) > 1 else None

S = 1.3                                   # 222 sizes x1.3
# sight line (pivot space, Enfusion): eye 0.147 above the pivot; zero 150 m (M430 table: drop 1.94 m at 148 m, bore
# 0.164 below the line) -> line 0.81 deg down towards the post: tip 0.1407 above the pivot at z +0.1185 (model z 0.05)
TIP_E = V((0.0, 0.1407, 0.1185))          # Enfusion x, y(up), z(fwd)
NECK_BOTTOM_Y = 0.06                      # inside the receiver
TIP = V((TIP_E.x, TIP_E.z, TIP_E.y))      # Blender


def log(*a):
    print('[fsight]', *a)


bpy.ops.wm.read_factory_settings(use_empty=True)
mat = bpy.data.materials.new('JMK_SightMetal')
parts = []


def new_obj(name, b):
    me = bpy.data.meshes.new(name)
    b.to_mesh(me); b.free()
    me.materials.append(mat)
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    parts.append(o)
    return o


def add_box(name, c, size):
    b = bmesh.new()
    bmesh.ops.create_cube(b, size=1.0)
    for v in b.verts:
        v.co = V((v.co.x * size[0], v.co.y * size[1], v.co.z * size[2])) + c
    return new_obj(name, b)


def add_cyl(name, a, bpt, r, n=8):
    b = bmesh.new()
    d = (bpt - a); L = d.length
    q = V((0, 0, 1)).rotation_difference(d.normalized())
    bmesh.ops.create_cone(b, cap_ends=True, segments=n, radius1=r, radius2=r, depth=L)
    for v in b.verts:
        v.co = q @ (v.co + V((0, 0, L / 2))) + a
    return new_obj(name, b)


def torus_arc(name, centre, R, r, a0, a1, n=16, m=6):
    """Tube along an arc in the x/z plane (normal = bore axis, Blender Y), angles in radians (prep_222.py copy)."""
    b = bmesh.new()
    rings = []
    for i in range(n + 1):
        a = a0 + (a1 - a0) * i / n
        cen = centre + V((R * math.cos(a), 0, R * math.sin(a)))
        rad = V((math.cos(a), 0, math.sin(a)))
        rings.append([b.verts.new(cen + (rad * math.cos(2 * math.pi * j / m) + V((0, 1, 0)) * math.sin(2 * math.pi * j / m)) * r)
                      for j in range(m)])
    for i in range(n):
        for j in range(m):
            b.faces.new((rings[i][j], rings[i][(j + 1) % m], rings[i + 1][(j + 1) % m], rings[i + 1][j]))
    return new_obj(name, b)


# prep_222.py iron_sight_parts(), front sight only, x1.3: neck, U-shaped ears open at the top, horns, post (tip = line)
RE, ear_up, wire = 0.014 * S, 0.012 * S, 0.0025 * S
neck_top = TIP.z - RE
add_box('fs_neck', V((0, TIP.y, (NECK_BOTTOM_Y + neck_top) / 2)), (0.014 * S, 0.010 * S, neck_top - NECK_BOTTOM_Y + 0.004))
torus_arc('fs_ears', TIP, RE, wire, math.pi, 2 * math.pi)
for sx in (-1, 1):
    add_cyl('fs_horn', TIP + V((sx * RE, 0, 0)), TIP + V((sx * RE, 0, ear_up)), wire)
add_box('fs_post', V((0, TIP.y, (neck_top + TIP.z) / 2)), (0.0035 * S, 0.004 * S, TIP.z - neck_top))

bpy.ops.object.select_all(action='DESELECT')
for p in parts:
    p.select_set(True)
bpy.context.view_layer.objects.active = parts[0]
bpy.ops.object.join()
fs = bpy.context.view_layer.objects.active
fs.name = 'JMK_Mk19_FrontSight_LOD0'
fs.data.uv_layers.new(name='UVMap')
log('tris', sum(len(p.vertices) - 2 for p in fs.data.polygons), 'tip (pivot space, Enfusion)', tuple(TIP_E))
os.makedirs(os.path.dirname(OUT), exist_ok=True)
bpy.ops.export_scene.fbx(filepath=OUT, use_selection=True, object_types={'MESH'}, add_leaf_bones=False, bake_anim=False,
                         mesh_smooth_type='OFF', colors_type='NONE', path_mode='STRIP', apply_unit_scale=True,
                         global_scale=1.0)
log('exported', OUT)

if RENDER:
    scene = bpy.context.scene
    scene.render.engine = 'BLENDER_WORKBENCH'
    scene.display.shading.light = 'STUDIO'
    mat.diffuse_color = (0.08, 0.08, 0.08, 1)
    w = bpy.data.worlds.new('w'); scene.world = w; w.color = (0.8, 0.82, 0.85)
    scene.render.resolution_x, scene.render.resolution_y = 600, 600
    cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); scene.collection.objects.link(cam); scene.camera = cam
    cam.location = TIP + V((0.12, -0.18, 0.02))
    cam.rotation_euler = (TIP - V((0, 0, 0.03)) - cam.location).to_track_quat('-Z', 'Y').to_euler()
    scene.render.filepath = os.path.abspath(RENDER)
    bpy.ops.render.render(write_still=True)
log('done')
