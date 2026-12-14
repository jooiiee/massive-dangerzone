# List every loose part of the source in game scale (+Y forward, Z up, ground 0) for classification.
# blender -b --factory-startup --python list_parts.py -- <out.json>
import bpy, sys, os, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common222 as C

out = sys.argv[sys.argv.index("--") + 1]
obj, s = C.import_source()
parts = C.loose_parts(obj)
rows = []
for i, (comp, mn, mx, tris) in enumerate(parts):
    c = (mn + mx) / 2
    rows.append({"i": i, "tris": tris, "verts": len(comp), "ctr": [round(x, 3) for x in c],
                 "size": [round(b - a, 3) for a, b in zip(mn, mx)],
                 "min": [round(x, 3) for x in mn], "max": [round(x, 3) for x in mx]})
json.dump({"scale": s, "parts": rows}, open(out, "w"), indent=0)
print("PARTS", len(rows), "scale", s)
