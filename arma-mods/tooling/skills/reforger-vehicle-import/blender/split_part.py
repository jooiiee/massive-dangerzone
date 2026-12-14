"""Split a moving part (propeller, rotor, gear leg, door, compass card ...) out of a prepared vehicle model
into its own FBX with the pivot at the origin. Run on the .blend saved by prep_<name>.py.

usage: blender -b <prepped.blend> --factory-startup --python split_part.py -- <out_main.fbx> <out_part.fbx> <bone> <mesh>[,<mesh>...]

Why: Enfusion's FBX importer merged meshes parented to bones into the static body (the A-29's propeller
blades and landing gear never moved although the bones animated). The part becomes its own model, put
in a slot on <bone> in the prefab (e.g. A29_Propeller.et on 'prop'), so it follows that bone.

The bone must keep a child mesh or it is dropped on import. If no other mesh stays under it, a 1 mm
triangle '<bone>_keep' is added (the A-29 kept its propeller blur disc under 'prop' instead - the
keep-triangle variant has not been verified in game yet; check the bone exists after import).
For spinning parts measure the real axis first (see SuperTucano_DevTools/blender/split_prop.py, which
finds the spinner centre) and move the bone onto it before splitting.
"""
import bpy, bmesh, mathutils, sys

argv = sys.argv[sys.argv.index('--') + 1:]
OUT_MAIN, OUT_PART, BONE = argv[0], argv[1], argv[2]
MESHES = argv[3].split(',')

EXPORT = dict(object_types={'MESH', 'EMPTY'}, use_custom_props=True, add_leaf_bones=False, bake_anim=False,
              mesh_smooth_type='OFF', use_mesh_modifiers=True, colors_type='NONE', path_mode='STRIP',
              apply_unit_scale=True, global_scale=1.0)

bone = bpy.data.objects[BONE]
pivot = bone.matrix_world.translation.copy()
parts = [bpy.data.objects[n] for n in MESHES]

# bake each part into world space, then move the pivot to the origin
for o in parts:
    mw = o.matrix_world.copy()
    o.parent = None
    o.data.transform(mw)
    o.matrix_world = mathutils.Matrix.Identity(4)
    o.data.transform(mathutils.Matrix.Translation(-pivot))
bpy.context.view_layer.update()

# keep the bone alive in the main model
if not [c for c in bone.children if c.type == 'MESH']:
    me = bpy.data.meshes.new(BONE + '_keep')
    bm = bmesh.new()
    for v in ((0, 0, 0), (0.001, 0, 0), (0, 0.001, 0)):
        bm.verts.new(v)
    bm.faces.new(bm.verts)
    bm.to_mesh(me); bm.free()
    if parts[0].data.materials:
        me.materials.append(parts[0].data.materials[0])
    keep = bpy.data.objects.new(BONE + '_keep', me)
    bpy.context.scene.collection.objects.link(keep)
    keep.parent = bone
    keep.matrix_parent_inverse = mathutils.Matrix.Identity(4)
    print('[split] added keep triangle under', BONE)

# export the part alone
for o in bpy.data.objects:
    o.select_set(o in parts)
bpy.ops.export_scene.fbx(filepath=OUT_PART, use_selection=True, **EXPORT)
print('[split] part ->', OUT_PART, [o.name for o in parts], 'pivot', pivot)

# export the main model without it
for o in parts:
    bpy.data.objects.remove(o, do_unlink=True)
bpy.ops.export_scene.fbx(filepath=OUT_MAIN, use_selection=False, **EXPORT)
print('[split] main ->', OUT_MAIN)
