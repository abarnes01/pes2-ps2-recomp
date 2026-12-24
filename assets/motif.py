# Pro Evolution Soccer 2: a football flying over a red and blue tile with a white slash and orange speed lines. Our own drawing, no logo.
BX, BY, R = .56, .56, .315
def background(x, y):
    s = x + .55 * y  # position across the slanted halves
    c = mix((214, 28, 34), (140, 8, 22), y) if s < .70 else mix((22, 60, 150), (6, 16, 58), y * 1.1)
    if .70 <= s < .745: c = (246, 246, 246)
    # speed lines, tapering away from the ball to the upper left
    u, v = (x - BX) * .8 + (y - BY) * .6, -(x - BX) * .6 + (y - BY) * .8
    for off, length, w in ((-.20, .50, .020), (-.07, .60, .026), (.07, .56, .022), (.20, .44, .016)):
        if -length < u < 0 and abs(v - off) < w * (1 + u / length): c = (255, 164, 28)
    c = mix(c, (0, 0, 0), .34 * max(0, 1 - max(0, math.hypot(x - BX - .010, y - BY - .014) - R + .004) / .022))  # a small, light shadow
    return c
# The ball is a real sphere: 12 pentagons and 20 hexagons (a truncated icosahedron), turned a little, lit from the upper left.
def unit(v): l = math.sqrt(sum(c * c for c in v)); return tuple(c / l for c in v)
def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
G = (1 + math.sqrt(5)) / 2
PENT = [unit(v) for a in (-1, 1) for b in (-G, G) for v in ((0, a, b), (a, b, 0), (b, 0, a))]
HEX = [unit(tuple(sum(c) for c in zip(p, q, r))) for i, p in enumerate(PENT) for j, q in enumerate(PENT[:i]) for r in PENT[:j]
       if dot(p, q) > .4 and dot(q, r) > .4 and dot(p, r) > .4]
FACES = [(f, 2.3274, True) for f in PENT] + [(f, 2.2673, False) for f in HEX]
def spin(v, ax, ay, az):
    x, y, z = v
    y, z = y * math.cos(ax) - z * math.sin(ax), y * math.sin(ax) + z * math.cos(ax)
    x, z = x * math.cos(ay) + z * math.sin(ay), -x * math.sin(ay) + z * math.cos(ay)
    return x * math.cos(az) - y * math.sin(az), x * math.sin(az) + y * math.cos(az), z
FACES = [(spin(f, .30, -.28, .25), d, p) for f, d, p in FACES]
LIGHT = unit((-.52, -.62, .62)); HALF = unit((LIGHT[0], LIGHT[1], LIGHT[2] + 1))
def motif(x, y):
    dx, dy = (x - BX) / R, (y - BY) / R; q = dx * dx + dy * dy
    if q > 1: return None
    n = (dx, dy, math.sqrt(1 - q))
    (first, pent), (second, _) = sorted(((dot(n, f) / d, p) for f, d, p in FACES), reverse=True)[:2]
    gap = (first - second) * 6  # 0 on a seam
    light = .20 + .86 * max(0, dot(n, LIGHT)); light *= .62 + .38 * n[2] ** .5  # darker towards the rim
    light *= .50 + .50 * min(1, gap / .16) if pent else .72 + .28 * min(1, gap / .16)  # panels bulge between the seams
    base = (46, 50, 64) if pent else (255, 255, 250)
    if gap < .035: base = (30, 32, 40)
    c = tuple(b * light for b in base)
    shine = max(0, dot(n, HALF)) ** 38 * (.75 if pent else .55)
    bounce = max(0, dot(n, unit((.7, .6, .1)))) ** 3 * .32  # blue light from the tile at the lower right
    return tuple(int(min(255, v + 255 * shine + b * bounce)) for v, b in zip(c, (60, 110, 255)))
