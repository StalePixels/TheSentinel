#ifndef TABLES_H
#define TABLES_H
#include <stdint.h>
/* `o`: the original's memory from 0x6600 to 0x72FF. */
void tables_make(const uint8_t *o);
#endif
