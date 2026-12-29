# The original

The Sentinel for the ZX Spectrum, on a +3 disk: 78080 bytes, CRC32 `5665C629`. It is a conversion of a 6502 program: its variables are at 0x6000 to 0x60FF where the 6502 has its zero page, and its tables and objects are arrays with one byte for each index.

`tools/map/map.json` has every part of the file, `tools/map/check.py` decodes it, and `gfx/pictures.json` says where the program's bytes are.

## From the disk to memory

| Track | |
|---|---|
| 1 | the directory, and four files: two BASIC programs, the loading screen, the loader |
| 2 to 5 | the rest of the files |
| 31 to 38 | the game, with no directory entry: 67 sectors from sector 1 of track 31 |
| all others in the image | filler, 0xE5 |

- The file `SENTINEL.001` has a +3DOS header of 128 bytes and then the loading screen, 6912 bytes.
- The loader reads the 67 sectors to 0x6600 to 0xEBFF, as they are, and jumps to 0xDD00.
- 0xDD00 is the menu: it writes text in the border while the loading screen shows. A key from 1 to 4 chooses the controls, and the game starts at 0x7600.
- The game copies 0xE500 to 0xFD00 (effects), 0xC4AA to 0x6F00 and 0xC3FF to 0x6CA0 (tables of the plotter). It keeps the tile map at 0x6100 and the objects at 0xF800.

Nothing is packed or scrambled. In the file, address `a` is at the pieces of the region `program`, from 0x6600.

## The landscape

The number has 4 decimal digits, 0000 to 9999. The ground has 32 x 32 corners and so 31 x 31 squares. A corner has a height from 1 to 11.

### Random numbers

A register of 40 bits, shifted left by 8 for each number. The new low byte is (bits 12 to 19) XOR (bits 25 to 32), and the number is the new top byte. A landscape starts with the low two digits in the lowest byte, the high two in the next, 1 in the third and 0 in the others.

A random pair of decimal digits is two numbers: the low half of the first and the high half of the second, each less 6 when it is above 9.

A "middle" number is one number `r`: `(r & 7) + (r >> 3 & 15)`.

### The ground

1. 81 numbers are taken and not used.
2. The scale is a middle number + 14. For landscape 0000 it is 24.
3. Each corner gets a number, from z = 31 down, and in a row from x = 31 down.
4. Twice: each row, from z = 31 down, then each column, from x = 31 down, is evened out. Corner `n` becomes the mean of corners `n` to `n + 3`. A line goes on at its start, and a corner that has changed is not used again for the end of the line.
5. The height is ((value - 128) * scale / 256, towards zero for positive values and down for negative ones) + 6, at least 0, then + 1, at most 11.
6. Twice, rows and then columns as before: a corner above both neighbours comes down to the higher of the two, and one below both goes up to the lower. This goes from corner 31 down to 0, with the neighbour after it already changed.

The slope of a square comes from its four corners:

| Slope | |
|---|---|
| 0 | flat |
| 1, 5, 9, 13 | an even slope towards one side |
| 2, 3, 6, 7, 10, 11, 14, 15 | one corner is different: two triangles |
| 4, 12 | the rest |

A byte of the map has the height in its high half and the slope in the low half. From 0xC0 on, it is the number of the top object on the square.

### The enemies

The first digits of the number give a base, `land >> 12` + 2. A random number gives a count of zeros: those in front of its lower 7 bits, 7 when they are all zero, and inverted when the top bit is set. Base + zeros must be below 8, or it is tried again. One more than that is the number of enemies, with a limit: the tens of the number + 1 while the thousands and hundreds are 0, and always 8 at most. Landscape 0000 has one.

The ground has 8 x 8 blocks of 4 x 4 squares, and 3 at the far edges. Each block has its highest flat square, the last one of them in reading order. Each enemy takes a random block of those with the greatest height that is left, by a number masked to the next power of two. The block and its eight neighbours are then empty for the others. The neighbours are by number, so those of a block at an edge are at the other edge, one row on. When no block has the height, it goes down by one.

The first enemy is the Sentinel, on a pedestal. The others are sentries. Each gets a first wait of `(r >> 1 & 63) | 5`, and turns by +20, or by -20 when `r` is odd.

### The player and the trees

The player's robot goes to a random flat square lower than the height of the last block and lower than 6. For landscape 0000 it is at 8, 17. The player has 10 units of energy.

There is a middle number + 10 of trees, 48 less 3 for each enemy at most, below the height of the last block.

A random place is x and z, each below 31. After 255 places that do not fit, the limit goes up by one, to 11. Each placed object takes one more number for its direction: `(r & 0xF8) + 0x60`.

### The entry code

After the trees, 38 pairs of digits are not used. The next four are the code. One more follows. Landscape 0000 needs no code.

## The objects

There are 64. A new one gets the highest free number.

| Type | | Energy |
|---|---|---|
| 0 | robot | 3 |
| 1 | sentry | 3 |
| 2 | tree | 1 |
| 3 | boulder | 2 |
| 4 | meanie | 1 |
| 5 | the Sentinel | 4 |
| 6 | pedestal | 0 |

An object has a square, a height of its eyes in 1/256, a direction in 1/256 of a turn and a pitch. On the ground the eyes are at height + 0xE0/256. On a boulder they are 0x80/256 above its own, and on a pedestal 1 above. Nothing else can carry an object. Energy counts up to 63 and wraps.

## The eye

### Angles

0 is along +z and a quarter of a turn is along +x. The angle of two lengths is the arc tangent of the shorter by the longer. Its table has 257 entries for 0 to 1. The quarters between two entries `a` and `b` are `(a + b + (a - b) / 2) / 2`, `(a + b) / 2` and `(a + b + (b - a) / 2) / 2`. The distance is the longer length + (the shorter one * table / 256) / 2.

The view shows angles and not a flat projection: 12 pixels across for 1/256 of a turn, and 16 rows. The pitch goes from -51 to 53, and the sideways view is 20/256 of a turn.

### A line of sight

A line starts at the eye, in the middle of its square, and goes in steps of 1/16. Sine and cosine are x - x³/6 and 1 - x²/2. After each step:

- It is over when it leaves the squares 0 to 30.
- Over a flat square, it goes on while it is above the ground. Under the surface it ends. The square counts when the line is less than half a square deep and goes down, and is not the square of the eye.
- Over a slope, it ends below the surface of the triangle that it is over, and the square never counts. A square with slope 4 or 12 counts as passed while the line is above its lowest corner.
- A boulder is a surface 0x60/256 under its eyes, for a line within a quarter of a square of the middle. The line may then also go up. A pedestal is a surface 0x20/256 above its eyes, within 0x64/256 of the middle, and the line must be less than 0x10/256 deep. Beside them, the line meets something solid.
- A tree hides what is behind it when the line is inside its cone.

An object is seen when the line comes over its square. A robot is looked at twice: at its eyes, and 0xE0/256 lower, at its square. All others are looked at only at the square.

## What the player can do

The sights move by 1/8 of a unit of angle in each 1/50 s. At the edges the view turns by 8, or 4 up and down.

| Key | |
|---|---|
| S, D | turn left, right |
| L or K, and M or SYMBOL SHIFT | look up, down |
| SPACE | the sights |
| A | absorb |
| Q | go to another robot |
| R, T, B | make a robot, a tree, a boulder |
| H | hyperspace, for 3 units |
| U | turn round |
| P, ENTER | pause, and go on |
| X, C, V | colours: those of the landscape, one back, one on |
| Z | tunes on or off |
| CAPS SHIFT + SPACE | end the game |

2 on the menu is the Sinclair joystick (6 to 0), 3 Kempston, and 4 the cursor keys with 0.

- An action needs a square that counts for the line through the sights. H and U need no sights.
- A new robot looks at the player. Things can be put on flat ground, a boulder or a pedestal.
- Only the top object of a square can be absorbed, and no pedestal. Once the Sentinel is gone, nothing can be absorbed.
- Hyperspace goes to a random place that is not higher than the player. With less than 3 units it ends the game. From the Sentinel's own square it wins.
- The energy that is left is added to the number of the landscape. The game then shows that number and its code.

## The enemies' clocks

They stand still until the player first does something. A tick is 256/205 of 1/50 s, and every third tick takes one from the clocks `drain`, `turn` and `wait` of each enemy, down to 1. So a unit is 75 ms.

The enemies take turns, from number 7 down to 0. An enemy does nothing while its `wait` is 2 or more. Then `wait` is 4, and it does the first of these that applies:

1. **It has a meanie.** While the target is more than 10 to either side of it, the meanie turns by 8 and `wait` is 10. When it sees the player's robot, the player goes to hyperspace. Otherwise it is a tree again.
2. **It has eaten.** One unit becomes a tree at a random place. This goes on when the enemy itself is gone.
3. **It could not make a meanie.** It takes a boulder, or something on another object, and does not look for robots.
4. **It has a target that it still sees**, or it finds a robot, from number 63 down. A robot with a tree in front of its eyes is not found. One whose square is in sight is taken at once. The player is also a target when only the head is in sight, unless a meanie failed for it.
   - The first time, `drain` is 120. When it is down to 1:
   - With the square in sight, it takes one unit: from the player, or a robot becomes a boulder, a boulder a tree, and a tree goes. `wait` is 30.
   - With only the head in sight, it makes a meanie of a tree that is less than 10 squares from the target in x and in z, and whose square it sees within 40/256 of a turn. `wait` is 50. After the first failure it does step 3 next, and after the second it forgets the target.
5. **It sees a boulder or a tree on something.** It takes one unit, as above, and `wait` is 30.
6. **`turn` is below 2.** It turns by its speed, and `turn` is 200.

It sees 20/256 of a turn at once. The player with no energy who has to give one is dead.

A fault: when the target of a meanie is no robot any more, the meanie goes by the angle of whatever anybody looked at last.

## The models

Ten types, of which 0 to 6 are the objects and 7 to 9 are parts of the title. For each type there is the first corner and the first face. A corner has an angle, a distance and half a height, with its sign in bit 7. A face has a kind and the address of a list of its 3 or 4 corners, with 0x40 added to each, and the first one again at the end. The kind has bit 0 set for 4 corners, a colour in bits 1 to 5, and bit 7 for the second part. Types with an order of 0 are drawn in one go. The others are drawn first without the second part and then with it when the eye is lower (1, 3), or when the front looks away (2).

## The sound

| When | Tune |
|---|---|
| the end of the game | 0 |
| another robot | 1 |
| hyperspace | 2 |
| a landscape is won | 3 |
| turning round | 4 |

A tune is a list of pairs, to 0xFF: a note for the next of 4 voices, and the time to the next pair in ticks of 14.07 ms. A note `n` has 3546900 / (77.7 * n) Hz. Its pulse is n / 8 wide, and gets one narrower every 4 ticks.

| Effect | |
|---|---|
| an enemy turns | 70 pulses with random gaps, wider and wider, 151 ms |
| a meanie turns | 6 changes of the speaker, 47 ms apart |
| a wrong action, or lost energy | 155 pulses at 2.3 kHz, narrower and narrower, 66 ms |
| an enemy sees the player | a burst in each frame, with a length that goes up and down. The box in the panel has noise: half of it for the head, all of it for the square |
