"""Convert an Enfusion .edds texture (DDS header + per-mip chunk table, COPY or LZ4 chunks) to PNG.

usage: python -I edds2png.py <in.edds> <out.png>

Layout (worked out on vanilla BRDM-2 textures, BC7): 128-byte DDS header (+20-byte DX10 header), then one
(tag, size) pair per mip from the smallest to the largest ('COPY' = raw, 'LZ4 ' = LZ4 data), then the mip data in the
same order. The largest mip is rebuilt into a plain DDS and decoded with Pillow.
"""
import struct, sys, io
from PIL import Image


def lz4_blocks(src, out_size):
    """Raw LZ4 block decoding; Enfusion chains 64 KB blocks, each prefixed by a 4-byte header
    (24-bit compressed size + flags) except when the chunk is a single raw block - both are tried."""
    def raw(buf, start, end, out):
        i = start
        while i < end:
            tok = buf[i]; i += 1
            lit = tok >> 4
            if lit == 15:
                while True:
                    b = buf[i]; i += 1; lit += b
                    if b != 255:
                        break
            out += buf[i:i + lit]; i += lit
            if i >= end:
                break
            off = buf[i] | (buf[i + 1] << 8); i += 2
            ml = tok & 15
            if ml == 15:
                while True:
                    b = buf[i]; i += 1; ml += b
                    if b != 255:
                        break
            ml += 4
            s = len(out) - off
            if off >= ml:
                out += out[s:s + ml]
            else:
                for k in range(ml):
                    out.append(out[s + k])
        return i

    # Enfusion chunk: uint32 uncompressed size, then blocks [uint32 compressed size (bit 31 = flag)][LZ4 block],
    # all decoded into one buffer (later blocks reference earlier output)
    if len(src) > 8 and struct.unpack_from('<I', src, 0)[0] == out_size:
        out = bytearray(); i = 4
        try:
            while i + 4 <= len(src) and len(out) < out_size:
                sz = struct.unpack_from('<I', src, i)[0] & 0x7FFFFFFF
                raw(src, i + 4, i + 4 + sz, out)
                i += 4 + sz
            if len(out) >= out_size:
                return bytes(out[:out_size])
        except (IndexError, ValueError):
            pass
    # try the chained-block layout
    out = bytearray(); i = 0
    try:
        while i < len(src) and len(out) < out_size:
            hdr = struct.unpack('<I', src[i:i + 4])[0]
            size, last = hdr & 0xFFFFFF, hdr >> 31
            if size == 0 or i + 4 + size > len(src):
                raise ValueError
            raw(src, i + 4, i + 4 + size, out)
            i += 4 + size
            if last:
                break
        if len(out) >= out_size:
            return bytes(out[:out_size])
    except (ValueError, IndexError):
        pass
    out = bytearray()
    raw(src, 0, len(src), out)
    return bytes(out[:out_size])


def main(path, dst):
    d = open(path, 'rb').read()
    assert d[:4] == b'DDS '
    h, w, mips = struct.unpack_from('<III', d, 12)[0], struct.unpack_from('<I', d, 16)[0], struct.unpack_from('<I', d, 28)[0]
    fourcc = d[84:88]
    hdr_len = 128 + (20 if fourcc == b'DX10' else 0)
    dxgi = struct.unpack_from('<I', d, 128)[0] if fourcc == b'DX10' else None
    bpb = 8 if (fourcc in (b'DXT1', b'ATI1') or dxgi in (71, 72, 80, 81)) else 16   # bytes per 4x4 block
    pf_flags, bitcount = struct.unpack_from('<I', d, 80)[0], struct.unpack_from('<I', d, 88)[0]
    uncompressed = fourcc == b'\0\0\0\0' and pf_flags & 0x40      # DDPF_RGB (e.g. UI icons: 32-bit BGRA)
    mips = max(mips, 1)
    table = [(d[hdr_len + 8 * k: hdr_len + 8 * k + 4], struct.unpack_from('<I', d, hdr_len + 8 * k + 4)[0])
             for k in range(mips)]
    p = hdr_len + 8 * mips
    for k, (tag, size) in enumerate(table):
        if k == mips - 1:
            lw, lh = w, h
            if uncompressed:
                expect = lw * lh * bitcount // 8
            else:
                expect = max(1, (lw + 3) // 4) * max(1, (lh + 3) // 4) * bpb
            blob = d[p:p + size]
            top = blob if tag == b'COPY' else lz4_blocks(blob, expect)
            assert len(top) == expect, (len(top), expect)
        p += size
    if uncompressed:
        # channel order from the DDS bit masks (R, G, B, A at offsets 92..104)
        masks = struct.unpack_from('<IIII', d, 92)
        order = {0xFF: 0, 0xFF00: 1, 0xFF0000: 2, 0xFF000000: 3}
        mode = {32: 'RGBA', 24: 'RGB'}[bitcount]
        raw_order = [''] * (bitcount // 8)
        for ch, m in zip('RGBA', masks):
            if m in order and order[m] < len(raw_order):
                raw_order[order[m]] = ch
        im = Image.frombuffer(mode, (w, h), top, 'raw', ''.join(raw_order), 0, 1)
        im.save(dst)
        print('wrote', dst, im.size, im.mode)
        return
    hdr = bytearray(d[:hdr_len])
    struct.pack_into('<I', hdr, 28, 1)                                  # one mip
    struct.pack_into('<I', hdr, 8, struct.unpack_from('<I', hdr, 8)[0] & ~0x20000)
    im = Image.open(io.BytesIO(bytes(hdr) + top))
    im.load()
    im.save(dst)
    print('wrote', dst, im.size, im.mode)


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
