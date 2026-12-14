"""Print the contents of a downloaded FBX: objects, triangles, materials (+ their image textures), bounding box.
Optionally renders 4 views into <outdir>.

usage: blender -b --factory-startup --python inspect_fbx.py -- <file.fbx> [<outdir>]
"""
import bpy, sys, os, math
from mathutils import Vector

argv = sys.argv[sys.argv.index('--') + 1:]
SRC = argv[0]
OUT = argv[1] if len(argv) > 1 else None
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=SRC)
scene = bpy.context.scene
total = 0
mn = Vector((1e9,) * 3); mx = Vector((-1e9,) * 3)
for o in sorted(scene.objects, key=lambda o: o.name):
    if o.type != 'MESH':
        print('[inspect] %-6s %s' % (o.type, o.name))
        continue
    me = o.data
    me.calc_loop_triangles()
    n = len(me.loop_triangles)
    total += n
    for c in o.bound_box:
        w = o.matrix_world @ Vector(c)
        mn = Vector(map(min, mn, w)); mx = Vector(map(max, mx, w))
    print('[inspect] MESH   %-40s tris %7d mats %s uv %s' % (o.name, n, [m.name for m in me.materials if m],
                                                          [u.name for u in me.uv_layers]))
for m in bpy.data.materials:
    imgs = []
    if m.use_nodes:
        for nd in m.node_tree.nodes:
            if nd.type == 'TEX_IMAGE' and nd.image:
                links = [l.to_socket.name for l in nd.outputs['Color'].links]
                imgs.append('%s->%s' % (os.path.basename(nd.image.filepath), links))
    print('[inspect] material %-30s %s' % (m.name, imgs))
print('[inspect] total tris', total)
print('[inspect] bbox min', [round(v, 3) for v in mn], 'max', [round(v, 3) for v in mx], 'size',
      [round(b - a, 3) for a, b in zip(mn, mx)])

if OUT:
    os.makedirs(OUT, exist_ok=True)
    scene.render.engine = 'BLENDER_WORKBENCH'
    scene.display.shading.light = 'STUDIO'
    scene.display.shading.color_type = 'TEXTURE'
    scene.display.shading.show_cavity = True
    w = bpy.data.worlds.new('w'); scene.world = w; w.color = (0.8, 0.82, 0.85)
    scene.render.resolution_x, scene.render.resolution_y = 900, 700
    c = (mn + mx) / 2; r = (mx - mn).length
    cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); scene.collection.objects.link(cam); scene.camera = cam
    cam.data.lens = 50
    for name, d in (('front', (0, -1, 0.3)), ('side', (1, 0, 0.3)), ('three_q', (0.8, -0.8, 0.6)), ('top', (0.01, -0.2, 1))):
        dv = Vector(d).normalized()
        cam.location = c + dv * r * 1.6
        cam.rotation_euler = (c - cam.location).to_track_quat('-Z', 'Y').to_euler()
        scene.render.filepath = os.path.join(OUT, name + '.png')
        bpy.ops.render.render(write_still=True)
