"""Minimal Enfusion PAC1 (.pak) lister/extractor.
usage: python pakx.py <data.pak> [outdir] [--filter substr,substr] [--maxsize bytes]
"""
import struct, sys, os, zlib

def main():
    pak = sys.argv[1]
    out = sys.argv[2] if len(sys.argv) > 2 and not sys.argv[2].startswith('--') else None
    filt = None; maxsize = None
    if '--filter' in sys.argv: filt = sys.argv[sys.argv.index('--filter') + 1].split(',')
    if '--maxsize' in sys.argv: maxsize = int(sys.argv[sys.argv.index('--maxsize') + 1])
    f = open(pak, 'rb')
    assert f.read(4) == b'FORM'
    f.read(4); assert f.read(4) == b'PAC1'
    filechunk = None
    while True:
        hdr = f.read(8)
        if len(hdr) < 8: break
        tag, sz = hdr[:4], struct.unpack('>I', hdr[4:])[0]
        if tag == b'FILE':
            filechunk = f.read(sz)
        else:
            f.seek(sz, 1)
    d = filechunk; pos = 0
    entries = []
    def rd(fmt):
        nonlocal pos
        v = struct.unpack_from(fmt, d, pos); pos += struct.calcsize(fmt); return v
    def walk(prefix):
        nonlocal pos
        typ, nl = rd('<BB')
        name = d[pos:pos + nl].decode('utf-8', 'replace'); pos += nl
        path = (prefix + '/' + name) if prefix else name
        if typ == 0:
            (cnt,) = rd('<I')
            for _ in range(cnt): walk(path)
        else:
            off, csize, usize, unk, unk2, comp, lvl, ts = rd('<IIIIHBBI')
            entries.append((path, off, csize, usize, comp))
    walk('')
    for path, off, csize, usize, comp in entries:
        if filt and not any(s.lower() in path.lower() for s in filt): continue
        if out is None:
            print(f'{usize:>10} {path}')
            continue
        if maxsize and usize > maxsize: continue
        f.seek(off); raw = f.read(csize)
        if comp:
            raw = zlib.decompress(raw)
        dst = os.path.join(out, path.lstrip('/'))
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        open(dst, 'wb').write(raw)
    if out: print('extracted to', out)

main()
