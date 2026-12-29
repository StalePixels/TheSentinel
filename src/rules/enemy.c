/* The Sentinel and the sentries. Each call gives one of them its turn. */
#include "rules/rules.h"
#include "view/arc.h"

#define FIELD        20                 /* what an enemy sees at once, in 1/256 of a turn */
#define FIELD_MEANIE 40

static uint8_t field;

void to_hyperspace(void);

/* How object `from` sees object n, when it is of this type: SEES_*. */
static uint8_t trees;                   /* the same, for a tree in the way */
static uint8_t side;                    /* from the middle of its view, plus 10 */
static uint8_t sees(uint8_t from, uint8_t n, uint8_t type)
{
    int16_t x, z, y;
    uint16_t a, away;
    uint8_t s = 0;

    trees = 0;
    if (ob.under[n] & NOBODY || ob.type[n] != type)
        return 0;
    x = (int16_t)((int8_t)(ob.x[n] - ob.x[from])) << 8;
    z = (int16_t)((int8_t)(ob.z[n] - ob.z[from])) << 8;
    a = arc_of(x, z);
    side = (uint8_t)(a >> 8) - ob.yaw[from] + 10;
    if ((uint8_t)(side - 10 + (field >> 1)) >= field)
        return 0;
    away = arc_length();
    y = (int16_t)(((uint16_t)ob.y[n] << 8 | ob.yf[n]) - ((uint16_t)ob.y[from] << 8 | ob.yf[from]));
    ray.from = from;
    ray.goal = n;
    ray.yaw = a;
    if (type == ROBOT) {
        ray.any = 1;
        ray.pitch = arc_up(y, away);
        ray_run();
        if (ray.met)
            s = SEES_HEAD;
        if (ray.tree)
            trees = SEES_HEAD;
    }
    ray.any = 0;
    ray.pitch = arc_up(y - 0xE0, away);
    ray_run();
    if (ray.met)
        s |= SEES_BASE;
    if (ray.tree)
        trees |= SEES_BASE;
    return s;
}

static void forget(uint8_t e)
{
    en.meanie[e] = NOBODY;
    en.failed[e] = NOBODY;
    en.scans[e] = 0;
    en.tries[e] = OBJECTS;
}

static void draw_again(uint8_t n, uint8_t comes)
{
    changed = n;
    dissolves = comes;
}

/* Takes one unit of energy from object n. */
static void eat(uint8_t e, uint8_t n)
{
    if (n == player) {
        if (!energy) {
            ended = END_DEAD;
            killer = ob.type[e];
            return;
        }
        --energy;
        noise = SND_WRONG;
    } else {
        if (ob.type[n] == ROBOT) {
            en.drain[e] = 0;
            ob.type[n] = BOULDER;
        } else if (ob.type[n] == TREE)
            object_take(n);
        else
            ob.type[n] = TREE;
        draw_again(n, 1);
    }
    ++en.eaten[e];
}

/* A meal comes back as a tree, somewhere on the landscape. */
static uint8_t give_back(uint8_t e)
{
    uint8_t n;

    if (!en.eaten[e])
        return 0;
    n = object_new(TREE);
    if (n == NOBODY || !object_scatter(n, level_top))
        return 0;
    --en.eaten[e];
    draw_again(n, 1);
    return 1;
}

/* A tree or a boulder with something on it, whose square the enemy sees. */
static uint8_t food(uint8_t e)
{
    uint8_t n = OBJECTS, t, on;

    do {
        --n;
        if (ob.under[n] & NOBODY)
            continue;
        if (!(ob.under[n] & ON_TOP) && ob.type[n] != BOULDER)
            continue;
        t = tile[TILE(ob.x[n], ob.z[n])];
        if (t < TILE_OBJECT)
            continue;
        on = t & 0x3F;
        if (ob.type[on] != TREE && ob.type[on] != BOULDER)
            continue;
        if (sees(e, on, ob.type[on]) & SEES_BASE)
            return on;
    } while (n);
    return NOBODY;
}

static uint8_t near(uint8_t a, uint8_t b)
{
    uint8_t d = a - b;

    if (d & 0x80)
        d = 0 - d;
    return d < 10;
}

/* Makes a meanie of a tree that is close to the target and in sight of the enemy. */
static uint8_t raise_meanie(uint8_t e)
{
    uint8_t n, t = en.target[e];

    field = FIELD_MEANIE;
    while (en.tries[e]) {
        n = --en.tries[e];
        if (ob.under[n] & NOBODY || ob.type[n] != TREE
            || !near(ob.x[t], ob.x[n]) || !near(ob.z[t], ob.z[n])
            || !(sees(e, n, TREE) & SEES_BASE))
            continue;
        en.meanie[e] = n;
        ob.type[n] = MEANIE;
        draw_again(n, 1);
        return 1;
    }
    ++en.scans[e];
    en.failed[e] = t;
    return 0;
}

/* The meanie turns to its target. When it faces the player's robot and sees it, the
 * player goes to hyperspace. */
static void meanie(uint8_t e)
{
    uint8_t m = en.meanie[e], t = en.target[e], s;

    if (ob.under[t] & NOBODY)
        en.drain[e] = 0;
    else {
        /* A target that is no robot any more leaves `side` as it was after the last
         * look of anybody. That is a fault of the original. */
        s = sees(m, t, ROBOT);
        if (side >= FIELD) {
            ob.yaw[m] += side & 0x80 ? 0xF8 : 8;
            en.wait[e] = 10;
            noise = SND_MEANIE;
            draw_again(m, 0);
            return;
        }
        if (t != player)
            en.drain[e] = 0;
        else if (s) {
            to_hyperspace();
            killer = MEANIE;
            return;
        }
    }
    en.meanie[e] = NOBODY;
    ob.type[m] = TREE;
    draw_again(m, 1);
}

/* It has a target: first it waits, then it takes energy from it. */
static void attack(uint8_t e, uint8_t n, uint8_t s)
{
    en.target[e] = n;
    en.seen[e] = s;
    if (!en.drain[e])
        en.drain[e] = 120;
    else if (en.drain[e] != 1)
        ;
    else if (s & SEES_BASE) {
        en.wait[e] = 30;
        eat(e, n);
    } else if (raise_meanie(e))
        en.wait[e] = 50;
    else if (en.scans[e] >= 2)
        en.drain[e] = 0;
    else
        en.blind[e] = 1;
}

static void look(uint8_t e)
{
    uint8_t n, s, half = NOBODY;

    if (give_back(e))
        return;
    if (en.blind[e]) {
        n = food(e);
        if (n != NOBODY) {
            en.tries[e] = OBJECTS;
            en.wait[e] = 30;
            eat(e, n);
            return;
        }
        en.blind[e] = 0;
    }
    if (en.drain[e]) {
        s = sees(e, en.target[e], ROBOT);
        if (s) {
            attack(e, en.target[e], s);
            return;
        }
        en.drain[e] = 0;
    }
    n = OBJECTS;
    do {
        s = sees(e, --n, ROBOT);
        if (!s || trees & SEES_HEAD)
            continue;
        if (s & SEES_BASE) {
            attack(e, n, s);
            return;
        }
        if (n == player)
            half = n;
    } while (n);
    if (half != NOBODY && half != en.failed[e]) {
        forget(e);
        attack(e, half, SEES_HEAD);
        return;
    }
    en.drain[e] = 0;
    n = food(e);
    if (n != NOBODY) {
        en.wait[e] = 30;
        eat(e, n);
        return;
    }
    if (en.turn[e] < 2) {
        ob.yaw[e] += en.speed[e];
        en.turn[e] = 200;
        forget(e);
        noise = SND_TURN;
        draw_again(e, 0);
    }
}

/* Who drains the player, for the panel. */
static void watched(void)
{
    uint8_t e = ENEMIES;

    watch = 0;
    do {
        --e;
        if (ob.under[e] & NOBODY || (ob.type[e] != SENTRY && ob.type[e] != SENTINEL))
            continue;
        if (en.target[e] != player || !en.drain[e])
            continue;
        watch = en.seen[e];
        if (watch & SEES_BASE)
            return;
    } while (e);
}

void *enemy(void)
{
    uint8_t e = turn_of & 7;

    if (ob.type[e] == SENTRY || ob.type[e] == SENTINEL) {
        if (ob.under[e] & NOBODY)
            give_back(e);
        else if (en.wait[e] < 2) {
            en.wait[e] = 4;
            field = FIELD;
            if (en.meanie[e] != NOBODY)
                meanie(e);
            else
                look(e);
        }
    }
    turn_of = e - 1;
    random8();
    watched();
    return 0;
}
