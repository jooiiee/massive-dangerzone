"""Quick-menu / inventory-tooltip icon from the big transparent render (blender ... --icon <big.png>).

usage: python -I make_icon.py <big.png> <out Natureza_Lawn_Icon_UI.png> [<compare.png> <vanilla icon png> ...]

Vanilla compass icons (UI/Textures/QuickMenu/Icons/compass_*.edds): 95x95 RGBA (we use 96x96), the item in colour at a 3/4 view,
filling ~85-90 px. The render is trimmed to its alpha box, fitted into 88 px and centred on 95x95.
With <compare.png>: the new icon next to the given vanilla icons, 4x enlarged on a dark background.
"""
import sys
from PIL import Image

SIZE, FILL = 96, 89                 # 96: DXT import needs sides divisible by 4 (vanilla 95 is uncompressed)
big = Image.open(sys.argv[1]).convert('RGBA')
big = big.crop(big.getbbox())
scale = FILL / max(big.size)
small = big.resize((max(1, round(big.width * scale)), max(1, round(big.height * scale))), Image.LANCZOS)
icon = Image.new('RGBA', (SIZE, SIZE), (0, 0, 0, 0))
icon.alpha_composite(small, ((SIZE - small.width) // 2, (SIZE - small.height) // 2))
icon.save(sys.argv[2])
print('icon', sys.argv[2], icon.getbbox())

if len(sys.argv) > 3:
    others = [Image.open(p).convert('RGBA') for p in sys.argv[4:]]
    tiles = others + [icon]
    k = 4
    out = Image.new('RGBA', (len(tiles) * (SIZE * k + 20) + 20, SIZE * k + 40), (60, 64, 70, 255))
    for i, t in enumerate(tiles):
        out.alpha_composite(t.resize((SIZE * k, SIZE * k), Image.NEAREST), (20 + i * (SIZE * k + 20), 20))
    out.convert('RGB').save(sys.argv[3])
    print('compare', sys.argv[3])
