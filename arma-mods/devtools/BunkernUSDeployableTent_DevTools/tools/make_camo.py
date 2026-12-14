"""Turn the user's brushstroke camo picture (3 flat colours, not tileable) into a seamless _BCR texture.

usage: python -I make_camo.py <source image> <out _BCR.png> [--size 2048] [--preview <png>]

How: classify every pixel to the nearest of the 3 palette colours, then make the label map tileable in two
separable passes (X, then Y). Each pass crops OVERLAP of the width and morphs the cropped strip beyond the right
edge into the left edge: out(x) = src(x + T) at x = 0 fading to src(x) at x = OVERLAP, so out(T-1) = src(T-1) meets
out(0) = src(T) when tiled and nothing is duplicated. The fade blends the signed distance fields of the colour
classes and takes the class with the largest field, so shapes morph with crisp edges (no ghosting).
Work at 2x and box-downsample for antialiasing.
Alpha = roughness (fabric, like vanilla T_CamoFIA_01_BCR, ~235).
"""
import sys
import numpy as np
from PIL import Image
from scipy import ndimage

PALETTE = np.array([(34, 71, 24), (120, 34, 33), (144, 120, 85)], dtype=np.float32)  # green, red, tan
ROUGHNESS = 235
CLAMP = 120.0      # px at work scale; distances beyond this do not matter
PAD = 256          # padding for the distance transforms
OVERLAP = 0.2      # fraction of the source width/height morphed into the opposite edge


def classify(rgb):
    d = ((rgb[:, :, None, :] - PALETTE[None, None]) ** 2).sum(-1)
    return d.argmin(-1).astype(np.int8)


def sdf_fields(labels, wrap_rows):
    """Signed distance (+ inside) per class. Rows that are already seamless are padded by wrapping."""
    padded = np.pad(labels, ((PAD, PAD), (0, 0)), mode='wrap' if wrap_rows else 'reflect')
    padded = np.pad(padded, ((0, 0), (PAD, PAD)), mode='reflect')
    out = []
    for c in range(len(PALETTE)):
        m = padded == c
        f = ndimage.distance_transform_edt(m) - ndimage.distance_transform_edt(~m)
        out.append(np.clip(f, -CLAMP, CLAMP)[PAD:-PAD, PAD:-PAD].astype(np.float32))
    return np.stack(out)


def pass_x(labels, target, wrap_rows):
    """Make the columns tileable with width `target` (< current width)."""
    f = sdf_fields(labels, wrap_rows)
    o = labels.shape[1] - target
    t = (np.arange(o) + 0.5) / o
    a = (t * t * (3 - 2 * t))[None, None, :]
    out = labels[:, :target].copy()
    out[:, :o] = ((1 - a) * f[:, :, target:target + o] + a * f[:, :, :o]).argmax(0)
    return out


def main():
    src, dst = sys.argv[1], sys.argv[2]
    size = int(sys.argv[sys.argv.index('--size') + 1]) if '--size' in sys.argv else 2048
    work = size * 2
    big = int(round(work / (1 - OVERLAP)))
    im = Image.open(src).convert('RGB').resize((big, big), Image.LANCZOS)
    labels = classify(np.asarray(im, dtype=np.float32))
    labels = pass_x(labels, work, False)                        # seamless in X
    labels = pass_x(labels.T.copy(), work, True).T.copy()      # seamless in Y (rows of the transpose = X, already seamless)

    rgb = PALETTE[labels]
    rgb = rgb.reshape(size, 2, size, 2, 3).mean((1, 3))   # 2x2 box = periodic-safe antialias
    out = np.dstack([rgb, np.full((size, size, 1), ROUGHNESS, np.float32)])
    Image.fromarray(np.clip(out + 0.5, 0, 255).astype(np.uint8), 'RGBA').save(dst)
    print('wrote', dst, out.shape, 'mean colour', rgb.reshape(-1, 3).mean(0).round(1))

    if '--preview' in sys.argv:
        prev = sys.argv[sys.argv.index('--preview') + 1]
        tile = Image.fromarray(np.clip(rgb + 0.5, 0, 255).astype(np.uint8)).resize((size // 2, size // 2), Image.LANCZOS)
        p = Image.new('RGB', (size, size))
        for x in (0, size // 2):
            for y in (0, size // 2):
                p.paste(tile, (x, y))
        p.save(prev)
        print('preview (2x2 tiles)', prev)


if __name__ == '__main__':
    main()
