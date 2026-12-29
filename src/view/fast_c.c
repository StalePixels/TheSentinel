/* What fast.c does, in C. The computer's tests use it, and compare the two. */
#include "view/arc.h"
#include "view/view.h"

int16_t corner_xy[18];
uint8_t poly_n, poly_colour;
uint8_t sky_column[256];

#define EDGE(n) poly_edge[n]
uint8_t poly_edge[64];                  /* the first row of each column, then the row after the last */

/* The rows of the line in each column that has its middle between its ends. */
static void edge(int16_t xa, int16_t ya, int16_t xb, int16_t yb, uint8_t *to)
{
    int32_t slope, y;
    uint32_t m;
    uint16_t dx = xb - xa, dy, delta;
    int16_t first = (int16_t)(xa + 7) >> 4, last = (int16_t)(xb + 7) >> 4, n;
    int8_t shift = 18, back = yb < ya;

    if (first < 0)
        first = 0;
    if (last > slice_w)
        last = slice_w;
    if (first >= last)
        return;
    dy = back ? ya - yb : yb - ya;
    while (dx < 1024) {
        dx <<= 1;
        --shift;
    }
    while (dx >= 2048) {
        dx >>= 1;
        ++shift;
    }
    m = (uint32_t)dy * inverse[dx - 1024];
    slope = (int32_t)(m >> shift);      /* 1/256 of a row for each column */
    delta = (uint16_t)(first << 4) + 8 - xa;
    y = (int32_t)(((int64_t)slope * delta) >> 4);
    if (back) {
        slope = -slope;
        y = -y;
    }
    y += (int32_t)(ya + 7) * 16;
    for (to += first, n = last - first; n; --n, y += slope)
        *to++ = y < 0 ? 0 : (y >> 8) >= slice_h ? slice_h : (uint8_t)(y >> 8);
}

void polygon(void)
{
    uint8_t n, r, end;
    int16_t left = 0x7FFF, right = -0x7FFF, x;

    vx[poly_n] = vx[0];
    vy[poly_n] = vy[0];
    for (n = 0; n != poly_n; ++n) {
        if (vx[n] < left)
            left = vx[n];
        if (vx[n] > right)
            right = vx[n];
    }
    left = (int16_t)(left + 7) >> 4;
    right = (int16_t)(right + 7) >> 4;
    if (left < 0)
        left = 0;
    if (right > slice_w)
        right = slice_w;
    if (left >= right)
        return;
    for (n = 0; n != poly_n; ++n)
        if (vx[n] < vx[n + 1])
            edge(vx[n], vy[n], vx[n + 1], vy[n + 1], poly_edge);
        else if (vx[n] > vx[n + 1])
            edge(vx[n + 1], vy[n + 1], vx[n], vy[n], poly_edge + 32);
    for (x = left; x != right; ++x)
        for (r = poly_edge[x], end = poly_edge[x + 32]; r < end; ++r)
            SLICE_AT[(uint16_t)x << 8 | r] = poly_colour;
}

uint16_t take_at;
const uint8_t *take_list;

void take_corners(void)
{
    const uint8_t *l = take_list;

    for (poly_n = 0; *l != 0xFF; ++l, ++poly_n) {
        vx[poly_n] = (int16_t)(corner_yaw[take_at + *l] - slice_yaw);
        vy[poly_n] = (int16_t)(slice_pitch - corner_pitch[take_at + *l]);
    }
}

const uint16_t *take_from;

void take_face(void)
{
    uint8_t n, c;

    for (n = 0; n != poly_n; ++n) {
        c = take_list[n] & 0x3F;
        vx[n] = (int16_t)(take_from[c] - slice_yaw);
        vy[n] = (int16_t)(slice_pitch - take_from[32 + c]);
    }
}

void sky(void)
{
    uint8_t x, r;

    for (x = 0; x != slice_w; ++x)
        for (r = 0; r != slice_h; ++r)
            SLICE_AT[(uint16_t)x << 8 | r] = sky_column[r];
}

void find_cells(void)
{
    const cell_t *c = all_cells;
    cell_t *t = cells;
    uint8_t first = (uint8_t)(slice_yaw >> 8), wide = (uint8_t)((uint16_t)(slice_yaw + (part << 4) - 1) >> 8) - first;
    uint8_t high = (uint8_t)(slice_pitch >> 8) + 0x80, low = (uint8_t)((uint16_t)(slice_pitch - ((uint16_t)slice_h << 4)) >> 8) + 0x80;

    for (; c->wide != 0xFF; ++c)
        if ((uint8_t)(first + wide - c->yaw) <= (uint8_t)(wide + c->wide) && c->top >= low && c->bottom <= high && t != cells + 511)
            *t++ = *c;
    t->wide = 0xFF;
}
