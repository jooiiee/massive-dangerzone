import bpy, mathutils

print("=== SCENE", bpy.context.scene.name, "unit scale", bpy.context.scene.unit_settings.scale_length)
for o in sorted(bpy.data.objects, key=lambda o: o.name):
    par = o.parent.name if o.parent else "-"
    info = f"{o.type:8} {o.name!r:40} parent={par!r} loc={tuple(round(v,3) for v in o.location)} rot={tuple(round(v,3) for v in o.rotation_euler)} scale={tuple(round(v,3) for v in o.scale)}"
    if o.type == 'MESH':
        me = o.data
        bb = [o.matrix_world @ mathutils.Vector(c) for c in o.bound_box]
        mn = [min(v[i] for v in bb) for i in range(3)]
        mx = [max(v[i] for v in bb) for i in range(3)]
        mats = [s.material.name if s.material else None for s in o.material_slots]
        info += f"\n          verts={len(me.vertices)} polys={len(me.polygons)} uvs={len(me.uv_layers)} mats={mats}\n          bbox min={tuple(round(v,2) for v in mn)} max={tuple(round(v,2) for v in mx)} hidden={o.hide_get()} coll={[c.name for c in o.users_collection]}"
    print(info)

print("=== MATERIALS")
for m in bpy.data.materials:
    texs = []
    if m.use_nodes:
        for n in m.node_tree.nodes:
            if n.type == 'TEX_IMAGE' and n.image:
                texs.append(n.image.filepath)
    print(f"  {m.name!r} users={m.users} textures={texs}")
print("=== IMAGES")
for im in bpy.data.images:
    print(f"  {im.name!r} {im.filepath} {tuple(im.size)}")
print("=== COLLECTIONS")
for c in bpy.data.collections:
    print(f"  {c.name!r} objs={len(c.objects)} children={[x.name for x in c.children]}")
