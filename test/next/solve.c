/* Plans how to win a landscape, with the rules of src/rules and no time: a list of
 * actions with the angles of the sights. The probe win.lua plays it.
 *   solve DISK LANDSCAPE        the first line has the entry code */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "original.h"
#include "rules/rules.h"
#include "view/arc.h"
#include "view/tables.h"

uint8_t tables_mem[0x2000];
#define HEIGHT(n) (ob.y[n] * 256 + ob.yf[n])

/* The angles to a point over the middle of a square, as the sights can have them. */
static int aim(int x, int z, int height)
{
    uint16_t away;
    act.yaw = (arc_of((x - ob.x[player]) * 256, (z - ob.z[player]) * 256) & 0xFFF0) | 8;
    away = arc_length();
    act.pitch = (arc_up(height - HEIGHT(player), away) & 0xFFF0) | 8;
    ray.from = player; ray.yaw = act.yaw; ray.pitch = act.pitch; ray.any = 0; ray.goal = NO_GOAL;
    return ray_run() && ray.x == x && ray.z == z && (int16_t)act.pitch < 0x4300 && (int16_t)act.pitch > -0x2F00;
}
static int top(int x, int z) { return tile[TILE(x, z)] >= TILE_OBJECT ? tile[TILE(x, z)] & 63 : NOBODY; }
static int see(int x, int z)
{
    int t = top(x, z), h, d;
    if (x == ob.x[player] && z == ob.z[player]) return 0;
    if (t == NOBODY) { if (tile[TILE(x, z)] & 15) return 0; h = (tile[TILE(x, z)] >> 4) * 256; }
    else if (ob.type[t] == BOULDER) h = HEIGHT(t) - 0x60;
    else if (ob.type[t] == PEDESTAL) h = HEIGHT(t) + 0x20;
    else {
        while (ob.under[t] & ON_TOP) { t = ob.under[t] & 63; if (ob.type[t] == BOULDER || ob.type[t] == PEDESTAL) break; }
        h = ob.type[t] == BOULDER ? HEIGHT(t) - 0x60 : ob.type[t] == PEDESTAL ? HEIGHT(t) + 0x20 : ob.y[t] * 256;
    }
    for (d = -8; d > -0x70; d -= 8) if (aim(x, z, h + d)) return 1;
    return 0;
}
static int act_on(int what, int x, int z)
{
    if (what < ACT_HYPER && !see(x, z)) return 0;
    act.what = what; noise = 0; moved = 0;
    action();
    if (noise) return 0;
    printf("%d %d %d %d\n", what, act.yaw, act.pitch, player);
    return 1;
}
static void eat_all(int most)
{
    int n, again;
    do for (again = 0, n = 63; n >= 0; --n) {
        if (energy >= most) return;
        if (ob.under[n] & 0x80 || n == player || top(ob.x[n], ob.z[n]) != n) continue;
        if (ob.type[n] == PEDESTAL || (ob.under[0] & 0x80)) continue;
        if (ob.type[n] == SENTINEL) continue;
        if (act_on(ACT_ABSORB, ob.x[n], ob.z[n])) again = 1;
    } while (again);
}

int main(int argc, char **argv)
{
    int x, z, n, move, bx, bz, best, h, k, old, px = 0, pz = 0;
    (void)argc;
    original_load(argv[1]);
    tables_make(om + 0x6600);
    n = strtol(argv[2], 0, 16); land_hi = n >> 8; land_lo = n;
    land_make(); land_people();
    printf("%02x%02x%02x%02x\n", secret[0], secret[1], secret[2], secret[3]);
    for (n = 0; n < 64; ++n) if (!(ob.under[n] & 0x80) && ob.type[n] == PEDESTAL) { px = ob.x[n]; pz = ob.z[n]; }
    for (move = 0; move < 24; ++move) {
        if (see(px, pz)) {
            eat_all(12);
            if (act_on(ACT_ABSORB, px, pz) && act_on(ACT_ROBOT, px, pz) && act_on(ACT_TRANSFER, px, pz) && act_on(ACT_HYPER, 0, 0) && ended == END_WON) return 0;
            fprintf(stderr, "it sees the stand, but cannot go there\n"); return 1;
        }
        eat_all(30);
        /* the highest place that it can build on */
        for (best = -1, z = 0; z < 31; ++z) for (x = 0; x < 31; ++x) {
            if (top(x, z) != NOBODY || !see(x, z)) continue;
            h = tile[TILE(x, z)] >> 4;
            h = h * 100 - abs(x - px) - abs(z - pz);
            if (h > best) { best = h; bx = x; bz = z; }
        }
        if (best < 0) { fprintf(stderr, "no place\n"); return 1; }
        for (k = (energy - 6) / 2; k > 0 && act_on(ACT_BOULDER, bx, bz); --k) if (!see(bx, bz)) break;
        if (!act_on(ACT_ROBOT, bx, bz)) { fprintf(stderr, "no robot at %d,%d\n", bx, bz); return 1; }
        old = player;
        if (!act_on(ACT_TRANSFER, bx, bz)) { fprintf(stderr, "no transfer\n"); return 1; }
        for (k = 0; k < 9 && top(ob.x[old], ob.z[old]) != NOBODY; ++k) if (!act_on(ACT_ABSORB, ob.x[old], ob.z[old])) break;
    }
    fprintf(stderr, "too many moves\n");
    return 1;
}
