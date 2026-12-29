#ifndef PANEL_H
#define PANEL_H

#include <stdint.h>

/* art.c and themes.c: tools/art makes them. */
extern const uint8_t sprite_art[5 * 256];
extern const uint8_t sprite_colours[40];
extern const uint8_t text_colours[4 * 32];
extern const uint8_t themes[8 * 512];

/* The tilemap: 40 x 32 tiles of 8 x 8 pixels over the whole display. */
#define WHITE   0x00
#define YELLOW  0x10
#define CYAN    0x20
#define RED     0x30

#define TILE_BOX    96                  /* the frame of the scanner: left, middle, right */
#define TILE_NOISE  99                  /* 4 of them */
#define TILE_BLACK  103

void colours_put(uint8_t select, uint8_t first, uint8_t n, const uint8_t *c);
void put_tile(uint8_t x, uint8_t y, uint8_t c, uint8_t colour);
void print(uint8_t x, uint8_t y, const char *s, uint8_t colour);        /* every second place */
/* n characters at an address of the original. Returns the x after them. */
uint8_t print_orig(uint8_t x, uint8_t y, uint16_t a, uint8_t n, uint8_t colour, uint8_t wide);
void print_bcd(uint8_t x, uint8_t y, uint8_t v, uint8_t colour);

/* Texts of the original. */
#define T_LANDSCAPE  0x6E58, 9
#define T_NUMBER     0x6DF6, 7
#define T_CODE       0x6E62, 17
#define T_PRESS      0x6E7E, 13
#define T_WRONG      0x6E0D, 17
#define T_SENTRIES   0x8B1C, 8
#define T_SENTR      0x8B1C, 5

#endif
