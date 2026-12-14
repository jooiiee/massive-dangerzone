"""Attitude indicator ball texture for the A-29 standby ADI (A29_ADI_BCR.png, alpha = roughness).
Equirectangular: u = (longitude + 180) / 360 (longitude 0 = the face towards the pilot, at u 0.5),
v = (latitude + 90) / 180 (image top = +90). Sky above the horizon, ground below, white horizon line, pitch
lines every 5 deg (10 deg longer) around the front meridian; an orange block in the top-left corner is the UV
source for the fixed aircraft symbol.  usage: python make_adi_texture.py <Data dir>"""
import sys, os
from PIL import Image, ImageDraw

W, H = 1024, 512
SKY, GROUND, LINE, SYMBOL = (40, 135, 215, 150), (125, 72, 32, 150), (240, 240, 240, 120), (255, 150, 0, 120)
im = Image.new('RGBA', (W, H), SKY)
d = ImageDraw.Draw(im)
d.rectangle((0, H // 2, W, H), fill=GROUND)


def lat_y(lat):
    return (90 - lat) / 180 * H


def lon_x(lon):
    return (lon + 180) / 360 * W


d.rectangle((0, lat_y(0) - 2, W, lat_y(0) + 2), fill=LINE)            # horizon all round
for lat in range(-60, 61, 5):
    if lat == 0:
        continue
    half = 14 if lat % 10 == 0 else 7                                    # degrees of longitude either side
    y = lat_y(lat)
    d.rectangle((lon_x(-half), y - 1.5, lon_x(half), y + 1.5), fill=LINE)
    if lat % 10 == 0:                                                     # short end ticks
        for s in (-1, 1):
            x = lon_x(s * half)
            tick = 6 if lat > 0 else -6                                   # ticks point towards the horizon
            d.rectangle((x - 1.5, min(y, y + tick), x + 1.5, max(y, y + tick)), fill=LINE)
d.rectangle((0, 0, 23, 23), fill=SYMBOL)                                  # aircraft symbol colour
out = os.path.join(sys.argv[1], 'A29_ADI_BCR.png')
im.save(out)
print('adi texture written', out)
