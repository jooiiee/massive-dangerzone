import bpy, mathutils
for o in bpy.data.objects:
    if o.type=='MESH' and (o.name.startswith('UCX') or o.name in ('body','ring_visual','wheel')):
        vs=[o.matrix_world@v.co for v in o.data.vertices]
        mn=[round(min(v[i] for v in vs),3) for i in range(3)]; mx=[round(max(v[i] for v in vs),3) for i in range(3)]
        print('DBG',o.name,len(vs),mn,mx, 'parent',o.parent.name if o.parent else None)
