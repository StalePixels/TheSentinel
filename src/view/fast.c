/* The inner loops of the view, for the Z80N. fast_c.c has each of them in C. */
#include "view/arc.h"
#include "view/view.h"

int16_t corner_xy[18];
uint8_t poly_n, poly_colour;
uint8_t sky_column[256];
uint8_t poly_edge[128];                 /* 64 are used: the first 64 bytes inside one page */

static int16_t edge_xa, edge_ya;
static uint16_t edge_dx, edge_dy;
static uint8_t edge_back;               /* 1: the line goes up */
static uint8_t edge_n;
static uint8_t slope_lo, slope_mid, slope_hi;
static uint8_t left, right;             /* the columns of the shape */
static uint8_t corners_left;

/* The filler: 240 stores, entered so that the right number of them is left. */
static void run(void) __naked
{
__asm
    REPT 240
    ld (hl), a
    inc l
    ENDR
_run_end:
    ret
__endasm;
}

/* In:  HL = xa, DE = ya, BC = xb, IX = yb, xa < xb. A = where the rows go: 0 or 32.
 * It writes the rows of the line for each column of the slice that it has. */
static void edge(void) __naked
{
__asm
    ld (_edge_to + 1), a
    ld (_edge_xa), hl
    ld (_edge_ya), de
    ; dx
    push bc
    ld a, c
    sub l
    ld l, a
    ld a, b
    sbc a, h
    ld h, a
    ld (_edge_dx), hl
    ; dy, without its sign
    push ix
    pop hl
    or a
    sbc hl, de
    ld a, 0
    jp p, e_down
    xor a
    sub l
    ld l, a
    sbc a, a
    sub h
    ld h, a
    ld a, 1
e_down:
    ld (_edge_back), a
    ld (_edge_dy), hl
    ; the first column: (xa + 7) >> 4, from 0
    ld hl, (_edge_xa)
    ld bc, 7
    add hl, bc
    bit 7, h
    jr z, e_first
    ld e, 0
    jr e_have_first
e_first:
    ld a, h
    and 0xF0
    jp nz, e_none               ; 256 or later
    ld a, l
    and 0xF0
    or h
    swapnib
    ld e, a
e_have_first:
    ; the column after the last: (xb + 7) >> 4, to the width
    pop hl
    add hl, bc
    bit 7, h
    ret nz
    ld a, h
    and 0xF0
    ld a, (_slice_w)
    jr nz, e_have_last
    ld d, a
    ld a, l
    and 0xF0
    or h
    swapnib
    cp d
    jr c, e_have_last
    ld a, d
e_have_last:
    sub e
    ret c
    ret z
    ld (_edge_n), a
    ld a, e
    ld (_edge_first + 1), a
    ; how far the middle of that column is from xa
    ld d, 0
    ex de, hl
    add hl, hl
    add hl, hl
    add hl, hl
    add hl, hl
    ld bc, 8
    add hl, bc
    ld bc, (_edge_xa)
    or a
    sbc hl, bc
    ld (_edge_delta + 1), hl
    ; dx as 1024 to 2047 and a shift
    ld hl, (_edge_dx)
    ld c, 18
    ld a, h
    or a
    jr nz, e_wide
    ld h, l                     ; below 256: 8 places at once
    ld l, 0
    ld c, 10
    ld a, h
e_wide:
    cp 8
    jr nc, e_too_big
    cp 4
    jr nc, e_scaled
e_double:
    add hl, hl
    dec c
    bit 2, h
    jr z, e_double
    jr e_scaled
e_too_big:
    srl h
    rr l
    inc c
    ld a, h
    cp 8
    jr nc, e_too_big
e_scaled:
    ; HL = 1024 to 2047: the table has it at 0x5800 + 2 * (n - 1024)
    add hl, hl
    ld a, h
    add a, 0x50
    ld h, a
    ld a, c
    ex af, af
    ld a, (hl)
    inc hl
    ld h, (hl)
    ld l, a                     ; HL = the inverse
    ld bc, (_edge_dy)
    ; HL * BC -> DEBC
    ld d, l
    ld e, c
    mul d, e
    push de                     ; low * low
    ld d, h
    ld e, b
    mul d, e
    push de                     ; high * high
    ld d, l
    ld e, b
    mul d, e
    ex de, hl
    ld e, c
    mul d, e
    add hl, de                  ; the middle: 17 bits
    ld a, 0
    adc a, a
    pop de
    pop bc
    add a, d
    ld d, a
    ld a, b
    add a, l
    ld b, a
    ld a, e
    adc a, h
    ld e, a
    jr nc, e_no_carry
    inc d
e_no_carry:
    ; DEBC >> shift: the slope, 24 bits
    ex af, af
    cp 16
    jr c, e_shift_8
    sub 16
    ld c, e
    ld b, d
    ld e, 0
    ld d, e
    jr e_shift
e_shift_8:
    sub 8
    ld c, b
    ld b, e
    ld e, d
    ld d, 0
e_shift:
    or a
    jr z, e_shifted
e_shift_1:
    srl e
    rr b
    rr c
    dec a
    jr nz, e_shift_1
e_shifted:
    ld a, c
    ld (_slope_lo), a
    ld a, b
    ld (_slope_mid), a
    ld a, e
    ld (_slope_hi), a
    ; slope * delta >> 4. The product is below 2^24: no line is higher than 2048 rows
_edge_delta:
    ld hl, 0
    ld d, c
    ld e, l
    mul d, e
    push de                     ; weight 2^0
    ld d, b
    ld e, l
    mul d, e
    push de                     ; 2^8
    ld d, c
    ld e, h
    mul d, e
    push de                     ; 2^8
    ld d, b
    ld e, h
    mul d, e
    ld b, e                     ; 2^16
    ld d, a
    ld e, l
    mul d, e
    ld a, e
    add a, b                    ; 2^16
    pop hl
    pop de
    add hl, de
    add a, h
    ld h, a
    pop de
    ld a, l
    add a, d
    ld l, a
    jr nc, e_product
    inc h
e_product:
    ld a, e
    REPT 4
    srl h
    rr l
    rra
    ENDR
    ld c, a                     ; HL.C = the way down in rows and 1/256
    ; the start: (ya + 7) * 16 as rows.parts
    push hl
    ld hl, (_edge_ya)
    ld de, 7
    add hl, de
    ld b, 4
    ex de, hl
    ld a, e
    swapnib
    and 0xF0
    ld l, a                     ; the parts
    bsra de, b                  ; the rows
    ld a, (_edge_back)
    or a
    jr nz, e_up
    ld a, l
    add a, c
    ld c, a
    pop hl
    adc hl, de                  ; HL.C = the row
    ld a, (_slope_lo)
    ld b, a
    ld de, (_slope_mid)
    jr e_draw
e_up:
    ld a, l
    sub c
    ld c, a
    ex de, hl
    pop de
    sbc hl, de
    ld a, (_slope_lo)
    neg
    ld b, a
    ld de, (_slope_mid)
    ld a, 0
    sbc a, e
    ld e, a
    ld a, 0
    sbc a, d
    ld d, a
e_draw:
    exx
    ld hl, _poly_edge + 63
    ld a, l
    and 0xC0
    ld l, a
_edge_to:
    ld a, 0
    add a, l
_edge_first:
    add a, 0
    ld l, a
    ld a, (_slice_h)
    ld b, a
    ld a, (_edge_n)
    ld c, a
e_column:
    exx
    ld a, h
    or a
    jr nz, e_off
    ld a, l
    exx
    cp b
    jr c, e_store
    ld a, b
e_store:
    ld (hl), a
    inc l
    dec c
    exx
    ret z
    ld a, c
    add a, b
    ld c, a
    adc hl, de
    exx
    jp e_column
e_off:
    exx
    rla
    sbc a, a                    ; 0xFF above, 0 below
    cpl
    and b
    jr e_store
e_none:
    pop hl
    ret
__endasm;
}

static void poly_fill(void) __naked
{
__asm
    ld hl, _poly_edge + 63
    ld a, l
    and 0xC0
    ld l, a
    ld a, (_left)
    ld d, a                     ; D = the column
    add a, l
    ld l, a
    ld a, (_right)
    sub d
    ld b, a
    push ix
f_column:
    ld e, (hl)                  ; the first row
    set 5, l
    ld a, (hl)
    res 5, l
    inc l
    sub e
    jr c, f_next
    jr z, f_next
    push hl
    push de
    ex de, hl                   ; HL = where it goes
    add a, a                    ; two bytes of code for each row
    ld e, a
    ld d, 0
    rl d
    push hl
    ld hl, _run_end
    or a
    sbc hl, de
    ex de, hl
    pop hl
    ld ix, f_back
    push ix
    push de
    ld a, (_poly_colour)
    ret                         ; to the filler, which returns to f_back
f_back:
    pop de
    pop hl
f_next:
    inc d
    djnz f_column
    pop ix
    ret
__endasm;
}

/* The columns of the shape, as `left` and `right`. 0: it has none in the slice, or
 * all its corners are above the slice or below it. */
static uint8_t in_slice(void) __naked
{
__asm
    ; is a corner below the first row, and is one above the last?
    ld hl, _corner_xy + 18
    ld a, (_poly_n)
    ld b, a
    ld a, (_slice_h)
    swapnib
    ld d, a
    and 0xF0
    ld e, a
    ld a, d
    and 0x0F
    ld d, a                     ; DE = rows * 16
    ld c, 0
is_row:
    ld a, (hl)
    inc hl
    or (hl)
    jr z, is_over               ; 0: at the first row
    bit 7, (hl)
    jr nz, is_over
    set 0, c                    ; under the first row
    dec hl
    ld a, (hl)
    inc hl
    sub e
    ld a, (hl)
    sbc a, d
    jr nc, is_next
is_over:
    set 1, c                    ; over the last row
is_next:
    inc hl
    djnz is_row
    ld a, c
    ld l, 0
    cp 3
    ret nz
    ; the first and the last column
    ld hl, _corner_xy
    ld e, (hl)
    inc hl
    ld d, (hl)
    ld a, d
    xor 0x80
    ld d, a                     ; with the sign bit changed, a plain compare will do
    ld b, d
    ld c, e                     ; BC = the smallest, DE = the largest
    ld a, (_poly_n)
    dec a
is_column:
    ex af, af
    inc hl
    ld a, (hl)
    inc hl
    push hl
    ld h, (hl)
    ld l, a
    ld a, h
    xor 0x80
    ld h, a
    or a
    sbc hl, bc
    add hl, bc
    jr nc, is_not_less
    ld b, h
    ld c, l
    jr is_done
is_not_less:
    or a
    sbc hl, de
    add hl, de
    jr c, is_done
    ex de, hl
is_done:
    pop hl
    ex af, af
    dec a
    jr nz, is_column
    ; (x + 7) >> 4, from 0 to the width
    ld hl, 7
    add hl, bc
    ld a, h
    sub 0x80
    jr nc, is_left
    xor a
    ld l, a
    jr is_have_left
is_left:
    cp 0x10
    jr nc, is_none
is_have_left:
    ld h, a
    ld a, l
    and 0xF0
    or h
    swapnib
    ld (_left), a
    ld c, a
    ld hl, 7
    add hl, de
    ld a, h
    sub 0x80
    jr c, is_none
    cp 0x10
    ld h, a
    ld a, (_slice_w)
    jr nc, is_have_right
    ld b, a
    ld a, l
    and 0xF0
    or h
    swapnib
    cp b
    jr c, is_have_right
    ld a, b
is_have_right:
    ld (_right), a
    ld l, 1
    cp c
    jr c, is_none
    ret nz
is_none:
    ld l, 0
    ret
__endasm;
}

void polygon(void)
{
    vx[poly_n] = vx[0];
    vy[poly_n] = vy[0];
    if (!in_slice())
        return;
__asm
    push ix
    ld a, (_poly_n)
    ld (_corners_left), a
    ld hl, _corner_xy
p_side:
    ld c, (hl)
    inc hl
    ld b, (hl)                  ; BC = xa
    inc hl
    ld e, (hl)
    inc hl
    ld d, (hl)                  ; DE = xb
    dec hl
    push hl
    push hl
    pop ix                      ; IX = x of the end. y is 18 bytes further
    ld a, c
    sub e
    ld l, a
    ld a, b
    sbc a, d
    jp po, p_sign
    xor 0x80
p_sign:
    jp m, p_top                 ; xa < xb
    or l
    jr z, p_next
    ; to the left: the lower side
    push de
    push bc
    ld l, (ix + 18)
    ld h, (ix + 19)
    ld c, (ix + 16)
    ld b, (ix + 17)
    push bc
    pop ix                      ; yb = that of the start
    ex de, hl                   ; DE = ya = that of the end
    pop bc
    pop hl
    ld a, 32
    call _edge
    jr p_next
p_top:
    push bc
    push de
    ld e, (ix + 16)
    ld d, (ix + 17)
    ld c, (ix + 18)
    ld b, (ix + 19)
    push bc
    pop ix
    pop bc
    pop hl
    xor a
    call _edge
p_next:
    pop hl
    ld a, (_corners_left)
    dec a
    ld (_corners_left), a
    jr nz, p_side
    call _poly_fill
    pop ix
__endasm;
}

uint16_t take_at;
const uint8_t *take_list;

void take_corners(void) __naked
{
__asm
    ld hl, (_take_list)
    ld de, _corner_xy
    xor a
    ld (_poly_n), a
tc_corner:
    ld a, (hl)
    inc a
    ret z
    dec a
    inc hl
    push hl
    push de
    ld hl, (_take_at)
    add hl, a
    add hl, hl
    ld a, h
    add a, 0x60
    ld h, a                     ; its yaw
    ld c, (hl)
    inc l
    ld b, (hl)
    dec l
    add a, 8
    ld h, a                     ; its pitch
    push hl
    ld hl, (_slice_yaw)
    ld a, c
    sub l
    ld (de), a
    inc de
    ld a, b
    sbc a, h
    ld (de), a
    pop hl
    ld c, (hl)
    inc l
    ld b, (hl)
    ld hl, 17
    add hl, de
    ld de, (_slice_pitch)
    ld a, e
    sub c
    ld (hl), a
    inc hl
    ld a, d
    sbc a, b
    ld (hl), a
    pop de
    inc de
    inc de
    ld hl, _poly_n
    inc (hl)
    pop hl
    jr tc_corner
__endasm;
}

const uint16_t *take_from;

void take_face(void) __naked
{
__asm
    ld a, (_poly_n)
    ld b, a
    ld hl, (_take_list)
    ld de, _corner_xy
tf_corner:
    push bc
    ld a, (hl)
    and 0x3F
    add a, a
    inc hl
    push hl
    push de
    ld hl, (_take_from)
    add hl, a                   ; its yaw
    ld c, (hl)
    inc l
    ld b, (hl)
    ld a, l
    add a, 63
    ld l, a                     ; its pitch
    push hl
    ld hl, (_slice_yaw)
    ld a, c
    sub l
    ld (de), a
    inc de
    ld a, b
    sbc a, h
    ld (de), a
    pop hl
    ld c, (hl)
    inc l
    ld b, (hl)
    ld hl, 17
    add hl, de
    ld de, (_slice_pitch)
    ld a, e
    sub c
    ld (hl), a
    inc hl
    ld a, d
    sbc a, b
    ld (hl), a
    pop de
    inc de
    inc de
    pop hl
    pop bc
    djnz tf_corner
    ret
__endasm;
}

void sky(void) __naked
{
__asm
    ld a, (_slice_w)
    ld b, a
    ld d, 0
s_column:
    push bc
    ld hl, _sky_column
    ld e, 0
    ld a, (_slice_h)
    ld c, a
    ld b, 0
    ldir
    ld a, (_slice_h)
    or a
    jr z, s_whole
    inc d
s_whole:
    pop bc
    djnz s_column
    ret
__endasm;
}

/* The squares whose angles touch those of the part. */
void find_cells(void) __naked
{
__asm
    push ix
    ld hl, (_slice_yaw)
    ld c, h                     ; the first unit
    ld de, (_part)
    ld a, d                     ; part * 16 - 1: 320 at most
    ld b, 4
    bsla de, b
    add hl, de
    dec hl
    ld a, h
    sub c
    ld b, a                     ; how many more
    add a, c
    ld (fc_last + 1), a
    ld a, b
    ld (fc_wide + 1), a
    ld hl, (_slice_pitch)
    ld a, h
    add a, 0x80
    ld (fc_high + 1), a
    ld a, (_slice_h)
    ld e, a
    ld d, 0
    ld b, 4
    bsla de, b
    or a
    sbc hl, de
    ld a, h
    add a, 0x80
    ld (fc_low + 1), a
    ld hl, 0x2000 + 2           ; the yaw of the first square
    ld de, 0x7000
    ld ix, 511
fc_square:
    ld c, (hl)
    inc l
    ld b, (hl)                  ; how wide it is
    inc b
    jr z, fc_end
    dec b
fc_last:
    ld a, 0
    sub c
    ld c, a
fc_wide:
    ld a, 0
    add a, b
    cp c
    jr c, fc_skip_5
    inc l
fc_low:
    ld b, 0
    ld a, (hl)
    cp b
    jr c, fc_skip_4
    inc l
fc_high:
    ld a, 0
    cp (hl)
    jr c, fc_skip_3
    ld a, l
    and 0xF8
    ld l, a
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    dec ix
    ld a, ixh
    or ixl
    jr z, fc_end
    inc hl
    inc hl
    jr fc_square
fc_skip_5:
    ld bc, 7
    add hl, bc
    jr fc_square
fc_skip_4:
    ld bc, 6
    add hl, bc
    jr fc_square
fc_skip_3:
    ld bc, 5
    add hl, bc
    jr fc_square
fc_end:
    inc de
    inc de
    inc de
    ld a, 0xFF
    ld (de), a
    pop ix
    ret
__endasm;
}
