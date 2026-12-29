/* The clock, the pages, the keys and the moving picture. In main memory. */
#include <string.h>
#include <intrinsic.h>
#include <z80.h>
#include "game.h"
#include "irq/irq.h"
#include "dma/dma.h"

#define VECTORS      0xBB00
#define LINE_AFTER   224                /* the first line under the picture */

volatile uint8_t frames, steps;
uint8_t clocks_run;
static uint8_t is_60, sixth;

/* Once a frame, when the beam has left the picture. */
static void frame(void)
{
    pan_step();
    ++frames;
    if (is_60 && ++sixth == 6) {
        sixth = 0;
        return;
    }
    ++steps;
    if (clocks_run)
        timers();
    sound_tick();
}

void system_start(void)
{
    shown = PAGE_BUF_0;
    is_60 = sp_video_is_60hz();
    map_game();
    intrinsic_di();
    sp_irq_im2_on(SP_PTR(VECTORS), frame);
    intrinsic_di();
    *(uint16_t *)SP_PTR(VECTORS) = (uint16_t)sp_irq_isr;    /* vector 0: the line interrupt */
    ZXN_NEXTREG(0x23, LINE_AFTER);
    ZXN_NEXTREG(0x22, 0x06);                                /* on, and no ULA interrupt */
    ZXN_NEXTREG(0xC4, 0x02);
    intrinsic_ei();
}

void map_files(void)
{
    ZXN_NEXTREG(REG_MMU0, 0xFF);
    ZXN_NEXTREG(REG_MMU1, 0xFF);
    ZXN_NEXTREG(REG_MMU2, 10);
    ZXN_NEXTREG(REG_MMU3, 11);
}

void map_game(void)
{
    ZXN_NEXTREG(REG_MMU0, PAGE_STRIPS);
    ZXN_NEXTREG(REG_MMU1, PAGE_CELLS);
    ZXN_NEXTREG(REG_MMU2, PAGE_TABLES);
    ZXN_NEXTREG(REG_MMU3, PAGE_EYE);
}

void wait_frame(void)
{
    uint8_t f = frames;

    while (f == frames)
        ;
}

void orig_copy(void *to, uint16_t a, uint16_t n)
{
    uint8_t *t = to, old = ZXN_READ_REG(REG_MMU1);
    uint16_t part_;

    a -= 0x6600;
    while (n) {
        ZXN_WRITE_REG(REG_MMU1, PAGE_ORIG + (uint8_t)(a >> 13));
        part_ = 0x2000 - (a & 0x1FFF);
        if (part_ > n)
            part_ = n;
        memcpy(t, (uint8_t *)(0x2000 + (a & 0x1FFF)), part_);
        t += part_;
        a += part_;
        n -= part_;
    }
    ZXN_WRITE_REG(REG_MMU1, old);
}

/* --- keys -----------------------------------------------------------------*/

uint8_t rows[8], controls;

void keys_read(void)
{
    static const uint16_t ports[8] = { 0xFEFE, 0xFDFE, 0xFBFE, 0xF7FE, 0xEFFE, 0xDFFE, 0xBFFE, 0x7FFE };
    uint8_t r;

    for (r = 0; r != 8; ++r)
        rows[r] = ~z80_inp(ports[r]) & 0x1F;
}

uint8_t key_char(void)
{
    static const char chars[] = "\1ZXCVASDFGQWERT1234509876POIUY\nLKJH \2MNB";
    uint8_t r, b, v;
    const char *c = chars;

    keys_read();
    if (rows[0] & 1 && rows[4] & 1)
        return 8;                       /* CAPS SHIFT and 0 */
    for (r = 0; r != 8; ++r)
        for (v = rows[r], b = 5; b; --b, v >>= 1, ++c)
            if (v & 1 && *c > 2)
                return *c;
    return 0;
}

uint8_t key_wait(void)
{
    uint8_t c;

    while (key_char())
        wait_frame();
    while (!(c = key_char()))
        wait_frame();
    return c;
}

uint8_t stick_read(void)
{
    uint8_t s = 0;

    if (rows[1] & 4) s |= STICK_RIGHT;                      /* D */
    if (rows[1] & 2) s |= STICK_LEFT;                       /* S */
    if (rows[6] & 2 || rows[6] & 4) s |= STICK_UP;          /* L, K */
    if (rows[7] & 2 || rows[7] & 4) s |= STICK_DOWN;        /* SYMBOL SHIFT, M */
    if (rows[7] & 1) s |= STICK_FIRE;
    if (controls == 2) {                                    /* 6 to 0 */
        if (rows[4] & 0x10) s |= STICK_LEFT;
        if (rows[4] & 8) s |= STICK_RIGHT;
        if (rows[4] & 4) s |= STICK_DOWN;
        if (rows[4] & 2) s |= STICK_UP;
        if (rows[4] & 1) s |= STICK_FIRE;
    } else if (controls == 3) {                             /* 5 to 8, and 0 */
        if (rows[3] & 0x10) s |= STICK_LEFT;
        if (rows[4] & 0x10) s |= STICK_DOWN;
        if (rows[4] & 8) s |= STICK_UP;
        if (rows[4] & 4) s |= STICK_RIGHT;
        if (rows[4] & 1) s |= STICK_FIRE;
    } else if (controls == 4)
        s |= z80_inp(0x001F) & 0x1F;                        /* right, left, down, up, fire */
    return s;
}

/* --- the moving picture ----------------------------------------------------*/

uint8_t shown, shown_y, pan_first, pan_part, pan_kind;
uint16_t shown_x, view_yaw, view_pitch;
volatile uint8_t pans;
uint8_t pan_kinds[2];

/* One column of 240 rows, from a strip into the picture. */
static void column(uint8_t from, uint16_t x)
{
    uint8_t row = shown_y + 16, n = 240;
    uint8_t *to;

    if (x >= VIEW_W)
        x -= VIEW_W;
    ZXN_NEXTREGA(REG_MMU1, shown + (uint8_t)(x >> 5));
    to = (uint8_t *)(0x2000 | ((uint16_t)((uint8_t)x & 31) << 8));
    if (row > 16)
        n = 0 - row;
    sp_dma_copy((uint8_t *)((uint16_t)from << 8), to + row, n);
    if (n != 240)
        sp_dma_copy((uint8_t *)((uint16_t)from << 8) + n, to, 240 - n);
}

/* A strip has its columns in one of two pages. */
void pan_step(void)
{
    uint8_t kind, n, from, slot_0, slot_1;
    uint16_t x;

    if (pans) {
        kind = pan_kinds[pan_first];
        if (kind < PAN_UP) {
            slot_0 = ZXN_READ_REG(REG_MMU0);
            slot_1 = ZXN_READ_REG(REG_MMU1);
            ZXN_NEXTREGA(REG_MMU0, PAGE_STRIPS + pan_first);
            if (kind == PAN_RIGHT) {
                x = shown_x;
                from = pan_part;
                shown_x += PAN_SPEED;
                if (shown_x >= VIEW_W)
                    shown_x -= VIEW_W;
                view_yaw += PAN_SPEED * 16;
            } else {
                shown_x = shown_x < PAN_SPEED ? shown_x + VIEW_W - PAN_SPEED : shown_x - PAN_SPEED;
                x = shown_x;
                from = STRIP - PAN_SPEED - pan_part;
                view_yaw -= PAN_SPEED * 16;
            }
            for (n = PAN_SPEED; n; --n)
                column(from++, x++);
            ZXN_NEXTREGA(REG_MMU0, slot_0);
            ZXN_NEXTREGA(REG_MMU1, slot_1);
        } else if (kind == PAN_UP) {
            shown_y -= PAN_SPEED;
            view_pitch += PAN_SPEED * 16;
        } else {
            shown_y += PAN_SPEED;
            view_pitch -= PAN_SPEED * 16;
        }
        pan_part += PAN_SPEED;
        if (pan_part == STRIP) {
            pan_part = 0;
            pan_first ^= 1;
            --pans;
        }
    }
    ZXN_NEXTREGA(REG_LAYER_2_RAM_BANK, shown >> 1);
    ZXN_NEXTREGA(REG_LAYER_2_OFFSET_X, (uint8_t)shown_x);
    ZXN_NEXTREGA(0x71, (uint8_t)(shown_x >> 8));
    ZXN_NEXTREGA(REG_LAYER_2_OFFSET_Y, shown_y);
}

void pan_end(void)
{
    while (pans)
        ;
}
