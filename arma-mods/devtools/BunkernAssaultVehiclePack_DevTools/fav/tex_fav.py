"""fal (Trellis 2) textures -> one Enfusion BCR atlas for all textured fal parts.

usage: python -I tex_fav.py <work/tex> <addon>/Assets/Vehicles/Wheeled/ChenowthFAV/Data
  <part>_base.png (glTF base colour) + <part>_orm.png (glTF metallicRoughness: G = roughness), 1024 each
  -> FAV_Props_BCR.png 4096x2048 (RGB base colour, A roughness), slots in prep_fav.py ATLAS order:
     row 0: engine, jerrycan, bag, radio   row 1: ammocans, extinguisher
"""
import os, sys
from PIL import Image

SRC, DST = sys.argv[1], sys.argv[2]
ATLAS = ['engine', 'jerrycan', 'bag', 'radio', 'ammocans', 'extinguisher']
T = 1024
os.makedirs(DST, exist_ok=True)
out = Image.new('RGBA', (4 * T, 2 * T), (60, 60, 55, 200))
for i, part in enumerate(ATLAS):
    base = Image.open(os.path.join(SRC, part + '_base.png')).convert('RGB').resize((T, T), Image.LANCZOS)
    rough = Image.open(os.path.join(SRC, part + '_orm.png')).convert('RGB').resize((T, T), Image.LANCZOS).split()[1]
    out.paste(Image.merge('RGBA', (*base.split(), rough)), ((i % 4) * T, (i // 4) * T))
out.save(os.path.join(DST, 'FAV_Props_BCR.png'))
print('wrote FAV_Props_BCR.png', out.size)
