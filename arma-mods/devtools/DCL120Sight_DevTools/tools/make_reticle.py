"""DCL-120 reticle opacity map: 3 MOA dot inside a 40 MOA circle (OpticsPlanet spec), white on black.

usage: python -I make_reticle.py <out.png> [size]
The circle (centre line) spans PORTION of the texture width; the prefab sets
ReticleDefaultAngularSize = 40 MOA in degrees and ReticleDefaultTexturePortion = PORTION.
"""
import sys
from PIL import Image, ImageDraw

out = sys.argv[1]
size = int(sys.argv[2]) if len(sys.argv) > 2 else 512
PORTION = 0.5
CIRCLE_MOA, DOT_MOA, LINE_MOA = 40.0, 3.0, 1.5
SS = 4                                   # supersampling for smooth edges

px_per_moa = size * PORTION / CIRCLE_MOA
big = size * SS
img = Image.new('L', (big, big), 0)
d = ImageDraw.Draw(img)
c = big / 2
r = CIRCLE_MOA / 2 * px_per_moa * SS
w = LINE_MOA * px_per_moa * SS
d.ellipse((c - r - w / 2, c - r - w / 2, c + r + w / 2, c + r + w / 2), fill=255)
d.ellipse((c - r + w / 2, c - r + w / 2, c + r - w / 2, c + r - w / 2), fill=0)
rd = DOT_MOA / 2 * px_per_moa * SS
d.ellipse((c - rd, c - rd, c + rd, c + rd), fill=255)
img = img.resize((size, size), Image.LANCZOS)
img.save(out)
print('reticle', out, size, 'px/MOA %.2f' % px_per_moa, 'angular size deg %.4f' % (CIRCLE_MOA / 60), 'portion', PORTION)
