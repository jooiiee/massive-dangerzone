"""Print the skeleton of a built Enfusion model (.xob, XOB9) without running the game.

usage: python -I xob_bones.py <model.xob>

HEAD chunk layout (worked out on Mk19.xob, matches in-game bone dumps): a string table (material name + path pairs,
then the bone names starting with Scene_Root, then more strings), later one 36-byte entry per bone:
int32 name index, float pos[3] (local to the parent), float quat[4] (x y z w), int16 next sibling, int16 first child.
Prints each bone's local and model-space position and rotated axes.
"""
import struct
import sys


def qrot(q, v):
    x, y, z, w = q
    # rotate v by quaternion q
    ux, uy, uz = x, y, z
    tx = 2 * (uy * v[2] - uz * v[1])
    ty = 2 * (uz * v[0] - ux * v[2])
    tz = 2 * (ux * v[1] - uy * v[0])
    return (v[0] + w * tx + (uy * tz - uz * ty),
            v[1] + w * ty + (uz * tx - ux * tz),
            v[2] + w * tz + (ux * ty - uy * tx))


def qmul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (aw * bx + ax * bw + ay * bz - az * by,
            aw * by - ax * bz + ay * bw + az * bx,
            aw * bz + ax * by - ay * bx + az * bw,
            aw * bw - ax * bx - ay * by - az * bz)


def main():
    d = open(sys.argv[1], 'rb').read()
    assert d[:4] == b'FORM' and d[8:12] == b'XOB9', 'not an XOB9 file'
    assert d[12:16] == b'HEAD'
    size = struct.unpack('>I', d[16:20])[0]
    h = d[20:20 + size]
    root = h.find(b'Scene_Root\0')
    assert root > 0, 'no skeleton'
    # bone table: the Scene_Root entry has pos 0 and the identity quaternion; its name index tells how many strings
    # precede "Scene_Root" in the string table
    tail = struct.pack('<3f4f', 0, 0, 0, 0, 0, 0, 1)
    base = -1
    k = h.find(tail, root)
    while k >= 0:
        first = struct.unpack('<i', h[k - 4:k])[0]
        if 0 <= first < 64:
            base = k - 4
            break
        k = h.find(tail, k + 1)
    assert base > 0, 'bone table not found'
    # walk back `first` strings from Scene_Root, then read the table forward
    start = root
    for _ in range(first):
        start = h.rindex(b'\0', 0, start - 1) + 1
    strings = []
    pos = start
    while pos < base:
        end = h.index(b'\0', pos)
        strings.append(h[pos:end].decode('latin-1'))
        pos = end + 1
    assert strings[first] == 'Scene_Root', strings[:first + 1]
    bones = []
    i = 0
    while base + 36 * (i + 1) <= len(h):
        e = h[base + 36 * i:base + 36 * (i + 1)]
        name, px, py, pz, qx, qy, qz, qw, sib, child = struct.unpack('<i3f4fhh', e)
        if name != first + i:
            break
        bones.append(dict(name=strings[name], pos=(px, py, pz), q=(qx, qy, qz, qw), sib=sib, child=child))
        i += 1
    # parents from the first-child / next-sibling links
    parent = [-1] * len(bones)
    for p, b in enumerate(bones):
        c = b['child']
        while 0 <= c < len(bones):
            parent[c] = p
            c = bones[c]['sib']
    world = [None] * len(bones)
    for k, b in enumerate(bones):
        if parent[k] < 0:
            world[k] = (b['pos'], b['q'])
        else:
            pp, pq = world[parent[k]]
            r = qrot(pq, b['pos'])
            world[k] = ((pp[0] + r[0], pp[1] + r[1], pp[2] + r[2]), qmul(pq, b['q']))
    for k, b in enumerate(bones):
        wp, wq = world[k]
        ax = [qrot(wq, v) for v in ((1, 0, 0), (0, 1, 0), (0, 0, 1))]
        par = bones[parent[k]]['name'] if parent[k] >= 0 else '-'
        print('%-22s parent %-20s model (%7.4f %7.4f %7.4f)  x(%5.2f %5.2f %5.2f) y(%5.2f %5.2f %5.2f) z(%5.2f %5.2f %5.2f)'
              % ((b['name'], par) + wp + ax[0] + ax[1] + ax[2]))


main()
