"""Tail-strike angle of the A-29: for every mesh vertex behind the main wheels, the pitch-up angle about the main-wheel
contact line at which it would touch the ground. Prints the smallest angles (Blender Z up, -Y aft).

usage: blender -b a29_prepped.blend --python measure_tail_clearance.py
"""
import bpy
import math

MAIN_Y = -0.07      # main wheel axle position along the fuselage (Blender y)
GROUND_Z = 0.005    # main tyre bottom

best = []
for ob in bpy.data.objects:
    if ob.type != 'MESH' or ob.name.startswith('UCX') or 'wheel' in ob.name.lower() or 'gear' in ob.name.lower():
        continue
    mw = ob.matrix_world
    for v in ob.data.vertices:
        p = mw @ v.co
        dy = MAIN_Y - p.y
        if dy < 1.0:
            continue
        ang = math.degrees(math.atan2(p.z - GROUND_Z, dy))
        best.append((ang, ob.name, round(p.y, 2), round(p.z, 2)))

best.sort()
for b in best[:8]:
    print('TAIL %.2f deg  %s  y %s z %s' % b)
