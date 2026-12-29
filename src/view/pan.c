/* The parts of the view, and how they come to the screen. */
#include "game.h"
#include "view/arc.h"
#include "view/view.h"
#include "view/model.h"
#include "view/tables.h"

/* The pitch of an object is that of the original's view. This is from there to the
 * top row here: the middle of both is the same. */
#define TOP_FROM_PITCH  4320

static uint16_t next_yaw, next_pitch;   /* the view after all strips in the queue */
static uint8_t next_y, queue_at;

static uint8_t hidden(void)
{
    return shown == PAGE_BUF_0 ? PAGE_BUF_1 : PAGE_BUF_0;
}

/* The sky for each row: a colour is 12 rows, and the horizon is the 10th. */
static void sky_rows(uint16_t top, uint8_t n)
{
    int16_t a = (int16_t)(top - 8) >> 4;
    uint8_t *s = sky_column, c, left;

    a += 120;                           /* rows above the bottom colour */
    do {
        if (a >= 32 * 12)
            c = 31;
        else if (a < 12)
            c = 0;
        else
            c = (uint8_t)((uint16_t)a / 12);
        left = a < 12 || a >= 32 * 12 ? 1 : (uint8_t)((uint16_t)a % 12) + 1;
        if (left > n)
            left = n;
        a -= left;
        n -= left;
        do
            *s++ = COLOUR_SKY + c;
        while (--left);
    } while (n);
}

static void plan(void)
{
    next_yaw = view_yaw;
    next_pitch = view_pitch;
    next_y = shown_y;
    queue_at = pan_first;
}

/* Rows go into the picture at once: they are under the panel until it moves. A strip
 * of rows takes almost as long to draw as two of them, so two are drawn, and the
 * second one waits in `later`, 8 bytes for each column. */
#define LATER ((uint8_t *)0x2000)       /* slot 1, page PAGE_STRIPS + 1 */
static uint8_t later_kind;              /* the way it is for, or PAN_NONE */
static uint16_t later_yaw, later_pitch;
#define PAN_NONE 0xFF

/* A strip's 8 bytes of one column. */
static uint8_t *move_from, *move_to;
static void move_8(void) __naked
{
__asm
    ld hl, (_move_from)
    ld de, (_move_to)
    REPT 8
    ldi
    ENDR
    ret
__endasm;
}

/* 32 columns from slot 0 into the picture, from its row `row` on. */
static void rows_in(uint8_t x, uint8_t row, uint8_t *from, uint16_t step)
{
    uint8_t c, page, col;
    uint16_t to = shown_x + ((uint16_t)x << 5);

    if (to >= VIEW_W)
        to -= VIEW_W;
    page = shown + (uint8_t)(to >> 5);
    col = (uint8_t)to & 31;
    MAP_1(page);
    move_from = from;
    move_to = (uint8_t *)(0x2000 | (uint16_t)col << 8 | row);
    for (c = 32; c; --c) {
        move_8();
        move_from += step;
        move_to += 256;
        if (++col == 32) {
            col = 0;
            if (++page == shown + VIEW_W / 32)
                page = shown;
            MAP_1(page);
            move_to -= 0x2000;
        }
    }
}

static void keep_rows(uint8_t x, uint8_t *from)
{
    uint8_t c;

    MAP_1(PAGE_STRIPS + 1);
    move_from = from;
    move_to = LATER + ((uint16_t)x << 8);
    for (c = 32; c; --c) {
        move_8();
        move_from += 256;
        move_to += STRIP;
    }
}

static void rows_ahead(void)
{
    uint8_t i, row, up = pan_kind == PAN_UP;

    if (up) {
        next_pitch += STRIP * 16;
        next_y -= STRIP;
        slice_pitch = next_pitch;
        row = next_y + 16;
    } else {
        slice_pitch = next_pitch - VIEW_H_ * 16;
        next_pitch -= STRIP * 16;
        row = next_y;
        next_y += STRIP;
    }
    if (later_kind == pan_kind && later_yaw == next_yaw && later_pitch == slice_pitch) {
        while (pans == 2)
            ;
        MAP_0(PAGE_STRIPS + 1);
        for (i = 0; i != VIEW_W / SLICE_W; ++i)
            rows_in(i, row, SLICE_AT + ((uint16_t)i << 8), STRIP);
        later_kind = PAN_NONE;
        MAP_1(PAGE_CELLS);
        return;
    }
    later_kind = pan_kind;
    later_yaw = next_yaw;
    later_pitch = up ? slice_pitch + STRIP * 16 : slice_pitch - STRIP * 16;
    if (up)
        slice_pitch = later_pitch;
    slice_h = 2 * STRIP;
    slice_w = SLICE_W;
    part = VIEW_W;
    slice_yaw = next_yaw;
    sky_rows(slice_pitch, 2 * STRIP);
    MAP_1(PAGE_CELLS);
    view_find();
    MAP_0(PAGE_STRIPS);
    while (pans == 2)
        ;
    for (i = 0; i != VIEW_W / SLICE_W; ++i) {
        MAP_1(PAGE_SHAPES);
        view_slice();
        rows_in(i, row, up ? SLICE_AT + STRIP : SLICE_AT, 256);
        keep_rows(i, up ? SLICE_AT : SLICE_AT + STRIP);
        slice_yaw += SLICE_W * 16;
    }
    MAP_1(PAGE_CELLS);
}

static uint8_t last_kind;

void *pan_ahead(void)
{
    if (pan_kind != last_kind) {
        pan_end();
        last_kind = pan_kind;
    }
    if (!pans)
        plan();
    if (pan_kind < PAN_UP) {
        later_kind = PAN_NONE;
        slice_pitch = next_pitch;
        next_yaw += pan_kind == PAN_RIGHT ? STRIP * 16 : -STRIP * 16;
        slice_yaw = pan_kind == PAN_RIGHT ? next_yaw + (VIEW_W - STRIP) * 16 : next_yaw;
        slice_w = STRIP;
        slice_h = VIEW_H_;
        part = STRIP;
        sky_rows(slice_pitch, VIEW_H_);
        MAP_1(PAGE_CELLS);
        view_find();
        while (pans == 2)
            ;
        MAP_0(PAGE_STRIPS + queue_at);
        MAP_1(PAGE_SHAPES);
        view_slice();
        MAP_1(PAGE_CELLS);
    } else
        rows_ahead();
    pan_kinds[queue_at] = pan_kind;
    queue_at ^= 1;
    __asm__("di");
    ++pans;                             /* the interrupt takes them away */
    __asm__("ei");
    return 0;
}

void *view_place(void)
{
    view_yaw = (uint16_t)(uint8_t)(ob.yaw[player] - 10) << 8;
    view_pitch = ((uint16_t)ob.pitch[player] << 8) + TOP_FROM_PITCH;
    eye_of = player;
    eye_x = (uint16_t)ob.x[player] << 8 | 0x80;
    eye_z = (uint16_t)ob.z[player] << 8 | 0x80;
    eye_y = (uint16_t)ob.y[player] << 8 | ob.yf[player];
    return 0;
}

/* Draws whole slices into the hidden buffer, from part_x on. */
static void slices(void)
{
    uint16_t x;

    later_kind = PAN_NONE;
    slice_pitch = view_pitch;
    slice_w = SLICE_W;
    slice_h = VIEW_H_;
    part = SLICE_W;
    sky_rows(view_pitch, VIEW_H_);
    for (x = part_x; x != part_x + part_w; x += SLICE_W) {
        slice_yaw = view_yaw + (x << 4);
        MAP_1(PAGE_CELLS);
        view_find();
        MAP_0(hidden() + (uint8_t)(x >> 5));
        MAP_1(PAGE_SHAPES);
        view_slice();
    }
    MAP_1(PAGE_CELLS);
}

void *view_all(void)
{
    pan_end();
    part_x = 0;
    part_w = VIEW_W;
    slices();
    return 0;
}

/* The columns of a square, in whole slices. */
void *view_square_again(void)
{
    uint8_t n;
    static const uint8_t to[3] = { 1, 33, 32 };
    int16_t lo = 0, hi = 0, e;
    uint16_t y0 = corner_yaw[view_square];

    pan_end();
    if (changed != NOBODY)
        model_forget(changed);
    for (n = 0; n != 3; ++n) {
        e = (int16_t)(corner_yaw[view_square + to[n]] - y0);
        if (e < lo)
            lo = e;
        if (e > hi)
            hi = e;
    }
    MAP_1(PAGE_CELLS);
    view_changed();
    e = (int16_t)(y0 - view_yaw) >> 4;
    lo = e + (lo >> 4) - 1;
    hi = e + (hi >> 4) + 2;
    part_w = 0;
    if (hi <= 0 || lo >= VIEW_W)
        return 0;
    if (lo < 0)
        lo = 0;
    if (hi > VIEW_W)
        hi = VIEW_W;
    part_x = lo & 0xFFE0;
    part_w = ((hi + 31) & 0xFFE0) - part_x;
    slices();
    return 0;
}

void *view_show(void)
{
    uint8_t n = hidden();

    __asm__("di");
    shown = n;
    shown_x = 0;
    shown_y = 240;
    __asm__("ei");
    wait_frame();
    return 0;
}

/* --- from the hidden buffer into the picture -------------------------------*/

static uint8_t *copy_from, *copy_to;
static uint8_t copy_phase, copy_down;   /* copy_down: from a row to its place in the picture */

/* All 240 rows of a column. */
static void copy_column(void) __naked
{
__asm
    ld hl, (_copy_from)
    ld de, (_copy_to)
    ld b, 240
cc_row:
    ld a, (hl)
    ld (de), a
    inc l
    inc e
    djnz cc_row
    ret
__endasm;
}

/* One of each 16 rows: a different one in each block of 16. */
static const uint8_t blocks[15] = {
    0x00, 0x1B, 0x26, 0x3D, 0x49, 0x52, 0x6F, 0x74, 0x8C, 0x97, 0xA1, 0xBA, 0xC5, 0xDE, 0xE3 };
static void copy_some(void) __naked
{
__asm
    push ix
    ld hl, (_copy_from)
    ld de, (_copy_to)
    ld bc, _blocks
    ld a, (_copy_phase)
    ld ixl, a
    ld a, (_copy_down)
    ld ixh, a
    ld a, 15
cs_row:
    ex af, af
    ld a, (bc)
    inc bc
    xor ixl
    ld l, a
    add a, ixh
    ld e, a
    ld a, (hl)
    ld (de), a
    ex af, af
    dec a
    jr nz, cs_row
    pop ix
    ret
__endasm;
}

/* Every column of the part. With `some`, the rows of this phase of 16. */
static void copy_part(uint8_t some, uint8_t phase)
{
    static const uint8_t scatter[64] = {
        3, 12, 6, 9, 0, 14, 5, 11, 2, 8, 15, 4, 13, 1, 10, 7, 14, 2, 9, 5, 11, 0, 7, 12, 1, 15, 4, 10, 6, 13, 3, 8,
        5, 0, 13, 10, 15, 3, 8, 6, 12, 1, 11, 14, 2, 7, 4, 9, 10, 7, 1, 12, 8, 6, 14, 3, 9, 0, 13, 5, 15, 11, 2, 4 };
    uint16_t x = part_x, to = shown_x + part_x;

    copy_down = shown_y + 16;
    if (to >= VIEW_W)
        to -= VIEW_W;
    for (; x != part_x + part_w; ++x) {
        MAP_0(hidden() + (uint8_t)(x >> 5));
        MAP_1(shown + (uint8_t)(to >> 5));
        copy_from = SLICE_AT + ((uint16_t)((uint8_t)x & 31) << 8);
        copy_to = (uint8_t *)(0x2000 | ((uint16_t)((uint8_t)to & 31) << 8) | copy_down);
        if (some) {
            copy_phase = scatter[(uint8_t)(x ^ (x >> 6)) & 63] ^ scatter[phase];
            copy_some();
        } else
            copy_column();
        if (++to == VIEW_W)
            to = 0;
    }
    MAP_1(PAGE_CELLS);
}

void *view_dissolve(void)
{
    uint8_t phase, n;

    if (!part_w)
        return 0;
    for (phase = 0; phase != 16; ++phase) {
        copy_part(1, phase);
        for (n = dissolve_time; n; --n)
            wait_frame();
    }
    return 0;
}

void *view_copy(void)
{
    if (!part_w)
        return 0;
    copy_part(0, 0);
    return 0;
}

void *view_start(void)
{
    MAP_1(PAGE_ORIG);
    tables_make((uint8_t *)0x2000);
    MAP_1(PAGE_CELLS);
    models_start();
    dissolve_time = 1;
    shown = PAGE_BUF_0;
    return 0;
}
