# Shared helpers for the Sd.Kfz. 222 Blender scripts: import the source FBX in game scale/orientation and
# enumerate its loose parts.
import bpy, bmesh, os, math, mathutils
from mathutils import Vector as V

DEV = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(DEV, "src", "sdkfz222.fbx")
REAL_LENGTH = 4.80  # Sd.Kfz. 222 overall length (m)


def import_source():
    """Factory scene with the source mesh scaled to real size, facing +Y (gun forward), ground at z=0,
    centred in X and between the axles in Y (wheel centres decide the Y offset later). Returns the mesh object."""
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=SRC)
    obj = [o for o in bpy.context.scene.objects if o.type == "MESH"][0]
    for o in list(bpy.context.scene.objects):
        if o is not obj:
            bpy.data.objects.remove(o, do_unlink=True)
    me = obj.data
    me.transform(obj.matrix_world)
    obj.matrix_world = mathutils.Matrix.Identity(4)
    xs = [v.co for v in me.vertices]
    mn = V((min(p.x for p in xs), min(p.y for p in xs), min(p.z for p in xs)))
    mx = V((max(p.x for p in xs), max(p.y for p in xs), max(p.z for p in xs)))
    s = REAL_LENGTH / (mx.y - mn.y)
    ctr = V(((mn.x + mx.x) / 2, (mn.y + mx.y) / 2, mn.z))
    # source gun points -Y: rotate 180 deg about Z
    M = mathutils.Matrix.Rotation(math.pi, 4, "Z") @ mathutils.Matrix.Scale(s, 4) @ mathutils.Matrix.Translation(-ctr)
    me.transform(M)
    me.update()
    obj.name = "Body"
    return obj, s


def loose_parts(obj):
    """List of (vertex index list, bbox min, bbox max, tri count) for every loose part of obj."""
    me = obj.data
    bm = bmesh.new(); bm.from_mesh(me); bm.verts.ensure_lookup_table()
    seen = set(); out = []
    for v in bm.verts:
        if v.index in seen:
            continue
        st, comp = [v], []
        while st:
            x = st.pop()
            if x.index in seen:
                continue
            seen.add(x.index); comp.append(x.index)
            st.extend(e.other_vert(x) for e in x.link_edges)
        pts = [bm.verts[i].co for i in comp]
        mn = V((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
        mx = V((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
        faces = {f for i in comp for f in bm.verts[i].link_faces}
        tris = sum(len(f.verts) - 2 for f in faces)
        out.append((comp, mn.copy(), mx.copy(), tris))
    bm.free()
    return out
