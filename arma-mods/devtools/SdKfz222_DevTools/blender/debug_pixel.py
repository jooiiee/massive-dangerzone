# Name the object under given pixels of the render_preview.py camera.
# blender -b <sk222_prep.blend> --python debug_pixel.py -- x1 y1 [x2 y2 ...]   (pixels in the 1024x576 preview)
import bpy, sys, math
from mathutils import Vector as V

argv = [float(a) for a in sys.argv[sys.argv.index("--") + 1:]]
W, H = 1024, 576
sc = bpy.context.scene
sc.render.resolution_x, sc.render.resolution_y = W, H
cam_d = bpy.data.cameras.new("C"); cam_d.lens = 50
cam = bpy.data.objects.new("C", cam_d); sc.collection.objects.link(cam); sc.camera = cam
tgt = V((0, 0.1, 0.95))
a, e = math.radians(35), math.radians(16)
cam.location = tgt + V((math.sin(a) * math.cos(e), math.cos(a) * math.cos(e), math.sin(e))) * 9.0
cam.rotation_euler = (tgt - cam.location).to_track_quat("-Z", "Y").to_euler()
bpy.context.view_layer.update()
frame = [cam.matrix_world @ v for v in cam_d.view_frame(scene=sc)]   # tr, br, bl, tl
tr, br, bl, tl = frame
dg = bpy.context.evaluated_depsgraph_get()
for i in range(0, len(argv), 2):
    u, v = argv[i] / W, argv[i + 1] / H
    top = tl.lerp(tr, u); bot = bl.lerp(br, u)
    p = top.lerp(bot, v)
    d = (p - cam.location).normalized()
    o = cam.location.copy()
    for k in range(4):                                      # list the first few surfaces along the ray
        ok, loc, nrm, idx, obj, mtx = sc.ray_cast(dg, o, d)
        if not ok:
            break
        print("PIXEL %d,%d hit %d: %s at %s normal %s" % (argv[i], argv[i + 1], k, obj.name, tuple(round(c, 3) for c in loc),
                                                         tuple(round(c, 2) for c in nrm)))
        o = loc + d * 0.002
