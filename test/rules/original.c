/* The original's own code, run by a Z80 core on the computer. It gives the
 * states that the rules of the new game must have. See test/README.md. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "original.h"
#include "z80.h"

#define FRAME 70908             /* T-states of a +3 */
#define DISK_SIZE 78080
#define FIRST 0x6600
#define SECTORS 67

/* The keyboard: ^ is CAPS SHIFT and $ is SYMBOL SHIFT. */
static const char *rows[8] = { "^ZXCV", "ASDFG", "QWERT", "12345", "09876", "POIUY", "\nLKJH", " $MNB" };

uint8_t om[65536], okeys[8], oseen[65536];
unsigned long long otime, oframes;
void (*oport)(uint8_t port, uint8_t v);
static z80 cpu;
static unsigned long long next_int;
typeof(oreg) oreg;

static uint8_t rd(void *u, uint16_t a) { (void)u; return om[a]; }
static void wr(void *u, uint16_t a, uint8_t v) { (void)u; if (a >= 0x4000) om[a] = v; }
static void out(z80 *z, uint8_t p, uint8_t v) { (void)z; if (oport) oport(p, v); }
static uint8_t in(z80 *z, uint8_t p)
{
    int i;
    uint8_t v = 0, high = z->a;         /* in a,(n) puts A on the high half */
    if (p != 0xFE) return p == 0x1F ? 0 : 0xFF;
    if (om[(uint16_t)(z->pc - 2)] == 0xED) high = z->b;
    for (i = 0; i < 8; ++i)
        if (!(high & (1 << i))) v |= okeys[i];
    return (uint8_t)~v;
}

void original_load(const char *disk)
{
    static uint8_t d[DISK_SIZE];
    FILE *f = fopen(disk, "rb");
    unsigned n, t, s, i, a = FIRST;
    if (!f || fread(d, 1, sizeof d, f) != sizeof d) { fprintf(stderr, "cannot read %s\n", disk); exit(1); }
    fclose(f);
    memset(om, 0, sizeof om);
    for (n = 0; n < SECTORS; ++n, a += 512) {
        t = 0x8600 + 0x1300 * (n / 9);
        s = n % 9;
        for (i = 0; i < 9; ++i)
            if (d[t + 0x1A + 8 * i] == s + 1)
                memcpy(om + a, d + t + 0x100 + 512 * i, 512);
    }
    /* What it needs of the ROM: the byte that its interrupt goes through, and the
     * table of the keys, from B, H, Y on. CAPS SHIFT is 0xE3 there. */
    om[0] = 0xF3;
    for (i = 0; i < 40; ++i) {
        char k = rows[7 - i % 8][4 - i / 8];
        om[0x205 + i] = k == '\n' ? 0x0D : k == '$' ? 0x0E : k == '^' ? 0xE3 : k;
    }
}

static void go(uint16_t pc)
{
    z80_init(&cpu);
    cpu.read_byte = rd; cpu.write_byte = wr; cpu.port_in = in; cpu.port_out = out;
    cpu.pc = pc;
    cpu.sp = 0xFFE0;
}
void original_start(void) { go(0x7600); otime = oframes = 0; next_int = FRAME; }

static void step(int ints)
{
    unsigned long before = cpu.cyc;
    oseen[cpu.pc] = 1;
    z80_step(&cpu);
    otime += cpu.cyc - before;
    if (otime >= next_int) {
        next_int += FRAME;
        ++oframes;
        if (ints) { z80_gen_int(&cpu, 0xFF); }
    } else if (cpu.int_pending && !cpu.iff1 && otime + FRAME - next_int > 64)
        cpu.int_pending = 0;            /* the ULA holds the line for a moment only */
}
int original_run(uint16_t to, unsigned long long limit)
{
    unsigned long long end = otime + limit;
    do { step(1); if (cpu.pc == to) return 1; } while (otime < end);
    return 0;
}
int original_call(uint16_t at, unsigned long long limit)
{
    z80 keep = cpu;
    unsigned long long end = otime + limit;
    int ok = 0;
    cpu.iff1 = cpu.iff2 = 0; cpu.int_pending = 0; cpu.halted = 0;
    cpu.sp = 0xFFD0; om[0xFFD0] = 0; om[0xFFD1] = 0;
    cpu.pc = at;
    cpu.a = oreg.a; cpu.b = oreg.b; cpu.c = oreg.c; cpu.d = oreg.d; cpu.e = oreg.e;
    cpu.h = oreg.h; cpu.l = oreg.l; cpu.cf = oreg.carry & 1;
    while (otime < end) { step(0); if (cpu.pc == 0) { ok = 1; break; } }
    oreg.a = cpu.a; oreg.b = cpu.b; oreg.c = cpu.c; oreg.d = cpu.d; oreg.e = cpu.e;
    oreg.h = cpu.h; oreg.l = cpu.l; oreg.carry = cpu.cf;
    cpu = keep;
    return ok;
}
void original_key(char c, int down)
{
    int r;
    const char *p;
    for (r = 0; r < 8; ++r)
        if (c && (p = strchr(rows[r], c))) {
            if (down) okeys[r] |= 1 << (p - rows[r]); else okeys[r] &= ~(1 << (p - rows[r]));
        }
}
