"""Outer weapon pylons for the A-29 (the source model only has thin inner pylon struts; the rocket pods on the
outer stations looked as if they hung in the air). Builds a streamlined pylon fairing per outer station, from
inside the wing down to the pod lugs, painted like the wing (UV of the wing face above the station).

usage: blender -b a29_prepped.blend --factory-startup --python make_pylons.py -- <out_A29_Pylons.fbx> [outer_x] [outer_z_e] [bottom_y_e]
Coordinates: Blender (x, y, z) = Enfusion (x, z, y); the model is attached at the aircraft origin.
"""
import bpy, bmesh, mathutils, math, sys

argv = sys.argv[sys.argv.index('--') + 1:]
OUT = argv[0]
OUTER_X = float(argv[1]) if len(argv) > 1 else 3.641
OUTER_Z = float(argv[2]) if len(argv) > 2 else 0.121      # Enfusion forward of the outer station (pod centre)
BOTTOM = float(argv[3]) if len(argv) > 3 else 1.183       # Enfusion height of the pod lugs (pod top)
CHORD, THICK = 1.0, 0.075                                  # pylon length (fore-aft) and thickness
FWD_SHIFT = 0.05                                           # pylon centre slightly ahead of the pod centre


def wing_hit(x, z_e):
    """Wing underside height (Enfusion y) and the UV there, skipping the collision hulls."""
    dg = bpy.context.evaluated_depsgraph_get()
    org = mathutils.Vector((x, z_e, -1))
    for _ in range(10):
        ok, loc, n, idx, obj, m = bpy.context.scene.ray_cast(dg, org, mathutils.Vector((0, 0, 1)))
        if not ok:
            return None, None
        if not obj.name.startswith('UCX_'):
            poly = obj.data.polygons[idx]
            uv = obj.data.uv_layers.active.data[poly.loop_indices[0]].uv.copy()
            return loc.z, uv
        org = loc + mathutils.Vector((0, 0, 0.002))
    return None, None


def section(n=16):
    """Symmetric streamlined cross-section (x = thickness, y = chord), rounded nose, pointed tail."""
    pts = []
    for i in range(n):
        t = i / n * 2 * math.pi
        c = 0.5 * CHORD * math.cos(t)
        half = 0.5 * THICK * math.sin(t)
        # thinner towards the tail (y < 0)
        if c < 0:
            half *= 1 + c / (0.5 * CHORD) * 0.7
        pts.append((half, c))
    return pts


body_mat = bpy.data.materials['A29_Body']
bm = bmesh.new()
uvl = bm.loops.layers.uv.new('UVMap')
for side in (-1, 1):
    x = side * OUTER_X
    top, uv = wing_hit(x, OUTER_Z)
    top += 0.04                                            # into the wing, no gap at the junction
    zc = OUTER_Z + FWD_SHIFT
    sec = section()
    low = [bm.verts.new((x + px, zc + py, BOTTOM)) for px, py in sec]
    high = [bm.verts.new((x + px, zc + py, top)) for px, py in sec]
    n = len(sec)
    for i in range(n):
        j = (i + 1) % n
        bm.faces.new((low[i], low[j], high[j], high[i]))
    bm.faces.new(list(reversed(low)))                       # bottom cap (facing down)
    for f in bm.faces:
        for l in f.loops:
            l[uvl].uv = uv                                 # wing paint
    print('[pylons] side %d: wing underside %.3f, pylon %.3f..%.3f (Enfusion y)' % (side, top - 0.04, BOTTOM, top))
bmesh.ops.recalc_face_normals(bm, faces=bm.faces)

for o in list(bpy.data.objects):
    bpy.data.objects.remove(o, do_unlink=True)
me = bpy.data.meshes.new('pylons_outer')
bm.to_mesh(me)
bm.free()
me.materials.append(body_mat)
obj = bpy.data.objects.new('pylons_outer', me)
bpy.context.scene.collection.objects.link(obj)
bpy.ops.export_scene.fbx(filepath=OUT, use_selection=False, object_types={'MESH'}, use_custom_props=True,
                         add_leaf_bones=False, bake_anim=False, mesh_smooth_type='OFF', use_mesh_modifiers=True,
                         colors_type='NONE', path_mode='STRIP', apply_unit_scale=True, global_scale=1.0)
print('[pylons] exported', OUT)
