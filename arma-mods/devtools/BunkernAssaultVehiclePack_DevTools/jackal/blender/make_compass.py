"""Jackal dash compass: card + housing models (copy of the A-29 standby compass, SuperTucano_DevTools/blender/
split_parts.py make_compass - own models and material name).

usage: blender -b --factory-startup --python make_compass.py -- <addon model dir>
Writes Jackal_CompassCard.fbx (disc facing the viewer, origin = card centre, turns about the forward axis in game)
and Jackal_CompassHousing.fbx (open black cup behind the card + white lubber mark on top; origin = card centre).
Blender axes: x right, y forward, z up; the card faces -Y (towards the driver). One material 'Jackal_Compass' with
the card texture (tools/make_compass_texture.py): black corner (0.02, 0.02) for the cup, white block (0.98, 0.98) for
the lubber mark - like the A-29.
"""
import math
import os
import sys
import bmesh
import bpy
import mathutils

OUT = sys.argv[sys.argv.index('--') + 1]
R = 0.032          # card radius (A-29: 0.026 in its panel; a bit larger on the Jackal's dash bracket)
CUP_R = R + 0.006
CUP_FRONT = -0.006  # rim slightly in front of the card
CUP_BACK = 0.035    # back of the cup (rests on the bracket plate)
SEGS = 48

for o in list(bpy.data.objects):
    bpy.data.objects.remove(o, do_unlink=True)
mat = bpy.data.materials.new('Jackal_Compass')

EXPORT = dict(object_types={'MESH', 'EMPTY'}, use_custom_props=True, add_leaf_bones=False, bake_anim=False,
              mesh_smooth_type='OFF', use_mesh_modifiers=True, colors_type='NONE', path_mode='STRIP',
              apply_unit_scale=True, global_scale=1.0)


def export(objs, name):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs:
        o.select_set(True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name), use_selection=True, **EXPORT)
    print('[compass] exported', name)


def new_obj(name, bm):
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    me.materials.append(mat)
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    return o


# card: same disc + UV mapping as the A-29 (normal towards -Y, the viewer)
bm = bmesh.new()
uv = bm.loops.layers.uv.new('UVMap')
centre = bm.verts.new((0, 0, 0))
ring = [bm.verts.new((R * math.cos(2 * math.pi * i / SEGS), 0, R * math.sin(2 * math.pi * i / SEGS))) for i in range(SEGS)]
for i in range(SEGS):
    f = bm.faces.new((centre, ring[i], ring[(i + 1) % SEGS]))
    for l in f.loops:
        l[uv].uv = (0.5 + 0.5 * l.vert.co.x / R, 0.5 + 0.5 * l.vert.co.z / R)
card = new_obj('compass_card', bm)

# housing: open cup (side wall + back) and the lubber mark, all on the cup texture corners
bm = bmesh.new()
uv = bm.loops.layers.uv.new('UVMap')
front = [bm.verts.new((CUP_R * math.cos(2 * math.pi * i / SEGS), CUP_FRONT, CUP_R * math.sin(2 * math.pi * i / SEGS))) for i in range(SEGS)]
back = [bm.verts.new((v.co.x, CUP_BACK, v.co.z)) for v in front]
for i in range(SEGS):
    j = (i + 1) % SEGS
    bm.faces.new((front[i], front[j], back[j], back[i]))
bm.faces.new(list(reversed(back)))
s = 0.007
lub = [bm.verts.new((-s, CUP_FRONT - 0.001, R + 0.010)), bm.verts.new((s, CUP_FRONT - 0.001, R + 0.010)),
       bm.verts.new((0, CUP_FRONT - 0.001, R - 0.003))]
lf = bm.faces.new((lub[0], lub[2], lub[1]))
for f in bm.faces:
    for l in f.loops:
        l[uv].uv = (0.98, 0.98) if f is lf else (0.02, 0.02)
housing = new_obj('compass_housing', bm)

export([card], 'Jackal_CompassCard.fbx')
export([housing], 'Jackal_CompassHousing.fbx')
print('[compass] done')
