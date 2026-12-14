"""Check that meshes in a built .txo are skinned to the expected bones.

usage: python -I check_txo_skin.py <model.txo> mesh=bone [mesh=bone ...]   (bone "-" = no weights / static)
Exit 1 if a mesh is missing or any vertex is weighted elsewhere.

txo format (worked out 2026-10-12): with FBXResourceClass ExportSkinning 1 the $lod has a "$bones { "a" "b" ... }"
list and every vertex line is  x y z <n> [<bone index into $bones> <weight>]*n ; without skinning (or without
weights) the line ends in 0 and the mesh does not follow any bone - meshes only parented to EMPTYs/bones stay put.
"""
import re, sys

txt = open(sys.argv[1], encoding='utf-8', errors='replace').read()
bm = re.search(r'\$bones \{(.*?)\}', txt, re.S)
bones = re.findall(r'"([^"]+)"', bm.group(1)) if bm else []
print('skin bones:', ', '.join(f'{i}={b}' for i, b in enumerate(bones)) or 'none (ExportSkinning off?)')
ok = True
for pair in sys.argv[2:]:
    mesh, want = pair.split('=')
    m = re.search(r'\$mesh "%s" \{.*?\$verts \{(.*?)\}' % re.escape(mesh), txt, re.S)
    if not m:
        print('MISSING mesh', mesh); ok = False; continue
    used = set()
    for line in m.group(1).strip().splitlines():
        f = line.split()
        n = int(f[3]) if len(f) > 3 else 0
        if n == 0:
            used.add('-')
        for k in range(n):
            b, w = int(f[4 + 2 * k]), float(f[5 + 2 * k])
            if w > 0:
                used.add(bones[b] if b < len(bones) else f'#{b}')
    good = used == {want}
    ok &= good
    print(('OK  ' if good else 'BAD ') + f'{mesh}: weighted to {sorted(used)} (want {want})')
sys.exit(0 if ok else 1)
