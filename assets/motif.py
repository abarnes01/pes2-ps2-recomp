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
    if math.hypot(x - BX - .02, (y - BY - .03)) < R + .012: c = mix(c, (0, 0, 0), .45)
    return c
def motif(x, y):
    dx, dy = x - BX, y - BY; d = math.hypot(dx, dy)
    if d > R: return None
    shade = 1 - .42 * max(0, min(1, (math.hypot(dx + .11, dy + .12) - .08) / .38))
    white = tuple(int(c * shade) for c in (252, 252, 248)); dark = tuple(int(c * shade) for c in (28, 32, 44))
    if d > R - .012: return white
    k = R / .27; x, y = turn(x, y, -14, BX, BY); x, y = (x - BX) / k, (y - BY) / k
    pt = lambda r, deg: (r * math.sin(math.radians(deg)), -r * math.cos(math.radians(deg)))
    if poly(x, y, [pt(.098, i * 72) for i in range(5)]): return dark
    for i in range(5):
        a = i * 72
        if poly(x, y, [pt(.188, a), pt(.235, a + 25), pt(.32, a + 21), pt(.32, a - 21), pt(.235, a - 25)]): return dark
        for (ax, ay), (bx, by) in ((pt(.09, a), pt(.195, a)), (pt(.23, a + 24), pt(.23, a + 48))):
            t = max(0, min(1, ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / ((bx - ax) ** 2 + (by - ay) ** 2)))
            if math.hypot(x - ax - t * (bx - ax), y - ay - t * (by - ay)) < .008: return dark
    return white
