# a plain football: white ball, dark centre patch, seams and five patches cut off by the edge
def motif(x, y):
    R = .27; dx, dy = x - .5, y - .5; d = math.hypot(dx, dy)
    if d > R: return None
    shade = 1 - .38 * max(0, min(1, (math.hypot(dx + .09, dy + .10) - .06) / .34))
    dark = (int(52 * shade), int(55 * shade), int(64 * shade)); white = tuple(int(c * shade) for c in (244, 244, 238))
    if d > R - .016: return white
    pt = lambda r, deg: (.5 + r * math.sin(math.radians(deg)), .5 - r * math.cos(math.radians(deg)))
    if poly(x, y, [pt(.098, k * 72) for k in range(5)]): return dark
    for k in range(5):
        a = k * 72
        if poly(x, y, [pt(.188, a), pt(.235, a + 25), pt(.32, a + 21), pt(.32, a - 21), pt(.235, a - 25)]): return dark
        for (ax, ay), (bx, by) in ((pt(.09, a), pt(.195, a)), (pt(.23, a + 24), pt(.23, a + 48))):
            t = max(0, min(1, ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / ((bx - ax) ** 2 + (by - ay) ** 2)))
            if math.hypot(x - ax - t * (bx - ax), y - ay - t * (by - ay)) < .009: return dark
    return white
