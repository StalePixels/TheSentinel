/* One landscape, from the first look to its end. */
#include "game.h"

#define SIGHTS_SPEED  2
#define EDGE_X        24                /* the sights do not come closer to the edges */
#define EDGE_Y        20
#define PITCH_TOP     (53 << 8)
#define PITCH_LOW     (-51 * 256)
#define TOP_FROM_PITCH 4320

#define KEY(r, b)     (rows[r] & (1 << (b)))

static uint8_t held;                    /* the action that the last look at the keys had */
static uint8_t repeat;

static uint8_t action_key(void)
{
    if (KEY(1, 0)) return ACT_ABSORB;           /* A */
    if (KEY(2, 0)) return ACT_TRANSFER;         /* Q */
    if (KEY(2, 3)) return ACT_ROBOT;            /* R */
    if (KEY(2, 4)) return ACT_TREE;             /* T */
    if (KEY(7, 4)) return ACT_BOULDER;          /* B */
    if (KEY(6, 4)) return ACT_HYPER;            /* H */
    if (KEY(5, 3)) return ACT_UTURN;            /* U */
    return 0xFF;
}

/* A key that stays down acts again after a while. */
static uint8_t new_action(void)
{
    uint8_t a = action_key();

    if (a != held) {
        held = a;
        repeat = steps + 40;
        return a;
    }
    if (a == 0xFF || (int8_t)(steps - repeat) < 0)
        return 0xFF;
    repeat = steps + 15;
    return a;
}

static void pan(uint8_t kind)
{
    int16_t p = (int16_t)(view_pitch - TOP_FROM_PITCH);

    if ((kind == PAN_UP && p + 2 * STRIP * 16 > PITCH_TOP) || (kind == PAN_DOWN && p - 2 * STRIP * 16 < PITCH_LOW))
        return;
    pan_kind = kind;
    VIEW(pan_ahead);
}

static void steer(void)
{
    static uint8_t fire_was, last;
    uint8_t s = stick_read(), n = frames - last;

    last = frames;
    if (n > 4)
        n = 4;
    n *= SIGHTS_SPEED;
    if (s & STICK_FIRE && !fire_was) {
        sights ^= 1;
        sights_x = VIEW_W / 2;
        sights_y = VIEW_H_ / 2;
    }
    fire_was = s & STICK_FIRE;
    if (sights) {
        if (s & STICK_RIGHT) {
            if (sights_x < VIEW_W - EDGE_X) { sights_x += n; s &= ~STICK_RIGHT; }
        } else if (s & STICK_LEFT) {
            if (sights_x > EDGE_X) { sights_x -= n; s &= ~STICK_LEFT; }
        }
        if (s & STICK_UP) {
            if (sights_y > EDGE_Y) { sights_y -= n; s &= ~STICK_UP; }
        } else if (s & STICK_DOWN) {
            if (sights_y < VIEW_H_ - EDGE_Y) { sights_y += n; s &= ~STICK_DOWN; }
        }
    }
    PANEL(sights_put);
    if (pans == 2)
        return;
    if (s & STICK_RIGHT)
        pan(PAN_RIGHT);
    else if (s & STICK_LEFT)
        pan(PAN_LEFT);
    else if (s & STICK_UP)
        pan(PAN_UP);
    else if (s & STICK_DOWN)
        pan(PAN_DOWN);
}

/* What the rules asked for. */
static void answer(void)
{
    if (noise) {
        sound_play(noise);
        noise = SND_NONE;
    }
    if (changed != NOBODY) {
        view_square = TILE(ob.x[changed], ob.z[changed]);
        VIEW(view_square_again);
        dissolve_time = 1;
        if (dissolves)
            VIEW(view_dissolve);
        else
            VIEW(view_copy);
        changed = NOBODY;
        dissolves = 0;
    }
    PANEL(panel_energy);
}

static void look_from_here(void)
{
    pan_end();
    VIEW(view_place);
    VIEW(view_eye);
    VIEW(view_all);
    dissolve_time = 1;
    VIEW(view_dissolve);
}

/* The view as an angle of the player's robot, for the rules and the next one. */
static void turn_player(void)
{
    pan_end();
    ob.yaw[player] = (uint8_t)((view_yaw + 0x80) >> 8) + 10;
    ob.pitch[player] = (uint8_t)((view_pitch - TOP_FROM_PITCH + 0x80) >> 8);
}

static void do_action(uint8_t what)
{
    act.what = what;
    turn_player();
    act.yaw = view_yaw + (sights_x << 4) + 8;
    act.pitch = view_pitch - ((uint16_t)sights_y << 4) - 8;
    RULES(action);
    answer();
    if (moved) {
        tune_play(moved == MOVED_TURN ? TUNE_UTURN : moved == MOVED_ROBOT ? TUNE_TRANSFER : TUNE_HYPER);
        if (!ended)
            look_from_here();
        moved = MOVED_NO;
    }
}

static void paused(void)
{
    clocks_run = 0;
    sound_stop();
    do {
        wait_frame();
        keys_read();
    } while (!KEY(6, 0));               /* ENTER */
    clocks_run = 1;
}

static void look_keys(void)
{
    static uint8_t was;
    uint8_t k = rows[0] & 0x1E, new = k & ~was;

    was = k;
    if (new & 2)                        /* Z */
        tunes_on ^= 1;
    if (new & 4)                        /* X */
        theme = enemies - 1;
    if (new & 8)                        /* C */
        theme = (theme - 1) & 7;
    if (new & 16)                       /* V */
        theme = (theme + 1) & 7;
    if (new & 0x1C)
        PANEL(theme_set);
}

void play(void)
{
    uint8_t a, f;

    sights = 0;
    held = 0xFF;
    rules_restart();
    pan_end();
    VIEW(view_place);
    VIEW(view_eye);
    VIEW(view_all);
    PANEL(text_clear);
    VIEW(view_show);
    PANEL(panel_energy);
    clocks_run = 1;
    for (;;) {
        f = frames;
        keys_read();
        if (KEY(0, 0) && KEY(7, 0))     /* BREAK */
            break;
        if (KEY(5, 0))                  /* P */
            paused();
        look_keys();
        steer();
        a = new_action();
        if (a != 0xFF && (sights || a >= ACT_HYPER))
            do_action(a);
        if (!ended) {
            RULES(enemy);
            if (moved) {                /* a meanie sent the player away */
                tune_play(TUNE_HYPER);
                if (!ended)
                    look_from_here();
                moved = MOVED_NO;
            }
        }
        if (ended)
            break;
        answer();
        PANEL(panel_watch);
        while (f == frames && pans != 1)        /* with one strip left, the next one is due */
            ;
    }
    turn_player();
    clocks_run = 0;
    watch = 0;
    sights = 0;
    PANEL(sights_put);
}
