#!/usr/bin/env python3
"""Decodes every item of map.json from original/ and writes what it finds to build/map.

    tools/map/check.py

It stops when an item is outside the file, when two items share a byte, when the
region of gfx/pictures.json has other bytes than the map at an address, or when a
pointer leads to something that is not there. Then it lists the bytes of the file
that are in no item. docs/map.md says what they are."""
import json
import os
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
os.chdir(ROOT)
OUT = 'build/map'
FIRST = 0x6600
data = open('original/The Sentinel.dsk', 'rb').read()
items = json.load(open('tools/map/map.json'))


def fail(text):
    sys.exit('check.py: ' + text)


def body(item):
    return b''.join(data[p['offset']:p['offset'] + p['length']] for p in item['pieces'])


owner, memory = {}, {}
for it in items:
    for p in it['pieces']:
        if p['offset'] + p['length'] > len(data):
            fail(it['id'] + ' is outside the file')
        for o in range(p['offset'], p['offset'] + p['length']):
            if o in owner:
                fail('%s and %s share the byte at %d' % (it['id'], owner[o], o))
            owner[o] = it['id']
    if 'address' in it and it['id'] != 'loader/code':
        a = int(it['address'], 16)
        for n, v in enumerate(body(it)):
            memory[a + n] = v
by = {it['id']: it for it in items}
if len(by) != len(items):
    fail('two items have the same id')

region = json.load(open('gfx/pictures.json'))['regions'][0]
at = int(region['first'], 16)
for p in region['pieces']:
    for o in range(p['offset'], p['offset'] + p['length']):
        if memory.get(at) != data[o]:
            fail('the region and the map differ at 0x%04X' % at)
        at += 1


def m(a, n=1):
    return bytes(memory[a + i] for i in range(n))


def picture(name, bits, width):
    im = Image.new('1', (width, len(bits) // width))
    im.putdata(bits)
    im.save(os.path.join(OUT, name + '.png'))


os.makedirs(OUT, exist_ok=True)
# the loading screen
scr = body(by['loading/screen'])
if len(scr) != 6912:
    fail('the loading screen has %d bytes' % len(scr))
picture('loading', [scr[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - (x & 7)) & 1
                    for y in range(192) for x in range(256)], 256)
# the letters, 16 in a row
for name in ('font/main', 'font/small'):
    f = body(by[name])
    n = len(f) // 8
    picture(name.replace('/', '-'), [f[(r * 16 + c) * 8 + y] >> (7 - x) & 1 for r in range(n // 16) for y in range(8)
                                     for c in range(16) for x in range(8)], 128)
# the texts
with open(os.path.join(OUT, 'texts.txt'), 'w') as f:
    for name in ('text/pieces', 'text/menu', 'text/sentries'):
        f.write(name + '\n' + ''.join(chr(c) if 32 <= c < 127 else '.' for c in body(by[name])) + '\n')
# the models: each face has 3 or 4 corners of its own type
corner, face = m(0x6600, 11), m(0x660B, 11)
lists = [(int(by[n]['address'], 16), len(body(by[n]))) for n in ('models/face_corners', 'models/face_corners_2')]
shapes = open(os.path.join(OUT, 'models.txt'), 'w')
for t in range(10):
    corners = corner[t + 1] - corner[t]
    for n in range(face[t], face[t + 1]):
        a, count = m(0x69C0 + n)[0] << 8 | m(0x6920 + n)[0], (m(0x6880 + n)[0] & 1) + 3
        if not any(s <= a <= s + size - count - 1 for s, size in lists):
            fail('face %d has its corners outside the list' % n)
        c = [v & 63 for v in m(a, count + 1)]
        if c[0] != c[-1] or max(c) >= corners:
            fail('face %d of type %d has corners that are not there' % (n, t))
        shapes.write('type %d face %d: %s\n' % (t, n - face[t], c[:-1]))
shapes.close()
# the tables grow, and the angles go from 0 to an eighth of a turn
atan = [m(0x7000 + n)[0] | m(0x7101 + n)[0] << 8 for n in range(257)]
if atan != sorted(atan) or atan[0] or atan[256] != 0x2000:
    fail('the arc tangents are not a rising table from 0 to 0x2000')
sine = body(by['tables/sine'])
if list(sine) != sorted(sine):
    fail('the sines do not rise')
# the tunes: pairs of a note and a time, to 0xFF
with open(os.path.join(OUT, 'tunes.txt'), 'w') as f:
    for n in range(5):
        a = m(0xBC37 + 2 * n)[0] | m(0xBC38 + 2 * n)[0] << 8
        if not 0xE763 <= a < 0xE7CA:
            fail('tune %d is not with the tunes' % n)
        notes = []
        while m(a)[0] != 0xFF:
            notes.append((m(a)[0], m(a + 1)[0]))
            a += 2
        f.write('tune %d: %s\n' % (n, notes))

print('%d items, all as the map says' % len(items))
o = 0
while o < len(data):
    if o in owner:
        o += 1
        continue
    e = o
    while e < len(data) and e not in owner:
        e += 1
    print('in no item: %d:%d, %s' % (o, e - o, 'all 0x%02X' % data[o] if len(set(data[o:e])) == 1 else 'data'))
    o = e
