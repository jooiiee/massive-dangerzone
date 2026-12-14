"""D5 analysis: can the fal seat's tube frame be separated from the cushions? Prints loose parts (size, tris) and the
mean texture colour + brightness per part (sampled at the face UV centres).

usage: blender -b --factory-startup --python inspect_seat.py -- <seat2.glb>
"""
import bpy, sys, bmesh
import numpy as np
from mathutils import Vector

path = sys.argv[sys.argv.index('--') + 1]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=path)
o = [x for x in bpy.context.scene.objects if x.type == 'MESH'][0]
img = None
for nd in o.data.materials[0].node_tree.nodes:
    if nd.type == 'TEX_IMAGE' and nd.image and any(l.to_socket.name == 'Base Color' for l in nd.outputs['Color'].links):
        img = nd.image
W, H = img.size
px = np.array(img.pixels[:]).reshape(H, W, 4)
bm = bmesh.new(); bm.from_mesh(o.data)
uv = bm.loops.layers.uv.active
bm.faces.ensure_lookup_table()
# group faces into loose parts
seen, parts = set(), []
for f in bm.faces:
    if f.index in seen:
        continue
    stack, comp = [f], []
    seen.add(f.index)
    while stack:
        g = stack.pop(); comp.append(g)
        for e in g.edges:
            for h in e.link_faces:
                if h.index not in seen:
                    seen.add(h.index); stack.append(h)
    parts.append(comp)
print('[seat] parts', len(parts), 'faces', len(bm.faces), 'texture', W, H)
rows = []
for comp in parts:
    vs = [v.co for f in comp for v in f.verts]
    mn = Vector([min(v[i] for v in vs) for i in range(3)]); mx = Vector([max(v[i] for v in vs) for i in range(3)])
    cols = []
    for f in comp:
        u = sum((l[uv].uv for l in f.loops), Vector((0, 0))) / len(f.loops)
        x = min(W - 1, max(0, int(u.x * W))); y = min(H - 1, max(0, int(u.y * H)))
        cols.append(px[y, x, :3])
    c = np.mean(cols, axis=0)
    rows.append((len(comp), [round(a, 2) for a in (mx - mn)], [round(a, 2) for a in c], round(float(c.mean()), 3)))
for r in sorted(rows, key=lambda r: -r[0])[:40]:
    print('[seat] faces %6d size %s colour %s bright %s' % r)
# brightness histogram per face (frame = dark grey, fabric = olive?)
allc = []
for f in bm.faces:
    u = sum((l[uv].uv for l in f.loops), Vector((0, 0))) / len(f.loops)
    x = min(W - 1, max(0, int(u.x * W))); y = min(H - 1, max(0, int(u.y * H)))
    c = px[y, x, :3]
    allc.append((c.mean(), c[1] - c[2]))
a = np.array(allc)
print('[seat] brightness percentiles', np.percentile(a[:, 0], [5, 25, 50, 75, 95]).round(3))
print('[seat] green-blue percentiles', np.percentile(a[:, 1], [5, 25, 50, 75, 95]).round(3))
