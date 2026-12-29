# The Sentinel Enhancer

A mod of the Spectrum game The Sentinel for the ZX Spectrum Next. It is a new 3D engine that plays the original's 10,000 landscapes, by its rules, from your own copy of the +3 disk. The view is 320 x 256 in 256 colours, and turns as smoothly as the screen can show it. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/title.png" width="320" height="256" alt="The title, with the Sentinel on its stand"> <img src="docs/screenshots/night.png" width="320" height="256" alt="The Sentinel over a landscape at night"> <img src="docs/screenshots/dusk.png" width="320" height="256" alt="The Sentinel at dusk, behind a tree">

You are a robot at the bottom of a landscape, and you cannot walk. The Sentinel stands at the top and turns. What it sees, it drains. Absorb trees for energy, build boulders and new robots, and move your mind from robot to robot, always higher, until you can see the ground that the Sentinel stands on. Then absorb it and take its place.

## Get the game

The game is on SPUN, the Next's package manager: [The Sentinel Enhancer](https://spun.nextbestnetwork.com/catalogue/nnwddz). On a Next with SPUN:

```
.spun get nnwddz
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/nnwddz/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/the_sentinel](https://www.stalepixels.com/dev/spooge/the_sentinel/).

The first run downloads the original disk image through the Next's WiFi and saves it as `The Sentinel.dsk`, beside the NEX. Later runs need no network. You can also put the file there yourself. It is 78080 bytes. The program checks its size and its CRC32 at each start, and never writes over a file that is on the card.

## Play

Open `TheSentinel.nex` in the NextZXOS Browser. Choose the controls with 1 to 4: keys, Sinclair joystick, Kempston joystick, or cursor keys. Type the number of a landscape and press ENTER. 0000 is the first one, and needs no code. A landscape that you win gives you the number and the code of another.

| Key | |
|---|---|
| S, D | turn left, turn right |
| L or K | look up |
| M or SYMBOL SHIFT | look down |
| SPACE | the sights, on and off. The four directions then move the sights, and turn the view at its edges |
| A | absorb what is on the square in the sights |
| R | make a robot, for 3 units of energy |
| B | make a boulder, for 2 |
| T | make a tree, for 1 |
| Q | move to the robot in the sights |
| H | hyperspace: a new robot at a random place that is not higher, for 3 |
| U | turn round |
| P | pause. ENTER goes on |
| Z | tunes, on and off |
| C, V | other colours. X is the landscape's own |
| CAPS SHIFT and SPACE | end the game |

The joystick does the four directions, and its button is SPACE. The keys work too.

A, R, B, T and Q need the sights, and the flat ground of the square must be in view, or the top of a boulder. You build on boulders to get higher. To win, absorb the Sentinel, make a robot on its stand, move to it, and use hyperspace.

The panel shows your energy: a tree is 1, a boulder 2, a robot 3 and a golden robot 15. The box beside it fills with noise when an enemy looks at you: half of it when it sees your head, and all of it when it sees your square and will take your energy.

The enemies wait until you first do something. After that they never stop.

## What is different

- The view has colours, light and distance. It is larger, and it turns by pixels and not in jumps, faster than the original. A new view takes less than a second.
- The enemies keep the original's time, also while you turn. In the original they stood still for a part of each turn.
- The tunes play on the AY chips while the game goes on.
- The preview of a landscape and the end of a game have new pictures.

## Build

You need Docker, with the image `z88dk/z88dk:latest`, git, GNU make and Python 3.9 or later. After a clone:

```
git submodule update --init
make release
```

The result is `build/release/TheSentinel.nex`. The build does not need the original.

`docs/map.md` describes the original, and `test/README.md` the tests. The loading screen is in `gfx/` as a mask: it shows nothing without the original.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
