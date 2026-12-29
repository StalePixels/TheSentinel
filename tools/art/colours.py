#!/usr/bin/env python3
"""Makes the colours of the view, src/panel/themes.c, and its tables of light,
src/view/colours.c. Run from the folder of the game.

There is one theme for each number of enemies, from 1 to 8. The indexes are in
src/view/model.h."""
import math

GROUND, SHADES, GROUND_COLOURS, SKY, THINGS = 16, 8, 18, 96, 128

# hue of the flat squares, of the slopes, and of the sky at the horizon and above:
# red, green and blue, 0 to 7
THEMES = [
    dict(flat=(3, 7, 2), slope=(2, 6, 3), low=(4, 6, 7), high=(0, 1, 4)),     # green, day
    dict(flat=(7, 6, 1), slope=(6, 4, 1), low=(7, 5, 3), high=(1, 1, 4)),     # sand, morning
    dict(flat=(7, 2, 1), slope=(6, 2, 2), low=(7, 4, 1), high=(2, 0, 1)),     # red, evening
    dict(flat=(6, 2, 7), slope=(5, 2, 6), low=(6, 3, 5), high=(1, 0, 3)),     # violet, dusk
    dict(flat=(7, 7, 7), slope=(4, 5, 7), low=(5, 6, 7), high=(1, 2, 4)),     # ice
    dict(flat=(1, 6, 7), slope=(1, 4, 6), low=(7, 6, 4), high=(1, 1, 4)),     # sea
    dict(flat=(2, 7, 4), slope=(1, 4, 5), low=(1, 2, 5), high=(0, 0, 1)),     # green, night
    dict(flat=(7, 6, 2), slope=(4, 3, 6), low=(3, 1, 4), high=(0, 0, 1)),     # gold, night
]

# The materials of the things: the darkest and the lightest colour.
MATERIALS = [
    ('metal', (1, 1, 2), (6, 6, 7)), ('joint', (0, 1, 2), (2, 4, 6)), ('visor', (3, 0, 0), (7, 5, 1)),
    ('coat', (0, 0, 2), (2, 3, 7)), ('hood', (1, 0, 2), (5, 2, 6)), ('eyes', (4, 1, 0), (7, 7, 2)),
    ('robe', (2, 0, 0), (7, 2, 1)), ('gold', (2, 1, 0), (7, 6, 1)), ('face', (3, 1, 1), (7, 5, 3)),
    ('leaf', (0, 1, 0), (2, 6, 1)), ('bark', (1, 0, 0), (4, 2, 1)), ('rock', (1, 1, 1), (6, 6, 5)),
    ('thorn', (2, 0, 1), (7, 3, 4)), ('stone', (1, 1, 2), (7, 7, 6)), ('plate', (2, 1, 2), (5, 5, 6)),
]
NAMES = [m[0] for m in MATERIALS]
# The material of each face of each type, in the order of the model: a name, then the
# numbers of its faces. What is not named has the first material.
FACES = [
    (27, 'metal', {'joint': (2, 3, 4, 5, 6, 16, 17, 20, 21), 'visor': (19, 26)}),
    (25, 'coat', {'hood': (0, 1, 2, 3, 12, 14, 15, 17, 18, 19, 20), 'eyes': (21, 22, 23, 24)}),
    (15, 'leaf', {'bark': (3, 4, 5, 6)}),
    (10, 'rock', {}),
    (25, 'thorn', {'eyes': (14, 15, 16, 21, 22), 'bark': (1, 2, 3, 4, 5)}),
    (35, 'robe', {'gold': (0, 1, 2, 4, 5, 6, 7, 16, 17, 18, 24, 25, 26, 27, 32, 33, 34),
                  'face': (3, 19, 20, 21, 22, 23, 28, 29, 30, 31)}),
    (11, 'stone', {'plate': (4, 5, 6, 7)}),
]

SUN = 0x28 / 256 * 2 * math.pi          # where the light comes from
HEIGHT = math.radians(50)


def lit(yaw, tilt):
    """How much light falls on a face that looks to `yaw` and `tilt`: 0 to 1."""
    dot = math.cos(tilt) * math.cos(yaw - SUN) * math.cos(HEIGHT) + math.sin(tilt) * math.sin(HEIGHT)
    return max(0.0, min(1.0, 0.42 + 0.58 * dot))


def level(v):
    return max(0, min(7, int(v + 0.5)))


def mix(a, b, t):
    return tuple(x + (y - x) * t for x, y in zip(a, b))


def rgb9(c):
    r, g, b = map(level, c)
    if (r, g, b >> 1) == (7, 0, 3):     # 0xE3 is transparent
        g = 1
    return r, g, b


def theme(t):
    pal = [(0, 0, 0)] * 256
    pal[8:11] = (7, 6, 2), (6, 3, 0), (3, 1, 1)     # the letters of the title
    pal[11:15] = (3, 3, 4), (5, 5, 6), (7, 7, 7), (7, 7, 4)     # stars
    pal[15] = (7, 7, 7)
    for far in range(4):
        haze = (0, 0.2, 0.38, 0.52)[far]
        for odd in range(2):
            base = GROUND + far * GROUND_COLOURS + odd * (SHADES + 1)
            flat = mix((0, 0, 0), t['flat'], (0.95, 0.62)[odd])
            pal[base] = rgb9(mix(flat, t['low'], haze))
            for s in range(SHADES):
                k = (0.18 + 0.72 * s / 7) * (1, 0.86)[odd]
                pal[base + 1 + s] = rgb9(mix(mix((0, 0, 0), t['slope'], k), t['low'], haze))
    for n in range(32):                 # 9 rows below the horizon, then up
        k = max(0.0, (n - 9) / 22)
        c = mix(t['low'], t['high'], k ** 0.8)
        if n < 9:
            c = mix(t['high'], t['low'], (n / 9) ** 2)
        pal[SKY + n] = rgb9(c)
    for m, (_, dark, light) in enumerate(MATERIALS):
        for s in range(SHADES):
            pal[THINGS + m * SHADES + s] = rgb9(mix(dark, light, s / 7))
    return pal


def nxp(pal):
    return b''.join(bytes((r << 5 | g << 2 | b >> 1, b & 1)) for r, g, b in pal)


def table(name, dims, values, per):
    rows = [values[i:i + per] for i in range(0, len(values), per)]
    body = ',\n'.join('    ' + ', '.join(map(str, r)) for r in rows)
    return f'const uint8_t {name}{dims} = {{\n{body}\n}};\n'


def main():
    data = b''.join(nxp(theme(t)) for t in THEMES)
    with open('src/panel/themes.c', 'w') as f:
        f.write('/* Written by tools/art/colours.py: the colours of the view for 1 to 8 enemies. */\n#include "panel/panel.h"\n\n')
        f.write(table('themes', f'[{len(data)}]', list(data), 16))
    light = []
    for sz in range(-3, 4):
        for sx in range(-3, 4):         # the normal is (-sx, 1, -sz)
            yaw, flat = math.atan2(-sx, -sz), math.hypot(sx, sz)
            light.append(round(7 * lit(yaw, math.atan2(1, flat))))
    face = [round(7 * lit(y / 16 * 2 * math.pi + math.pi / 16, math.radians(-90 + 180 * (t + 0.5) / 8)))
            for y in range(16) for t in range(8)]
    kinds = []
    for count, first, others in FACES:
        k = [NAMES.index(first)] * count
        for name, faces in others.items():
            for f in faces:
                k[f] = NAMES.index(name)
        kinds += k
    with open('src/view/colours.c', 'w') as f:
        f.write('/* Written by tools/art/colours.py. */\n#include "view/view.h"\n\n')
        f.write('/* The light on a slope: rise along x and z, from -3 to 3. */\n')
        f.write(table('light', '[49]', light, 7))
        f.write('\n/* The light on a face, by the way it looks: 16 parts of a turn, 8 of up and down. */\n')
        f.write(table('face_light', '[128]', face, 8))
        f.write('\n/* The material of each face, type after type. */\n')
        f.write(table('face_material', f'[{len(kinds)}]', kinds, 16))


if __name__ == '__main__':
    main()
