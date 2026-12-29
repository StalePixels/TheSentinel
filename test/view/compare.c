/* The view as the NEX has it, compiled for the Z80N, against the same view in C on
 * this computer: the angles of the corners, the squares, and the pixels.
 *   compare DISK NEX MAP landscapes seed */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "original.h"
#include "next.h"
#include "rules/rules.h"
#include "view/arc.h"
#include "view/tables.h"
#include "view/view.h"
#include "view/model.h"

uint8_t tables_mem[0x2000], eye_mem[0x2000], cells_mem[0x2000], slice_mem[0x2000], shapes_mem[0x2000];
static unsigned rs;
static unsigned rn(unsigned n) { rs = rs * 1103515245u + 12345; return (rs >> 16) % n; }

int main(int argc, char **argv)
{
    int n, k, i, x, y, d, bad = 0, wrong = 0, most = 0, worst_n = 0;
    unsigned long eye_t = 0, find_t = 0, slice_t = 0, slices = 0, t, worst = 0, flat_t = 0, flats = 0;
    (void)argc;
    original_load(argv[1]);
    next_load(argv[2], argv[3], 17);
    next_slots[0] = 44; next_slots[1] = 43; next_slots[2] = 30; next_slots[3] = 31;
    tables_make(om + 0x6600);
    memcpy(next_pages[43], om + 0x6600, 8192);
    models_start();
    /* the tables, as the program makes them */
    static const char *w[] = { "_polygon", "fast_c__edge", "fast_c__poly_fill", "_sky", "_model_draw", "view_c__draw_square", "view_c__in_rows", "view_c__draw_own", "_find_cells" };
    for (i = 0; i < 9; ++i) next_watch(w[i]);
    memcpy(next_pages[48], om + 0x6600, 8192);
    next_call("_view_start");
    if (memcmp(next_pages[30], tables_mem, 0x1300) || memcmp(next_pages[30] + 0x1800, tables_mem + 0x1800, 0x800)) { printf("the tables are DIFFERENT\n"); ++bad; }
    next_report(1);
    for (n = 0; n < atoi(argv[4]); ++n) {
        rs = atoi(argv[5]) * 1000 + n;
        land_hi = rn(10) << 4 | rn(10); land_lo = rn(10) << 4 | rn(10);
        land_make(); land_people();
        for (i = rn(20); i; --i) { k = object_new(rn(4)); object_scatter(k, 11); }
        k = rn(8) ? (int)player : NOBODY;
        eye_of = k;
        if (k == NOBODY) { eye_x = 0x0F80; eye_y = 30 << 8; eye_z = 0xC280; }
        else { eye_x = ob.x[k] << 8 | 0x80; eye_y = ob.y[k] << 8 | ob.yf[k]; eye_z = ob.z[k] << 8 | 0x80; }
        view_eye();
        memcpy(next_pages[30] + 0x1300, ground, 1024);
        memcpy(next_var("_tile"), tile, sizeof tile); memcpy(next_var("_ob"), &ob, sizeof ob);
        next_word("_eye_x", eye_x); next_word("_eye_y", eye_y); next_word("_eye_z", eye_z); *next_var("_eye_of") = eye_of;
        next_slots[1] = 43;
        eye_t += next_call("_view_eye");
        for (i = 0; i < 0x1000; ++i) if (next_pages[31][i] != eye_mem[i]) { ++bad; if (bad < 4) printf("landscape %02x%02x: corner %d DIFFERENT\n", land_hi, land_lo, i >> 1 & 1023); break; }
        for (i = 0; all_cells[i].wide != 0xFF; ++i) ;
        if (memcmp(next_pages[43], cells_mem, i * 8)) { ++bad; printf("landscape %02x%02x: the squares are DIFFERENT\n", land_hi, land_lo); }
        for (k = 0; k < 12; ++k) {
            int rows = k & 1 || getenv("TS_LOW") ? 16 : 240;
            slice_yaw = rn(65536); slice_pitch = 4320 + ((int)rn(100) - 60) * 256; slice_w = k % 3 ? 32 : 8; slice_h = rows; part = slice_w;
            if (eye_of == NOBODY) { slice_yaw = 0xF600 + rn(10) * 512; slice_pitch = 4320 - 22 * 256; }
            for (i = 0; i < 256; ++i) sky_column[i] = 100;
            memset(slice_mem, 0, sizeof slice_mem);
            view_find(); view_slice();
            memset(next_pages[44], 0, 8192); memset(next_var("_sky_column"), 100, 256);
            next_word("_slice_yaw", slice_yaw); next_word("_slice_pitch", slice_pitch); *next_var("_slice_w") = slice_w; *next_var("_slice_h") = rows; next_word("_part", part);
            find_t += next_call("_view_find");
            next_slots[1] = 46;
            t = next_call("_view_slice");
            next_slots[1] = 43;
            if (rows == 240 && slice_w == 32) { slice_t += t; ++slices; if (t > worst) { worst = t; worst_n = land_hi << 8 | land_lo; } } else if (slice_w == 32) { flat_t += t; ++flats; }
            for (d = x = 0; x < slice_w; ++x) for (y = 0; y < rows; ++y) d += slice_mem[x << 8 | y] != next_pages[44][x << 8 | y];
            if (d > most) most = d;
            wrong += d;
            if (d > 60 && getenv("TS_DEBUG")) {
                int o;
                for (x = 0; x < slice_w; ++x) for (y = 0; y < rows; ++y) if (slice_mem[x << 8 | y] != next_pages[44][x << 8 | y]) { printf("  %d,%d: %d, next %d\n", x, y, slice_mem[x << 8 | y], next_pages[44][x << 8 | y]); x = 999; break; }
                for (o = 0; o < 64; ++o) if (memcmp(shapes_mem + o * 128, next_pages[46] + o * 128, 128) && !(ob.under[o] & 0x80)) { printf("  object %d type %d at %d,%d eye %d,%d:", o, ob.type[o], ob.x[o], ob.z[o], eye_x >> 8, eye_z >> 8); for (i = 0; i < 128; i += 2) { int u = shapes_mem[o * 128 + i] | shapes_mem[o * 128 + i + 1] << 8, v = next_pages[46][o * 128 + i] | next_pages[46][o * 128 + i + 1] << 8; if (u != v) printf(" %d:%04x/%04x", i / 2, u, v); } puts(""); }
            }
            if (d > 60) { ++bad; if (bad < 10) printf("landscape %02x%02x slice %d (%d x %d): %d pixels DIFFERENT\n", land_hi, land_lo, k, slice_w, rows, d); }
        }
    }
    printf("%d landscapes: eye %lu T, find %lu T, slice %lu T (worst %lu at %04x), 16 rows %lu T, other pixels %d, at most %d in a slice: %s\n", n, eye_t / n, find_t / n / 12,
           slices ? slice_t / slices : 0, worst, worst_n, flats ? flat_t / flats : 0, wrong, most, bad ? "DIFFERENT" : "the same");
    next_report(n * 12);
    return bad != 0;
}
