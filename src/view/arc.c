/* Angles and lengths from the original's tables. In main memory: the rules and the
 * view both use them. */
#include "view/arc.h"

uint16_t arc_x, arc_z, arc_low, arc_high;
uint8_t arc_nx, arc_nz, arc_q;

#ifdef HOST
/* 1024 * low / high, for low < high < 0x8000. */
static uint16_t ratio(uint16_t low, uint16_t high) { return (uint16_t)(((uint32_t)low << 10) / high); }

uint16_t arc_get(void)
{
    uint16_t a, q;
    uint8_t flip = arc_nx ^ arc_nz;

    if (arc_z >= arc_x) {
        arc_low = arc_x;
        arc_high = arc_z;
        if (!arc_z) {
            arc_q = 0;
            return 0;
        }
    } else {
        arc_low = arc_z;
        arc_high = arc_x;
    }
    if (arc_low == arc_high) {
        q = 1024;
        arc_q = 0xFF;
    } else {
        q = ratio(arc_low, arc_high);
        arc_q = (uint8_t)(q >> 2);
    }
    a = arctan[q];
    if (arc_z >= arc_x) {
        if (flip & 0x80)
            a = 0 - a;
        if (arc_nz & 0x80)
            a += 0x8000;
        return a;
    }
    if (!(flip & 0x80))
        a = 0 - a;
    return a + (arc_nx & 0x80 ? 0xC000 : 0x4000);
}

uint16_t arc_length(void)
{
    uint8_t s = stretch[arc_q];

    return arc_high + ((uint16_t)((uint8_t)(arc_low >> 8) * s + (uint8_t)(((uint8_t)arc_low * s) >> 8)) >> 1);
}

uint16_t arc_of(int16_t x, int16_t z)
{
    arc_nx = (uint8_t)((uint16_t)x >> 8);
    arc_nz = (uint8_t)((uint16_t)z >> 8);
    arc_x = x < 0 ? 0 - (uint16_t)x : (uint16_t)x;
    arc_z = z < 0 ? 0 - (uint16_t)z : (uint16_t)z;
    return arc_get();
}

uint16_t arc_up(int16_t up, uint16_t away)
{
    arc_nx = (uint8_t)((uint16_t)up >> 8);
    arc_x = up < 0 ? 0 - (uint16_t)up : (uint16_t)up;
    arc_nz = 0;
    arc_z = away;
    return arc_get();
}
#else
uint16_t arc_get(void) __naked
{
__asm
    ld hl, (_arc_x)
    ld de, (_arc_z)
    ld a, (_arc_nx)
    ld b, a
    ld a, (_arc_nz)
    ld c, a
    xor b
    ld b, a                     ; bit 7: the signs differ
    or a
    sbc hl, de
    jr c, ag_z                  ; x < z
    jr z, ag_same
    ; x is the longer one: a quarter of a turn, less the angle
    add hl, de
    ex de, hl                   ; HL = z, DE = x
    call ag_table
    ld a, b
    rla
    jr c, ag_x_sum
    xor a
    sub l
    ld l, a
    sbc a, a
    sub h
    ld h, a
ag_x_sum:
    ld a, (_arc_nx)
    and 0x80
    add a, 0x40
    add a, h
    ld h, a
    ret
ag_same:
    ld (_arc_low), de
    ld (_arc_high), de
    xor a
    ld (_arc_q), a
    ld h, a
    ld l, a
    ld a, d
    or e
    ret z
    ld a, 0xFF
    ld (_arc_q), a
    ld h, 0x20
    jr ag_z_sum
ag_z:
    add hl, de
    call ag_table
ag_z_sum:
    ld a, b
    rla
    jr nc, ag_z_plus
    xor a
    sub l
    ld l, a
    sbc a, a
    sub h
    ld h, a
ag_z_plus:
    ld a, c
    and 0x80
    add a, h
    ld h, a
    ret

    ; HL < DE: HL = the angle with 1024 * HL / DE as its tangent. It keeps BC
ag_table:
    ld (_arc_low), hl
    ld (_arc_high), de
    push bc
    ld a, e
    cpl
    ld e, a
    ld a, d
    cpl
    ld d, a
    inc de                      ; the longer one, negative
    ld bc, 0
    REPT 10
    add hl, hl
    add hl, de
    jr c, ASMPC + 4
    sbc hl, de                  ; the carry is 0: put it back
    rl c
    rl b
    ENDR
    ; BC = the ratio, 0 to 1023
    ld h, b
    ld l, c
    ld a, c
    srl b
    rra
    srl b
    rra
    ld (_arc_q), a
    add hl, hl
    ld a, h
    add a, 0x40
    ld h, a
    ld a, (hl)
    inc l
    ld h, (hl)
    ld l, a
    pop bc
    ret
__endasm;
}

uint16_t arc_length(void) __naked
{
__asm
    ld a, (_arc_q)
    ld l, a
    ld h, 0x49
    ld a, (hl)
    ld hl, (_arc_low)
    ld d, a
    ld e, l
    mul d, e
    ld l, d
    ld d, a
    ld e, h
    mul d, e
    ld h, 0
    add hl, de
    srl h
    rr l
    ld de, (_arc_high)
    add hl, de
    ret
__endasm;
}

uint16_t arc_of(int16_t x, int16_t z) __naked __z88dk_callee __preserves_regs(iyl,iyh)
{
    (void)x;
    (void)z;
__asm
    pop bc
    pop hl
    pop de
    push bc
    ld a, h
    ld (_arc_nx), a
    rla
    jr nc, ao_x
    xor a
    sub l
    ld l, a
    sbc a, a
    sub h
    ld h, a
ao_x:
    ld (_arc_x), hl
    ld a, d
    ld (_arc_nz), a
    rla
    jr nc, ao_z
    xor a
    sub e
    ld e, a
    sbc a, a
    sub d
    ld d, a
ao_z:
    ld (_arc_z), de
    jp _arc_get
__endasm;
}

uint16_t arc_up(int16_t up, uint16_t away) __naked __z88dk_callee __preserves_regs(iyl,iyh)
{
    (void)up;
    (void)away;
__asm
    pop bc
    pop hl
    pop de
    push bc
    ld a, h
    ld (_arc_nx), a
    rla
    jr nc, au_up
    xor a
    sub l
    ld l, a
    sbc a, a
    sub h
    ld h, a
au_up:
    ld (_arc_x), hl
    ld (_arc_z), de
    xor a
    ld (_arc_nz), a
    jp _arc_get
__endasm;
}
#endif
