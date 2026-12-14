# Draws a labelled metre grid (0.25 m minor, 1 m labelled) over render_grid.py images.
# python -I grid_overlay.py <outdir> <tag>
import sys, os, json
from PIL import Image, ImageDraw
outdir, tag = sys.argv[1], sys.argv[2]
info = json.load(open(os.path.join(outdir, f"{tag}_views.json")))
AX = "xyz"
for name, v in info.items():
    path = os.path.join(outdir, f"{tag}_{name}.png")
    im = Image.open(path).convert("RGB"); d = ImageDraw.Draw(im)
    W, H, s = v["W"], v["H"], v["scale"]
    c = v["ctr3"]; r = v["right"]; u = v["up"]
    ri = max(range(3), key=lambda i: abs(r[i])); ui = max(range(3), key=lambda i: abs(u[i]))
    rs = 1 if r[ri] > 0 else -1; us = 1 if u[ui] > 0 else -1
    def px(val):  # world coord along right axis -> pixel x
        return W / 2 + (val - c[ri]) * rs / s * W
    def py(val):
        return H / 2 - (val - c[ui]) * us / s * W
    for k in range(-40, 41):
        val = k * 0.25
        x = px(val); y = py(val)
        major = k % 4 == 0
        col = (255, 60, 60) if major else (90, 90, 140)
        if 0 <= x < W:
            d.line([(x, 0), (x, H)], fill=col, width=1)
            if major: d.text((x + 2, 2), f"{AX[ri]}={val:g}", fill=(255, 255, 0))
        if 0 <= y < H:
            d.line([(0, y), (W, y)], fill=col, width=1)
            if major: d.text((2, y + 2), f"{AX[ui]}={val:g}", fill=(255, 255, 0))
    d.text((W - 220, H - 20), f"{name}: right={'+' if rs>0 else '-'}{AX[ri]} up={'+' if us>0 else '-'}{AX[ui]}", fill=(0, 255, 0))
    im.save(os.path.join(outdir, f"{tag}_{name}_grid.png"))
