/* The original's own code, run by a Z80 core on the computer. See test/README.md. */
#ifndef ORIGINAL_H
#define ORIGINAL_H
#include <stdint.h>

extern uint8_t om[65536];               /* its memory */
extern uint8_t okeys[8];                /* the key rows: a set bit is a key that is down */
extern unsigned long long otime;        /* T-states since the start */
extern unsigned long long oframes;      /* interrupts since the start */
extern uint8_t oseen[65536];            /* 1 at each address that was executed */

void original_load(const char *disk);
void original_start(void);
/* Runs to an address, or for `limit` T-states. Returns 1 when it got there. */
int original_run(uint16_t to, unsigned long long limit);
/* Calls a routine with interrupts off. The registers are those in `oreg`. */
int original_call(uint16_t at, unsigned long long limit);
extern struct { uint8_t a, b, c, d, e, h, l, carry; } oreg;
void original_key(char c, int down);
#endif
