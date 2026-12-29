/* What the player does. */
#include "rules/rules.h"

static uint8_t top_object(uint8_t x, uint8_t z)
{
    uint8_t t = tile[TILE(x, z)];

    return t >= TILE_OBJECT ? t & 0x3F : NOBODY;
}

static void show(uint8_t n)
{
    changed = n;
    dissolves = 1;
}

static void hyperspace(void)
{
    uint8_t n = object_new(ROBOT);

    killer = ROBOT;
    if (n == NOBODY || !object_scatter(n, ob.y[player] + 1))
        return;
    if (!energy_spend(ROBOT)) {
        object_take(n);
        ended = END_DEAD;
        return;
    }
    if (land_won(player))
        ended = END_WON;
    player = n;
    moved = MOVED_HYPER;
}

void to_hyperspace(void) { hyperspace(); }

static uint8_t create(void)
{
    uint8_t n = object_new(act.what);

    if (n == NOBODY || !energy_spend(act.what))
        return 0;
    if (!object_put(n, ray.x, ray.z)) {
        energy_add(act.what);
        return 0;
    }
    if (act.what == ROBOT)
        ob.yaw[n] = ob.yaw[player] ^ 0x80;
    show(n);
    return 1;
}

static uint8_t absorb(uint8_t n)
{
    uint8_t e;

    if (ob.under[0] & NOBODY || ob.type[n] == PEDESTAL)
        return 0;                       /* without the Sentinel, energy is out of reach */
    if (ob.type[n] == MEANIE)
        for (e = ENEMIES; e;)
            if (!(ob.under[--e] & NOBODY) && (ob.type[e] == SENTRY || ob.type[e] == SENTINEL)
                && en.meanie[e] == n) {
                en.meanie[e] = NOBODY;
                break;
            }
    object_take(n);
    energy_add(ob.type[n]);
    show(n);
    return 1;
}

static uint8_t transfer(uint8_t n)
{
    if (ob.type[n] != ROBOT)
        return 0;
    player = n;
    moved = MOVED_ROBOT;
    return 1;
}

void *action(void)
{
    uint8_t n;

    awake = 1;
    if (act.what == ACT_HYPER) {
        hyperspace();
        return 0;
    }
    if (act.what == ACT_UTURN) {
        ob.yaw[player] ^= 0x80;
        moved = MOVED_TURN;
        return 0;
    }
    ray.from = player;
    ray.yaw = act.yaw;
    ray.pitch = act.pitch;
    ray.any = 0;
    ray.goal = NO_GOAL;
    if (ray_run()) {
        if (act.what < ACT_ABSORB) {
            if (create())
                return 0;
        } else {
            n = top_object(ray.x, ray.z);
            if (n != NOBODY && (act.what == ACT_ABSORB ? absorb(n) : transfer(n)))
                return 0;
        }
    }
    noise = SND_WRONG;
    return 0;
}
