/* A line of sight. It goes from the eyes of an object in steps of 1/16 of a square,
 * until it meets the ground or leaves the landscape. Its arithmetic is that of the
 * original, so that the same squares are in sight. */
#include "rules/rules.h"
#include "view/arc.h"

static uint8_t sin_lo, sin_hi, cos_lo, cos_hi;  /* bit 0 of the low byte: negative */

/* A sine as x - x^3 / 6 and a cosine as 1 - x^2 / 2. */
static uint16_t mul8(uint8_t a, uint8_t b) { return (uint16_t)a * b; }
/* a * b / 256 */
static uint16_t mul16(uint16_t a, uint8_t b)
{
    return mul8((uint8_t)(a >> 8), b) + (uint8_t)(mul8((uint8_t)a, b) >> 8);
}

static uint16_t wave(uint16_t v)
{
    uint8_t h = (uint8_t)(v >> 8), k;
    uint16_t r;

    if (h < 0x7A) {
        k = (uint8_t)(mul8(0xAB, h) >> 8);
        k = (uint8_t)(mul8(k, h) >> 8);
        /* the low byte is what the product before left */
        r = mul16((uint16_t)k << 8 | (uint8_t)mul8((uint8_t)(mul8(0xAB, h) >> 8), h), h);
        return ((v - r) << 1) & 0xFFFE;
    }
    v = 0xC900 - v;
    r = mul16(v, (uint8_t)(v >> 8)) << 1;
    if (!r)
        return 0xFFFE;
    r = 0 - r;
    return r & 0xFFFE;
}

static void sine_cosine(uint16_t a)
{
    uint16_t v = mul16(a << 2, 0xC9), s = wave(v), c = wave(0xC900 - v);

    if (a & 0x4000) {
        v = s;
        s = c;
        c = v;
    }
    if (a & 0x8000)
        s |= 1;
    if ((a ^ (a << 1)) & 0x8000)
        c |= 1;
    sin_lo = (uint8_t)s;
    sin_hi = (uint8_t)(s >> 8);
    cos_lo = (uint8_t)c;
    cos_hi = (uint8_t)(c >> 8);
}

/* `m` times a sine, with its sign in bit 0. */
static int16_t part(uint16_t m, uint8_t lo, uint8_t hi, uint8_t back)
{
    uint8_t mh = (uint8_t)(m >> 8);
    uint16_t t = mul8(mh, lo) + 0x80, r;

    r = mul8(mh, hi) + (uint8_t)(t >> 8);
    t = (uint16_t)(uint8_t)t + mul8((uint8_t)m, hi);
    r += (uint8_t)(t >> 8);
    if (lo & 1)
        back ^= 1;
    return back ? 0 - r : r;
}

static uint8_t px, pz, sx, sy, sz;      /* 1/65536 parts of a square, and 1/256 */
static uint8_t qx, qz;                  /* the square */
static int16_t py;                      /* the height, in 1/256 */

/* What the ray meets over a square. */
static uint8_t surface_lo;              /* the height is this and 1/256 parts */
static uint8_t depth;                   /* how far below the surface is still on it */
static uint8_t solid;                   /* it is under something */
static uint8_t climbs;                  /* it is a boulder: a ray that goes up can end on it */

static uint8_t off_middle(void)
{
    uint8_t a = px - 0x80, b = pz - 0x80;

    if (a & 0x80)
        a = ~a;
    if (b & 0x80)
        b = ~b;
    return a > b ? a : b;
}

#define corner(x, z) ground[TILE(x, z)]

/* The top of what stands on the square, from the highest object down. */
static uint8_t on_square(uint8_t n)
{
    uint8_t type, m;
    uint16_t y;

    for (;;) {
        type = ob.type[n];
        if (n == ray.goal)
            ray.met = 1;
        if (type == PEDESTAL) {
            if (off_middle() < 0x64) {
                depth = 0x10;
                y = ((uint16_t)ob.y[n] << 8 | ob.yf[n]) + 0x20;
                surface_lo = (uint8_t)y;
                return (uint8_t)(y >> 8);
            }
            solid = 1;
        } else if (type == BOULDER) {
            if (off_middle() < 0x40) {
                climbs = 1;
                y = ((uint16_t)ob.y[n] << 8 | ob.yf[n]) - 0x60;
                surface_lo = (uint8_t)y;
                return (uint8_t)(y >> 8);
            }
            solid = 1;
        } else if (type == TREE) {
            m = off_middle();
            if (m < 0x40) {
                y = ((uint16_t)ob.y[n] << 8 | ob.yf[n]) - (uint16_t)py + 0xE0;
                if (!(y & 0x8000) && y < 0x400 && (uint8_t)(y >> 2) >= m && !ray.met)
                    ray.tree = 1;
            }
        }
        if (!(ob.under[n] & ON_TOP))
            return ob.y[n];
        n = ob.under[n] & 0x3F;
    }
}

/* 1: the ray is over the slope of this square. */
static uint8_t over_slope(uint8_t slope, uint8_t here)
{
    static const uint8_t side[8] = { 0, 3, 1, 0, 1, 2, 2, 3 };
    uint8_t h[5], n, t, high = (uint8_t)((uint16_t)py >> 8);
    uint16_t y;

    h[0] = h[4] = here;
    h[3] = corner(qx + 1, qz);
    h[2] = corner(qx + 1, qz + 1);
    h[1] = corner(qx, qz + 1);
    if (slope == 4 || slope == 12)
        return high >= h[0] || high >= h[1] || high >= h[2] || high >= h[3];
    if ((slope & 3) == 1)
        n = (slope >> 2) & 1;
    else {
        n = slope & 1 ? ((slope >> 2) + 2) & 3 : slope >> 2;
        t = n & 1 ? ~px : px;
        n = side[(uint8_t)(n << 1) | (t >= pz)];
    }
    t = n & 1 ? px : pz;
    if (n & 2)
        t = ~t;
    y = (uint16_t)h[n] << 8;
    if (h[n + 1] >= h[n])
        y += mul8(t, h[n + 1] - h[n]);
    else
        y -= mul8(t, h[n] - h[n + 1]);
    return (int16_t)((uint16_t)py - y) >= 0;
}

#define STEP(whole, part, small, v)  \
    t = (uint8_t)(small) + (uint16_t)(uint8_t)(v); \
    small = (uint8_t)t; \
    t = (part) + (uint8_t)((uint16_t)(v) >> 8) + (uint8_t)(t >> 8); \
    part = (uint8_t)t; \
    whole += (uint8_t)(t >> 8); \
    if ((v) < 0) \
        --whole;

uint8_t ray_run(void)
{
    uint16_t m, t;
    int16_t vx, vy, vz;
    uint8_t own_x = ob.x[ray.from], own_z = ob.z[ray.from], h, back, b;
    int8_t d;

    sine_cosine(ray.pitch);
    t = ((uint16_t)sin_hi << 8 | sin_lo) >> 4;
    vy = sin_lo & 1 ? 0 - t : t;
    m = ((uint16_t)cos_hi << 8 | cos_lo) >> 4;
    back = cos_lo & 1;
    sine_cosine(ray.yaw);
    vz = part(m, cos_lo, cos_hi, back);
    vx = part(m, sin_lo, sin_hi, back);

    ray.met = ray.tree = 0;
    px = pz = 0x80;
    sx = sy = sz = 0;
    qx = own_x;
    qz = own_z;
    py = (int16_t)((uint16_t)ob.y[ray.from] << 8 | ob.yf[ray.from]);
    for (;;) {
        STEP(qx, px, sx, vx)
        STEP(qz, pz, sz, vz)
        t = sy + (uint16_t)(uint8_t)vy;
        sy = (uint8_t)t;
        py += (int16_t)(vy >> 8) + (uint8_t)(t >> 8);
        if (qx >= 31 || qz >= 31)
            break;
        depth = 0x80;
        solid = climbs = 0;
        surface_lo = 0;
        b = tile[TILE(qx, qz)];
        if (b < TILE_OBJECT) {
            if (b & 15) {
                if (over_slope(b & 15, b >> 4))
                    continue;
                break;
            }
            h = b >> 4;
        } else
            h = on_square(b & 0x3F);
        t = ((uint16_t)h << 8 | surface_lo) - (uint16_t)py;
        d = (int8_t)(t >> 8);
        if (d < 0)
            continue;
        if (d || (uint8_t)t >= depth || solid)
            break;
        if (!ray.any && !climbs && vy >= 0)
            break;
        if (qx == own_x && qz == own_z)
            continue;
        ray.x = qx;
        ray.z = qz;
        return 1;
    }
    ray.x = qx;
    ray.z = qz;
    return 0;
}
