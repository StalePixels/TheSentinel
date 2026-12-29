/* The pictures that are not of a landscape: letters of blocks, as high as a step,
 * and one large figure on its stand. */
#include "game.h"
#include "view/arc.h"
#include "view/view.h"
#include "view/model.h"

#define FONT         0x7400             /* of the original: 8 bytes for a character, from the space */
#define NAME_1       0xAE5F             /* its name: a word of 3 letters, 2 codes, a word of 8 */

#define COLOUR_TOP   8                  /* the letters: from above, the front, the side */
#define COLOUR_FRONT 9
#define COLOUR_SIDE  10

static uint8_t shape_[8];

/* A point of the letters: x in 1/2 squares, height and z in squares. */
static void point(uint8_t n, uint8_t x, uint8_t y, uint8_t z)
{
    uint16_t a = arc_of((int16_t)(((uint16_t)x << 7) - eye_x), (int16_t)(((uint16_t)z << 8) - eye_z));

    vx[n] = (int16_t)(a - slice_yaw);
    vy[n] = (int16_t)(slice_pitch - arc_up((int16_t)(((uint16_t)y << 8) - eye_y), arc_length()));
}

static void face(uint8_t colour)
{
    poly_n = 4;
    poly_colour = colour;
    polygon();
}

/* One character: its left edge in half squares, and the z of its foot. */
static void letter(uint8_t c, uint8_t x, uint8_t z)
{
    uint8_t row, bits, col, end, i;

    MAP_1(PAGE_ORIG);
    for (row = 0; row != 8; ++row)
        shape_[row] = ((uint8_t *)0x2000)[FONT - 0x6600 + ((uint16_t)(uint8_t)(c - 32) << 3) + row];
    for (row = 0; row != 8; ++row) {
        bits = shape_[row];
        i = z + 7 - row;
        for (col = 0; col != 8; col = end) {
            end = col + 1;
            if (!(bits & (0x80 >> col)))
                continue;
            while (end != 8 && bits & (0x80 >> end))
                ++end;
            /* the side at the right, then the front, then the top */
            point(0, x + end, 3, i);
            point(1, x + end, 3, i + 1);
            point(2, x + end, 1, i + 1);
            point(3, x + end, 1, i);
            face(COLOUR_SIDE);
            point(0, x + col, 3, i);
            point(1, x + end, 3, i);
            point(2, x + end, 1, i);
            point(3, x + col, 1, i);
            face(COLOUR_FRONT);
            point(0, x + col, 3, i + 1);
            point(1, x + end, 3, i + 1);
            point(2, x + end, 3, i);
            point(3, x + col, 3, i);
            face(COLOUR_TOP);
        }
    }
}

static void stars(void)
{
    uint8_t n, x, y, r = 77;

    for (n = 0; n != 6; ++n) {
        r = r * 5 + 41 + (uint8_t)(slice_yaw >> 6);
        x = r & 31;
        r = r * 5 + 41;
        y = r;
        if (y < 240)
            SLICE_AT[(uint16_t)x << 8 | y] = 11 + (r >> 3 & 3);
    }
}

/* Objects 0 and 1 stand in for the figure and its stand. */
static void figure(uint8_t type, uint8_t yaw)
{
    eye_x = 0x8080;
    eye_y = 0x8000;
    eye_z = 0x8000;
    ob.type[0] = type;
    ob.type[1] = PEDESTAL;
    ob.x[0] = ob.x[1] = 0x80;
    ob.z[0] = ob.z[1] = 0x84;
    ob.y[0] = 0x80;
    ob.y[1] = 0x7F;
    ob.yf[0] = ob.yf[1] = 0x6A;
    ob.yaw[0] = yaw;
    ob.yaw[1] = yaw;
    models_forget();
    MAP_1(PAGE_SHAPES);
    model_draw(1);
    model_draw(0);
}

void *title_all(void)
{
    static uint8_t letters[13];         /* it is copied through slot 1 */
    uint8_t n, i, c;
    uint16_t x, side_yaw;

    slice_w = SLICE_W;
    slice_h = VIEW_H_;
    for (n = 0; n != 240; ++n)
        sky_column[n] = title_what == TITLE_KILLER ? 0 : COLOUR_SKY + (n >> 3);
    if (title_what == TITLE_CODE)
        for (n = 0; n != 4; ++n) {
            letters[5 + (n << 1)] = '0' + (secret[n] >> 4);
            letters[6 + (n << 1)] = '0' + (secret[n] & 15);
        }
    else
        orig_copy(letters, NAME_1, sizeof letters);
    side_yaw = title_what == TITLE_KILLER ? 0 - (VIEW_W / 2) * 16 : 0 - (VIEW_W - 44) * 16;
    for (x = 0; x != VIEW_W; x += SLICE_W) {
        MAP_0((shown == PAGE_BUF_0 ? PAGE_BUF_1 : PAGE_BUF_0) + (uint8_t)(x >> 5));
        sky();
        slice_yaw = x << 4;
        stars();
        if (title_what != TITLE_KILLER) {
            eye_x = 0x0080;
            eye_y = 96 << 8;
            eye_z = 0xAC80;
            slice_yaw = 0xFE80 + (x << 4);
            slice_pitch = ((uint16_t)(uint8_t)-39 << 8) + 4320 + 0x0060;
            if (title_what == TITLE_NAME)
                for (i = 0; i != 3; ++i)
                    letter(letters[i], 8 + (i << 3), 21);
            for (i = 0; i != 8; ++i)
                letter(letters[5 + i], i << 3, 7);
        }
        slice_yaw = side_yaw + (x << 4);
        slice_pitch = 120 * 16;
        c = title_what == TITLE_NAME ? SENTINEL : title_what == TITLE_CODE ? ROBOT : killer;
        figure(c, 0x80 + (title_what == TITLE_KILLER ? 0 : 0x10));
    }
    MAP_1(PAGE_CELLS);
    return 0;
}

/* Stars in the hidden buffer, where it has nothing but sky. */
void *sky_night(void)
{
    uint8_t x, n, r = 13, y, *p;

    for (x = 0; x != VIEW_W / SLICE_W; ++x) {
        MAP_0((shown == PAGE_BUF_0 ? PAGE_BUF_1 : PAGE_BUF_0) + x);
        for (n = 0; n != 10; ++n) {
            r = r * 5 + 41 + x;
            y = r;
            r = r * 5 + 41;
            if (y >= 240)
                continue;
            p = SLICE_AT + ((uint16_t)(r & 31) << 8) + y;
            if (*p >= COLOUR_SKY && *p < COLOUR_THINGS)
                *p = 11 + (r >> 5 & 3);
        }
    }
    return 0;
}
