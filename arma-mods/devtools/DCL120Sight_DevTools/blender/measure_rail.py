"""Measure Picatinny slot pitch and rail width on the DCL-120 rails (SketchUp inches).
usage: blender -b -P measure_rail.py -- <model.dae>"""
import bpy, sys
from collections import Counter
dae = sys.argv[sys.argv.index('--') + 1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.wm.collada_import(filepath=dae)
for name in ('SketchUp_Instance_0', 'SketchUp_Instance_1', 'SketchUp_Instance_2'):
    o = bpy.data.objects[name]
    vs = [o.matrix_world @ v.co for v in o.data.vertices]
    ztop = max(v.z for v in vs) if name.endswith('_0') else None
    xs = sorted({round(v.x, 3) for v in vs})
    # slot walls: distinct x positions; pitch = spacing of every other wall
    print('RAIL', name, 'n_x', len(xs), 'x', xs[:30])
    ys = sorted({round(v.y, 3) for v in vs}); zs = sorted({round(v.z, 3) for v in vs})
    print('  y', ys[:12], '...', ys[-6:]); print('  z', zs[:12], '...', zs[-6:])
