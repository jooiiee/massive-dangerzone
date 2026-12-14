"""Render the prepped Jackal from a viewpoint with red marker spheres (placement check).

usage: blender -b <jackal_prepped.blend> --python view_marker.py -- <out.png> eye_x eye_y eye_z look_x look_y look_z
       [marker_x marker_y marker_z ...]   (all Enfusion coords: x right, y up, z forward)
"""
import sys
import math
import bpy
import mathutils

a = sys.argv[sys.argv.index('--') + 1:]
out = a[0]
vals = [float(x) for x in a[1:]]
E = lambda x, y, z: mathutils.Vector((x, z, y))          # Enfusion -> Blender
eye, look = E(*vals[0:3]), E(*vals[3:6])
markers = [E(*vals[i:i + 3]) for i in range(6, len(vals), 3)]

scene = bpy.context.scene
red = bpy.data.materials.new('marker_red')
red.diffuse_color = (1, 0, 0, 1)
for m in markers:
    bpy.ops.mesh.primitive_uv_sphere_add(radius=0.012, location=m)
    bpy.context.active_object.data.materials.append(red)

cam_data = bpy.data.cameras.new('cam')
cam_data.lens = 18
cam = bpy.data.objects.new('cam', cam_data)
scene.collection.objects.link(cam)
cam.location = eye
d = look - eye
cam.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
scene.camera = cam
scene.render.engine = 'BLENDER_WORKBENCH'
scene.display.shading.color_type = 'MATERIAL'
scene.render.resolution_x = 1600
scene.render.resolution_y = 900
scene.render.filepath = out
bpy.ops.render.render(write_still=True)
print('rendered', out)
