/* The tilemap: text in the original's letters, and the panel's own tiles. */
#include <string.h>
#include "game.h"
#include "panel/panel.h"

#define FONT  0x7400                    /* 8 bytes for each character, from the space */
#define MAP_AT   ((uint8_t *)0x6000)    /* page PAGE_TILES in slot 3 */
#define TILES_AT ((uint8_t *)0x6C00)

static uint8_t slot_3;

static void open_(void)
{
    slot_3 = ZXN_READ_REG(REG_MMU3);
    ZXN_NEXTREG(REG_MMU3, PAGE_TILES);
}
static void close_(void) { ZXN_NEXTREGA(REG_MMU3, slot_3); }

void colours_put(uint8_t select, uint8_t first, uint8_t n, const uint8_t *c)
{
    ZXN_NEXTREGA(REG_PALETTE_CONTROL, select);
    ZXN_NEXTREGA(REG_PALETTE_INDEX, first);
    do {
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, *c++);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, *c++);
    } while (--n);
}

void *text_clear(void)
{
    uint8_t *m = MAP_AT;

    open_();
    memset(m, 0, 40 * 32 * 2);
    close_();
    return 0;
}

void put_tile(uint8_t x, uint8_t y, uint8_t c, uint8_t colour)
{
    uint8_t *m = MAP_AT + (((uint16_t)y * 40 + x) << 1);

    open_();
    m[0] = c;
    m[1] = colour;
    close_();
}

void print(uint8_t x, uint8_t y, const char *s, uint8_t colour)
{
    for (; *s; ++s, x += 2)
        put_tile(x, y, *s - ' ', colour);
}

uint8_t print_orig(uint8_t x, uint8_t y, uint16_t a, uint8_t n, uint8_t colour, uint8_t wide)
{
    uint8_t c;

    for (; n; --n, ++a, x += wide) {
        orig_copy(&c, a, 1);
        put_tile(x, y, c - ' ', colour);
    }
    return x;
}

void print_bcd(uint8_t x, uint8_t y, uint8_t v, uint8_t colour)
{
    put_tile(x, y, (v >> 4) + 16, colour);
    put_tile(x + 2, y, (v & 15) + 16, colour);
}

/* A letter has the colour of its row: pens 1 to 8. */
static void tiles(void)
{
    static uint8_t font[96 * 8];        /* the original has the first 64 */
    uint8_t n, r, b, i, v, *t = TILES_AT, *f = font;
    uint8_t noise = 0x5A;

    orig_copy(font, FONT, 64 * 8);
    open_();
    for (n = 96; n; --n)
        for (r = 1; r != 9; ++r)
            for (b = *f++, i = 4; i; --i, b <<= 2) {
                v = b & 0x80 ? r << 4 : 0;
                *t++ = b & 0x40 ? v | r : v;
            }
    /* the box, 8 pixels high: pens 9 black, 13 to 15 greys */
    for (n = 0; n != 3; ++n)
        for (r = 0; r != 8; ++r)
            for (i = 0; i != 4; ++i) {
                v = r == 0 || r == 7 ? 0xDD : 0x99;
                if (n == 0 && i == 0)
                    v = (v & 0x0F) | 0xD0;
                if (n == 2 && i == 3)
                    v = (v & 0xF0) | 0x0D;
                *t++ = v;
            }
    for (n = 0; n != 4; ++n)
        for (r = 0; r != 8; ++r)
            for (i = 0; i != 4; ++i) {
                noise = noise * 5 + 23;
                v = noise & 0x40 ? 0xF0 : 0x90;
                v |= noise & 0x20 ? 0x0F : 0x09;
                *t++ = r == 0 || r == 7 ? 0xDD : v;
            }
    memset(t, 0x99, 32);
    close_();
}

void text_start(void)
{
    tiles();
    text_clear();
    colours_put(0x30, 0, 64, text_colours);
    ZXN_NEXTREG(0x6C, 0x00);
    ZXN_NEXTREG(0x6E, 0x20);            /* the map, in bank 5 */
    ZXN_NEXTREG(0x6F, 0x2C);            /* its tiles */
    ZXN_NEXTREG(0x4C, 0x00);            /* pen 0 is transparent */
    ZXN_NEXTREG(0x1C, 0x08);
    ZXN_NEXTREG(0x1B, 0);
    ZXN_NEXTREG(0x1B, 159);
    ZXN_NEXTREG(0x1B, 0);
    ZXN_NEXTREG(0x1B, 255);
    ZXN_NEXTREG(0x6B, 0x81);
}
