"""Compass card texture for the Jackal dash compass (Jackal_Compass_BCR.png, alpha = roughness).
Copied from SuperTucano_DevTools/blender/make_compass_texture.py (our A-29 mod) - same card, own file and GUID.
Card: black disc, ticks every 5/10/30 deg, N E S W and 3 6 12 15 21 24 30 33; white block in the top
right corner (UV source for the fixed lubber mark).  usage: python make_compass_texture.py <Data dir>"""
import sys, os, math
from PIL import Image, ImageDraw, ImageFont
S = 512
im = Image.new('RGBA', (S, S), (10, 10, 10, 255))
d = ImageDraw.Draw(im)
c = S / 2
R = S / 2 - 4
d.ellipse((c - R, c - R, c + R, c + R), fill=(18, 18, 18, 255), outline=(200, 200, 200, 255), width=3)
try:
    font = ImageFont.truetype('arialbd.ttf', 54)
    small = ImageFont.truetype('arialbd.ttf', 40)
except OSError:
    font = small = ImageFont.load_default()
for deg in range(0, 360, 5):
    a = math.radians(deg)                       # 0 = up (north), clockwise
    ln = 46 if deg % 30 == 0 else (30 if deg % 10 == 0 else 18)
    x0, y0 = c + math.sin(a) * (R - 6), c - math.cos(a) * (R - 6)
    x1, y1 = c + math.sin(a) * (R - 6 - ln), c - math.cos(a) * (R - 6 - ln)
    d.line((x0, y0, x1, y1), fill=(235, 235, 235, 255), width=5 if deg % 30 == 0 else 3)
labels = {0: 'N', 90: 'E', 180: 'S', 270: 'W', 30: '3', 60: '6', 120: '12', 150: '15', 210: '21', 240: '24', 300: '30', 330: '33'}
for deg, txt in labels.items():
    a = math.radians(deg)
    r = R - 100
    x, y = c + math.sin(a) * r, c - math.cos(a) * r
    f = font if len(txt) == 1 and txt in 'NESW' else small
    col = (255, 200, 40, 255) if txt == 'N' else (235, 235, 235, 255)
    tw, th = d.textbbox((0, 0), txt, font=f)[2:]
    # letters stand upright relative to the card (rotated with their bearing)
    t = Image.new('RGBA', (tw + 8, th + 8), (0, 0, 0, 0))
    ImageDraw.Draw(t).text((4, 0), txt, font=f, fill=col)
    t = t.rotate(-deg, expand=True, resample=Image.BICUBIC)
    im.alpha_composite(t, (int(x - t.width / 2), int(y - t.height / 2)))
d.rectangle((S - 24, 0, S - 1, 23), fill=(255, 255, 255, 255))     # lubber mark colour
im.putalpha(180)                                                        # roughness
im.save(os.path.join(sys.argv[1], 'Jackal_Compass_BCR.png'))
print('compass texture written')
