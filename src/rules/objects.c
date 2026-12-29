/* Objects: new ones, their places, and their energy. */
#include "rules/rules.h"

/* 40 bits that shift left by 8. The new byte is two of the others, moved. */
uint8_t random8(void)
{
    uint8_t in = (uint8_t)(rnd[2] << 4 | rnd[1] >> 4) ^ (uint8_t)(rnd[4] << 7 | rnd[3] >> 1);

    rnd[4] = rnd[3];
    rnd[3] = rnd[2];
    rnd[2] = rnd[1];
    rnd[1] = rnd[0];
    rnd[0] = in;
    return rnd[4];
}

/* Two decimal digits. 0 to 5 are more probable than 6 to 9. */
uint8_t random_bcd(void)
{
    uint8_t low = random8() & 0x0F, high;

    if (low >= 10)
        low -= 6;
    high = random8() & 0xF0;
    if (high >= 0xA0)
        high -= 0x60;
    return high | low;
}

uint8_t object_new(uint8_t type)
{
    uint8_t n = OBJECTS;

    do {
        --n;
        if (ob.under[n] == NOBODY) {
            ob.type[n] = type;
            return n;
        }
    } while (n);
    return NOBODY;
}

uint8_t object_put(uint8_t n, uint8_t x, uint8_t z)
{
    uint8_t *t = tile + TILE(x, z), below;
    uint16_t y;

    if (*t >= TILE_OBJECT) {
        below = *t & 0x3F;
        if (ob.type[below] == PEDESTAL)
            y = 0x100;
        else if (ob.type[below] == BOULDER)
            y = 0x80;
        else
            return 0;
        y += (uint16_t)ob.y[below] << 8 | ob.yf[below];
        ob.under[n] = ON_TOP | below;
    } else {
        ob.under[n] = 0;
        y = (uint16_t)(*t >> 4) << 8 | 0xE0;
    }
    ob.x[n] = x;
    ob.z[n] = z;
    ob.y[n] = (uint8_t)(y >> 8);
    ob.yf[n] = (uint8_t)y;
    *t = TILE_OBJECT | n;
    ob.pitch[n] = 0xF5;
    ob.yaw[n] = (random8() & 0xF8) + 0x60;
    return 1;
}

uint8_t object_scatter(uint8_t n, uint8_t top)
{
    uint8_t tries = 255, x, z, t;

    for (;;) {
        do {
            do
                x = random8() & 31;
            while (x == 31);
            do
                z = random8() & 31;
            while (z == 31);
            t = tile[TILE(x, z)];
            if (t < TILE_OBJECT && !(t & 15) && (t >> 4) < top)
                return object_put(n, x, z);
        } while (--tries);
        if (++top >= 12)
            return 0;
    }
}

void object_take(uint8_t n)
{
    uint8_t *t = tile + TILE(ob.x[n], ob.z[n]);

    if (ob.under[n] & ON_TOP)
        *t = TILE_OBJECT | ob.under[n];
    else
        *t = ob.y[n] << 4;
    ob.under[n] = NOBODY;
}

static const uint8_t worth[TYPES] = { 3, 3, 1, 2, 1, 4, 0 };

uint8_t energy_add(uint8_t type)
{
    energy = (energy + worth[type]) & 0x3F;
    return 1;
}

uint8_t energy_spend(uint8_t type)
{
    if (energy < worth[type])
        return 0;
    energy -= worth[type];
    return 1;
}
