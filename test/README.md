# Tests

`run.sh` runs on a computer and needs no emulator. It runs the original's own code with a Z80 core, gives it and the new code the same input, and compares. It needs a C compiler, `original/The Sentinel.dsk`, a built NEX, and the variable `Z80_CORE`: a folder with `z80.c` and `z80.h` of [superzazu/z80](https://github.com/superzazu/z80). `TS_BUILD` is `release`, the default, or `debug`.

| Part | What is compared |
|---|---|
| `rules/` | the ground, the enemies, the trees and the code of random landscapes. Then random actions and turns of the enemies: after each, all objects, the energy, the clocks of the enemies and the random numbers |
| `view/` | the view of the NEX, as it is compiled, in the Z80 core with the Z80N's instructions, against `src/view/fast_c.c`: the angles of all corners, the squares, and each pixel. The line has the time of each part at 28 MHz, with no waits of the memory |

`run.sh 200` takes more landscapes. With `TS_LOW` set, `build/test/view` draws only low slices, as when the view goes up or down.

`leaks.py` looks for texts and bytes of the original in the release and in the files that git takes.

`next/` runs the NEX on an emulated Next, from an SD card with NextZXOS, with a harness for MAME. `TS_HARNESS` is its folder, with `run.py`. `next/run.py NAME` runs one scenario. A `.scn` has steps for the harness, and a `.lua` plays with the keys and reads the program's variables by their names in the link map.

| Scenario | |
|---|---|
| `start` | the menu, the title, the number, the preview and the first view |
| `win PLAN=file NUMBER=0000` | plays a plan from the menu to the code of the next landscape. `run.sh` builds `build/test/solve`, which makes a plan: `build/test/solve "original/The Sentinel.dsk" 0000 > file` |
| `dead` | the player does nothing until the Sentinel has all the energy. The same landscape comes again |
| `keys` | a wrong code, the sights, pause, colours, tunes and BREAK |
| `pan` | how many frames have a new picture while the view turns, with the enemies awake. `NUMBER` and `CODE` are the landscape. `HZ=60` runs at 60 Hz |
| `shot` | a picture of a landscape |
| `nowifi` | no original, and no answer from the WiFi module |
| `download` | fetches the original from the server, at real speed |
