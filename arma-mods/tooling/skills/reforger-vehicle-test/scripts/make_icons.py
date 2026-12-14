"""Turn icon-photo screenshots (PFX_IconPhoto / -<flag>photo) into review images and GM icon candidates.

usage: python -I make_icons.py <ModId>_DevTools [profile_dir]
  in : <profile_dir>/profile/<PFX>_<n>_icon_<name>_<dist>m.bmp   (game screenshots, 1600x900)
       profile_dir defaults to <DevTools>/testprofile
  out: <DevTools>/icons/16x9/<name>_<dist>m.jpg   full frame (16:9)
       <DevTools>/icons/1x1/<name>_<dist>m.png    centre square, 800x800 (GM spawn icon candidates)
       <DevTools>/icons/contact_sheet.jpg         all 1:1 images with labels
Move older pictures away first (e.g. <DevTools>/old_pictures/<date>/) so sets do not mix.
"""
import glob, os, re, sys
from PIL import Image, ImageDraw

DEV = os.path.abspath(sys.argv[1])
PROFILE = os.path.abspath(sys.argv[2]) if len(sys.argv) > 2 else os.path.join(DEV, 'testprofile')
SRC = os.path.join(PROFILE, 'profile')
OUT = os.path.join(DEV, 'icons')
os.makedirs(os.path.join(OUT, '16x9'), exist_ok=True)
os.makedirs(os.path.join(OUT, '1x1'), exist_ok=True)

done = []
for path in sorted(glob.glob(os.path.join(SRC, '*_icon_*.bmp')), key=os.path.getmtime):
    m = re.match(r'[A-Za-z0-9]+_\d+_icon_(.+)\.bmp$', os.path.basename(path))
    if not m:
        continue
    name = m.group(1)
    im = Image.open(path).convert('RGB')
    im.save(os.path.join(OUT, '16x9', name + '.jpg'), quality=92)
    w, h = im.size
    side = min(w, h)
    sq = im.crop(((w - side) // 2, (h - side) // 2, (w + side) // 2, (h + side) // 2)).resize((800, 800), Image.LANCZOS)
    sq.save(os.path.join(OUT, '1x1', name + '.png'))
    done.append((name, sq))
    print(name)

if done:
    cols = 3
    rows = (len(done) + cols - 1) // cols
    sheet = Image.new('RGB', (cols * 400, rows * 420), (30, 30, 30))
    d = ImageDraw.Draw(sheet)
    for i, (name, sq) in enumerate(done):
        x, y = (i % cols) * 400, (i // cols) * 420
        sheet.paste(sq.resize((400, 400), Image.LANCZOS), (x, y + 20))
        d.text((x + 5, y + 4), name, fill=(255, 255, 0))
    sheet.save(os.path.join(OUT, 'contact_sheet.jpg'), quality=90)
    print('sheet', os.path.join(OUT, 'contact_sheet.jpg'))
