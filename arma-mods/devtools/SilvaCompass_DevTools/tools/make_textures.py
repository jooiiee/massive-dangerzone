"""Generate the Natureza Lawn compass textures (Silva Field-style; PNG, Workbench converts them to .edds).

usage: python -I make_textures.py <out dir>

Writes:
  Natureza_Body_BCR.png  opaque parts: printed bezel ring, rubber, needle red/white, rim, luminous paint
                       (RGB = base colour, A = roughness)
  Natureza_Body_EM.png   luminous points (emissive)
  Natureza_Print_BCR.png  translucent parts: baseplate print, capsule floor print, clear glass (A = roughness)
  Natureza_Print_A.png   opacity of the translucent parts (ink 1, clear acrylic ~0.15)
  Natureza_Print_EM.png   luminous points on the plate (index) and the orienting arrow
  preview_top.png      flat top-view composite of plate + housing at rest, for a quick visual check
All drawing is done at 2x and downsampled (anti-aliasing). Layout constants: silva_layout.py.
"""
import math, os, sys
from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import silva_layout as L

SS = 2                                  # supersampling
N = L.ATLAS * SS
OUT = sys.argv[1] if len(sys.argv) > 1 else '.'
os.makedirs(OUT, exist_ok=True)

INK = (20, 20, 22)
RED = (205, 35, 30)
WHITE = (240, 240, 236)
LUMI = (190, 255, 170)


def font(px, bold=True, face=None):
    try:
        return ImageFont.truetype(face or ('arialbd.ttf' if bold else 'arial.ttf'), max(6, int(px)))
    except OSError:
        return ImageFont.load_default()


class Canvas:
    """RGBA colour layer + separate greyscale layers (opacity / roughness / emissive) drawn in parallel."""

    def __init__(self, bg_rgb, bg_alpha=255, bg_rough=200):
        self.rgb = Image.new('RGB', (N, N), bg_rgb)
        self.opa = Image.new('L', (N, N), bg_alpha)
        self.rough = Image.new('L', (N, N), bg_rough)
        self.em = Image.new('RGB', (N, N), (0, 0, 0))
        self.d = ImageDraw.Draw(self.rgb)
        self.do = ImageDraw.Draw(self.opa)
        self.dr = ImageDraw.Draw(self.rough)
        self.de = ImageDraw.Draw(self.em)

    def rect(self, box, rgb, opa=255, rough=None, em=None):
        b = [v * SS for v in box]
        self.d.rectangle(b, fill=rgb)
        self.do.rectangle(b, fill=opa)
        if rough is not None:
            self.dr.rectangle(b, fill=rough)
        if em is not None:
            self.de.rectangle(b, fill=em)

    def line(self, p0, p1, w, rgb, opa=255):
        pts = [p0[0] * SS, p0[1] * SS, p1[0] * SS, p1[1] * SS]
        self.d.line(pts, fill=rgb, width=max(1, int(w * SS)))
        self.do.line(pts, fill=opa, width=max(1, int(w * SS)))

    def poly(self, pts, rgb, opa=255, outline=None, w=0):
        p = [(x * SS, y * SS) for x, y in pts]
        if rgb is not None:
            self.d.polygon(p, fill=rgb)
            self.do.polygon(p, fill=opa)
        if outline is not None:
            self.d.line(p + [p[0]], fill=outline, width=max(1, int(w * SS)), joint='curve')
            self.do.line(p + [p[0]], fill=opa, width=max(1, int(w * SS)), joint='curve')

    def dot(self, c, r, rgb, opa=255, em=None):
        b = [(c[0] - r) * SS, (c[1] - r) * SS, (c[0] + r) * SS, (c[1] + r) * SS]
        self.d.ellipse(b, fill=rgb)
        self.do.ellipse(b, fill=opa)
        if em is not None:
            self.de.ellipse(b, fill=em)

    def text(self, c, txt, px, rgb, rot=0.0, opa=255, bold=True, face=None, tracking=0.0):
        """centred text at px-coordinate c, rotated rot degrees (counter-clockwise, PIL convention).
        tracking: extra space between letters as a fraction of the font size."""
        f = font(px * SS, bold, face)
        if tracking:
            gap = px * SS * tracking
            widths = [ImageDraw.Draw(self.rgb).textlength(ch, font=f) for ch in txt]
            total = sum(widths) + gap * (len(txt) - 1)
            x = c[0] * SS - total / 2
            for ch, w in zip(txt, widths):
                self.text(((x + w / 2) / SS, c[1]), ch, px, rgb, rot, opa, bold, face)
                x += w + gap
            return
        x0, y0, x1, y1 = ImageDraw.Draw(self.rgb).textbbox((0, 0), txt, font=f)
        tw, th = x1 - x0, y1 - y0
        m = int(px * SS * 0.3)
        mask = Image.new('L', (tw + 2 * m, th + 2 * m), 0)
        ImageDraw.Draw(mask).text((m - x0, m - y0), txt, font=f, fill=255)
        if rot:
            mask = mask.rotate(rot, expand=True, resample=Image.BICUBIC)
        pos = (int(c[0] * SS - mask.width / 2), int(c[1] * SS - mask.height / 2))
        self.rgb.paste(Image.new('RGB', mask.size, rgb), pos, mask)
        self.opa.paste(Image.new('L', mask.size, opa), pos, mask)

    def save(self, base, with_opacity=False):
        down = lambda im: im.resize((L.ATLAS, L.ATLAS), Image.LANCZOS)
        rgb, rough = down(self.rgb), down(self.rough)
        bcr = rgb.copy()
        bcr.putalpha(rough)
        bcr.save(os.path.join(OUT, base + '_BCR.png'))
        down(self.em).save(os.path.join(OUT, base + '_EM.png'))
        if with_opacity:
            down(self.opa).save(os.path.join(OUT, base + '_A.png'))
        return rgb, down(self.opa)


# ---------------------------------------------------------------- body atlas (opaque)
body = Canvas((60, 60, 60), bg_rough=170)
ppm_b = (L.BODY_BEZEL[2] - L.BODY_BEZEL[0]) / (2 * L.BODY_BEZEL_HALF)      # px per mm on the bezel
bz = lambda x, y: L.bezel_mm_to_px(x, y)

# bezel top: dark rubber background, black printed ring
body.rect(L.BODY_BEZEL, (34, 34, 36), rough=190)
cx, cy = bz(0, 0)
for r_mm, col in ((L.BEZEL_R_OUT + 0.5, (34, 34, 36)), (L.BEZEL_R_OUT, (16, 16, 18)), (L.BEZEL_R_IN, (40, 40, 42))):
    r = r_mm * ppm_b * SS
    body.d.ellipse([cx * SS - r, cy * SS - r, cx * SS + r, cy * SS + r], fill=col)


def polar(deg, r_mm):
    a = math.radians(deg)                      # 0 = north (+y), clockwise seen from above
    return bz(math.sin(a) * r_mm, math.cos(a) * r_mm)


for deg in range(0, 360, 2):
    ln = 1.6 if deg % 10 == 0 else 0.9
    w = 0.28 if deg % 10 == 0 else 0.18
    body.line(polar(deg, L.BEZEL_R_OUT - 0.25), polar(deg, L.BEZEL_R_OUT - 0.25 - ln), w * ppm_b, WHITE)
for deg in range(0, 360, 20):
    if deg % 90 == 0:
        continue
    body.text(polar(deg, L.BEZEL_R_IN + 1.25), str(deg), 1.55 * ppm_b, WHITE, rot=-deg)
for deg, t in ((0, 'N'), (90, 'E'), (180, 'S'), (270, 'W')):
    body.text(polar(deg, L.BEZEL_R_IN + 1.2), t, 2.1 * ppm_b, RED if t == 'N' else WHITE, rot=-deg)

# swatches
body.rect(L.SW_RUBBER, (34, 34, 36), rough=200)
body.rect(L.SW_NEEDLE_RED, RED, rough=110)
body.rect(L.SW_NEEDLE_WHITE, WHITE, rough=110)
body.rect(L.SW_LANYARD, (25, 25, 28), rough=230)
body.rect(L.SW_RIM, (55, 55, 58), rough=120)
body.rect(L.SW_LUMI, (215, 235, 200), rough=120, em=LUMI)
body_rgb, _ = body.save('Natureza_Body')

# ---------------------------------------------------------------- print atlas (translucent)
CLEAR_A = 38                                    # clear acrylic opacity (~0.15)
pr = Canvas((235, 238, 240), bg_alpha=CLEAR_A, bg_rough=15)
ppm_p = (L.PRINT_PLATE[2] - L.PRINT_PLATE[0]) / L.PLATE_W
pp = L.plate_mm_to_px
hw = L.PLATE_W / 2

# plate outline band so the edge reads on the map
band = 0.7
pr.poly([pp(-hw, L.PLATE_REAR), pp(hw, L.PLATE_REAR), pp(hw, L.PLATE_FRONT), pp(-hw, L.PLATE_FRONT)],
        None, opa=150, outline=(200, 205, 210), w=band * ppm_p)

# direction-of-travel arrow (centre line, head at the front)
y_tail, y_head0, y_tip = L.INDEX_Y + 17.5, L.PLATE_FRONT - 13.0, L.PLATE_FRONT - 4.0
pr.line(pp(0, y_tail), pp(0, y_head0), 0.45 * ppm_p, INK)
pr.poly([pp(-3.2, y_head0), pp(0, y_tip), pp(3.2, y_head0)], RED)
pr.line(pp(-3.2, y_head0), pp(3.2, y_head0), 0.35 * ppm_p, INK)
# read-off index in front of the bezel + luminous dot
pr.poly([pp(-1.2, L.INDEX_Y + 1.2), pp(0, L.BEZEL_R_OUT + 0.3), pp(1.2, L.INDEX_Y + 1.2)], INK)
pr.dot(pp(0, L.INDEX_Y + 2.6), 0.9 * ppm_p, (215, 235, 200), em=LUMI)

# left edge: mm ruler, 0 at the front, 0..60 mm
xe = -hw + 0.6
for mm in range(0, 61):
    ln = 3.0 if mm % 10 == 0 else (2.0 if mm % 5 == 0 else 1.2)
    y = L.PLATE_FRONT - 2.0 - mm
    pr.line(pp(xe, y), pp(xe + ln, y), (0.28 if mm % 10 == 0 else 0.18) * ppm_p, INK)
    if mm % 10 == 0:
        pr.text(pp(xe + 4.6, y), str(mm), 1.7 * ppm_p, INK, rot=-90)
pr.text(pp(xe + 4.6, L.PLATE_FRONT - 2.0 - 65), 'mm', 1.6 * ppm_p, INK, rot=-90)

# right edge: 1:25 000 (100 m = 4 mm), 0 at the front, 0..1.5 km
xe = hw - 0.6
for i in range(0, 16):
    y = L.PLATE_FRONT - 7.0 - i * 4.0
    ln = 3.0 if i % 5 == 0 else 1.6
    pr.line(pp(xe, y), pp(xe - ln, y), (0.28 if i % 5 == 0 else 0.18) * ppm_p, INK)
    if i % 5 == 0:
        pr.text(pp(xe - 4.6, y), ('0', '0.5', '1', '1.5')[i // 5], 1.7 * ppm_p, INK, rot=90)
pr.text(pp(xe - 4.6, L.PLATE_FRONT - 7.0 - 66), '1:25 000', 1.5 * ppm_p, INK, rot=90)

# front edge: 1:50 000 (100 m = 2 mm), 0 at the left, 0..2.5 km
ye = L.PLATE_FRONT - 0.6
x_start = -hw + 9.0
for i in range(0, 26):
    x = x_start + i * 2.0                                      # 2 mm per 100 m
    if x > hw - 4.0:
        break
    ln = 2.6 if i % 5 == 0 else 1.4
    pr.line(pp(x, ye), pp(x, ye - ln), (0.28 if i % 5 == 0 else 0.18) * ppm_p, INK)
    if i % 10 == 0:
        pr.text(pp(x, ye - 3.9), str(i // 10), 1.6 * ppm_p, INK)
pr.text(pp(x_start + 19.0, ye - 6.4), '1:50 000  km', 1.4 * ppm_p, INK, bold=False)

# lanyard hole ring
lx, ly = pp(*L.LANYARD_HOLE)
r = (L.LANYARD_HOLE_R + 0.5) * ppm_p
pr.d.ellipse([(lx - r) * SS, (ly - r) * SS, (lx + r) * SS, (ly + r) * SS], outline=(200, 205, 210), width=int(0.4 * ppm_p * SS))
pr.do.ellipse([(lx - r) * SS, (ly - r) * SS, (lx + r) * SS, (ly + r) * SS], outline=150, width=int(0.4 * ppm_p * SS))

# Natureza logo (user decision 2026-10-12: "Natureza Lawn", stylized Natureza logo instead of the maker's):
# a two-leaf sprout in green beside the spaced wordmark, model name below
GREEN = (34, 118, 62)
lx0, ly0 = -9.6, L.INDEX_Y + 9.5                   # sprout base (plate mm)


def leaf(base, length, width, ang_deg, steps=24):
    """vesica-shaped leaf from base, pointing ang_deg (0 = up / forward, clockwise), in plate mm."""
    a = math.radians(ang_deg)
    ux, uy = math.sin(a), math.cos(a)                # along the leaf
    vx, vy = uy, -ux                                 # across
    pts = []
    for side in (1, -1):
        rng = range(steps + 1) if side == 1 else range(steps, -1, -1)
        for i in rng:
            t = i / steps
            w = math.sin(math.pi * t) * width / 2 * side
            pts.append((base[0] + ux * t * length + vx * w, base[1] + uy * t * length + vy * w))
    return [pp(x, y) for x, y in pts]


pr.line(pp(lx0, ly0), pp(lx0, ly0 + 2.2), 0.35 * ppm_p, GREEN)                    # stem
pr.poly(leaf((lx0, ly0 + 1.6), 3.4, 1.7, -38), GREEN)                              # left leaf
pr.poly(leaf((lx0, ly0 + 2.1), 4.0, 1.9, 30), GREEN)                               # right leaf
pr.text(pp(2.4, L.INDEX_Y + 11.6), 'NATUREZA', 2.9 * ppm_p, INK, face='Candarab.ttf', tracking=0.16)
pr.text(pp(2.4, L.INDEX_Y + 7.9), 'LAWN', 1.7 * ppm_p, GREEN, face='Candara.ttf', tracking=0.55)

# capsule floor: meridian lines, orienting arrow, declination scale (all within CAPSULE_R)
ppm_f = (L.PRINT_FLOOR[2] - L.PRINT_FLOOR[0]) / (2 * L.CAPSULE_R)
fp = L.floor_mm_to_px
R = L.CAPSULE_R - 0.3
pr.rect(L.PRINT_FLOOR, (225, 230, 232), opa=28, rough=15)
for xm in (-12, -8, -4, 4, 8, 12):
    yy = math.sqrt(max(0.0, R * R - xm * xm))
    col = RED if abs(xm) == 4 else INK
    pr.line(fp(xm, -yy), fp(xm, yy), 0.22 * ppm_f, col)
# orienting arrow ("shed"): outline, open, needle sits inside it
sh = 3.0
arrow = [(-sh, -7.0), (-sh, 8.0), (-5.6, 8.0), (0, 14.8), (5.6, 8.0), (sh, 8.0), (sh, -7.0)]
pr.poly([fp(x, y) for x, y in arrow], None, outline=RED, w=0.55 * ppm_f)
for xm in (-3.2, 3.2):
    pr.dot(fp(xm * 1.15, 12.6), 0.65 * ppm_f, (215, 235, 200), em=LUMI)
# declination scale around south, +-30 deg in 2 deg steps
for d in range(-30, 31, 2):
    a = math.radians(180 + d)
    ln = 1.2 if d % 10 == 0 else 0.7
    r0 = R - 0.2
    p0 = fp(math.sin(a) * r0, math.cos(a) * r0)
    p1 = fp(math.sin(a) * (r0 - ln), math.cos(a) * (r0 - ln))
    pr.line(p0, p1, (0.22 if d % 10 == 0 else 0.15) * ppm_f, INK)
for d, t in ((-20, 'E'), (20, 'W')):          # seen from above, S at the bottom
    a = math.radians(180 + d)
    pr.text(fp(math.sin(a) * (R - 2.6), math.cos(a) * (R - 2.6)), t, 1.2 * ppm_f, INK, rot=-(180 + d))
# outside the capsule circle: fully clear
mask = Image.new('L', (N, N), 0)
cxf, cyf = fp(0, 0)
mask_draw = ImageDraw.Draw(mask)
mask_draw.rectangle([v * SS for v in L.PRINT_FLOOR], fill=255)
mask_draw.ellipse([(cxf - R * ppm_f) * SS, (cyf - R * ppm_f) * SS, (cxf + R * ppm_f) * SS, (cyf + R * ppm_f) * SS], fill=0)
pr.opa.paste(CLEAR_A, mask=mask)

pr.rect(L.SW_CLEAR, (235, 238, 240), opa=CLEAR_A, rough=10)
pr.rect(L.SW_LID, (240, 242, 244), opa=12, rough=5)
print_rgb, print_opa = pr.save('Natureza_Print', with_opacity=True)

# ---------------------------------------------------------------- flat top-view preview (housing at rest)
scale = 12                                                     # px per mm
W, H = int(L.PLATE_W * scale) + 40, int(L.PLATE_L * scale) + 40
prev = Image.new('RGB', (W, H), (205, 196, 160))                 # map-paper background
pd = ImageDraw.Draw(prev)
for gx in range(0, W, 60):                                       # fake grid so transparency shows
    pd.line([(gx, 0), (gx, H)], fill=(150, 140, 110), width=1)
for gy in range(0, H, 60):
    pd.line([(0, gy), (W, gy)], fill=(150, 140, 110), width=1)


def blit(src_rgb, src_a, box_px, dst_xy, size):
    tile = src_rgb.crop(box_px).resize(size, Image.LANCZOS)
    a = src_a.crop(box_px).resize(size, Image.LANCZOS) if src_a else None
    prev.paste(tile, dst_xy, a)


ox, oy = 20, 20                                                  # plate rear-left at bottom
blit(print_rgb, print_opa, L.PRINT_PLATE, (ox, oy), (int(L.PLATE_W * scale), int(L.PLATE_L * scale)))
ccx, ccy = ox + hw * scale, oy + (L.PLATE_FRONT - 0) * scale    # capsule centre in preview px
rb = L.BODY_BEZEL_HALF
bez = body_rgb.crop(L.BODY_BEZEL).resize((int(2 * rb * scale),) * 2, Image.LANCZOS)
m = Image.new('L', bez.size, 0)
ImageDraw.Draw(m).ellipse([0, 0, bez.size[0] - 1, bez.size[1] - 1], fill=255)
ImageDraw.Draw(m).ellipse([(rb - L.BEZEL_R_IN) * scale, (rb - L.BEZEL_R_IN) * scale,
                           (rb + L.BEZEL_R_IN) * scale, (rb + L.BEZEL_R_IN) * scale], fill=0)
prev.paste(bez, (int(ccx - rb * scale), int(ccy - rb * scale)), m)
cr = L.CAPSULE_R
fl = print_rgb.crop(L.PRINT_FLOOR).resize((int(2 * cr * scale),) * 2, Image.LANCZOS)
fa = print_opa.crop(L.PRINT_FLOOR).resize(fl.size, Image.LANCZOS)
fm = Image.new('L', fl.size, 0)
ImageDraw.Draw(fm).ellipse([0, 0, fl.size[0] - 1, fl.size[1] - 1], fill=255)
from PIL import ImageChops
prev.paste(fl, (int(ccx - cr * scale), int(ccy - cr * scale)), ImageChops.multiply(fa, fm))
# needle pointing north = forward (housing at 0 and compass facing north)
nl, nw = L.NEEDLE_LEN / 2 * scale, L.NEEDLE_W / 2 * scale
pd.polygon([(ccx - nw, ccy), (ccx, ccy - nl), (ccx + nw, ccy)], fill=RED)
pd.polygon([(ccx - nw, ccy), (ccx, ccy + nl), (ccx + nw, ccy)], fill=WHITE, outline=(120, 120, 120))
pd.ellipse([ccx - 10, ccy - 10, ccx + 10, ccy + 10], fill=(70, 70, 70))
prev.save(os.path.join(OUT, 'preview_top.png'))
print('textures written to', OUT)
