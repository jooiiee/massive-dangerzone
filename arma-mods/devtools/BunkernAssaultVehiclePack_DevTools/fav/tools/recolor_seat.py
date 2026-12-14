"""D13: recolour the downloaded Bride seat texture (red fabric/shell) to BLACK, keeping the shading, and write it as a
BCR texture (roughness in alpha) for the addon.

Red pixels (R clearly above G and B) become a dark neutral grey whose brightness follows the red channel (so folds,
stitching and the logo stay readable); the black panels and grey metal parts are left as they are.

usage: python -I recolor_seat.py <in.png> <out_BCR.png> [preview.jpg]
"""
import sys
import numpy as np
from PIL import Image

src, dst = sys.argv[1], sys.argv[2]
prev = sys.argv[3] if len(sys.argv) > 3 else None
im = np.asarray(Image.open(src).convert('RGB')).astype(np.float32)
r, g, b = im[..., 0], im[..., 1], im[..., 2]
red = (r > 6) & (r > 1.35 * g) & (r > 1.35 * b)          # incl. the very dark reds in the shadows
# how "red" a pixel is (0..1), for a soft edge at the borders of the red areas
w = np.clip((r - np.maximum(g, b)) / np.maximum(r, 1) * 2.0, 0, 1) * red
grey = 0.06 * 255 + r * 0.16                      # red 200 -> ~47 (dark grey-black), keeps the folds
out = im.copy()
for c in range(3):
    out[..., c] = im[..., c] * (1 - w) + grey * w
rough = np.where(red, 0.78, 0.55) * 255           # fabric matt, metal/plastic a bit shinier
bcr = np.dstack([np.clip(out, 0, 255), rough]).astype(np.uint8)
Image.fromarray(bcr, 'RGBA').save(dst)
print('red pixels %.1f %%' % (100.0 * red.mean()), '->', dst)
if prev:
    Image.fromarray(np.clip(out, 0, 255).astype(np.uint8)).resize((1024, 1024)).save(prev, quality=88)
