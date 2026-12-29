/* A landscape from its number: the ground, the enemies, the player and the trees. */
#include <string.h>
#include "rules/rules.h"
#include "view/arc.h"

static uint8_t line[35];                /* a row or a column, that goes on in itself */
static uint8_t scale;

/* 0 to 22, most often near the middle. */
static uint8_t random_mid(void)
{
    uint8_t r = random8();

    return (r & 7) + ((r >> 3) & 15);
}

/* Each corner is the mean of itself and the next three. */
static void even_out(void)
{
    uint8_t n;

    for (n = 0; n != 32; ++n)
        line[n] = (uint8_t)(((uint16_t)line[n] + line[n + 1] + line[n + 2] + line[n + 3]) >> 2);
}

/* A corner that is above both sides comes down to the higher one. One that is below
 * both goes up to the lower one. */
static void cut_peaks(void)
{
    uint8_t *l = line + 32, a, b, c;

    do {
        --l;
        a = l[0];
        b = l[1];
        c = l[2];
        if (b > a && b > c)
            l[1] = a > c ? a : c;
        else if (b < a && b < c)
            l[1] = a < c ? a : c;
    } while (l != line);
}

static void lines(uint8_t *t, uint8_t step, uint8_t peaks)
{
    uint8_t n;
    uint8_t *p = t;

    for (n = 0; n != 32; ++n, p += step)
        line[n] = *p;
    line[32] = line[0];
    line[33] = line[1];
    line[34] = line[2];
    if (peaks)
        cut_peaks();
    else
        even_out();
    for (n = 0, p = t; n != 32; ++n, p += step)
        *p = line[n];
}

static void smooth(uint8_t peaks)
{
    uint8_t times = 2, n;

    do {
        n = 32;
        do
            lines(tile + TILE(0, --n), 1, peaks);
        while (n);
        n = 32;
        do
            lines(tile + --n, 32, peaks);
        while (n);
    } while (--times);
}

/* The slope of the square with these corners, from the one at its x and z round. */
static uint8_t slope_of(uint8_t here, uint8_t right, uint8_t opposite, uint8_t behind)
{
    if (here == right) {
        if (here == behind)
            return opposite == here ? 0 : opposite > here ? 10 : 3;
        if (opposite == behind)
            return opposite < right ? 1 : 9;
        if (opposite != right)
            return 12;
        return opposite < behind ? 6 : 15;
    }
    if (here == behind) {
        if (opposite == right)
            return opposite < behind ? 5 : 13;
        if (opposite != behind)
            return 4;
        return opposite < right ? 14 : 7;
    }
    if (opposite != right)
        return 12;
    if (opposite != behind)
        return 4;
    return opposite > here ? 2 : 11;
}

static void slopes(void)
{
    uint8_t x, z = 31;
    uint8_t *t;

    /* The heights stay in the low half until all slopes are known. */
    do {
        --z;
        t = tile + TILE(30, z);
        x = 31;
        do {
            *t |= slope_of(*t & 15, t[1] & 15, t[33] & 15, t[32] & 15) << 4;
            --t;
        } while (--x);
    } while (z);
    for (t = tile; t != tile + sizeof tile; ++t) {
        ground[t - tile] = *t & 15;
        *t = *t << 4 | *t >> 4;
    }
}

static void raise(void)
{
    uint8_t *t, n, v;
    int16_t h;

    for (n = 81; n; --n)
        random8();
    scale = land_lo || land_hi ? random_mid() + 14 : 24;
    t = tile + sizeof tile;
    do
        *--t = random8();
    while (t != tile);
    smooth(0);
    do {
        v = *t - 0x80;
        h = (uint16_t)(v & 0x80 ? (uint8_t)(0 - v) : v) * scale;
        if (v & 0x80)
            h = -h;
        h = (h >> 8) + 6;
        if (h < 0)
            h = 0;
        ++h;
        *t++ = h >= 12 ? 11 : (uint8_t)h;
    } while (t != tile + sizeof tile);
    smooth(1);
    slopes();
}

/* --- the enemies -----------------------------------------------------------
 *
 * The ground is divided into 8 x 8 blocks of 4 x 4 squares. Each enemy takes the
 * highest flat square of one of the highest blocks, and no other enemy then gets a
 * block beside it. */
static uint8_t blocks[9 + 64 + 9];      /* the height of the best place, in the high half */
#define block (blocks + 9)
static uint8_t block_x[64], block_z[64];
static uint8_t start_x, start_z;        /* where the Sentinel stands */

static void survey(void)
{
    uint8_t n, x, z, w, h, t, i, j;

    level_top = 0;
    for (n = 0; n != 64; ++n) {
        block[n] = 0;
        z = (n & 0x38) >> 1;
        h = z == 28 ? 3 : 4;
        for (j = 0; j != h; ++j, ++z) {
            x = (n & 7) << 2;
            w = x == 28 ? 3 : 4;
            for (i = 0; i != w; ++i, ++x) {
                t = tile[TILE(x, z)];
                if (t & 15 || (t & 0xF0) < block[n])
                    continue;
                block[n] = t;
                if (t >= level_top)
                    level_top = t;
                block_x[n] = x;
                block_z[n] = z;
            }
        }
    }
}

static uint8_t how_many(void)
{
    uint8_t base = (land_hi >> 4) + 2, r, zeros, n;

    do {
        r = random8();
        n = r << 1;
        zeros = 7;
        if (n)
            for (zeros = 0; !(n & 0x80); n <<= 1)
                ++zeros;
        if (r & 0x80)
            zeros = ~zeros;
        n = base + zeros;
    } while (n >= 8);
    return n + 1;
}

static void sentries(void)
{
    uint8_t list[64];
    uint8_t n, b, count, mask, r;

    survey();
    for (n = 0; n != enemies; ++n) {
        ob.type[n] = SENTRY;
        for (;;) {
            count = 0;
            b = 64;
            do {
                --b;
                if (block[b] == level_top)
                    list[count++] = b;
            } while (b);
            if (count)
                break;
            level_top -= 0x10;
            if (!level_top) {
                enemies = n;
                return;
            }
        }
        for (mask = 0xFF, r = count; !(r & 0x80); r <<= 1)
            mask >>= 1;
        do
            r = random8() & mask;
        while (r >= count);
        b = list[r];
        for (r = 7; r != 10; ++r) {
            blocks[b + r - 7] = 0;
            blocks[b + r + 1] = 0;
            blocks[b + r + 9] = 0;
        }
        if (!n) {
            start_x = block_x[b];
            start_z = block_z[b];
            ob.type[0] = SENTINEL;
            r = object_new(PEDESTAL);
            object_put(r, start_x, start_z);
            ob.yaw[r] = 0;
        }
        object_put(n, block_x[b], block_z[b]);
        en.meanie[n] = NOBODY;
        en.failed[n] = NOBODY;
        en.scans[n] = 0;
        en.tries[n] = OBJECTS;
        r = random8();
        en.wait[n] = ((r >> 1) & 0x3F) | 5;
        en.speed[n] = r & 1 ? 0xEC : 0x14;
    }
}

void *land_make(void)
{
    uint8_t most;

    memset(&ob, 0, sizeof ob);
    memset(ob.under, NOBODY, sizeof ob.under);
    memset(&en, 0, sizeof en);
    awake = 0;
    ended = END_NONE;
    watch = 0;
    changed = NOBODY;
    moved = noise = 0;
    rnd[0] = land_lo;
    rnd[1] = land_hi;
    rnd[2] = 1;
    rnd[3] = rnd[4] = 0;
    raise();
    if (land_lo || land_hi) {
        most = land_hi || land_lo >= 0x80 ? 8 : (land_lo >> 4) + 1;
        enemies = how_many();
        if (enemies > most)
            enemies = most;
    } else
        enemies = 1;
    sentries();
    level_top >>= 4;
    return 0;
}

void *land_people(void)
{
    uint8_t trees, most, n;

    n = player = object_new(ROBOT);
    energy = 10;
    if (land_lo || land_hi)
        while (!object_scatter(n, level_top < 6 ? level_top : 6))
            ;
    else
        object_put(n, 8, 17);
    most = 48 - 3 * enemies;
    trees = random_mid() + 10;
    if (trees > most)
        trees = most;
    do {
        n = object_new(TREE);
        if (!object_scatter(n, level_top))
            break;
    } while (--trees);
    for (n = 38; n; --n)
        random_bcd();
    for (n = 0; n != 4; ++n)
        secret[n] = random_bcd();
    random_bcd();
    return 0;
}

/* The energy that is left is the distance to the next landscape. */
void *land_next(void)
{
    uint8_t n;

    for (n = energy; n; --n) {
        ++land_lo;
        if ((land_lo & 15) == 10)
            land_lo += 6;
        if (land_lo == 0xA0) {
            land_lo = 0;
            ++land_hi;
            if ((land_hi & 15) == 10)
                land_hi += 6;
            if (land_hi == 0xA0)
                land_hi = 0;
        }
    }
    return 0;
}

/* The player leaves from the Sentinel's own square. */
uint8_t land_won(uint8_t n)
{
    return ob.x[n] == start_x && ob.z[n] == start_z;
}
