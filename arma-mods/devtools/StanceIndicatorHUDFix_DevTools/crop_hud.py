"""Copy the SIHF test shots to screenshots/ (PNG, full 1600x900) and cut 3x close-ups of the stance panel.
usage: python crop_hud.py   (run from anywhere; paths are relative to this file)"""
import glob, os
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__))
out = os.path.join(here, 'screenshots')
os.makedirs(out, exist_ok=True)
for bmp in sorted(glob.glob(os.path.join(here, 'testprofile', 'profile', 'SIHF_*.bmp'))):
    name = os.path.splitext(os.path.basename(bmp))[0]
    im = Image.open(bmp).convert('RGB')
    im.save(os.path.join(out, name + '_full.png'))
    w, h = im.size
    # panel: right edge 16 px in, ~220 px (UI scale h/1080) up from the bottom
    box = (w - 220, h - 300, w, h - 160)
    crop = im.crop(box)
    crop.resize((crop.width * 3, crop.height * 3), Image.LANCZOS).save(os.path.join(out, name + '_panel_x3.png'))
    print(name, im.size, '->', box)
