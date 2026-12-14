"""Convert the Mayess Jackal PBR textures to Enfusion maps.

usage: python -I tex_jackal.py <source textures dir> <addon>/Assets/Vehicles/Wheeled/Jackal/Data [size]

  <Mat>_BCR.png : base colour RGB + roughness in A          (MatPBRBasic BCRMap)
  <Mat>_NMO.png : normal X/Y in R/G (DirectX: green flipped from the OpenGL source),
                  metalness in B, ambient occlusion in A    (MatPBRBasic NMOMap)
Source sets (Substance export, Cyrillic names): 'Материал' -> Jackal_A, 'Материал.001' -> Jackal_B.
The source normal maps are OpenGL style (checked with the curl test: |dNx/dy + dNy/dx| is the smaller one).
"""
import os, sys
from PIL import Image, ImageOps

SRC, DST = sys.argv[1], sys.argv[2]
SIZE = int(sys.argv[3]) if len(sys.argv) > 3 else 4096
SETS = {'Материал': 'Jackal_A', 'Материал.001': 'Jackal_B'}
os.makedirs(DST, exist_ok=True)


def load(name, mode):
    for ext in ('.jpeg', '.jpg', '.png'):
        p = os.path.join(SRC, name + ext)
        if os.path.exists(p):
            im = Image.open(p).convert(mode)
            if im.size != (SIZE, SIZE):
                im = im.resize((SIZE, SIZE), Image.LANCZOS)
            return im
    raise FileNotFoundError(name)


for src, dst in SETS.items():
    albedo = load(src + '_albedo', 'RGB')
    rough = load(src + '_roughness', 'L')
    r, g, b = albedo.split()
    Image.merge('RGBA', (r, g, b, rough)).save(os.path.join(DST, dst + '_BCR.png'))

    normal = load(src + '_normal', 'RGB')
    nr, ng, _ = normal.split()
    ng = ImageOps.invert(ng)  # OpenGL -> DirectX
    metal = load(src + '_metallic', 'L')
    ao = load(src + '_AO', 'L')
    Image.merge('RGBA', (nr, ng, metal, ao)).save(os.path.join(DST, dst + '_NMO.png'))
    print('wrote', dst, SIZE)
