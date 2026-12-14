"""List Model/Geometry/Material nodes of a binary FBX file (no SDK)."""
import struct, sys, zlib

data = open(sys.argv[1], 'rb').read()
assert data[:20] == b'Kaydara FBX Binary  ', 'not binary fbx'
ver = struct.unpack_from('<I', data, 23)[0]
wide = ver >= 7500
print('FBX version', ver)

def read_props(pos, n):
    out = []
    for _ in range(n):
        t = chr(data[pos]); pos += 1
        if t == 'S' or t == 'R':
            l = struct.unpack_from('<I', data, pos)[0]; pos += 4
            v = data[pos:pos + l]; pos += l
            out.append(v.decode('utf-8', 'replace') if t == 'S' else v)
        elif t in 'YCIFDL':
            fmt = {'Y': '<h', 'C': '<?', 'I': '<i', 'F': '<f', 'D': '<d', 'L': '<q'}[t]
            out.append(struct.unpack_from(fmt, data, pos)[0]); pos += struct.calcsize(fmt)
        elif t in 'fdlib':
            alen, enc, clen = struct.unpack_from('<III', data, pos); pos += 12
            raw = data[pos:pos + clen]; pos += clen
            if enc == 1: raw = zlib.decompress(raw)
            fmt = {'f': 'f', 'd': 'd', 'l': 'q', 'i': 'i', 'b': '?'}[t]
            out.append(('arr', t, alen, raw))
        else:
            raise ValueError(t)
    return out

def read_node(pos):
    if wide:
        end, nprops, plen = struct.unpack_from('<QQQ', data, pos); pos += 24
    else:
        end, nprops, plen = struct.unpack_from('<III', data, pos); pos += 12
    if end == 0:
        return None, pos
    nl = data[pos]; pos += 1
    name = data[pos:pos + nl].decode(); pos += nl
    props = read_props(pos, nprops); pos += plen
    children = []
    while pos < end:
        c, pos = read_node(pos)
        if c is None: break
        children.append(c)
    return (name, props, children), end

pos = 27
top = []
while pos < len(data) - 200:
    n, pos = read_node(pos)
    if n is None: break
    top.append(n)

objs = {}
conns = []
for name, props, ch in top:
    if name == 'Objects':
        for cname, cp, cch in ch:
            objs[cp[0]] = (cname, cp[1].split('\x00')[0] if isinstance(cp[1], str) else cp[1], cp[2], cch)
    if name == 'Connections':
        for cname, cp, cch in ch:
            conns.append(cp)

geoinfo = {}
for oid, (kind, nm, sub, ch) in objs.items():
    if kind == 'Geometry':
        nv = 0
        for cn, cp, cc in ch:
            if cn == 'Vertices': nv = cp[0][2] // 3
        geoinfo[oid] = nv

parent = {}
for c in conns:
    if c[0] == 'OO': parent.setdefault(c[1], []).append(c[2])

def lcl(ch):
    out = {}
    for cn, cp, cc in ch:
        if cn == 'Properties70':
            for pn, pp, _ in cc:
                if pp[0] in ('Lcl Translation', 'Lcl Rotation', 'Lcl Scaling'):
                    out[pp[0].split()[1][0]] = tuple(round(x, 3) for x in pp[4:7])
    return out

print('--- Models')
for oid, (kind, nm, sub, ch) in objs.items():
    if kind == 'Model':
        par = [objs[p][1] for p in parent.get(oid, []) if p in objs]
        geos = [geoinfo[c] for c, plist in parent.items() if oid in plist and c in geoinfo]
        mats = [objs[c][1] for c, plist in parent.items() if oid in plist and c in objs and objs[c][0] == 'Material']
        print(f'{sub:10} {nm!r:42} parent={par} verts={geos} mats={mats} {lcl(ch)}')
