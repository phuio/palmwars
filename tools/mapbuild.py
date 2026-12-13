#!/usr/bin/env python3
"""Build Rsc/palmwarsmaps.bin = original sectors A..N (bytes copied
verbatim from Rsc/origsectors.bin) + Rsc/maps/new_sectors.txt.

    python3 tools/mapbuild.py [--preview out.png]

Binary layout (Src/palmwarsmaps.h, all UInt8, no padding):
    header   numSystems, reserved
    system   numStars, reserved, then numStars x { x, y, char linkedStars[16] }
"""
import struct
import sys
import zlib

ORIG = 'Rsc/maps/original_sectors.bin'
NEW = 'Rsc/maps/new_sectors.txt'
OUT = 'Rsc/palmwarsmaps.bin'


def split_systems(b):
    off, out = 2, []
    for _ in range(b[0]):
        n = b[off]
        size = 2 + 18 * n
        out.append(b[off:off + size])
        off += size
    assert off == len(b), 'trailing bytes in %s' % ORIG
    return out


def parse_text(path):
    lines = [l.strip() for l in open(path) if l.strip() and not l.startswith('#')]
    it = iter(lines)
    systems = []
    for _ in range(int(next(it))):
        n = int(next(it))
        stars = []
        for _ in range(n):
            x, y, links = next(it).split(',')
            stars.append((int(x), int(y), links))
        systems.append(stars)
    return systems


def encode(stars):
    b = bytes([len(stars), 0])
    for x, y, links in stars:
        assert len(links) <= 15
        b += bytes([x, y]) + links.encode('latin1').ljust(16, b'\0')
    return b


def decode(sysb):
    n = sysb[0]
    return [(sysb[2 + 18 * i], sysb[3 + 18 * i],
             sysb[4 + 18 * i:20 + 18 * i].split(b'\0')[0].decode('latin1')) for i in range(n)]


# ---- tiny PNG preview (no PIL) ----------------------------------------
def png(path, w, h, px):
    raw = b''.join(b'\0' + bytes(px[y * w * 3:(y + 1) * w * 3]) for y in range(h))
    def chunk(t, d):
        return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0))
                           + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))


def preview(systems, path, names):
    cols, cw, ch, sc = 6, 164, 104, 2
    rows = (len(systems) + cols - 1) // cols
    W, H = cols * cw * sc, rows * ch * sc
    px = bytearray(W * H * 3)

    def put(x, y, c):
        if 0 <= x < W and 0 <= y < H:
            px[(y * W + x) * 3:(y * W + x) * 3 + 3] = bytes(c)

    def rect(x0, y0, x1, y1, c):
        for y in range(y0, y1):
            for x in range(x0, x1):
                put(x, y, c)

    def line(x0, y0, x1, y1, c):
        n = max(abs(x1 - x0), abs(y1 - y0), 1)
        for i in range(n + 1):
            put(round(x0 + (x1 - x0) * i / n), round(y0 + (y1 - y0) * i / n), c)

    GLYPH = {  # 3x5 font for sector letters
        c: g for c, g in zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ', [
            '010101111101101', '110101110101110', '011100100100011', '110101101101110', '111100110100111',
            '111100110100100', '011100101101011', '101101111101101', '111010010010111', '001001001101010',
            '101101110101101', '100100100100111', '101111111101101', '110101101101101', '010101101101010',
            '110101110100100', '010101101011001', '110101110101101', '011100010001110', '111010010010010',
            '101101101101111', '101101101101010', '101101111111101', '101101010101101', '101101010010010',
            '111001010100111'])}

    for k, stars in enumerate(systems):
        ox, oy = (k % cols) * cw * sc, (k // cols) * ch * sc
        rect(ox + 2, oy + 2, ox + (cw - 2) * sc, oy + (ch - 2) * sc, (0, 0, 0))
        P = [((4 + 4 * x) * sc + ox - 2 * sc, (4 * y) * sc + oy + 4 * sc) for x, y, _ in stars]
        for i, (x, y, links) in enumerate(stars):
            for c in links:
                j = ord(c) - 65
                line(P[i][0], P[i][1], P[j][0], P[j][1], (200, 200, 200))
        new = k >= 14
        for x, y in P:
            r = 6 * sc
            for dy in range(-r, r + 1):
                for dx in range(-r, r + 1):
                    if dx * dx + dy * dy <= r * r:
                        put(x + dx, y + dy, (120, 200, 255) if new else (180, 180, 180))
        g = GLYPH[chr(65 + k)]
        for i, bit in enumerate(g):
            if bit == '1':
                rect(ox + 6 + (i % 3) * 4, oy + 6 + (i // 3) * 4, ox + 10 + (i % 3) * 4, oy + 10 + (i // 3) * 4,
                     (255, 255, 0) if new else (255, 255, 255))
    png(path, W, H, px)


def main():
    orig = split_systems(open(ORIG, 'rb').read())
    new = [encode(s) for s in parse_text(NEW)]
    systems = orig + new
    assert len(systems) <= 26, 'sector names run A..Z'
    out = bytes([len(systems), 0]) + b''.join(systems)
    open(OUT, 'wb').write(out)
    print('%s: %d sectors (%d original + %d new), %d bytes' % (OUT, len(systems), len(orig), len(new), len(out)))
    if '--preview' in sys.argv:
        path = sys.argv[sys.argv.index('--preview') + 1]
        preview([decode(s) for s in systems], path, None)
        print('preview:', path)


if __name__ == '__main__':
    main()
