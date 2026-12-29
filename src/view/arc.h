/* Angles. 65536 is a whole turn, 0 is along +z and 0x4000 along +x. The tables come
 * from the original (tables.c), so that a line of sight ends on the same square. */
#ifndef ARC_H
#define ARC_H

#include <stdint.h>

/* Slot 2, page PAGE_TABLES. */
#ifdef HOST
extern uint8_t tables_mem[0x2000];
#define TABLES_AT tables_mem
#define ARC_CALL
#else
#define ARC_CALL __z88dk_callee __preserves_regs(iyl,iyh)
#define TABLES_AT ((uint8_t *)0x4000)
#endif
#define arctan    ((uint16_t *)TABLES_AT)           /* [1025]: of n / 1024 */
#define stretch   (TABLES_AT + 0x0900)              /* [256]: how much longer the diagonal is */
#define sine      (TABLES_AT + 0x0A00)              /* [129]: a quarter of a turn */
#define MODEL_AT  0x0B00                            /* the original's 0x6600 to 0x6DBF */
#define model     (TABLES_AT + MODEL_AT)
#define ground    (TABLES_AT + 0x1300)              /* [1024]: the height of each corner */
#define inverse   ((uint16_t *)(TABLES_AT + 0x1800))    /* [1024]: 2^26 / (1024 + n) */

extern uint16_t arc_x, arc_z;           /* two lengths, below 0x8000 */
extern uint8_t arc_nx, arc_nz;          /* bit 7: x, z is negative */
extern uint16_t arc_low, arc_high;      /* the shorter and the longer, after arc_get */
extern uint8_t arc_q;                   /* 256 * shorter / longer */

uint16_t arc_get(void);
uint16_t arc_length(void);              /* sqrt(x * x + z * z), after arc_get */
/* Of the signed lengths. */
uint16_t arc_of(int16_t x, int16_t z) ARC_CALL;
/* The angle upwards of a point `up` higher and `away` from here. */
uint16_t arc_up(int16_t up, uint16_t away) ARC_CALL;

#endif
