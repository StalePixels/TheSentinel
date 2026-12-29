/* The screens before and after a game. */
#include <string.h>
#include "game.h"
#include "panel/panel.h"

#define CREDITS      0xDF3E             /* lines of 32 characters */
#define CHOICES      0xDFBE
#define CHOSEN       0xDFFE             /* keys, cursor, Sinclair, Kempston */
#define LINE         32

/* Layer 2 as the picture of the game: 320 x 256, with the panel's rows cut off. */
static void picture_mode(void)
{
    ZXN_NEXTREG(0x69, 0x00);
    ZXN_NEXTREG(REG_LAYER_2_CONTROL, 0x10);
    ZXN_NEXTREG(0x1C, 0x01);
    ZXN_NEXTREG(0x18, 0);
    ZXN_NEXTREG(0x18, 159);
    ZXN_NEXTREG(0x18, 16);
    ZXN_NEXTREG(0x18, 255);
    ZXN_NEXTREG(0x14, 0xE3);
    ZXN_NEXTREG(0x4A, 0x00);
}

/* The loading screen stays, and the lines come under it, two at a time. */
void *screen_menu(void)
{
    static const uint8_t order[4] = { 0, 2, 3, 1 };     /* of CHOSEN, for 1 to 4 */
    uint8_t line = 0, wait = 0, c, s = steps;

    for (;;) {
        if (!wait) {
            print_orig(4, 29, CREDITS + ((uint16_t)(line & 3) << 5), LINE, CYAN, 1);
            print_orig(4, 30, CHOICES + ((line & 1) ? LINE : 0), LINE, YELLOW, 1);
            ++line;
            wait = 150;
        }
        c = key_char();
        if (c >= '1' && c <= '4')
            break;
        while (s == steps)
            ;
        s = steps;
        --wait;
    }
    controls = c == '1' ? 1 : c == '2' ? 2 : c == '3' ? 4 : 3;
    text_clear();
    print_orig(4, 29, CHOSEN + ((uint16_t)order[c - '1'] << 5), LINE, YELLOW, 1);
    for (wait = 50; wait; --wait)
        wait_frame();
    text_clear();
    ZXN_NEXTREG(0x69, 0x00);
    picture_mode();
    return 0;
}

static void title_picture(uint8_t what)
{
    clocks_run = 0;
    panel_off();
    title_what = what;
    theme = 7;
    VIEW(title_all);
    text_clear();
    theme_set();
    VIEW(view_show);
    ZXN_NEXTREG(0x69, 0x80);
}

static void press_any_key(uint8_t y)
{
    print_orig(7, y, T_PRESS, RED, 2);
    key_wait();
}

void *screen_title(void)
{
    title_picture(TITLE_NAME);
    press_any_key(30);
    return 0;
}

/* Up to n digits, from the left. Returns 0 for BREAK. */
static uint8_t digits(uint8_t x, uint8_t y, uint8_t n, uint8_t *to)
{
    uint8_t got = 0, c, i;

    for (;;) {
        for (i = 0; i != n; ++i)
            put_tile(x + (i << 1), y, i < got ? to[i] - ' ' : i == got ? '-' - ' ' : '.' - ' ', i < got ? WHITE : CYAN);
        c = key_wait();
        if (c == '\n')
            return got;
        if (c == 8) {
            if (got)
                --got;
        } else if (c >= '0' && c <= '9' && got < n)
            to[got++] = c;
    }
}

/* The last 2 digits before place n as one byte. Before the first digit there are zeros. */
static uint8_t pair(const uint8_t *d, uint8_t n)
{
    uint8_t v = n > 0 ? d[n - 1] & 15 : 0;

    return n > 1 ? v | d[n - 2] << 4 : v;
}

void *screen_number(void)
{
    uint8_t d[8], n, x, i, wrong = 0;

    for (;;) {
        text_clear();
        if (wrong)
            print_orig(3, 30, T_WRONG, RED, 2);
        x = print_orig(1, 0, T_LANDSCAPE, CYAN, 2);
        print_orig(x + 2, 0, T_NUMBER, CYAN, 2);
        n = digits(16, 28, 4, d);
        land_lo = pair(d, n);
        land_hi = n > 2 ? pair(d, n - 2) : 0;
        RULES(land_make);
        RULES(land_people);
        if (!land_lo && !land_hi)
            return 0;
        text_clear();
        x = print_orig(1, 0, T_CODE, CYAN, 2);
        put_tile(x, 0, '?' - ' ', CYAN);
        n = digits(12, 28, 8, d);
        for (i = 0, wrong = n != 8; i != 4; ++i)
            if (n == 8 && pair(d, (i << 1) + 2) != secret[i])
                wrong = 1;
        if (!wrong)
            return 0;
    }
}

static void number_line(uint8_t y)
{
    uint8_t x = print_orig(6, y, T_LANDSCAPE, YELLOW, 2) + 2;

    print_bcd(x, y, land_hi, YELLOW);
    print_bcd(x + 4, y, land_lo, YELLOW);
}

/* The landscape from far away, with its enemies. */
void *screen_preview(void)
{
    uint8_t x;

    clocks_run = 0;
    panel_off();
    RULES(land_make);
    theme = enemies - 1;
    eye_of = NOBODY;
    eye_x = 0x0F80;
    eye_y = 30 << 8;
    eye_z = 0xC280;
    view_yaw = 0xF600;
    view_pitch = ((uint16_t)(uint8_t)-22 << 8) + 4320;
    VIEW(view_eye);
    VIEW(view_all);
    VIEW(sky_night);
    text_clear();
    theme_set();
    VIEW(view_show);
    number_line(0);
    if (enemies > 1) {
        put_tile(10, 28, enemies - 1 + 16, CYAN);  /* without the Sentinel */
        x = enemies == 2 ? print_orig(14, 28, T_SENTR, CYAN, 2) : print_orig(14, 28, T_SENTRIES, CYAN, 2);
        if (enemies == 2)
            put_tile(x, 28, 'Y' - ' ', CYAN);
    }
    press_any_key(30);
    RULES(land_people);
    return 0;
}

void *screen_won(void)
{
    RULES(land_next);
    RULES(land_make);
    RULES(land_people);
    title_picture(TITLE_CODE);
    number_line(28);
    print_orig(3, 0, T_CODE, CYAN, 2);
    key_wait();
    return 0;
}

void *screen_dead(void)
{
    uint8_t n;

    clocks_run = 0;
    panel_off();
    text_clear();
    title_what = TITLE_KILLER;
    VIEW(title_all);
    part_x = 0;
    part_w = VIEW_W;
    dissolve_time = 5;
    VIEW(view_dissolve);
    for (n = 100; n && !key_char(); --n)
        wait_frame();
    return 0;
}
