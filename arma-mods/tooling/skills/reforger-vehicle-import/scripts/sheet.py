# python sheet.py <dir> <out.png> name1 name2 ...  -> 2-column labelled contact sheet (half-size tiles)
import sys, os
from PIL import Image, ImageDraw
d, out, names = sys.argv[1], sys.argv[2], sys.argv[3:]
ims = [(n, Image.open(os.path.join(d, n + ".png")).convert("RGB")) for n in names]
w, h = 600, 400
cols = 2
rows = (len(ims) + cols - 1) // cols
sheet = Image.new("RGB", (w * cols, h * rows), (30, 30, 30))
for i, (n, im) in enumerate(ims):
    im = im.resize((w, h))
    ImageDraw.Draw(im).text((8, 6), n, fill=(255, 255, 0))
    sheet.paste(im, ((i % cols) * w, (i // cols) * h))
sheet.save(out)
