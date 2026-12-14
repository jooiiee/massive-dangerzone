"""Hinge line of the flaps (leading edge, top) in Enfusion coords."""
import bpy
for n in ('gear_door_rl2', 'gear_door_rr2'):
    o = bpy.data.objects[n]
    vs = [o.matrix_world @ v.co for v in o.data.vertices]
    xs = sorted(set(round(v.x, 1) for v in vs))
    pts = []
    for x0 in (min(v.x for v in vs) + 0.15, max(v.x for v in vs) - 0.15):
        near = sorted(vs, key=lambda v: abs(v.x - x0))[:12]
        lead = max(near, key=lambda v: v.y)                     # most forward point (Blender y = Enfusion z)
        top = max(v.z for v in near if v.y > lead.y - 0.08)
        pts.append((x0, top, lead.y))
    (xa, ya, za), (xb, yb, zb) = pts
    d = (xb - xa, yb - ya, zb - za); L = (d[0] ** 2 + d[1] ** 2 + d[2] ** 2) ** 0.5
    print('FLAP %s hinge a (%.3f %.3f %.3f) b (%.3f %.3f %.3f) axis %.4f %.4f %.4f  chord-aft %.2f' % (n, xa, ya, za, xb, yb, zb, d[0] / L, d[1] / L, d[2] / L, min(v.y for v in vs)))
