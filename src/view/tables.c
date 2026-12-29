/* Makes the tables of arc.h from the original's program. */
#include <string.h>
#include "view/arc.h"
#include "view/tables.h"

/* The original keeps the arc tangent of n / 256 as two tables of 257 bytes, and
 * takes the quarters between two entries as the mean of a mean. */
#define ATAN_LOW   0x7000
#define ATAN_HIGH  0x7101
#define DIAGONAL   0x7202               /* for every second n */
#define SINE       0x6D40
#define MODELS     0x6600

static uint16_t entry(const uint8_t *o, uint16_t n)
{
    return o[ATAN_LOW - MODELS + n] | (uint16_t)o[ATAN_HIGH - MODELS + n] << 8;
}

void tables_make(const uint8_t *o)
{
    uint16_t n, a, b, *t = arctan;
    int16_t half;

    for (n = 0; n != 256; ++n) {
        a = entry(o, n);
        b = entry(o, n + 1);
        half = (int16_t)(a - b);
        *t++ = a;
        *t++ = (uint16_t)(a + b + (half >> 1)) >> 1;
        *t++ = (uint16_t)(a + b) >> 1;
        *t++ = (uint16_t)(a + b + ((int16_t)-half >> 1)) >> 1;
    }
    *t = 0x2000;
    for (n = 0; n != 256; ++n)
        stretch[n] = o[DIAGONAL - MODELS + ((n + 1) >> 1)];
    memcpy(sine, o + SINE - MODELS, 129);
    memcpy(model, o, SINE - MODELS + 128);
    inverse[0] = 0xFFFF;
    for (n = 1; n != 1024; ++n)
        inverse[n] = (uint16_t)(0x4000000UL / (1024 + n));
}
