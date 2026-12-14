"""Radial blur-disc textures for the A-29 propeller (u = radius / tip radius, v unused).
usage: python make_blur_textures.py <Data dir>   -> A29_PropBlur_BCR.png (colour + roughness), A29_PropBlur_A.png (opacity)"""
import sys, os
from PIL import Image
out = sys.argv[1]
W, H = 256, 16
LAYERS = 4                      # the disc is drawn as LAYERS stacked copies that switch on one by one (fade-in)
def LAYER(a):
    """Opacity of one layer so that LAYERS layers together give a."""
    return 1 - (1 - a) ** (1.0 / LAYERS)
bcr = Image.new('RGBA', (W, H)); opa = Image.new('L', (W, H))
for x in range(W):
    r = (x + 0.5) / W
    if r < 0.2:                     # spinner: no disc
        col, a = (40, 40, 40), 0.0
    elif r < 0.84:                  # blades: faint, growing toward the tips (they cover more of the circle)
        t = (r - 0.2) / 0.64
        col, a = (45, 45, 45), 0.03 + 0.07 * t
    elif r < 0.91:                  # white tip stripe
        col, a = (225, 225, 225), 0.16
    elif r < 0.985:                 # red tip
        col, a = (200, 40, 35), 0.20
    else:                           # soft outer edge
        col, a = (200, 40, 35), 0.06
    for y in range(H):
        bcr.putpixel((x, y), col + (230,))      # alpha channel of _BCR = roughness
        opa.putpixel((x, y), int(round(LAYER(a) * 255)))
bcr.save(os.path.join(out, 'A29_PropBlur_BCR.png')); opa.save(os.path.join(out, 'A29_PropBlur_A.png'))
print('blur textures written')
