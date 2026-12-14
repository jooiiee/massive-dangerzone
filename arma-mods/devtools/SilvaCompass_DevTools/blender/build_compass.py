"""Build the Natureza Lawn baseplate compass (Silva Field-style) procedurally and export FBX + renders.

usage: blender -b --factory-startup --python build_compass.py -- <out dir> <tex dir> [--render <review dir>] [--map2d <dir>]
       [--icon <png>] [--grip-back <mm>] [--name <fbx base name>]

Dimensions and UV layout come from ../tools/silva_layout.py (shared with make_textures.py). Modelled in mm,
written in metres. Blender: x right, y forward (direction of travel, = Enfusion +Z), z up. Origin = capsule
centre on the underside of the plate (grip point, like the vanilla SY183 / Adrianov).

Bones: an ARMATURE object "i_root" with rigidly skinned meshes (EMPTY bones were imported unbound - game test 3):
  i_root     plate
  i_needle   needle + the whole housing (bezel ring, capsule floor, lid): the housing FLOATS with the needle
             (user decision 2026-10-12), so the needle always sits in the orienting arrow and the index mark in
             front reads the bearing the plate points along. Driven by the vanilla SY183 ProcAnim ("Needle").
  i_cover / i_holder / i_magnifying_tool: dummies so the vanilla Compass_SY183.pap finds all its bones.
Materials: Natureza_Body (opaque atlas), Natureza_Print (translucent atlas), collider gadget_plastic_<GUID>.

Outputs in <out dir>: Natureza_Lawn.fbx, Natureza_Lawn.blend, Natureza_Lawn_info.json
--icon <png>: 3/4 view on transparent background like the vanilla quick-menu icons (95x95 after make_icon.py)
--map2d: Natureza_Map_Plate_UI.png (plate only) + Natureza_Map_Dial_UI.png (housing + needle, north up), square,
         transparent, centred on the capsule centre (= rotation pivot), MAP2D_HALF_MM mm from centre to edge.
"""
import bpy, bmesh, mathutils, math, sys, os, json

argv = sys.argv[sys.argv.index('--') + 1:]
OUT, TEX = argv[0], argv[1]
RENDER = argv[argv.index('--render') + 1] if '--render' in argv else None
MAP2D = argv[argv.index('--map2d') + 1] if '--map2d' in argv else None
ICON = argv[argv.index('--icon') + 1] if '--icon' in argv else None   # quick-menu icon render (big, downscaled later)
# --grip-back <mm>: the whole compass (geometry, bones, colliders) moved back (towards the holder, -y) relative to the
# model origin = the grip point of the vanilla SY183 hand pose. The fingers clipped through the plate at 0; the user
# picked 30 mm from in-game screenshots (2026-10-12). The map uses flat images rendered centred on the capsule
# (--map2d), so the offset does not affect it.
GRIP_BACK = float(argv[argv.index('--grip-back') + 1]) if '--grip-back' in argv else 30.0
NAME = argv[argv.index('--name') + 1] if '--name' in argv else 'Natureza_Lawn'
MAP2D_HALF_MM = 68.0                     # plate corner furthest from the capsule centre: hypot(27, 61) = 66.7
os.makedirs(OUT, exist_ok=True)
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'tools'))
import silva_layout as L

MM = 0.001
GM_PLASTIC = 'gadget_plastic_DFAD927815FE1E61'
COLLIDER_USAGE = 'ItemFireView'          # TODO verify the layer preset name on the first import


def log(*a):
    print('[natureza]', *a)


bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene


# ------------------------------------------------------------------ materials (for FBX names + renders)
def img(name, noncolor=False):
    p = os.path.join(TEX, name)
    if not os.path.exists(p):
        return None
    im = bpy.data.images.load(p)
    if noncolor:
        im.colorspace_settings.name = 'Non-Color'
    im.alpha_mode = 'CHANNEL_PACKED'
    return im


def make_mat(name, base, translucent):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    bsdf = nt.nodes['Principled BSDF']
    bcr = img(base + '_BCR.png')
    if bcr:
        t = nt.nodes.new('ShaderNodeTexImage'); t.image = bcr
        nt.links.new(t.outputs['Color'], bsdf.inputs['Base Color'])
        nt.links.new(t.outputs['Alpha'], bsdf.inputs['Roughness'])
    em = img(base + '_EM.png')
    if em:
        t = nt.nodes.new('ShaderNodeTexImage'); t.image = em
        nt.links.new(t.outputs['Color'], bsdf.inputs['Emission Color'])
        bsdf.inputs['Emission Strength'].default_value = 1.5
    if translucent:
        a = img(base + '_A.png', noncolor=True)
        if a:
            t = nt.nodes.new('ShaderNodeTexImage'); t.image = a
            nt.links.new(t.outputs['Color'], bsdf.inputs['Alpha'])
        try:
            m.surface_render_method = 'BLENDED'
        except AttributeError:
            m.blend_method = 'BLEND'
    return m


MAT_BODY = make_mat('Natureza_Body', 'Natureza_Body', False)
MAT_PRINT = make_mat('Natureza_Print', 'Natureza_Print', True)
MAT_COL = bpy.data.materials.new(GM_PLASTIC)


# ------------------------------------------------------------------ mesh helpers (mm in, metres out)
def px_to_uv(p):
    return (p[0] / L.ATLAS, 1.0 - p[1] / L.ATLAS)


def swatch_uv(sw):
    return px_to_uv(L.swatch_centre(sw))


class Builder:
    def __init__(self, name):
        self.name = name
        self.bm = bmesh.new()
        self.uv = self.bm.loops.layers.uv.new('UVMap')
        self.mats = []

    def mat(self, m):
        if m not in self.mats:
            self.mats.append(m)
        return self.mats.index(m)

    def face(self, pts, mat, uvfn):
        """pts: list of (x, y, z) in mm, counter-clockwise seen from the outside; uvfn(x, y, z) -> uv."""
        vs = [self.bm.verts.new((x * MM, (y - GRIP_BACK) * MM, z * MM)) for x, y, z in pts]
        f = self.bm.faces.new(vs)
        f.material_index = self.mat(mat)
        for loop, p in zip(f.loops, pts):
            loop[self.uv].uv = uvfn(*p)
        return f

    def finish(self, recalc=False):
        bmesh.ops.remove_doubles(self.bm, verts=self.bm.verts, dist=0.00001)
        if recalc:                                   # closed meshes only
            bmesh.ops.recalc_face_normals(self.bm, faces=self.bm.faces)
        me = bpy.data.meshes.new(self.name)
        self.bm.to_mesh(me)
        self.bm.free()
        for m in self.mats:
            me.materials.append(m)
        o = bpy.data.objects.new(self.name, me)
        scene.collection.objects.link(o)
        return o


def const_uv(sw):
    u = swatch_uv(sw)
    return lambda x, y, z: u


def circle(r, n, z, a0=0.0):
    return [(math.sin(a0 + 2 * math.pi * i / n) * r, math.cos(a0 + 2 * math.pi * i / n) * r, z) for i in range(n)]


def prism(b, outline, z0, z1, mat_top, uv_top, mat_side, uv_side, mat_bot=None, uv_bot=None):
    """Extrude a closed outline (list of (x, y), counter-clockwise from above) from z0 to z1."""
    top = [(x, y, z1) for x, y in outline]
    b.face(top, mat_top, uv_top)
    b.face([(x, y, z0) for x, y in reversed(outline)], mat_bot or mat_side, uv_bot or uv_side)
    n = len(outline)
    for i in range(n):
        (xa, ya), (xb, yb) = outline[i], outline[(i + 1) % n]
        b.face([(xa, ya, z0), (xb, yb, z0), (xb, yb, z1), (xa, ya, z1)], mat_side, uv_side)


# ------------------------------------------------------------------ plate
def rounded_rect(x0, y0, x1, y1, r, seg=8):
    pts = []
    for cx, cy, a0 in ((x1 - r, y0 + r, -90), (x1 - r, y1 - r, 0), (x0 + r, y1 - r, 90), (x0 + r, y0 + r, 180)):
        for i in range(seg + 1):
            a = math.radians(a0 + 90 * i / seg)
            pts.append((cx + math.cos(a) * r, cy + math.sin(a) * r))
    return pts


hw = L.PLATE_W / 2
b = Builder('plate')
outline = rounded_rect(-hw, L.PLATE_REAR, hw, L.PLATE_FRONT, L.PLATE_CORNER_R)
prism(b, outline, 0.0, L.PLATE_T, MAT_PRINT, lambda x, y, z: px_to_uv(L.plate_mm_to_px(x, y)),
      MAT_PRINT, const_uv(L.SW_CLEAR))
plate = b.finish()

# ------------------------------------------------------------------ housing: ridged bezel ring
NSEG = 120
b = Builder('housing')
z0, z1 = L.BEZEL_Z0, L.BEZEL_Z0 + L.BEZEL_H
r_in = L.BEZEL_R_IN
outer = []
for i in range(NSEG):
    a = 2 * math.pi * i / NSEG
    r = L.BEZEL_R_OUT if (i // 2) % 2 == 0 else L.BEZEL_R_OUT - 0.45      # 30 grip ridges
    outer.append((math.sin(a) * r, math.cos(a) * r))
inner = [(math.sin(2 * math.pi * i / NSEG) * r_in, math.cos(2 * math.pi * i / NSEG) * r_in) for i in range(NSEG)]
bz_uv = lambda x, y, z: px_to_uv(L.bezel_mm_to_px(x, y))
rub, rim = const_uv(L.SW_RUBBER), const_uv(L.SW_RIM)
for i in range(NSEG):
    j = (i + 1) % NSEG
    (ox0, oy0), (ox1, oy1) = outer[i], outer[j]
    (ix0, iy0), (ix1, iy1) = inner[i], inner[j]
    # outer/inner points run clockwise seen from above (angle grows clockwise) -> wind faces accordingly
    b.face([(ix0, iy0, z1), (ix1, iy1, z1), (ox1, oy1, z1), (ox0, oy0, z1)], MAT_BODY, bz_uv)   # printed top
    b.face([(ox0, oy0, z1), (ox1, oy1, z1), (ox1, oy1, z0), (ox0, oy0, z0)], MAT_BODY, rub)     # grip wall
    b.face([(ix1, iy1, z1), (ix0, iy0, z1), (ix0, iy0, z0), (ix1, iy1, z0)], MAT_BODY, rim)     # inner wall
    b.face([(ox0, oy0, z0), (ox1, oy1, z0), (ix1, iy1, z0), (ix0, iy0, z0)], MAT_BODY, rub)     # underside
# capsule floor print (rotates with the housing) and clear lid
fl = list(reversed(circle(L.CAPSULE_R, 96, L.CAPSULE_FLOOR_Z)))      # counter-clockwise from above
b.face(fl, MAT_PRINT, lambda x, y, z: px_to_uv(L.floor_mm_to_px(x, y)))
lid = list(reversed(circle(L.CAPSULE_R, 96, L.LID_Z)))
b.face(lid, MAT_PRINT, const_uv(L.SW_LID))
b.face(list(reversed(lid)), MAT_PRINT, const_uv(L.SW_LID))          # underside of the lid (one-sided mats)
housing = b.finish()

# ------------------------------------------------------------------ needle
b = Builder('needle')
hl, nw, t = L.NEEDLE_LEN / 2, L.NEEDLE_W / 2, 0.4
zt, zb = L.NEEDLE_Z + t / 2, L.NEEDLE_Z - t / 2
red, white, lumi = const_uv(L.SW_NEEDLE_RED), const_uv(L.SW_NEEDLE_WHITE), const_uv(L.SW_LUMI)
ylum = hl - 3.0                                        # luminous north tip
wl = nw * 3.0 / hl
for z, up in ((zt, True), (zb, False)):
    def F(pts, uv, up=up):
        b.face(pts if up else list(reversed(pts)), MAT_BODY, uv)
    F([(-nw, 0, z), (nw, 0, z), (wl, ylum, z), (-wl, ylum, z)], red)
    F([(-wl, ylum, z), (wl, ylum, z), (0, hl, z)], lumi)
    F([(nw, 0, z), (-nw, 0, z), (0, -hl, z)], white)
rim_pts = [(0, hl), (-wl, ylum), (-nw, 0), (0, -hl), (nw, 0), (wl, ylum)]      # counter-clockwise from above
for i in range(len(rim_pts)):
    (xa, ya), (xb, yb) = rim_pts[i], rim_pts[(i + 1) % len(rim_pts)]
    uv = white if ya < 0 or yb < 0 else red
    b.face([(xa, ya, zb), (xb, yb, zb), (xb, yb, zt), (xa, ya, zt)], MAT_BODY, uv)
cap = [(math.cos(2 * math.pi * i / 16) * 1.2, math.sin(2 * math.pi * i / 16) * 1.2) for i in range(16)]
prism(b, cap, zt, zt + 0.8, MAT_BODY, rim, MAT_BODY, rim)
needle = b.finish()



# ------------------------------------------------------------------ bones
info = {'bones': {}, 'bbox_mm': None}


def to_e(v):
    return [round(v[0], 5), round(v[2], 5), round(v[1], 5)]


# Bones are a real ARMATURE with rigidly skinned meshes. EMPTY bones with parented meshes were imported with every
# vertex bound to the scene root (txo vertex 4th column 0): the i_needle bone turned in game (ProcAnim) but the
# needle/dial meshes stayed put (game test 3, 2026-10-12). The armature object itself is the "i_root" node.
BONE_LEN = 0.01
arm_data = bpy.data.armatures.new('i_root')
i_root = bpy.data.objects.new('i_root', arm_data)
scene.collection.objects.link(i_root)
bpy.context.view_layer.objects.active = i_root
DUMMY_PIVOT = (0.0, -(L.BEZEL_R_IN + L.BEZEL_R_OUT) / 2, L.BEZEL_Z0 + L.BEZEL_H / 2)
BONES = {'i_needle': (0, 0, L.NEEDLE_Z), 'i_cover': DUMMY_PIVOT, 'i_holder': DUMMY_PIVOT, 'i_magnifying_tool': DUMMY_PIVOT}
bpy.ops.object.mode_set(mode='EDIT')
for name, piv in BONES.items():
    eb = arm_data.edit_bones.new(name)
    eb.head = mathutils.Vector((piv[0], piv[1] - GRIP_BACK, piv[2])) * MM
    # along +Y with roll 0 = identity rest matrix, exported like the old EMPTY bones (vanilla frames: Y up in game);
    # a bone pointing up came out rotated R(90,0,0) in the FBX
    eb.tail = eb.head + mathutils.Vector((0, BONE_LEN, 0))
    eb.roll = 0
bpy.ops.object.mode_set(mode='OBJECT')
for name, piv in BONES.items():
    info['bones'][name] = {'pivot': to_e(mathutils.Vector(piv) * MM), 'parent': 'i_root'}


def skin(obj, bone):
    """parent obj to the armature; bone=None keeps it on i_root (static)."""
    mw = obj.matrix_world.copy()
    obj.parent = i_root
    obj.matrix_parent_inverse = i_root.matrix_world.inverted()
    obj.matrix_world = mw
    if bone:
        vg = obj.vertex_groups.new(name=bone)
        vg.add(list(range(len(obj.data.vertices))), 1.0, 'REPLACE')
        mod = obj.modifiers.new('armature', 'ARMATURE')
        mod.object = i_root


skin(plate, None)
skin(needle, 'i_needle')
skin(housing, 'i_needle')            # the housing floats with the needle

# Dummy bones named like the SY183's lid parts, so the vanilla Compass_SY183.pap (cover / holder / magnifier,
# driven by the compiled SY183 signals) finds every bone and can be reused unchanged; each gets a 0.1 mm triangle
# hidden inside the opaque bezel wall.
for dn in ('i_cover', 'i_holder', 'i_magnifying_tool'):
    b = Builder(dn + '_dummy')
    x, y, z = DUMMY_PIVOT
    b.face([(x - 0.05, y, z), (x + 0.05, y, z), (x, y, z + 0.1)], MAT_BODY, rim)
    skin(b.finish(), dn)


# ------------------------------------------------------------------ colliders (convex)
def hull(name, pts_mm, parent):
    bm = bmesh.new()
    for p in pts_mm:
        bm.verts.new(mathutils.Vector((p[0], p[1] - GRIP_BACK, p[2])) * MM)
    bmesh.ops.convex_hull(bm, input=bm.verts)
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    o = bpy.data.objects.new(name, me)
    scene.collection.objects.link(o)
    o.data.materials.append(MAT_COL)
    o['usage'] = COLLIDER_USAGE
    o.parent = parent
    return o


# plain box: the rounded corners gave degenerate faces on a 2 mm plate and Workbench dropped the hull
hull('UCX_plate', [(x, y, z) for x in (-hw, hw) for y in (L.PLATE_REAR, L.PLATE_FRONT) for z in (0.0, L.PLATE_T)], i_root)
hull('UCX_housing', [(x, y, z) for x, y, _ in circle(L.BEZEL_R_OUT, 16, 0) for z in (L.BEZEL_Z0, L.BEZEL_Z0 + L.BEZEL_H)], i_root)

bpy.context.view_layer.update()
mn = [1e9] * 3; mx = [-1e9] * 3
for o in (plate, housing, needle):
    for c in o.bound_box:
        w = o.matrix_world @ mathutils.Vector(c)
        for i in range(3):
            mn[i] = min(mn[i], w[i] / MM); mx[i] = max(mx[i], w[i] / MM)
info['bbox_mm'] = [[round(v, 2) for v in mn], [round(v, 2) for v in mx]]
info['tris'] = {o.name: sum(len(p.vertices) - 2 for p in o.data.polygons) for o in (plate, housing, needle)}
log('bbox mm', info['bbox_mm'], 'tris', info['tris'])


# ------------------------------------------------------------------ export
def export(path, objs):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs:
        o.select_set(True)
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={'MESH', 'EMPTY', 'ARMATURE'},
                             use_custom_props=True, add_leaf_bones=False, bake_anim=False,
                             mesh_smooth_type='OFF', use_mesh_modifiers=True, colors_type='NONE',
                             path_mode='STRIP', apply_unit_scale=True, global_scale=1.0)
    log('exported', path)


allobjs = [o for o in scene.objects]
export(os.path.join(OUT, NAME + '.fbx'), allobjs)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, NAME + '.blend'))
info['grip_back_mm'] = GRIP_BACK
json.dump(info, open(os.path.join(OUT, NAME + '_info.json'), 'w'), indent=1)


# ------------------------------------------------------------------ renders (review images, 2D map images)
cam = None


def setup_render(with_ground):
    global cam
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 48
    scene.cycles.use_denoising = False
    world = bpy.data.worlds.new('w'); scene.world = world
    world.use_nodes = True
    world.node_tree.nodes['Background'].inputs['Color'].default_value = (0.55, 0.57, 0.6, 1)
    world.node_tree.nodes['Background'].inputs['Strength'].default_value = 0.7 if with_ground else 1.0
    sun = bpy.data.objects.new('sun', bpy.data.lights.new('sun', 'SUN'))
    sun.data.energy = 3.5 if with_ground else 2.5
    sun.rotation_euler = (math.radians(35), math.radians(15), math.radians(30)) if with_ground else (math.radians(12), 0, 0)
    scene.collection.objects.link(sun)
    if with_ground:
        # map-like ground so the transparency can be judged
        bpy.ops.mesh.primitive_plane_add(size=0.6, location=(0, 0.02, -0.0002))
        ground = bpy.context.active_object
        gm = bpy.data.materials.new('ground'); gm.use_nodes = True
        nt = gm.node_tree
        chk = nt.nodes.new('ShaderNodeTexChecker')
        chk.inputs['Scale'].default_value = 40
        chk.inputs['Color1'].default_value = (0.78, 0.74, 0.58, 1)
        chk.inputs['Color2'].default_value = (0.70, 0.66, 0.50, 1)
        nt.links.new(chk.outputs['Color'], nt.nodes['Principled BSDF'].inputs['Base Color'])
        ground.data.materials.append(gm)
    for o in scene.objects:
        if o.name.startswith('UCX_') or o.name.endswith('_dummy'):
            o.hide_render = True
    cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam'))
    scene.collection.objects.link(cam); scene.camera = cam


def shot(path, loc, target, lens=None, ortho=None, bearing=0.0, res=None):
    # baseplate pointing at <bearing>: needle (and the floating housing) turned to north (counter-clockwise seen
    # from above = +z) -> <bearing> at the index, needle inside the orienting arrow
    if res is None:
        res = (900, 1300) if ortho else (1400, 1050)
    scene.render.resolution_x, scene.render.resolution_y = res
    pb = i_root.pose.bones['i_needle']
    pb.rotation_mode = 'XYZ'
    pb.rotation_euler = (0, 0, math.radians(bearing))   # about the bone's Z = world up (identity rest)
    shift = mathutils.Vector((0, -GRIP_BACK * MM, 0))       # camera framing follows the capsule
    loc = mathutils.Vector(loc) + shift
    target = mathutils.Vector(target) + shift
    cam.location = loc
    d = target - loc
    cam.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
    if ortho:
        cam.data.type = 'ORTHO'; cam.data.ortho_scale = ortho
    else:
        cam.data.type = 'PERSP'; cam.data.lens = lens or 80
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    log('render', path)


if RENDER:
    os.makedirs(RENDER, exist_ok=True)
    setup_render(True)
    scene.render.film_transparent = False
    shot(os.path.join(RENDER, '02_top.png'), (0, 0.0185, 0.4), (0, 0.0185, 0), ortho=0.095)
    shot(os.path.join(RENDER, '03_three_quarter.png'), (-0.13, -0.12, 0.13), (0, 0.012, 0.004), lens=95)
    shot(os.path.join(RENDER, '04_front_low.png'), (0.0, 0.2, 0.06), (0, 0.0, 0.004), lens=110)
    shot(os.path.join(RENDER, '05_top_bearing_65.png'), (0, 0.0185, 0.4), (0, 0.0185, 0), ortho=0.095, bearing=65)

if MAP2D:
    os.makedirs(MAP2D, exist_ok=True)
    if not RENDER:
        setup_render(False)
    else:
        for o in scene.objects:
            if o.type == 'MESH' and o.name.startswith('Plane'):
                o.hide_render = True
    scene.render.film_transparent = True
    top = dict(loc=(0, 0, 0.4), target=(0, 0, 0), ortho=2 * MAP2D_HALF_MM * MM, res=(1024, 1024))
    for o, hide in ((housing, True), (needle, True), (plate, False)):
        o.hide_render = hide
    shot(os.path.join(MAP2D, 'Natureza_Map_Plate_UI.png'), **top)
    for o, hide in ((housing, False), (needle, False), (plate, True)):
        o.hide_render = hide
    shot(os.path.join(MAP2D, 'Natureza_Map_Dial_UI.png'), **top)
    plate.hide_render = False

if ICON:
    if not (RENDER or MAP2D):
        setup_render(False)
    for o in scene.objects:
        if o.type == 'MESH' and o.name.startswith('Plane'):
            o.hide_render = True
    for o in (plate, housing, needle):
        o.hide_render = False
    scene.render.film_transparent = True
    # vanilla icons: the item seen from the front-left and above, filling the square
    shot(ICON, (-0.13, -0.09, 0.17), (0, 0.016, 0.004), lens=120, bearing=0, res=(760, 760))
