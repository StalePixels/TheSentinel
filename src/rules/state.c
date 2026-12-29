/* The state of the game, in main memory. */
#include "rules/rules.h"

uint8_t tile[1024];
objects_t ob;
enemies_t en;
uint8_t player, energy, enemies, level_top, land_lo, land_hi, awake, watch;
uint8_t secret[4], rnd[5];
uint8_t ended, changed, dissolves, moved, noise, killer;
act_t act;
ray_t ray;
uint8_t turn_of;

/* The clocks of the enemies stand still until the player does something. A tick is
 * 256 / 205 / 50 s, and every third tick counts. */
static uint8_t part, third;

void rules_restart(void)
{
    turn_of = part = third = 0;
}

void timers(void)
{
    uint8_t *t = en.drain, n = 3 * ENEMIES;

    if (!awake)
        return;
    part += 205;
    if (part >= 205)
        return;
    if (third) {
        --third;
        return;
    }
    third = 2;
    do {
        if (*t >= 2)
            --*t;
        ++t;
    } while (--n);
}
