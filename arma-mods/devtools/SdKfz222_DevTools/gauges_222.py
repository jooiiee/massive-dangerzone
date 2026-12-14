"""Draw the Sd.Kfz. 222 instrument panel face (speedometer, oil pressure, water temperature, 3 switches).

usage: python -I gauges_222.py <addon>/Assets/Vehicles/Wheeled/SdKfz222/Data
Writes SK222_Dash_BCR.png (1024x512, RGB + roughness in A). The panel quad is 0.32 x 0.12 m, so circles are drawn
squashed vertically (x0.75) to look round on it.
"""
import math, os, sys
from PIL import Image, ImageDraw, ImageFont

DST = sys.argv[1]
W, H = 1024, 512
SY = (0.12 / 0.32) / (H / W)          # vertical scale so circles stay round on the 0.32 x 0.12 m quad
im = Image.new('RGB', (W, H), (34, 33, 30))
rough = Image.new('L', (W, H), 150)
d = ImageDraw.Draw(im); dr = ImageDraw.Draw(rough)
try:
    font = ImageFont.truetype('arialbd.ttf', 34); small = ImageFont.truetype('arial.ttf', 26)
except OSError:
    font = small = ImageFont.load_default()


def ell(cx, cy, r):
    return (cx - r, cy - r * SY, cx + r, cy + r * SY)


def gauge(cx, cy, r, lo, hi, step, label, needle_frac):
    d.ellipse(ell(cx, cy, r + 14), fill=(70, 66, 58))          # bezel
    d.ellipse(ell(cx, cy, r), fill=(12, 12, 11))
    dr.ellipse(ell(cx, cy, r), fill=40)                        # glossy glass
    a0, a1 = math.radians(225), math.radians(-45)
    n = int(round((hi - lo) / step))
    for i in range(n + 1):
        a = a0 + (a1 - a0) * i / n
        for j in range(5 if i < n else 1):
            aa = a + (a1 - a0) / n * j / 5
            r0 = r * (0.78 if j == 0 else 0.86)
            p0 = (cx + r0 * math.cos(aa), cy - r0 * math.sin(aa) * SY)
            p1 = (cx + r * 0.94 * math.cos(aa), cy - r * 0.94 * math.sin(aa) * SY)
            d.line([p0, p1], fill=(225, 215, 185), width=5 if j == 0 else 2)
        tx, ty = cx + r * 0.6 * math.cos(a), cy - r * 0.6 * math.sin(a) * SY
        d.text((tx, ty), str(lo + step * i), fill=(225, 215, 185), font=small, anchor='mm')
    d.text((cx, cy + r * 0.32 * SY), label, fill=(225, 215, 185), font=small, anchor='mm')
    a = a0 + (a1 - a0) * needle_frac
    d.line([(cx, cy), (cx + r * 0.88 * math.cos(a), cy - r * 0.88 * math.sin(a) * SY)], fill=(235, 235, 225), width=7)
    d.ellipse(ell(cx, cy, 14), fill=(60, 60, 55))


gauge(215, 250, 160, 0, 100, 20, 'km/h', 0.0)
gauge(540, 250, 108, 0, 5, 1, 'Öl', 0.0)
gauge(810, 250, 108, 40, 120, 40, '°C', 0.0)
for i, x in enumerate((930, 970, 1005)):
    d.ellipse(ell(x, 455, 16), fill=(15, 15, 14)); d.rectangle((x - 4, 455 - 30 * SY, x + 4, 455), fill=(170, 160, 140))
d.text((40, 30), 'Sd.Kfz. 222', fill=(160, 150, 125), font=font)
r, g, b = im.split()
os.makedirs(DST, exist_ok=True)
Image.merge('RGBA', (r, g, b, rough)).save(os.path.join(DST, 'SK222_Dash_BCR.png'))
print('wrote SK222_Dash_BCR.png')
