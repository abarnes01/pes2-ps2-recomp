"""Draws the button pictures of mods/steam-deck-buttons: our own drawings, nothing of the game. The file names are the names under which the
renderer looks for a replacement of the game's button pictures. usage: python assets/button_icons.py"""
import math, os, struct, zlib
S = 8   # times the game's size
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'mods', 'steam-deck-buttons')
# strokes in a box from -1 to 1, y down
LETTERS = {
    'A': [(-.62, .8, 0, -.8), (0, -.8, .62, .8), (-.38, .25, .38, .25)],
    'B': [(-.45, -.8, -.45, .8), (-.45, -.8, .1, -.8), (-.45, -.02, .15, -.02), (-.45, .8, .15, .8), ('arc', .1, -.41, .39, -90, 90), ('arc', .15, .39, .41, -90, 90)],
    'X': [(-.55, -.8, .55, .8), (.55, -.8, -.55, .8)],
    'Y': [(-.6, -.8, 0, .05), (.6, -.8, 0, .05), (0, .05, 0, .8)],
    'view': [(-.75, -.6, .25, -.6), (.25, -.6, .25, -.25), (-.75, -.6, -.75, .25), (-.75, .25, -.3, .25), (-.25, -.2, .75, -.2), (.75, -.2, .75, .62), (.75, .62, -.25, .62), (-.25, .62, -.25, -.2)],
    'menu': [(-.65, -.5, .65, -.5), (-.65, 0, .65, 0), (-.65, .5, .65, .5)],
}
def distance(part, x, y):
    if part[0] == 'arc':
        _, cx, cy, r, a, b = part; t = math.degrees(math.atan2(y - cy, x - cx))
        if a <= t <= b: return abs(math.hypot(x - cx, y - cy) - r)
        return min(math.hypot(x - cx - r * math.cos(math.radians(q)), y - cy - r * math.sin(math.radians(q))) for q in (a, b))
    x0, y0, x1, y1 = part; dx, dy = x1 - x0, y1 - y0; t = max(0, min(1, ((x - x0) * dx + (y - y0) * dy) / (dx * dx + dy * dy)))
    return math.hypot(x - x0 - t * dx, y - y0 - t * dy)
def draw(name, letter, width, cx, cy, radius, height=16):
    rows = b''; half = radius * (.52 if letter in ('view', 'menu') else .56); weight = .125 if letter in ('view', 'menu') else .16
    for py in range(height * S):
        rows += b'\0'
        for px in range(width * S):
            x, y = (px + .5) / S, (py + .5) / S; d = math.hypot(x - cx, y - cy) - radius
            cover = max(0, min(1, .5 - d * S)); shade = 58 - 16 * (y - cy) / radius                    # the dark button, a little lighter above
            rim = max(0, 1 - abs(d + .55) / .5); c = shade + (118 - shade) * rim
            ink = max(0, min(1, .5 - (min(distance(p, (x - cx) / half, (y - cy) / half) for p in LETTERS[letter]) - weight) * half * S)); c = c + (244 - c) * ink
            rows += bytes((int(c), int(c), min(255, int(c + 4 * (1 - ink))), int(128 * cover)))             # 128 is opaque on the PS2
    chunk = lambda t, b: struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b))
    with open(os.path.join(out, name + '.png'), 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', width * S, height * S, 8, 6, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(rows, 9)) + chunk(b'IEND', b''))
os.makedirs(out, exist_ok=True)
draw('eceb9aa12fbd229d-ce2419476b7b5f1e-00001113', 'A', 16, 7.5, 7.5, 7.3)     # Cross
draw('6603d3c03b02e8ef-ce2419476b7b5f1e-00001113', 'B', 16, 7.5, 7.5, 7.3)     # Circle
draw('6a682047b494d063-ce2419476b7b5f1e-00001113', 'X', 16, 7.5, 7.5, 7.3)     # Square
draw('308d9cf9c15c7e8f-ce2419476b7b5f1e-00001113', 'Y', 16, 7.5, 7.5, 7.3)     # Triangle
draw('fd2075da43fa0a7b-ce2419476b7b5f1e-00001153', 'view', 32, 16, 7.8, 7.3)   # SELECT
draw('9d63a587096cf344-ce2419476b7b5f1e-00001153', 'menu', 32, 16, 7.8, 7.3)   # START
draw('8c5c17f7779a0f66-a031b25c1dd927f1-00001553', 'A', 32, 8.6, 10, 8, 32)      # the bigger Cross in the option file menu
