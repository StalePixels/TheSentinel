/* The program of the NEX, run by a Z80 core with the Z80N's own instructions. */
#ifndef NEXT_H
#define NEXT_H
#include <stdint.h>
extern uint8_t nm[65536];               /* 0x8000 and up: main memory and one bank */
extern uint8_t next_pages[256][8192];   /* what slots 0 to 3 can have */
extern int next_slots[4];
void next_load(const char *nex, const char *map, int bank);
uint16_t next_sym(const char *name);
uint8_t *next_var(const char *name);
void next_word(const char *name, unsigned v);
/* Calls a function with no arguments. Returns its T-states, with no waits. */
unsigned long next_call(const char *name);
/* The T-states of the functions named here, summed over the calls. */
void next_watch(const char *name);
void next_report(double calls);
#endif
