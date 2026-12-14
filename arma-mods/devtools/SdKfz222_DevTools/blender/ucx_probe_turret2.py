import bpy, sys, math
fbx = sys.argv[sys.argv.index('--') + 1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=fbx)
for o in sorted(bpy.context.scene.objects, key=lambda o: o.name):
    if o.type == 'MESH':
        vs = [o.matrix_world @ v.co for v in o.data.vertices]
        if o.name.upper().startswith('UCX'):
            lo = [v for v in vs if v.z < 0.06]
            print('W %s low verts %d angles %s r %s' % (o.name, len(lo), sorted(round(math.degrees(math.atan2(v.y, v.x))) for v in lo),
                  sorted(round(math.hypot(v.x, v.y), 2) for v in lo)))
        else:
            print('M %s x %.2f..%.2f y %.2f..%.2f z %.2f..%.2f' % (o.name, min(v.x for v in vs), max(v.x for v in vs), min(v.y for v in vs), max(v.y for v in vs), min(v.z for v in vs), max(v.z for v in vs)))
