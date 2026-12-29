#!/usr/bin/env python3
"""Paints art/loading/screen.png over the original's loading screen, which it reads
from original/. Run from the folder of the game, then:

    tools/masks.py palette loading art/loading/screen.png
    tools/masks.py make loading"""
import configparser
import math
import os

from PIL import Image

W, H = 256, 192
CX, CY, HALO, IRIS, PUPIL = 133, 111, 73, 65, 27


def original():
    cfg = configparser.ConfigParser(interpolation=None)
    cfg.read('game.cfg')
    data = open(os.path.join('original', cfg['file1']['name']), 'rb').read()
    scr = b''.join(data[int(a):int(a) + int(n)] for a, n in (p.split(':') for p in cfg['loading']['place'].split()))
    bit = [[scr[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - (x & 7)) & 1 for x in range(W)] for y in range(H)]
    return bit, [[scr[6144 + (y >> 3) * 32 + (x >> 3)] for x in range(W)] for y in range(H)]


def ramp(a, b, n):
    return [tuple(int(p + (q - p) * i / (n - 1) + 0.5) for p, q in zip(a, b)) for i in range(n)]


# Each ramp is a list of Next colours, 3 bits for red, green and blue.
RAMPS = {
    'night': ramp((0, 0, 0), (0, 0, 2), 4), 'halo': ramp((0, 1, 7), (2, 4, 7), 5), 'glow': ramp((0, 0, 1), (0, 1, 5), 6),
    'gold': ramp((7, 7, 3), (5, 2, 0), 10), 'amber': ramp((5, 3, 0), (2, 0, 0), 10), 'line': ramp((2, 1, 0), (1, 0, 0), 2),
    'glare': ramp((7, 7, 7), (4, 5, 7), 6), 'steel': ramp((3, 4, 6), (1, 2, 4), 6),
    'sky': ramp((7, 7, 5), (1, 5, 7), 8), 'land': ramp((1, 1, 5), (3, 1, 6), 6), 'deep': ramp((0, 0, 2), (1, 0, 3), 6),
    'letter': ramp((7, 6, 1), (6, 1, 0), 10), 'rim': ramp((7, 7, 5), (7, 4, 0), 10), 'script': ramp((7, 7, 7), (5, 5, 7), 4),
    'flame': ramp((7, 7, 1), (6, 0, 0), 9), 'chrome': ramp((7, 7, 7), (2, 3, 6), 7),
    'ribbon': ramp((7, 7, 2), (7, 4, 0), 10), 'ink': [(2, 0, 0)],
}
PALETTE, FIRST = [(0, 0, 0)], {}
for _name, _r in RAMPS.items():
    FIRST[_name] = len(PALETTE)
    PALETTE += _r


def shade(name, t):
    r = RAMPS[name]
    return FIRST[name] + max(0, min(len(r) - 1, int(t * len(r))))


def inside(bit, x0, y0, x1, y1):
    """The pixels of a box that its outlines keep apart from the box's edge."""
    out, todo = set(), []
    for x in range(x0, x1):
        todo += [(x, y0), (x, y1 - 1)]
    for y in range(y0, y1):
        todo += [(x0, y), (x1 - 1, y)]
    while todo:
        x, y = todo.pop()
        if x0 <= x < x1 and y0 <= y < y1 and not bit[y][x] and (x, y) not in out:
            out.add((x, y))
            todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return {(x, y) for y in range(y0, y1) for x in range(x0, x1)} - out


def paint(x, y, c, word):
    """The index for a pixel that has the colour c, 0 to 7, in the original."""
    r = math.hypot(x - CX, y - CY)
    night = shade('night', 1 - y / H)
    if y < 32:
        if x < 40:
            return shade('script', y / 22) if c else night
        return shade('rim', y / 31) if c else shade('letter', y / 31) if (x, y) in word else night
    if 367 <= x + y < 432 and r > HALO:
        return shade('ribbon', (y - 112) / 80) if c == 6 else shade('ink', 0)
    if x < 64 and y >= 156 and r > HALO and c:
        return shade('flame', (y - 160) / 24) if c == 2 else shade('chrome', (y - 184) / 8)
    if c == 1 and r > PUPIL + 8:
        return shade('halo', 1 - abs(r - HALO) / 14)
    if r > IRIS + 1:
        t = abs(r - HALO) / 16
        return night if t >= 1 else shade('glow', 1 - t)
    if c == 7:
        return shade('glare', (y - 46) / 44)
    if c == 5:
        return shade('sky', 1 - (y - 78) / 34)
    if c == 1:
        return shade('land', (y - 80) / 60)
    t = (r - PUPIL) / (IRIS - PUPIL)
    if c == 6:
        return shade('gold', abs(t - 0.45) * 1.7)
    if r < PUPIL + 2:
        return shade('deep', (y - 80) / 60)
    if y < 92 and abs(x - CX) < 46 - (y - 46) * 0.2:
        return shade('steel', (y - 46) / 44)
    return shade('amber', abs(t - 0.45) * 1.7)


def main():
    bit, attr = original()
    word = inside(bit, 40, 0, 240, 32)
    im = Image.new('P', (W, H))
    for y in range(H):
        for x in range(W):
            a = attr[y][x]
            im.putpixel((x, y), paint(x, y, a & 7 if bit[y][x] else a >> 3 & 7, word))
    pal = []
    for r, g, b in PALETTE:
        pal += [round(r * 255 / 7), round(g * 255 / 7), round(b * 255 / 7)]
    im.putpalette(pal + [0] * (768 - len(pal)))
    os.makedirs('art/loading', exist_ok=True)
    im.save('art/loading/screen.png')


if __name__ == '__main__':
    main()
