"""blender -b --factory-startup --python preview_glb.py -- <out_dir> <a.glb> [...] : tris/bbox + one 3/4 render each"""
import bpy, sys, os, math
from mathutils import Vector
a = sys.argv[sys.argv.index('--') + 1:]; out, files = a[0], a[1:]
for f in files:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=f)
    ms = [o for o in bpy.context.scene.objects if o.type == 'MESH']
    pts = [o.matrix_world @ Vector(c) for o in ms for c in o.bound_box]
    mn = Vector([min(p[i] for p in pts) for i in range(3)]); mx = Vector([max(p[i] for p in pts) for i in range(3)])
    tris = sum(len(p.vertices) - 2 for o in ms for p in o.data.polygons)
    print('[glb]', os.path.basename(f), 'tris', tris, 'size', [round(v, 3) for v in (mx - mn)], 'mats', len(bpy.data.materials), 'imgs', [(i.name, i.size[:]) for i in bpy.data.images])
    sc = bpy.context.scene; sc.render.engine = 'BLENDER_EEVEE_NEXT'; sc.render.resolution_x = sc.render.resolution_y = 400
    w = bpy.data.worlds.new('w'); sc.world = w; w.color = (0.8, 0.8, 0.8)
    c = (mn + mx) / 2; r = (mx - mn).length
    cam = bpy.data.objects.new('c', bpy.data.cameras.new('c')); sc.collection.objects.link(cam); sc.camera = cam
    cam.location = c + Vector((r * 0.9, -r * 1.2, r * 0.7)); cam.rotation_euler = (c - cam.location).to_track_quat('-Z', 'Y').to_euler()
    for d in ((1, -1, 1), (-1, -0.5, 0.6)):
        l = bpy.data.objects.new('l', bpy.data.lights.new('l', 'SUN')); l.data.energy = 3; sc.collection.objects.link(l)
        l.rotation_euler = (-Vector(d)).to_track_quat('-Z', 'Y').to_euler()
    sc.render.filepath = os.path.join(out, os.path.splitext(os.path.basename(f))[0] + '_prev.png')
    bpy.ops.render.render(write_still=True)
