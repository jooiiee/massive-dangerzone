"""Enfusion-space bounding boxes of named objects in the prepared A-29 blend.
usage: blender -b a29_prepped.blend --factory-startup --python probe_objects.py -- name [name ...]"""
import bpy, sys
for n in sys.argv[sys.argv.index('--') + 1:]:
    o = bpy.data.objects.get(n)
    if not o:
        print('OBJ %s missing' % n); continue
    vs = [o.matrix_world @ v.co for v in o.data.vertices]
    print('OBJ %-14s x %.2f..%.2f  y(up) %.2f..%.2f  z(fwd) %.2f..%.2f  verts %d' % (n, min(v.x for v in vs), max(v.x for v in vs), min(v.z for v in vs), max(v.z for v in vs), min(v.y for v in vs), max(v.y for v in vs), len(vs)))
