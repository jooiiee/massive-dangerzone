"""Face statistics of the DCL-120 Collada: faces per material, material colours, coincident (double-sided) faces.
usage: blender -b -P analyze_faces.py -- <model.dae>"""
import bpy, sys, re, bmesh
from collections import Counter, defaultdict
dae = sys.argv[sys.argv.index('--') + 1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.wm.collada_import(filepath=dae)
bpy.data.objects['SketchUp'].scale = (1, 1, 1)
bpy.context.view_layer.update()
for m in bpy.data.materials:
    print('MAT %-28s rgba %s users %d' % (m.name, tuple(round(c, 3) for c in m.diffuse_color), m.users))
fc = Counter(); dup = Counter(); keyfaces = defaultdict(list)
for o in bpy.context.scene.objects:
    if o.type != 'MESH' or re.match(r'group_(2|3|34)(\.\d+)?$|mount', o.name):
        continue
    mw = o.matrix_world
    for p in o.data.polygons:
        mn = o.material_slots[p.material_index].material.name if o.material_slots and o.material_slots[p.material_index].material else '-'
        fc[mn] += 1
        key = tuple(sorted(tuple(round(c, 4) for c in (mw @ o.data.vertices[v].co)) for v in p.vertices))
        keyfaces[key].append((o.name, mn))
for k, lst in keyfaces.items():
    if len(lst) > 1:
        dup[tuple(sorted(m for _, m in lst))] += 1
print('FACES per material', dict(fc))
print('COINCIDENT groups', sum(dup.values()), dict(dup.most_common(10)))
