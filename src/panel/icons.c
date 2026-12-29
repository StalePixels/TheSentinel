/* The panel over the view: the energy as sprites, who looks at the player, and the
 * sights. */
#include "game.h"
#include "panel/panel.h"

#define SPR_SIGHTS  0
#define SPR_ENERGY  1
#define ICONS       14                  /* more are never needed: 63 is 4 and 1, or 3, 4 and 1 */
#define ENERGY_Y    0

enum { ICON_TREE, ICON_BOULDER, ICON_ROBOT, ICON_GOLD, ICON_SIGHTS };

void text_start(void);

static void sprite(uint8_t n, uint16_t x, uint8_t y, uint8_t pattern, uint8_t on)
{
    IO_SPRITE_SLOT = n;
    IO_SPRITE_ATTRIBUTE = (uint8_t)x;
    IO_SPRITE_ATTRIBUTE = y;
    IO_SPRITE_ATTRIBUTE = (uint8_t)(x >> 8);
    IO_SPRITE_ATTRIBUTE = on ? 0x80 | pattern : 0;
}

void *panel_start(void)
{
    uint16_t n;
    const uint8_t *s = sprite_art;

    text_start();
    IO_SPRITE_SLOT = 0;
    for (n = sizeof sprite_art; n; --n)
        IO_SPRITE_PATTERN = *s++;
    colours_put(0x20, 0, sizeof sprite_colours / 2, sprite_colours);
    ZXN_NEXTREG(REG_SPRITE_LAYER_SYSTEM, 0x4B);  /* sprites, tilemap, Layer 2, over the border */
    panel_off();
    return 0;
}

void *theme_set(void)
{
    const uint8_t *t = themes + ((uint16_t)theme << 9);

    colours_put(0x10, 0, 128, t);
    colours_put(0x10, 128, 128, t + 256);
    return 0;
}

void *panel_energy(void)
{
    uint8_t e = energy, n = SPR_ENERGY;
    uint16_t x = 4;

    for (; e >= 15; e -= 15, x += 15)
        sprite(n++, x, ENERGY_Y, ICON_GOLD, 1);
    for (; e >= 3; e -= 3, x += 15)
        sprite(n++, x, ENERGY_Y, ICON_ROBOT, 1);
    if (e)
        sprite(n++, x, ENERGY_Y, e == 1 ? ICON_TREE : ICON_BOULDER, 1);
    while (n != SPR_ENERGY + ICONS)
        sprite(n++, 0, 0, 0, 0);
    return 0;
}

/* The box is empty, half full of noise when an enemy sees only the head of the
 * player, and full when it takes energy. */
#define BOX_X  29
#define BOX_W  10
void *panel_watch(void)
{
    static uint8_t r;
    uint8_t n, c;

    for (n = 0; n != BOX_W; ++n) {
        c = TILE_BOX + (n == 0 ? 0 : n == BOX_W - 1 ? 2 : 1);
        if (n && n != BOX_W - 1 && (watch & SEES_BASE || (watch && n < BOX_W / 2))) {
            r = r * 5 + 41 + frames;
            c = TILE_NOISE + (r >> 3 & 3);
        }
        put_tile(BOX_X + n, 0, c, WHITE);
    }
    return 0;
}

void *sights_put(void)
{
    sprite(SPR_SIGHTS, sights_x - 7, sights_y + 16 - 7, ICON_SIGHTS, sights);
    return 0;
}

void *panel_off(void)
{
    uint8_t n;

    for (n = 0; n != SPR_ENERGY + ICONS; ++n)
        sprite(n, 0, 0, 0, 0);
    return 0;
}
