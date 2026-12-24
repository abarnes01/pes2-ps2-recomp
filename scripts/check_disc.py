"""Checks that a disc image is the European PS2 release of Pro Evolution Soccer 2 (SLES-51114). Usage: check_disc.py <image>"""
import hashlib, struct, sys

PROGRAM, SHA256 = "SLES_511.14", "8c769e07f3332a81ca9e5e69dbb1400f0892f0ab1b529ee979c1d95efa3b602b"

def find(image, name):
    image.seek(16 * 2048)
    head = image.read(2048)
    if head[1:6] != b"CD001":
        return None
    at, size = struct.unpack("<I", head[158:162])[0], struct.unpack("<I", head[166:170])[0]
    image.seek(at * 2048)
    folder, i = image.read(min(size, 1 << 20)), 0
    while i < len(folder):
        length = folder[i]
        if length == 0:
            i = (i // 2048 + 1) * 2048
            continue
        entry = folder[i:i + length]
        if entry[33:33 + entry[32]].decode("latin1").split(";")[0] == name:
            at, size = struct.unpack("<I", entry[2:6])[0], struct.unpack("<I", entry[10:14])[0]
            image.seek(at * 2048)
            return image.read(size)
        i += length
    return None

with open(sys.argv[1], "rb") as image:
    program = find(image, PROGRAM)
if program is None:
    sys.exit("This is not the European PS2 disc of Pro Evolution Soccer 2 (SLES-51114). Other releases of the game do not work.")
if hashlib.sha256(program).hexdigest() != SHA256:
    sys.exit("This is Pro Evolution Soccer 2 (SLES-51114), but its program is changed or damaged. Use an unmodified image of your own disc.")
print("disc ok: Pro Evolution Soccer 2, SLES-51114")
