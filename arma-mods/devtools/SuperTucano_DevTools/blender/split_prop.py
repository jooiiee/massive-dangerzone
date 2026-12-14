"""Split the propeller out of the prepared A-29 model (run after prep_a29.py, on its output blend).

usage: blender -b a29_prepped.blend --factory-startup --python split_prop.py -- <out_A29.fbx> <out_A29_Prop.fbx>

Why: on import Enfusion merged the blades (prop_1_slow) into the body mesh and they did not follow the
'prop' bone. The blades and spinner become their own model (hub at the origin), attached to the
aircraft in a slot on the 'prop' pivot, so they follow that bone. The blur disc is re-parented to
'prop' (the bone needs a child mesh to survive the import) and 'prop_blur_bone' is removed.
"""
import bpy, mathutils, sys

argv = sys.argv[sys.argv.index('--') + 1:]
OUT_MAIN, OUT_PROP = argv[0], argv[1]

EXPORT = dict(object_types={'MESH', 'EMPTY'}, use_custom_props=True, add_leaf_bones=False, bake_anim=False,
              mesh_smooth_type='OFF', use_mesh_modifiers=True, colors_type='NONE', path_mode='STRIP',
              apply_unit_scale=True, global_scale=1.0)

prop_bone = bpy.data.objects['prop']
blades = bpy.data.objects['prop_1_slow']
blur = bpy.data.objects['prop_blur']

# The spin axis is the spinner's axis, not the bounding-box centre of the (asymmetric) blades:
# centre of the vertices near the axis in the front part of the spinner.
vs = [blades.matrix_world @ v.co for v in blades.data.vertices]
ymin, ymax = min(v.y for v in vs), max(v.y for v in vs)
bx = (min(v.x for v in vs) + max(v.x for v in vs)) / 2
bz = (min(v.z for v in vs) + max(v.z for v in vs)) / 2
spinner = [v for v in vs if v.y > ymin + 0.6 * (ymax - ymin) and ((v.x - bx) ** 2 + (v.z - bz) ** 2) ** 0.5 < 0.3]
ax = (min(v.x for v in spinner) + max(v.x for v in spinner)) / 2
az = (min(v.z for v in spinner) + max(v.z for v in spinner)) / 2
old_hub = prop_bone.matrix_world.translation.copy()
hub = mathutils.Vector((ax, old_hub.y, az))
delta = hub - old_hub
print('[split] hub', hub, 'moved by', delta)

# prop bone onto the spin axis (it has no children yet); blur disc re-centred and parented to it
for c in list(prop_bone.children):
    cmw = c.matrix_world.copy()
    c.parent = None
    c.matrix_world = cmw
prop_bone.matrix_world = mathutils.Matrix.Translation(hub)
bmw = blur.matrix_world.copy()
blur.parent = None
blur.data.transform(bmw)
blur.matrix_world = mathutils.Matrix.Identity(4)
blur.data.transform(mathutils.Matrix.Translation(delta))
bpy.context.view_layer.update()
blur.parent = prop_bone
blur.matrix_parent_inverse = prop_bone.matrix_world.inverted()
bpy.data.objects.remove(bpy.data.objects['prop_blur_bone'], do_unlink=True)

# blades: bake into world space, then move the hub to the origin
mw = blades.matrix_world.copy()
blades.parent = None
blades.data.transform(mw)
blades.matrix_world = mathutils.Matrix.Identity(4)
blades.data.transform(mathutils.Matrix.Translation(-hub))
blades.name = 'prop_blades'
bpy.context.view_layer.update()

for o in bpy.data.objects:
    o.select_set(o == blades)
bpy.context.view_layer.objects.active = blades
bpy.ops.export_scene.fbx(filepath=OUT_PROP, use_selection=True, **EXPORT)
print('[split] exported', OUT_PROP, len(blades.data.vertices), 'verts')

bpy.data.objects.remove(blades, do_unlink=True)
bpy.ops.export_scene.fbx(filepath=OUT_MAIN, use_selection=False, **EXPORT)
print('[split] exported', OUT_MAIN)
