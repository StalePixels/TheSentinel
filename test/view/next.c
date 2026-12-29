#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "z80.h"
#include "next.h"

uint8_t nm[65536], next_pages[256][8192];
int next_slots[4];
static z80 cpu;
static struct { char *name; uint16_t at; int bank; } syms[30000];
static int nsyms, bank_now;
static struct { const char *name; uint16_t at, back, sp; unsigned long from, sum, n; } watched[24];
static int nwatched;

uint16_t next_sym(const char *name)
{
    int i;
    for (i = 0; i < nsyms; ++i) if (!strcmp(syms[i].name, name)) return syms[i].at;
    fprintf(stderr, "the map has no %s\n", name); exit(1);
}
uint8_t *next_var(const char *name) { return nm + next_sym(name); }
void next_word(const char *name, unsigned v) { uint8_t *p = next_var(name); p[0] = v; p[1] = v >> 8; }

static uint8_t rd(void *u, uint16_t a) { (void)u; return a < 0x8000 ? next_pages[next_slots[a >> 13]][a & 0x1FFF] : nm[a]; }
static void wr(void *u, uint16_t a, uint8_t v) { (void)u; if (a < 0x8000) next_pages[next_slots[a >> 13]][a & 0x1FFF] = v; else nm[a] = v; }
static uint8_t in(z80 *z, uint8_t p) { (void)z; (void)p; return 0xFF; }
static void out(z80 *z, uint8_t p, uint8_t v) { (void)z; (void)p; (void)v; }

void next_load(const char *nex, const char *map, int bank)
{
    static const uint8_t first[8] = { 5, 2, 0, 1, 3, 4, 6, 7 };
    static uint8_t head[512], b[16384];
    char l[400], n[200]; unsigned a; int i, k;
    FILE *f = fopen(nex, "rb");
    if (!f || fread(head, 1, 512, f) != 512) { fprintf(stderr, "cannot read %s\n", nex); exit(1); }
    bank_now = bank;
    for (i = 0; i < 112; ++i) {
        k = i < 8 ? first[i] : i;
        if (!head[18 + k]) continue;
        if (fread(b, 1, 16384, f) != 16384) exit(1);
        if (k == 2) memcpy(nm + 0x8000, b, 16384);
        if (k == bank) memcpy(nm + 0xC000, b, 16384);
    }
    fclose(f);
    f = fopen(map, "r");
    if (!f) { fprintf(stderr, "cannot read %s\n", map); exit(1); }
    while (fgets(l, sizeof l, f))
        if (sscanf(l, "%199s = $%x ; addr", n, &a) == 2 && nsyms < 30000) { syms[nsyms].name = strdup(n); syms[nsyms++].at = a; }
    fclose(f);
    z80_init(&cpu);
    cpu.read_byte = rd; cpu.write_byte = wr; cpu.port_in = in; cpu.port_out = out;
}

#define B(n) rd(0, (uint16_t)(cpu.pc + (n)))
static int z80n(void)
{
    uint8_t op = B(1);
    uint16_t v, de = cpu.d << 8 | cpu.e, nn = B(2) | B(3) << 8;
    int n = 2, t = 8, s = cpu.b & 31;
    if (B(0) != 0xED) return 0;
    switch (op) {
    case 0x23: cpu.a = cpu.a << 4 | cpu.a >> 4; break;
    case 0x30: v = cpu.d * cpu.e; cpu.d = v >> 8; cpu.e = v; break;
    case 0x31: v = (cpu.h << 8 | cpu.l) + cpu.a; cpu.h = v >> 8; cpu.l = v; break;
    case 0x32: v = de + cpu.a; cpu.d = v >> 8; cpu.e = v; break;
    case 0x33: v = (cpu.b << 8 | cpu.c) + cpu.a; cpu.b = v >> 8; cpu.c = v; break;
    case 0x34: v = (cpu.h << 8 | cpu.l) + nn; cpu.h = v >> 8; cpu.l = v; n = 4; t = 16; break;
    case 0x35: v = de + nn; cpu.d = v >> 8; cpu.e = v; n = 4; t = 16; break;
    case 0x36: v = (cpu.b << 8 | cpu.c) + nn; cpu.b = v >> 8; cpu.c = v; n = 4; t = 16; break;
    case 0x28: v = s > 15 ? 0 : de << s; cpu.d = v >> 8; cpu.e = v; break;
    case 0x29: v = (uint16_t)((int16_t)de >> (s > 15 ? 15 : s)); cpu.d = v >> 8; cpu.e = v; break;
    case 0x2A: v = s > 15 ? 0 : de >> s; cpu.d = v >> 8; cpu.e = v; break;
    case 0x8A: cpu.sp -= 2; wr(0, cpu.sp + 1, B(2)); wr(0, cpu.sp, B(3)); n = 4; t = 23; break;
    case 0x91: if (B(2) >= 0x50 && B(2) < 0x54) next_slots[B(2) - 0x50] = B(3); n = 4; t = 20; break;
    case 0x92: if (B(2) >= 0x50 && B(2) < 0x54) next_slots[B(2) - 0x50] = cpu.a; n = 3; t = 17; break;
    default: return 0;
    }
    cpu.pc += n;
    cpu.cyc += t;
    return 1;
}

void next_watch(const char *name) { watched[nwatched].name = name; watched[nwatched++].at = next_sym(name); }
void next_report(double calls)
{
    int i;
    for (i = 0; i < nwatched; ++i)
        printf("  %-22s %8.0f T in %6.1f calls\n", watched[i].name, watched[i].sum / calls, watched[i].n / calls);
    for (i = 0; i < nwatched; ++i) watched[i].sum = watched[i].n = 0;
}

unsigned long next_call(const char *name)
{
    unsigned long start = cpu.cyc;
    int i;
    cpu.sp = 0xBFE0;
    nm[--cpu.sp] = 0; nm[--cpu.sp] = 0;     /* it returns to 0 */
    cpu.pc = next_sym(name);
    while (cpu.pc) {
        for (i = 0; i < nwatched; ++i) {
            if (cpu.pc == watched[i].at && !watched[i].back) {
                watched[i].back = nm[cpu.sp] | nm[(uint16_t)(cpu.sp + 1)] << 8; watched[i].sp = cpu.sp + 2; watched[i].from = cpu.cyc;
            } else if (watched[i].back && cpu.pc == watched[i].back && cpu.sp >= watched[i].sp) {
                watched[i].back = 0; watched[i].sum += cpu.cyc - watched[i].from; ++watched[i].n;
            }
        }
        if (!z80n()) z80_step(&cpu);
        if (cpu.cyc - start > 400000000) { fprintf(stderr, "%s does not return\n", name); exit(1); }
    }
    for (i = 0; i < nwatched; ++i) watched[i].back = 0;
    return cpu.cyc - start;
}
