/* The rules of src/rules against the original's own code: landscapes, the player's
 * actions, and the enemies. See test/README.md.
 *   compare DISK landscapes passes seed [v] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "original.h"
#include "rules/rules.h"
#include "view/arc.h"
#include "view/tables.h"

uint8_t tables_mem[0x2000];
static int bad, verbose;
static unsigned rs;
static unsigned rn(unsigned n) { rs = rs * 1103515245u + 12345; return (rs >> 16) % n; }
static int call(uint16_t at) { if (!original_call(at, 400000000ULL)) { printf("0x%04X does not return\n", at); exit(1); } return oreg.carry; }

static uint8_t orig_tile(int x, int z) { return om[0x6100 + ((x & 3) << 8) + ((x << 3 & 0xE0) | z)]; }
static void diff(const char *what, int n, int mine, int theirs)
{
    if (mine != theirs) { if (bad < 40) printf("  %s %d: %02x, original %02x\n", what, n, mine, theirs); ++bad; }
}
static int same(const char *when, int people)
{
    int i, was = bad;
    for (i = 0; i < 1024; ++i) diff("tile", i, tile[i], orig_tile(i & 31, i >> 5));
    for (i = 0; i < 64; ++i) {
        int free_ = om[0x5E00 + i] & 0x80;
        diff("under", i, ob.under[i] & 0x80 ? 0x80 : ob.under[i], free_ ? 0x80 : om[0x5E00 + i]);
        if (free_) continue;
        diff("type", i, ob.type[i], om[0xFAC0 + i]); diff("x", i, ob.x[i], om[0xF800 + i]);
        diff("z", i, ob.z[i], om[0xF880 + i]); diff("y", i, ob.y[i], om[0xF840 + i]);
        diff("yf", i, ob.yf[i], om[0xF9C0 + i]); diff("yaw", i, ob.yaw[i], om[0xF8C0 + i]);
    }
    for (i = 0; i < 5; ++i) diff("rnd", i, rnd[i], om[0x607B + i]);
    if (people) {
        diff("player", 0, player, om[0x650B]); diff("energy", 0, energy, om[0x600A]);
        for (i = 0; i < enemies; ++i) {
            if (om[0x5E00 + i] & 0x80) continue;
            diff("drain", i, en.drain[i], om[0x6020 + i]); diff("turn", i, en.turn[i], om[0x6028 + i]);
            diff("wait", i, en.wait[i], om[0x6030 + i]); diff("eaten", i, en.eaten[i], om[0x6088 + i]);
            diff("tries", i, en.tries[i], om[0x6080 + i]); diff("scans", i, en.scans[i], om[0x6098 + i]);
            diff("meanie", i, en.meanie[i], om[0x60A0 + i]); diff("failed", i, en.failed[i], om[0x6090 + i]);
        }
    }
    if (bad != was) printf("landscape %02x%02x, %s: DIFFERENT\n", land_hi, land_lo, when);
    return bad == was;
}

int main(int argc, char **argv)
{
    int n, p, lands = atoi(argv[2]), passes = atoi(argv[3]), i, stats[8] = { 0 };
    static uint8_t clean[65536];
    verbose = argc > 5;
    original_load(argv[1]);
    original_start();
    original_run(0xC263, 70908ULL * 900);
    static const uint16_t quiet[] = { 0x7C77, 0xBCAF, 0xBCDF, 0xBBFD, 0xB143 };
    for (i = 0; i < 5; ++i) om[quiet[i]] = 0xC9;
    om[0x85D1] = 0xC9;                  /* the right code: it goes on into the game */
    memcpy(clean, om, sizeof om);
    tables_make(om + 0x6600);
    for (n = 0; n < lands && bad < 40; ++n) {
        rs = atoi(argv[4]) * 7919 + n;
        memcpy(om, clean, sizeof om);
        land_hi = n ? rn(10) << 4 | rn(10) : 0;
        if (n && rn(3) == 0) land_hi = 0;
        land_lo = n ? rn(10) << 4 | rn(10) : 0;
        memset(&oreg, 0, sizeof oreg);
        call(0x8175);
        oreg.a = oreg.b = oreg.d = 0; oreg.e = land_hi; oreg.c = land_lo; call(0xAFC9);
        oreg.b = oreg.d = 0; call(0xA406);
        oreg.b = oreg.d = 0; call(0x84F4);
        land_make();
        diff("enemies", 0, enemies, om[0x606F]);
        diff("top", 0, level_top, om[0x6006]);
        if (!same("the ground and the enemies", 0)) continue;
        land_people();
        for (i = 0; i < 4; ++i) om[0x60F3 - i] = secret[i];
        om[0x6071] = 0; oreg.b = oreg.d = 0; call(0x8530);
        diff("secret accepted", 0, 0x1E, om[0x6065] & 0x1E);
        if (!same("the player and the trees", 0)) continue;
        /* play */
        om[0x84F3] = 0x7F; om[0x6060] = 0; om[0x601F] = 0; om[0x83DD] = 0; om[0x6050] = 0; om[0x651F] = 0; om[0x6500] = 0;
        om[0x656E] = player; om[0x606E] = 0; om[0x604E] = 0; om[0x60DE] = 0;
        ended = END_NONE;
        { extern void rules_restart(void); rules_restart(); }
        static const uint8_t what[12] = { ACT_ROBOT, ACT_TREE, ACT_BOULDER, ACT_BOULDER, ACT_ABSORB, ACT_ABSORB, ACT_ABSORB, ACT_ABSORB, ACT_TRANSFER, ACT_TRANSFER, ACT_ROBOT, ACT_UTURN };
        for (p = 0; p < passes && !ended; ++p) {
            char s[80];
            if (rn(12) == 0) {
                uint8_t cx = 0x10 + rn(128), cy = 0x20 + rn(128), w = rn(60) ? what[rn(12)] : ACT_HYPER, yaw, pitch, l;
                /* half of the time aim at something */
                yaw = rn(32) * 8; pitch = 0xF5 + 4 * (int)rn(9) - 16;
                if (rn(2)) {
                    int t = rn(64);
                    if (!(ob.under[t] & 0x80) && t != player) {
                        int16_t dx = (ob.x[t] - ob.x[player]) * 256, dz = (ob.z[t] - ob.z[player]) * 256;
                        uint16_t a = arc_of(dx, dz), l2 = arc_length(), u;
                        int16_t dy = (ob.y[t] * 256 + ob.yf[t]) - (ob.y[player] * 256 + ob.yf[player]) - 0xC0;
                        u = arc_up(dy, l2) - 0x320 ;
                        yaw = (a >> 8) - 2; cx = 0x60; l = (a & 0xFF) >> 5; cx += l;
                        pitch = (u >> 8) - 3; cy = 5 + 0x30 + ((u >> 4) & 15);
                        if (rn(3) == 0) w = ACT_ABSORB;
                        if (ob.type[t] == ROBOT && rn(2)) w = ACT_TRANSFER;
                    }
                }
                ob.yaw[player] = om[0xF8C0 + player] = yaw; ob.pitch[player] = om[0x5E40 + player] = pitch;
                om[0x60C6] = cx; om[0x60C7] = cy; om[0x656E] = player; om[0x60E5] = 0;
                om[0x6061] = w; om[0x6051] = w == ACT_UTURN ? 0x40 : 0; om[0x60DE] = 0;
                oreg.b = oreg.d = 0; call(0x760A);
                act.what = w;
                act.yaw = ((yaw - 10) << 8) + (cx << 5);
                l = ((cy - 5) << 4) + 0x20;
                act.pitch = ((pitch + 3 + (((uint8_t)((cy - 5) << 4) + 0x20) >> 8) + ((cy - 5) >> 4)) << 8) | l;
                noise = SND_NONE; changed = NOBODY; moved = 0;
                action();
                ++stats[noise ? 0 : 1];
                sprintf(s, "pass %d, action %02x", p, w);
                diff("ended", 0, ended, om[0x60DE] == 0x80 ? END_DEAD : om[0x60DE] == 0xC0 ? END_WON : 0);
                if (!same(s, 1)) break;
                if (ended) { ++stats[ended == END_WON ? 2 : 3]; break; }
            }
            for (i = rn(20); i; --i) { oreg.b = oreg.d = 0; if (awake) call(0x83B1); timers(); }
            changed = NOBODY; dissolves = 0;
            oreg.b = oreg.d = 0; call(0x8D9B);
            enemy();
            ++stats[changed == NOBODY ? 4 : 5];
            if (om[0x604E] & 0x80) { diff("dead", 0, ended, END_DEAD); ++stats[6]; if (ended) break; }
            else if (om[0x60DE]) { diff("ended", 0, ended, om[0x60DE] == 0x80 ? END_DEAD : END_WON); ++stats[7]; break; }
            sprintf(s, "pass %d, the enemy", p);
            if (!same(s, 1)) break;
            /* the original keeps the clock of its interrupt apart: what a call to it asked for is done */
        }
    }
    printf("%d landscapes: wrong actions %d, done %d, won %d, lost %d; enemy turns quiet %d, with a change %d, drained dead %d, sent away dead %d: %s\n",
           n, stats[0], stats[1], stats[2], stats[3], stats[4], stats[5], stats[6], stats[7], bad ? "DIFFERENT" : "the same");
    return bad != 0;
}
