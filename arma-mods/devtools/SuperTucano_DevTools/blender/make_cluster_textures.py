"""Instrument textures for the A-29 right-hand display (alpha = roughness):
  A29_ASI_BCR.png            airspeed dial: 0-400 km/h over 300 deg (0 at 7 o'clock, clockwise), white flap arc,
                             green normal arc, yellow caution arc, red line; white block top-left (needle UV),
                             grey block next to it (hub UV)
  A29_Annunciator_BCR.png    the annunciator lamps unlit (dim labels on dark grey), one atlas cell per lamp
  A29_AnnunciatorLit_BCR.png the same lamps lit (coloured, black text) - also the emissive map
Lamp atlas: COLS x ROWS cells of CELL_W x CELL_H px, lamp n (0-based) at column n // ROWS, row n % ROWS
(filled top to bottom, left column first) - the same layout split_parts.py uses for the lamp quads.
usage: python make_cluster_textures.py <Data dir> [cols]"""
import sys, os, math
from PIL import Image, ImageDraw, ImageFont

OUT = sys.argv[1]
COLS = int(sys.argv[2]) if len(sys.argv) > 2 else 2
ROUGH = 150
# (two-line label, one-line label, colour); left column = status, right column = warnings
LAMPS = [('FLAPS|T/O', 'FLAPS T/O', 'amber'), ('FLAPS|LDG', 'FLAPS LDG', 'amber'), ('GEAR|UP', 'GEAR UP', 'green'),
         ('GEAR|DOWN', 'GEAR DOWN', 'green'), ('AIR|BRAKE', 'AIRBRAKE', 'amber'),
         ('PARK|BRAKE', 'PARK BRAKE', 'red'), ('LOW|FUEL', 'LOW FUEL', 'amber'), ('ENGINE', 'ENGINE', 'red'),
         ('GEAR', 'GEAR', 'red'), ('STALL', 'STALL', 'red')]
ROWS = math.ceil(len(LAMPS) / COLS)
LIT = {'amber': (255, 165, 20), 'green': (70, 235, 100), 'red': (245, 45, 35)}
DIM = {'amber': (95, 70, 30), 'green': (40, 85, 45), 'red': (95, 40, 35)}


def font(size):
    try:
        return ImageFont.truetype('arialbd.ttf', size)
    except OSError:
        return ImageFont.load_default()


# ------------------------------------------------------------------ airspeed dial
S = 512
im = Image.new('RGBA', (S, S), (8, 8, 8, ROUGH))
d = ImageDraw.Draw(im)
c, R = S / 2, S / 2 - 6
d.ellipse((c - R, c - R, c + R, c + R), fill=(14, 14, 14, ROUGH), outline=(170, 170, 170, ROUGH), width=5)
VMAX, SWEEP = 400.0, 300.0


def ang(v):                                   # degrees clockwise from 12 o'clock
    return -SWEEP / 2 + v / VMAX * SWEEP


def arc(v0, v1, r, w, col):
    d.arc((c - r, c - r, c + r, c + r), ang(v0) - 90, ang(v1) - 90, fill=col + (ROUGH,), width=w)


arc(100, 230, R - 34, 7, (235, 235, 235))     # flap operating range
arc(170, 340, R - 18, 12, (40, 200, 60))       # normal operating range
arc(340, 370, R - 18, 12, (235, 200, 30))      # caution
arc(368, 372, R - 18, 22, (230, 30, 25))       # never exceed
for v in range(0, 401, 10):
    a = math.radians(ang(v))
    ln = 30 if v % 50 == 0 else 16
    w = 5 if v % 50 == 0 else 3
    x0, y0 = c + math.sin(a) * (R - 8), c - math.cos(a) * (R - 8)
    x1, y1 = c + math.sin(a) * (R - 8 - ln), c - math.cos(a) * (R - 8 - ln)
    d.line((x0, y0, x1, y1), fill=(235, 235, 235, ROUGH), width=w)
f = font(36)
for v in range(0, 401, 50):
    a = math.radians(ang(v))
    r = R - 72
    txt = str(v)
    tw, th = d.textbbox((0, 0), txt, font=f)[2:]
    d.text((c + math.sin(a) * r - tw / 2, c - math.cos(a) * r - th / 2 - 4), txt, font=f, fill=(235, 235, 235, ROUGH))
for txt, y, size in (('AIRSPEED', c + 70, 30), ('KM/H', c + 108, 30)):
    ff = font(size)
    tw, th = d.textbbox((0, 0), txt, font=ff)[2:]
    d.text((c - tw / 2, y), txt, font=ff, fill=(200, 200, 200, ROUGH))
d.rectangle((0, 0, 23, 23), fill=(245, 245, 245, ROUGH))       # needle colour
d.rectangle((24, 0, 47, 23), fill=(70, 70, 70, ROUGH))          # hub colour
im.save(os.path.join(OUT, 'A29_ASI_BCR.png'))

# ------------------------------------------------------------------ annunciator lamps (unlit / lit)
if COLS == 1:
    CELL_W, CELL_H = 512, 96
else:
    CELL_W, CELL_H = 256, 160
W, H = CELL_W * COLS, 1024
for lit, name in ((False, 'A29_Annunciator_BCR.png'), (True, 'A29_AnnunciatorLit_BCR.png')):
    im = Image.new('RGBA', (W, H), (12, 12, 12, ROUGH))
    d = ImageDraw.Draw(im)
    for n, (two, one, colour) in enumerate(LAMPS):
        x0, y0 = (n // ROWS) * CELL_W, (n % ROWS) * CELL_H
        bg, fg = (LIT[colour], (10, 10, 10)) if lit else ((28, 28, 28), DIM[colour])
        d.rectangle((x0 + 4, y0 + 4, x0 + CELL_W - 5, y0 + CELL_H - 5), fill=bg + (ROUGH,), outline=(60, 60, 60, ROUGH), width=3)
        lines = two.split('|') if COLS > 1 else [one]
        size = 54 if COLS > 1 else 60
        ff = font(size)
        heights = [d.textbbox((0, 0), ln, font=ff)[3] for ln in lines]
        total = sum(heights) + 6 * (len(lines) - 1)
        y = y0 + (CELL_H - total) / 2 - 4
        for ln, h in zip(lines, heights):
            tw = d.textbbox((0, 0), ln, font=ff)[2]
            d.text((x0 + (CELL_W - tw) / 2, y), ln, font=ff, fill=fg + (ROUGH,))
            y += h + 6
    im.save(os.path.join(OUT, name))
print('cluster textures written to', OUT, 'cols', COLS, 'rows', ROWS)
