"""Bounding box / face count of the inner pylon geometry in bodyshell (prepared A-29 blend)."""
import bpy, bmesh
o = bpy.data.objects['bodyshell']
mw = o.matrix_world
for side in (-1, 1):
    sel = []
    for p in o.data.polygons:
        vs = [mw @ o.data.vertices[i].co for i in p.vertices]
        if all(abs(v.x - side * 2.585) < 0.35 for v in vs) and all(v.z < 1.365 for v in vs) and min(v.z for v in vs) < 1.33:
            sel.append((p.index, vs))
    xs = [v.x for _, vs in sel for v in vs]; ys = [v.y for _, vs in sel for v in vs]; zs = [v.z for _, vs in sel for v in vs]
    print('PYLON side', side, 'faces', len(sel), 'x %.3f..%.3f' % (min(xs), max(xs)), 'z_e(fwd) %.3f..%.3f' % (min(ys), max(ys)), 'y_e(up) %.3f..%.3f' % (min(zs), max(zs)))
    mats = set(o.material_slots[p.material_index].name for p in o.data.polygons if p.index in {i for i, _ in sel})
    print('PYLON mats', mats)
