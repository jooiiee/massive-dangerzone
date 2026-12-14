import bpy
o = bpy.data.objects['gear_door_fl']
vs = [o.matrix_world @ v.co for v in o.data.vertices]
top = [v for v in vs if v.z > max(w.z for w in vs) - 0.03]
bot = [v for v in vs if v.z < min(w.z for w in vs) + 0.03]
f = lambda L: '(%.3f %.3f %.3f)' % (sum(v.x for v in L) / len(L), sum(v.z for v in L) / len(L), sum(v.y for v in L) / len(L))
print('DOOR top edge centre', f(top), 'bottom edge centre', f(bot), 'fwd range %.2f..%.2f' % (min(v.y for v in vs), max(v.y for v in vs)))
