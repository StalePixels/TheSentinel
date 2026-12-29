# TheSentinel

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/TheSentinel.nex`. `make release` builds `build/release/TheSentinel.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## This game

`docs/map.md` describes the original, its data and its rules. Read it before you change a rule.

| Part | Files | Where |
|---|---|---|
| the loop of a landscape, the sights, what the rules ask for | `src/play.c` | main memory |
| clock, pages, keys, the scrolling picture | `src/system.c` | main memory |
| tunes and effects | `src/sound/sound.c` | main memory |
| angles, for the rules and the view | `src/view/arc.c` | main memory |
| rules | `src/rules/` | bank 16. `state.c` in main memory |
| view, and the pictures of the title | `src/view/` | bank 17 |
| panel, texts, screens before and after a landscape | `src/panel/` | bank 18 |

`src/game.h` has the pages and the calls between banks. `src/shared.c` has what the banks give each other. `src/rules/rules.h` has the state, and what the rules ask for.

A `static` variable in a bank has no start value: write `static uint8_t x;` and set it in code. `static const` data is fine.

### Rules and picture

The rules change the state and never the screen. They set `changed`, `moved`, `noise` and `ended`, and `play.c` does what these say. The files in `src/rules` also build on a computer with `HOST`, and `test/run.sh` compares them with the original's own code. Run it after each change of a rule. The arithmetic of `ray.c` and `arc.c` is that of the original to the last bit, because one step less can hide a square.

`timers` runs in the frame interrupt, at 50 steps a second at 50 and at 60 Hz. `enemy` gives one enemy its turn in each round of the loop.

### The picture is a panorama

A column of the view is an angle, and so is a row: 16 pixels are 1/256 of a turn. So a turn of the eye is a scroll. `view_yaw` and `view_pitch` are the angles of the top left corner of what the screen shows.

- The buffer on the screen wraps at its edges. `shown_x` and `shown_y` are its place under the screen.
- `pan_ahead` draws a strip of 8 pixels before it is needed and puts it in a queue of 2. `pan_step`, in the interrupt at line 224, moves the picture by 4 pixels and copies the columns of the strip that come into view. Rows go into the buffer at once, under the panel, where the clip window hides them.
- A strip of rows costs almost as much as two, so `rows_ahead` draws two and keeps the second.
- What changes on a square is drawn in the hidden buffer in whole slices, and then copied over or dissolved (`view_square_again`). A new place of the eye redraws all.

### The view

1. `view_eye` works out the yaw and the pitch of all 1024 corners, and makes a list of the squares in sight, the farthest first. No square hides one that is later in the list.
2. `view_find` takes those that touch the part to draw.
3. `view_slice` draws at most 32 columns, one page of Layer 2: the sky, each square, and the objects on it.
4. `polygon` draws a shape with its corners clockwise. Every edge goes from left to right with the same arithmetic, so two shapes with a common edge leave no gap.
5. `look_at` works out the corners of an object once, and `known` says that they are still right. Call `model_forget` when an object changes.

`fast.c` is in assembly, and `fast_c.c` has the same in C for the tests.

### Pages in the game

Slot 0 has the page that a slice goes to. Slot 1 has the list of all squares (`PAGE_CELLS`), and other pages for a moment: a function that maps one puts `PAGE_CELLS` back. Slots 2 and 3 have the tables and what the eye sees. Main memory ends under 0xBB00, and has the interrupt vectors and the stack above it. The interrupt uses the DMA, so nothing else may.

### Colours

`tools/art/colours.py` has the colours of the landscapes, one theme for each number of enemies, the materials of the objects by face, and the light. It writes `src/panel/themes.c` and `src/view/colours.c`. The indexes are in `src/view/model.h`. `tools/art/panel.py` draws the sprites and writes `src/panel/art.c`. `tools/art/loading.py` paints the loading screen.

### Sound

`sound_tick` writes all registers of the three AY chips, 50 times a second. The first chip and a voice of the second have the 4 voices of the tune, the rest of the second an echo, and the third the effects.
