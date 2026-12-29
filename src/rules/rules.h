/* The state of the game, and the rules that change it. The rules never touch the
 * screen: they say what changed, in the request variables at the end. docs/map.md
 * has the rules in words. These files also build on a computer with HOST. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* --- the landscape ---------------------------------------------------------
 *
 * tile[z * 32 + x]: the height of the corner in the high half and the slope in the
 * low half, 0 for flat. From TILE_OBJECT on: the number of the object on top. */
#define TILE_OBJECT 0xC0
#define TILE(x, z)  (((uint16_t)(z) << 5) + (x))
extern uint8_t tile[1024];

/* --- objects ---------------------------------------------------------------*/

enum { ROBOT, SENTRY, TREE, BOULDER, MEANIE, SENTINEL, PEDESTAL, TYPES };

#define OBJECTS  64
#define ENEMIES  8                      /* the first objects: the Sentinel, then sentries */
#define NOBODY   0x80
#define ON_TOP   0x40                   /* in `under`: on another object, its number below */

typedef struct {
    uint8_t under[OBJECTS];             /* NOBODY: free. 0: on the ground. ON_TOP + n */
    uint8_t type[OBJECTS];
    uint8_t x[OBJECTS], z[OBJECTS];
    uint8_t y[OBJECTS], yf[OBJECTS];    /* the height of the eyes, and 1/256 */
    uint8_t yaw[OBJECTS], pitch[OBJECTS];
} objects_t;
extern objects_t ob;

/* --- the enemies ------------------------------------------------------------*/

typedef struct {
    uint8_t drain[ENEMIES];             /* 3 clocks, that `timers` counts down to 1 */
    uint8_t turn[ENEMIES];
    uint8_t wait[ENEMIES];
    uint8_t tries[ENEMIES];             /* objects left to look at for a meanie */
    uint8_t eaten[ENEMIES];             /* energy to give back as trees */
    uint8_t failed[ENEMIES];            /* the target that no tree can harm, or NOBODY */
    uint8_t scans[ENEMIES];             /* how often it found no tree for a meanie */
    uint8_t meanie[ENEMIES];            /* its meanie, or NOBODY */
    uint8_t target[ENEMIES];
    uint8_t seen[ENEMIES];              /* how it sees the target: SEES_* */
    uint8_t blind[ENEMIES];             /* its meanie failed: look for food first */
    uint8_t speed[ENEMIES];             /* the angle of one turn */
} enemies_t;
extern enemies_t en;

#define SEES_BASE 0x80                  /* the square that it stands on */
#define SEES_HEAD 0x40

/* --- the game --------------------------------------------------------------*/

extern uint8_t player;                  /* the number of the player's robot */
extern uint8_t energy;
extern uint8_t enemies;                 /* how many the landscape has */
extern uint8_t level_top;               /* the highest place for new things */
extern uint8_t land_lo, land_hi;        /* the landscape's number, 4 decimal digits */
extern uint8_t awake;                   /* the player did something: the clocks run */
extern uint8_t secret[4];               /* the entry code of the landscape */
extern uint8_t watch;                   /* SEES_* of who drains the player, or 0 */
extern uint8_t rnd[5];
extern uint8_t turn_of;                 /* the enemy that is next */

/* --- what the rules ask for -----------------------------------------------*/

#define END_NONE    0
#define END_DEAD    1
#define END_WON     2
extern uint8_t ended;
extern uint8_t changed;                 /* the object to draw again, or NOBODY */
extern uint8_t dissolves;               /* it comes or goes, and does not just turn */
extern uint8_t moved;                   /* MOVED_*: another view */
extern uint8_t noise;                   /* a sound: SND_* */
extern uint8_t killer;                  /* the type of the object that ended the game */

#define MOVED_NO     0
#define MOVED_TURN   1
#define MOVED_ROBOT  2
#define MOVED_HYPER  3

#define SND_NONE     0
#define SND_TURN     1                  /* an enemy turned */
#define SND_MEANIE   2
#define SND_WRONG    3                  /* an action that cannot be, or lost energy */

/* --- calls ------------------------------------------------------------------*/

#define ACT_ROBOT    0x00
#define ACT_TREE     0x02
#define ACT_BOULDER  0x03
#define ACT_ABSORB   0x20
#define ACT_TRANSFER 0x21
#define ACT_HYPER    0x22
#define ACT_UTURN    0x23

uint8_t random8(void);
uint8_t random_bcd(void);

void *land_make(void);                  /* from land_lo and land_hi: ground and enemies */
void *land_people(void);                /* then the player, the trees and `secret` */
void *land_next(void);                  /* the number of the next landscape */
uint8_t land_won(uint8_t n);            /* object n is where the Sentinel stood */

typedef struct {
    uint8_t what;                       /* ACT_* */
    uint16_t yaw, pitch;                /* of the sights: 65536 for a turn */
} act_t;
extern act_t act;
void *action(void);

void *enemy(void);                      /* the next enemy has its turn */
void timers(void);                      /* once in 1/50 s */
void rules_restart(void);               /* for a new landscape */

/* objects.c */
uint8_t object_new(uint8_t type);       /* the number, or NOBODY */
uint8_t object_put(uint8_t n, uint8_t x, uint8_t z);    /* 0 when it does not go there */
uint8_t object_scatter(uint8_t n, uint8_t top);         /* anywhere below `top` */
void object_take(uint8_t n);
uint8_t energy_add(uint8_t type);
uint8_t energy_spend(uint8_t type);     /* 0 when there is not enough */

/* ray.c: a line of sight. */
typedef struct {
    uint8_t from;                       /* the object at the eye */
    uint16_t yaw, pitch;
    uint8_t any;                        /* 1: it may also end where it goes up */
    uint8_t goal;                       /* the object that it looks for */
    /* results */
    uint8_t met;                        /* it came over the square of `goal` */
    uint8_t tree;                       /* it went through a tree before */
    uint8_t x, z;                       /* where it ended */
} ray_t;
extern ray_t ray;
uint8_t ray_run(void);                  /* 1: it ended on a square that can be used */

#define NO_GOAL 0xFF

#endif
