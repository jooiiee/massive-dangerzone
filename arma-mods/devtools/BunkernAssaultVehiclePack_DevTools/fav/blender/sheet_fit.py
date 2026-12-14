"""python -I sheet_fit.py <dir> <out.png> <cols> name1 name2 ... -> labelled sheet, tiles keep aspect (trimmed white borders)"""
import sys, os
from PIL import Image, ImageDraw, ImageChops
d, out, cols, names = sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4:]
W, H = 700, 480
def trim(im):
    bg = Image.new('RGB', im.size, (255, 255, 255))
    bb = ImageChops.difference(im, bg).getbbox()
    return im.crop((max(bb[0]-20,0), max(bb[1]-20,0), min(bb[2]+20,im.width), min(bb[3]+20,im.height))) if bb else im
rows = (len(names) + cols - 1) // cols
sheet = Image.new('RGB', (W * cols, H * rows), (255, 255, 255))
dr = ImageDraw.Draw(sheet)
for i, n in enumerate(names):
    im = trim(Image.open(os.path.join(d, n + '.png')).convert('RGB'))
    im.thumbnail((W - 10, H - 30))
    x, y = (i % cols) * W, (i // cols) * H
    sheet.paste(im, (x + (W - im.width) // 2, y + 25 + (H - 30 - im.height) // 2))
    dr.text((x + 8, y + 6), n, fill=(0, 0, 0))
    dr.rectangle([x, y, x + W - 1, y + H - 1], outline=(200, 200, 200))
sheet.save(out)
