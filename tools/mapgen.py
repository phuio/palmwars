#!/usr/bin/env python3
"""Design the extra Palmwars sectors (O..Z) -> Rsc/maps/new_sectors.txt

Output uses the original mapdata.txt format read by Src/palmwarsmaps.c:
    <number of systems>
    <number of stars>
    x,y,LINKS          (one line per star, LINKS = letters of linked stars)

Grid: x 1..37, y 1..18 (game draws at 4+4x, 20+4y). Every map is checked:
links symmetric, connected, stars >= 4 units apart, no two links cross,
no link passes over a third star, at most 26 stars, <= 15 links per star.
"""
import math
import random
import sys

MAPS = []          # (name, [(x, y)], set of (a, b))


def add(name, pts, edges):
    pts = [(int(round(x)), int(round(y))) for x, y in pts]
    es = set()
    for a, b in edges:
        if a != b:
            es.add((min(a, b), max(a, b)))
    MAPS.append((name, pts, es))


def near(pts, maxd):
    return [(a, b) for a in range(len(pts)) for b in range(a + 1, len(pts))
            if math.dist(pts[a], pts[b]) <= maxd]


def gabriel(pts):
    """Gabriel graph: planar, natural-looking 'constellation' links."""
    es = []
    n = len(pts)
    for a in range(n):
        for b in range(a + 1, n):
            mx, my = (pts[a][0] + pts[b][0]) / 2, (pts[a][1] + pts[b][1]) / 2
            r2 = math.dist(pts[a], pts[b]) ** 2 / 4
            if all((pts[c][0] - mx) ** 2 + (pts[c][1] - my) ** 2 > r2
                   for c in range(n) if c not in (a, b)):
                es.append((a, b))
    return es


# --- O: Ring - a 16-star ring around a hub that sees four of them --------
def ellipse(cx, cy, rx, ry, n, phase=0.0):
    """n points evenly spaced by arc length"""
    fine = [(cx + rx * math.cos(2 * math.pi * k / 2000), cy + ry * math.sin(2 * math.pi * k / 2000)) for k in range(2000)]
    seg = [math.dist(fine[k], fine[(k + 1) % 2000]) for k in range(2000)]
    total, acc, out, k = sum(seg), 0.0, [], 0
    for i in range(n):
        want = total * (i + phase) / n
        while acc + seg[k] < want: acc += seg[k]; k += 1
        out.append(fine[k])
    return out

pts = ellipse(19, 9.5, 17.5, 8, 14, 0.5) + [(19, 9.5)]
add('Ring', pts, [(i, (i + 1) % 14) for i in range(14)] + [(14, i) for i in (0, 3, 7, 10)])

# --- P: Twin Galaxies - two dense clusters, one narrow bridge ------------
L = [(2, 2), (8, 1), (13, 4), (3, 8), (9, 7), (14, 10), (2, 14), (8, 13), (13, 17), (5, 18)]
R = [(38 - x, 19 - y) for x, y in L]
pts = L + R + [(19, 10)]
es = [(a, b) for a, b in gabriel(L)] + [(a + 10, b + 10) for a, b in gabriel(R)]
es += [(5, 20), (20, 15)]
add('Twin Galaxies', pts, es)

# --- Q: Grid - 6x4 lattice with a few holes in the wiring ----------------
pts = [(2 + 7 * i, 2 + 5 * j) for j in range(4) for i in range(6)]
es = []
for j in range(4):
    for i in range(6):
        k = j * 6 + i
        if i < 5: es.append((k, k + 1))
        if j < 3: es.append((k, k + 6))
for cut in [(1, 2), (9, 15), (14, 20), (3, 9), (20, 21), (16, 22)]:
    es.remove(cut)
add('Grid', pts, es)

# --- R: Spiral - a long spiral road with three shortcuts -----------------
pts = [(2, 2), (9, 2), (16, 2), (23, 2), (30, 2), (37, 2), (37, 9), (37, 17), (30, 17),
       (23, 17), (16, 17), (9, 17), (2, 17), (2, 10),
       (8, 7), (16, 7), (24, 7), (31, 7), (31, 12), (24, 12), (16, 12), (10, 12)]
es = [(i, i + 1) for i in range(len(pts) - 1)]
add('Spiral', pts, es + [(2, 15), (9, 19), (6, 17)])

# --- S: Hub - a strong centre with six spokes and an outer rim -----------
pts = [(19, 9.5)]
for i in range(6):
    a = 2 * math.pi * i / 6 + math.pi / 6
    pts.append((19 + 8 * math.cos(a), 9.5 + 4.5 * math.sin(a)))
for i in range(6):
    a = 2 * math.pi * i / 6 + math.pi / 6
    pts.append((19 + 17.5 * math.cos(a), 9.5 + 8.4 * math.sin(a)))
es = [(0, i) for i in range(1, 7)] + [(i, i + 6) for i in range(1, 7)]
es += [(7 + i, 7 + (i + 1) % 6) for i in range(6)]
add('Hub', pts, es)

# --- T: Archipelago - four islands joined by single bridges -------------
isl = [[(2, 2), (7, 2), (4, 6), (9, 6)],
       [(29, 1), (35, 3), (31, 6), (36, 8)],
       [(28, 17), (34, 17), (31, 13), (36, 13)],
       [(2, 17), (7, 17), (4, 12), (10, 13)]]
pts = [p for i in isl for p in i] + [(19, 5), (19, 14)]
es = []
for k in range(4):
    b = 4 * k
    es += [(b, b + 1), (b, b + 2), (b + 1, b + 3), (b + 2, b + 3), (b + 1, b + 2)]
es += [(3, 16), (16, 6), (10, 17), (17, 15), (7, 10), (14, 2)]
add('Archipelago', pts, es)

# --- U: River - two banks, three fords ----------------------------------
top = [(2 + 5 * i, 2 + 3 * (i % 2)) for i in range(8)]
bot = [(2 + 5 * i, 17 - 3 * ((i + 1) % 2)) for i in range(8)]
pts = top + bot
es = [(i, i + 1) for i in range(7)] + [(8 + i, 9 + i) for i in range(7)]
es += [(1, 9), (4, 12), (7, 15)]
add('River', pts, es)

# --- V: Honeycomb - offset rows, every star has up to six neighbours ----
pts = []
for j in range(4):
    for i in range(6 if j % 2 == 0 else 5):
        pts.append((3 + 6.4 * i + (3.2 if j % 2 else 0), 2 + 5 * j))
add('Honeycomb', pts, near(pts, 7.2))

# --- W: Duel - small mirrored map for a quick game ----------------------
pts = [(4, 9), (12, 3), (12, 15), (19, 9), (26, 3), (26, 15), (34, 9), (19, 2), (19, 16)]
es = [(0, 1), (0, 2), (1, 3), (2, 3), (3, 4), (3, 5), (4, 6), (5, 6), (1, 7), (7, 4), (2, 8), (8, 5)]
add('Duel', pts, es)

# --- X: Fortress - inner keep with two gates, outer ring of stars -------
keep = [(15, 6), (23, 6), (15, 13), (23, 13)]
ring = [(3, 2), (11, 1), (19, 1), (27, 1), (35, 2), (36, 9), (35, 17),
        (27, 18), (19, 18), (11, 18), (3, 17), (2, 9)]
pts = keep + ring
es = [(0, 1), (0, 2), (1, 3), (2, 3)]
es += [(4 + i, 4 + (i + 1) % 12) for i in range(12)]
es += [(1, 6), (2, 12)]          # the two gates
add('Fortress', pts, es)

# --- Y: Diamond - rotated lattice, many diagonal routes -----------------
pts = []
for j in range(5):
    for i in range(5):
        x = 19 + (i - j) * 4.2
        y = 1 + (i + j) * 2.1
        pts.append((x, y))
add('Diamond', pts, [(a, b) for a, b in near(pts, 4.8)])

# --- Z: Constellation - random sky, Gabriel links (fixed seed) ----------
rnd = random.Random(20261213)
pts = []
while len(pts) < 22:
    p = (rnd.randint(1, 37), rnd.randint(1, 18))
    if all(math.dist(p, q) >= 5 for q in pts):
        pts.append(p)
add('Constellation', pts, gabriel(pts))


# ------------------------------------------------------------------------
def segs_cross(p1, p2, p3, p4):
    def o(a, b, c):
        v = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
        return (v > 1e-9) - (v < -1e-9)
    return o(p1, p2, p3) * o(p1, p2, p4) < 0 and o(p3, p4, p1) * o(p3, p4, p2) < 0


def seg_dist(p, a, b):
    ax, ay, bx, by = a[0], a[1], b[0], b[1]
    t = ((p[0] - ax) * (bx - ax) + (p[1] - ay) * (by - ay)) / ((bx - ax) ** 2 + (by - ay) ** 2)
    t = max(0, min(1, t))
    return math.dist(p, (ax + t * (bx - ax), ay + t * (by - ay)))


def validate(name, pts, es):
    errs = []
    n = len(pts)
    if n > 26: errs.append('more than 26 stars')
    for x, y in pts:
        if not (1 <= x <= 37 and 1 <= y <= 18): errs.append('out of grid %s' % ((x, y),))
    for a in range(n):
        for b in range(a + 1, n):
            if math.dist(pts[a], pts[b]) < 4: errs.append('stars %s %s too close' % (chr(65 + a), chr(65 + b)))
    el = sorted(es)
    for i, (a, b) in enumerate(el):
        for c, d in el[i + 1:]:
            if len({a, b, c, d}) == 4 and segs_cross(pts[a], pts[b], pts[c], pts[d]):
                errs.append('links %s%s and %s%s cross' % (chr(65 + a), chr(65 + b), chr(65 + c), chr(65 + d)))
        for c in range(n):
            if c not in (a, b) and seg_dist(pts[c], pts[a], pts[b]) < 2.0:
                errs.append('link %s%s passes over %s' % (chr(65 + a), chr(65 + b), chr(65 + c)))
    deg = [0] * n
    for a, b in es: deg[a] += 1; deg[b] += 1
    if max(deg) > 15: errs.append('degree > 15')
    seen, todo = {0}, [0]
    while todo:
        v = todo.pop()
        for a, b in es:
            for u, w in ((a, b), (b, a)):
                if u == v and w not in seen: seen.add(w); todo.append(w)
    if len(seen) != n: errs.append('not connected')
    return errs


def main():
    out = ['%d' % len(MAPS)]
    bad = 0
    for k, (name, pts, es) in enumerate(MAPS):
        errs = validate(name, pts, es)
        letter = chr(ord('O') + k)
        print('%s %-14s %2d stars %2d links %s' % (letter, name, len(pts), len(es), '; '.join(errs) or 'ok'))
        bad += len(errs)
        out.append('%d' % len(pts))
        for i, (x, y) in enumerate(pts):
            links = ''.join(chr(65 + (b if a == i else a)) for a, b in sorted(es) if i in (a, b))
            out.append('%d,%d,%s' % (x, y, links))
    if bad:
        sys.exit('validation failed')
    with open('Rsc/maps/new_sectors.txt', 'w') as f:
        f.write('\n'.join(out) + '\n')
    with open('Rsc/maps/new_sectors_names.txt', 'w') as f:
        f.write('\n'.join('%s %s' % (chr(ord('O') + k), m[0]) for k, m in enumerate(MAPS)) + '\n')


if __name__ == '__main__':
    main()
