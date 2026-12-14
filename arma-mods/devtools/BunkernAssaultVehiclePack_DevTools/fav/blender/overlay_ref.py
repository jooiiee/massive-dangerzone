"""Overlay the exact-scale side render on reference photo 17 (left vehicle, telephoto ~ orthographic).

Photo 17 calibration (original pixels): 193 px/m, front axle at x=337, ground at y=995.
Render 'overlay_side_193.png': 1000x600, camera centre Y=-0.05 m, Z=1.10 m, screen right = -Y.
usage: python -I overlay_ref.py <refs/17.jpg> <renders dir>
"""
import sys, os
from PIL import Image, ImageChops, ImageOps

ref_path, rdir = sys.argv[1], sys.argv[2]
S, FAX, GY = 193.0, 337, 995
YC, ZC, W, H = -0.05, 1.10, 1000, 600
dx = round(W / 2 + (YC - 1.35) * S - FAX)      # render u = photo x + dx
dy = round(H / 2 + ZC * S - GY)                # render v = photo y + dy

ref = Image.open(ref_path).convert('RGB')
crop = ref.crop((-dx, -dy, -dx + W, -dy + H))  # photo region covering the render
ren = Image.open(os.path.join(rdir, 'overlay_side_193.png')).convert('RGB')

# model drawn in red over the greyed photo
mask = ImageOps.invert(ren.convert('L')).point(lambda v: 255 if v > 40 else 0)
grey = ImageOps.grayscale(crop).convert('RGB')
red = Image.new('RGB', (W, H), (230, 30, 30))
over = Image.composite(Image.blend(grey, red, 0.55), grey, mask)
both = Image.new('RGB', (W, H * 2), 'white')
both.paste(over, (0, 0)); both.paste(Image.blend(crop, ren, 0.5), (0, H))
both.save(os.path.join(rdir, 'overlay_photo17.png'))
print('overlay written, offset', dx, dy)
