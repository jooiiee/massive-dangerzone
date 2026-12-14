# Front / front-left views of the hull model alone (interior objects hidden) to find holes.
# blender -b <sk222_prep.blend> --python debug_hull_front.py -- <outdir>
import bpy, sys, os, math
from mathutils import Vector as V

OUT = sys.argv[sys.argv.index("--") + 1]
os.makedirs(OUT, exist_ok=True)
sc = bpy.context.scene
for o in sc.objects:
    o.hide_render = o.name not in ("SK222",)
sc.render.engine = "BLENDER_WORKBENCH"
sh = sc.display.shading
sh.color_type = "RANDOM"; sh.show_backface_culling = True; sh.show_cavity = True
sc.render.resolution_x, sc.render.resolution_y = 900, 700
w = bpy.data.worlds.new("w"); sc.world = w; w.color = (1.0, 0.1, 0.6)     # magenta background = holes
cam_d = bpy.data.cameras.new("c"); cam = bpy.data.objects.new("c", cam_d); sc.collection.objects.link(cam); sc.camera = cam
for name, loc in (("front", V((0, 6, 1.0))), ("front_left", V((-3.5, 4.5, 2.2))), ("front_low", V((0.6, 4.0, 0.5)))):
    cam.location = loc
    tgt = V((0, 1.6, 0.85))
    cam.rotation_euler = (tgt - loc).to_track_quat("-Z", "Y").to_euler()
    cam_d.lens = 45
    sc.render.filepath = os.path.join(OUT, name + ".png")
    bpy.ops.render.render(write_still=True)
print("DONE")
