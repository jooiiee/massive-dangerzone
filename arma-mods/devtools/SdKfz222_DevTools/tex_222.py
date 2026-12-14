"""Convert the Arbuzz747 Sd.Kfz. 222 PBR textures to Enfusion maps.

usage: python -I tex_222.py <source textures dir> <addon>/Assets/Vehicles/Wheeled/SdKfz222/Data [size]

  SK222_Body_BCR.png : base colour RGB + roughness in A          (MatPBRBasic BCRMap)
  SK222_Body_NMO.png : normal X/Y in R/G (DirectX), metalness in B, ambient occlusion in A (MatPBRBasic NMOMap)
The light-grey paint is darkened to Panzergrau (RAL 7021-like; user choice 2026-10-12, option B).
The source's green side cross is repainted as a black cross with a white border (Wehrmacht 1939-41 style).
The normal map convention is detected with the curl test (the right convention has the smaller curl).
"""
import os, sys
from PIL import Image, ImageOps, ImageFilter, ImageChops, ImageEnhance

SRC, DST = sys.argv[1], sys.argv[2]
SIZE = int(sys.argv[3]) if len(sys.argv) > 3 else 4096
BASE = '03_-_Default_'
os.makedirs(DST, exist_ok=True)


def load(name, mode):
    for ext in ('.jpg', '.jpeg', '.png'):
        p = os.path.join(SRC, BASE + name + ext)
        if os.path.exists(p):
            im = Image.open(p).convert(mode)
            if im.size != (SIZE, SIZE):
                im = im.resize((SIZE, SIZE), Image.LANCZOS)
            return im
    raise FileNotFoundError(name)


def curl(normal):
    """Mean |dNx/dy - dNy/dx| for the image as stored and with green flipped; returns (as_is, flipped)."""
    sm = normal.resize((512, 512), Image.BILINEAR)
    px = sm.load()
    a = b = 0.0
    for y in range(1, 511):
        for x in range(1, 511):
            nx = lambda xx, yy: px[xx, yy][0] / 127.5 - 1
            ny = lambda xx, yy: px[xx, yy][1] / 127.5 - 1
            dnx_dy = (nx(x, y + 1) - nx(x, y - 1)) / 2
            dny_dx = (ny(x + 1, y) - ny(x - 1, y)) / 2
            a += abs(dnx_dy - dny_dx)
            b += abs(dnx_dy + dny_dx)
    return a, b


# --- base colour + cross repaint
albedo = load('albedo', 'RGB')
r, g, b = albedo.split()
green = Image.eval(ImageChops.subtract(g, r), lambda v: 255 if v > 25 else 0)
green = ImageChops.multiply(green, Image.eval(ImageChops.subtract(g, b), lambda v: 255 if v > 25 else 0))
core = green.filter(ImageFilter.MaxFilter(3))                    # close jpeg fringes
border = core.filter(ImageFilter.MaxFilter(17))                  # ~8 px white outline at 4K
n_core = sum(1 for v in core.getdata() if v)
print('cross pixels', n_core)
lum = ImageOps.grayscale(albedo)                                 # keep the plate's grime in the paint
white = Image.merge('RGB', [Image.eval(lum, lambda v: min(255, 150 + v // 3))] * 3)
black = Image.merge('RGB', [Image.eval(lum, lambda v: 18 + v // 12)] * 3)
# Panzergrau: darken the light-grey paint (mean 100/255 -> ~42), slight blue-grey cast; grime/rust keep their contrast.
# Done before the cross is painted so its white border stays white.
albedo = ImageEnhance.Brightness(albedo).enhance(0.42)
albedo = ImageChops.multiply(albedo, Image.new('RGB', albedo.size, (235, 245, 255)))
albedo = Image.composite(white, albedo, border)
albedo = Image.composite(black, albedo, core)
rough = load('roughness', 'L')
r, g, b = albedo.split()
Image.merge('RGBA', (r, g, b, rough)).save(os.path.join(DST, 'SK222_Body_BCR.png'))

# --- normal + metal + AO
normal = load('normal', 'RGB')
c_as_is, c_flip = curl(normal)
opengl = c_flip < c_as_is      # as stored the curl is large -> green must be flipped (OpenGL source)
print('curl as stored %.1f, green flipped %.1f -> source is %s' % (c_as_is, c_flip, 'OpenGL' if opengl else 'DirectX'))
nr, ng, _ = normal.split()
if opengl:
    ng = ImageOps.invert(ng)
metal = load('metallic', 'L')
ao = load('AO', 'L')
Image.merge('RGBA', (nr, ng, metal, ao)).save(os.path.join(DST, 'SK222_Body_NMO.png'))
print('wrote SK222_Body', SIZE)
