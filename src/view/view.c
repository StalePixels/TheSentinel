/* The landscape and its objects, as angles from the eye, and the drawing of one
 * slice of them, from the farthest to the nearest. */
#include <string.h>
#include "rules/rules.h"
#include "view/arc.h"
#include "view/view.h"
#include "view/model.h"

uint16_t slice_yaw, slice_pitch;
uint8_t slice_w, slice_h;
static uint16_t eye_cell;               /* the square that the eye is on */

#define HI(v) ((uint8_t)((v) >> 8))

static void corners(void)
{
    uint8_t x, z;
    uint8_t *h = ground;
    uint16_t *yaw = corner_yaw, *pitch = corner_pitch, a = 0 - eye_x, b = 0 - eye_z;

    for (z = 32; z; --z, b += 0x100)
        for (x = 32, a = 0 - eye_x; x; --x, a += 0x100) {
            *yaw++ = arc_of(a, b);
            *pitch++ = arc_up((int16_t)(((uint16_t)*h++ << 8) - eye_y), arc_length());
        }
}

/* Is the eye above a plane through a corner of height h? The plane rises sx and sz
 * for each square, and the eye is ex and ez half squares away. */
static uint8_t above(int16_t up, int8_t sx, int8_t sz, int16_t ex, int16_t ez)
{
    if (sx)
        up -= sx * ex;
    if (sz)
        up -= sz * ez;
    return up > 0;
}

static uint8_t shade(int8_t sx, int8_t sz)
{
    if (sx > 3) sx = 3;
    if (sx < -3) sx = -3;
    if (sz > 3) sz = 3;
    if (sz < -3) sz = -3;
    return light[(uint8_t)((sz + 3) * 7 + sx + 3)];
}

static cell_t *cell;
static int16_t from_x, from_z;          /* from the first corner to the eye, in half squares */

static void one_cell(uint8_t x, uint8_t z, uint8_t base)
{
    uint16_t at = TILE(x, z), y0 = corner_yaw[at], d;
    int16_t lo = 0, hi = 0, e, up;
    uint8_t *h = ground + at, h0 = h[0], h1 = h[1], h2 = h[33], h3 = h[32], n, top, bottom, p;
    static const uint8_t next[3] = { 1, 33, 32 };
    int8_t ax, az, bx, bz;

    for (n = 0, top = bottom = HI(corner_pitch[at]) + 0x80; n != 3; ++n) {
        d = at + next[n];
        e = (int16_t)(corner_yaw[d] - y0);
        if (e < lo)
            lo = e;
        if (e > hi)
            hi = e;
        p = HI(corner_pitch[d]) + 0x80;
        if (p > top)
            top = p;
        if (p < bottom)
            bottom = p;
    }
    cell->yaw = HI(y0 + lo);
    cell->wide = HI(y0 + hi) - cell->yaw;
    cell->top = top;
    cell->bottom = bottom;
    if ((x ^ z) & 1)
        base += SHADES + 1;
    up = (int16_t)(eye_y - ((uint16_t)h0 << 8)) >> 1;   /* in 1/128: from_x has halves */
    if (h0 == h1 && h0 == h2 && h0 == h3) {
        cell->colour = cell->colour_2 = up > 0 ? base : 0;
    } else {
        base += 1;
        up = (int16_t)(eye_y - ((uint16_t)h0 << 8));
        ax = h1 - h0;
        bz = h3 - h0;
        if (h0 + h2 == h1 + h3) {
            cell->colour = above(up, ax, bz, from_x, from_z) ? base + shade(ax, bz) : 0;
            cell->colour_2 = cell->colour;
        } else if (h1 == h3 && (h0 == h1 || h2 == h1)) {
            at |= CELL_CUT_13;                  /* 0 1 3 and 1 2 3 */
            cell->colour = above(up, ax, bz, from_x, from_z) ? base + shade(ax, bz) : 0;
            bx = h2 - h3;
            az = h2 - h1;
            up = (int16_t)(eye_y - ((uint16_t)h2 << 8));
            cell->colour_2 = above(up, bx, az, from_x - 256, from_z - 256) ? base + shade(bx, az) : 0;
        } else {
            at |= CELL_CUT_02;                  /* 0 1 2 and 0 2 3 */
            az = h2 - h1;
            bx = h2 - h3;
            cell->colour = above(up, ax, az, from_x, from_z) ? base + shade(ax, az) : 0;
            cell->colour_2 = above(up, bx, bz, from_x, from_z) ? base + shade(bx, bz) : 0;
        }
    }
    if (tile[at & CELL_NUMBER] >= TILE_OBJECT) {
        at |= CELL_OBJECT;
        cell->top = 0xFF;
    } else if (!cell->colour && !cell->colour_2)
        return;                         /* leave it out: the next one takes its place */
    cell->at = at;
    ++cell;
}

/* All squares, the farthest row first, and in a row the farthest square first. No
 * square then hides one that comes after it. */
void *view_eye(void)
{
    int8_t ex = (int8_t)HI(eye_x), ez = (int8_t)HI(eye_z), x, z;
    uint8_t dx, dz, i, j, fog;

    corners();
    models_forget();
    cell = all_cells;
    eye_cell = 0xFFFF;
    if (eye_of != NOBODY)
        eye_cell = TILE(ex, ez);
    dz = 96;
    do {
        --dz;
        for (i = 0; i != 2; ++i) {
            z = i ? ez - dz : ez + dz;
            if ((uint8_t)z >= 31 || (i && !dz))
                continue;
            from_z = (int16_t)(eye_z - ((uint16_t)(uint8_t)z << 8));
            dx = 31;
            do {
                --dx;
                for (j = 0; j != 2; ++j) {
                    x = j ? ex - dx : ex + dx;
                    if ((uint8_t)x >= 31 || (j && !dx) || (!dx && !dz && eye_of != NOBODY))
                        continue;
                    from_x = (int16_t)(eye_x - ((uint16_t)(uint8_t)x << 8));
                    fog = eye_of == NOBODY ? 0 : (dx > dz ? dx : dz) >> 3;
                    one_cell(x, z, COLOUR_GROUND + fog * GROUND_COLOURS);
                }
            } while (dx);
        }
    } while (dz);
    cell->wide = 0xFF;
    return 0;
}

void *view_changed(void)
{
    cell_t *c = all_cells;

    for (; c->wide != 0xFF; ++c)
        if ((c->at & CELL_NUMBER) == view_square) {
            c->at &= ~CELL_OBJECT;
            if (tile[view_square] >= TILE_OBJECT) {
                c->at |= CELL_OBJECT;
                c->top = 0xFF;
            }
            return 0;
        }
    return 0;
}

/* --- drawing --------------------------------------------------------------*/

/* The corners of a square that a shape has, clockwise as the eye above sees them. */
static const uint8_t whole[] = { 0, 32, 33, 1, 0xFF };
static const uint8_t half_a[] = { 0, 32, 33, 0xFF }, half_b[] = { 0, 33, 1, 0xFF };
static const uint8_t half_c[] = { 0, 32, 1, 0xFF }, half_d[] = { 1, 32, 33, 0xFF };

static void shape(uint16_t at, const uint8_t *list, uint8_t colour)
{
    if (!colour)
        return;
    poly_colour = colour;
    take_at = at;
    take_list = list;
    take_corners();
    polygon();
}

static void draw_square(const cell_t *c)
{
    uint16_t at = c->at & CELL_NUMBER;

    if (c->at & CELL_CUT_02) {
        shape(at, half_a, c->colour_2);
        shape(at, half_b, c->colour);
    } else if (c->at & CELL_CUT_13) {
        shape(at, half_c, c->colour);
        shape(at, half_d, c->colour_2);
    } else
        shape(at, whole, c->colour);
}

/* For a slice of few rows: is a corner above its last row and one below its first? */
static uint8_t in_rows(uint16_t at)
{
    const uint16_t *p = corner_pitch + at;
    int16_t end = (int16_t)((uint16_t)slice_h << 4), d;
    uint8_t over = 0, under = 0, n = 4;

    do {
        d = (int16_t)(slice_pitch - *p);
        if (d < end)
            over = 1;
        if (d > 0)
            under = 1;
        p += n == 3 ? 31 : 1;
    } while (--n);
    return over && under;
}

/* The square under the eye goes down out of the view on every side. */
static void draw_own(void)
{
    static const uint8_t side[4][3] = { { 0, 32, 0xFF }, { 32, 33, 0xFF }, { 33, 1, 0xFF }, { 1, 0, 0xFF } };
    uint8_t n;

    poly_colour = COLOUR_GROUND + ((HI(eye_x) ^ HI(eye_z)) & 1 ? SHADES + 1 : 0);
    for (n = 0; n != 4; ++n) {
        take_at = eye_cell;
        take_list = side[n];
        take_corners();
        if (vx[0] >= (int16_t)((uint16_t)slice_w << 4) || vx[1] <= 0)
            continue;
        vx[2] = vx[1];
        vx[3] = vx[0];
        vy[2] = vy[3] = 0x7000;
        poly_n = 4;
        polygon();
    }
}

/* The highest first while they are above the eye, then the lowest first. */
static void draw_stack(uint8_t top)
{
    uint8_t list[OBJECTS / 2], n = 0;

    for (;;) {
        list[n++] = top;
        if (HI(eye_y) <= ob.y[top])
            model_draw(top);
        if (!(ob.under[top] & ON_TOP) || n == OBJECTS / 2)
            break;
        top = ob.under[top] & 0x3F;
    }
    while (n) {
        top = list[--n];
        if (HI(eye_y) > ob.y[top])
            model_draw(top);
    }
}

void *view_find(void)
{
    find_cells();
    return 0;
}

void *view_slice(void)
{
    cell_t *c = cells;
    uint8_t first = HI(slice_yaw), wide = HI(slice_yaw + ((uint16_t)slice_w << 4) - 1) - first;

    sky();
    for (; c->wide != 0xFF; ++c) {
        if ((uint8_t)(first + wide - c->yaw) > (uint8_t)(wide + c->wide))
            continue;
        if (slice_h > LOW_SLICE || in_rows(c->at & CELL_NUMBER))
            draw_square(c);
        if (c->at & CELL_OBJECT)
            draw_stack(tile[c->at & CELL_NUMBER] & 0x3F);
    }
    if (eye_cell != 0xFFFF)
        draw_own();
    return 0;
}
