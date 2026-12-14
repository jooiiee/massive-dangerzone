"""FAV_PintleMk19.fbx = copy of FAV_Pintle.fbx (the Jackal's 6T5-style pintle) for the Mk19 on the gun bar (FIXLIST F8).
User 2026-10-12: the plate sits on the gun bar again and the post is shorter, so the gun stays at the same height:
the post goes, v_mount_jaw (with v_mount_pitch, the snap/hand bones) drops DROP metres, the collider is cut to a disc.
The M249 keeps FAV_Pintle.fbx.

usage: blender -b --factory-startup --python make_pintle_mk19.py -- <FAV_Pintle.fbx> <FAV_PintleMk19.fbx> [check]
       'check' only imports the file and prints every object's world position + axes (to compare round trips).
"""
import bpy, sys
from mathutils import Matrix, Vector

argv = sys.argv[sys.argv.index('--') + 1:]
SRC, DST = argv[0], argv[1] if len(argv) > 1 else None
CHECK = 'check' in argv
DROP = 0.12          # pivots 0.12 lower: v_mount_pitch 0.181 -> 0.061 above the plate (gun height unchanged)

# same settings as prep_jackal.py / prep_fav.py
EXPORT = dict(object_types={'MESH', 'EMPTY'}, use_custom_props=True, add_leaf_bones=False, bake_anim=False,
              mesh_smooth_type='OFF', use_mesh_modifiers=True, colors_type='NONE', path_mode='STRIP',
              apply_unit_scale=True, global_scale=1.0)

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=SRC)


def dump(tag):
    bpy.context.view_layer.update()
    for o in sorted(bpy.context.scene.objects, key=lambda o: o.name):
        m = o.matrix_world
        t = m.to_translation()
        ax = [tuple(round(c, 3) for c in m.to_3x3().col[i]) for i in range(3)]
        print('[pintle] %s %-28s %-6s pos (%.4f %.4f %.4f) axes %s' % (tag, o.name, o.type, t.x, t.y, t.z, ax))


dump('in')
if CHECK:
    sys.exit(0)

objs = bpy.context.scene.objects
bpy.data.objects.remove(objs['pintle_post'], do_unlink=True)
jaw = objs['v_mount_jaw']
jaw.matrix_world = Matrix.Translation((0, 0, -DROP)) @ jaw.matrix_world
# collider: the post's cylinder becomes a 3 cm disc on the plate (the swivel/yoke above it have no collider either)
ucx = objs['UCX_post']
mw = ucx.matrix_world.copy()
inv = mw.inverted()
for v in ucx.data.vertices:
    w = mw @ v.co
    w.z = min(w.z, 0.03)
    v.co = inv @ w
dump('out')

bpy.ops.object.select_all(action='SELECT')
bpy.ops.export_scene.fbx(filepath=DST, use_selection=True, **EXPORT)
print('[pintle] exported', DST)
