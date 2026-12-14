"""Repaint the Jackal's desert-tan paint in a _BCR texture (the paint is baked into the Sketchfab albedo; a material
Color does not tint a BCRMap - FAV lesson).

usage: python -I recolor.py <in_BCR.png> <out_BCR.png> <r> <g> <b> [preview.jpg]

Paint pixels = hue 20..60 deg, saturation 0.15..0.6 (excludes the saturated amber/red lamp lenses), value > 0.12
(excludes black seats/tyres). Each paint pixel becomes target * (its luminance / the paint's median luminance), so the
baked shading, dirt and wear stay; the mask edge is softened 1 px. Alpha (roughness) is kept.
"""
import sys
import numpy as np
from PIL import Image, ImageFilter

src, dst = sys.argv[1], sys.argv[2]
target = np.array([float(sys.argv[3]), float(sys.argv[4]), float(sys.argv[5])], dtype=np.float32)
preview = sys.argv[6] if len(sys.argv) > 6 else None

im = Image.open(src)
alpha = im.getchannel('A') if im.mode == 'RGBA' else None
rgb = np.asarray(im.convert('RGB')).astype(np.float32)
hsv = np.asarray(im.convert('RGB').convert('HSV')).astype(np.float32)
h, s, v = hsv[..., 0] * 360 / 255, hsv[..., 1] / 255, hsv[..., 2] / 255
paint = (h > 20) & (h < 60) & (s > 0.15) & (s < 0.6) & (v > 0.12)
lum = rgb @ np.array([0.2126, 0.7152, 0.0722], dtype=np.float32)
ref = float(np.median(lum[paint]))
new = np.clip(target[None, None, :] * (lum / ref)[..., None], 0, 255)
mask = Image.fromarray((paint * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1))
w = (np.asarray(mask).astype(np.float32) / 255)[..., None]
out = (rgb * (1 - w) + new * w).round().astype(np.uint8)
res = Image.fromarray(out, 'RGB')
if alpha is not None:
    res.putalpha(alpha)
res.save(dst)
print('recoloured %s -> %s (paint %.0f%%, reference luminance %.1f)' % (src, dst, paint.mean() * 100, ref))
if preview:
    p = res.convert('RGB')
    p.thumbnail((700, 700))
    p.save(preview, quality=85)
