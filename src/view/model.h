#ifndef MODEL_H
#define MODEL_H
#include <stdint.h>

/* The palette of the view. tools/art/colours.py makes it. */
#define COLOUR_GROUND   16      /* 4 distances: flat, 8 slopes, and both again darker */
#define SHADES          8
#define GROUND_COLOURS  18
#define COLOUR_SKY      96      /* 32, from the bottom to the top */
#define COLOUR_THINGS   128     /* 15 materials of 8 shades */

void model_draw(uint8_t n);             /* object n, in the slice */
/* The angles of an object stay the same until the eye moves or the object changes. */
void model_forget(uint8_t n);
void models_forget(void);
/* The way that each face of the models looks. Once. */
void models_start(void);
#endif
