/* The objects. Their shapes come from the original: corners as an angle, a distance
 * and a height, and faces of 3 or 4 corners. The light on a face is worked out here. */
#include <string.h>
#include "rules/rules.h"
#include "view/arc.h"
#include "view/view.h"
#include "view/model.h"

/* Offsets in the original's memory from 0x6600. */
#define FIRST_CORNER  0x0000            /* [type]: the corners of a type */
#define FIRST_FACE    0x000B
#define ORDER         0x0016            /* 0: the faces are in order. 1, 3: from below, 2: from the front, in two parts */
#define CORNER_YAW    0x00A0
#define CORNER_Y      0x0140            /* half the height, the sign in bit 7 */
#define CORNER_AWAY   0x01E0
#define FACE_KIND     0x0280            /* bit 7: the second part, bits 1 to 5: colour, bit 0: 4 corners */
#define FACE_LOW      0x0320            /* where its list of corners is */
#define FACE_HIGH     0x03C0
#define FACES         148

static uint8_t face_yaw[FACES], face_tilt[FACES];

/* What the eye sees of each object: 32 yaws, then 32 pitches. */
static uint8_t known[OBJECTS];
static uint16_t middles[OBJECTS];       /* the yaw of its middle */
static uint8_t second[OBJECTS];         /* its faces are drawn in two parts */
static uint16_t highest[OBJECTS], lowest[OBJECTS];      /* pitches, + 0x8000 */
static uint16_t reach[OBJECTS];         /* how far it goes to both sides of its middle */

static int16_t side, ahead;             /* of a corner */

/* Turns the corner by `turn` round the middle of the object. */
static void turned(uint8_t corner, uint16_t turn)
{
    uint8_t r = model[CORNER_AWAY + corner], a, c, q, n;
    uint16_t v = turn + ((uint16_t)model[CORNER_YAW + corner] << 8);

    q = (uint8_t)(v >> 14);
    n = (uint8_t)(v >> 7) & 0x7F;
    a = sine[n];
    c = n ? sine[128 - n] : 255;
    if (q & 1) {
        n = a;
        a = c;
        c = n;
    }
    side = (uint8_t)(((uint16_t)r * a) >> 8);
    ahead = (uint8_t)(((uint16_t)r * c) >> 8);
    if (q & 2)
        side = -side;
    if (q == 1 || q == 2)
        ahead = -ahead;
}

static int16_t height(uint8_t corner)
{
    uint8_t h = model[CORNER_Y + corner];

    return h & 0x80 ? -(int16_t)((h & 0x7F) << 1) : (int16_t)(h << 1);
}

static const uint8_t *face_corners(uint8_t f)
{
    return model + (((uint16_t)model[FACE_HIGH + f] << 8 | model[FACE_LOW + f]) - 0x6600);
}

void models_start(void)
{
    uint8_t type, f, end, first, i;
    const uint8_t *l;
    int16_t p[3][3];
    int32_t x, y, z;

    for (type = 0; type != TYPES; ++type) {
        first = model[FIRST_CORNER + type];
        f = model[FIRST_FACE + type];
        end = model[FIRST_FACE + type + 1];
        for (; f != end; ++f) {
            l = face_corners(f);
            for (i = 0; i != 3; ++i) {
                turned(first + (l[i] & 0x3F), 0);
                p[i][0] = side;
                p[i][1] = height(first + (l[i] & 0x3F));
                p[i][2] = ahead;
            }
            for (i = 0; i != 3; ++i) {
                p[1][i] -= p[0][i];
                p[2][i] -= p[0][i];
            }
            x = (int32_t)p[1][1] * p[2][2] - (int32_t)p[1][2] * p[2][1];
            y = (int32_t)p[1][2] * p[2][0] - (int32_t)p[1][0] * p[2][2];
            z = (int32_t)p[1][0] * p[2][1] - (int32_t)p[1][1] * p[2][0];
            while (x > 0x3FFF || x < -0x3FFF || y > 0x3FFF || y < -0x3FFF || z > 0x3FFF || z < -0x3FFF) {
                x >>= 1;
                y >>= 1;
                z >>= 1;
            }
            face_yaw[f] = (uint8_t)(arc_of((int16_t)x, (int16_t)z) >> 8);
            face_tilt[f] = (uint8_t)(arc_up((int16_t)y, arc_length()) >> 8);
        }
    }
}

void model_forget(uint8_t n) { known[n] = 0; }
void models_forget(void) { memset(known, 0, sizeof known); }

static void look_at(uint8_t n, uint16_t *yaws, uint16_t *pitches)
{
    uint8_t type = ob.type[n], c, end, m;
    uint16_t a, away, turn, p, high = 0, low = 0xFFFF, wide = 0;
    int16_t up;

    a = arc_of((int16_t)(((uint16_t)ob.x[n] << 8 | 0x80) - eye_x), (int16_t)(((uint16_t)ob.z[n] << 8 | 0x80) - eye_z));
    away = arc_length();
    up = (int16_t)(((uint16_t)ob.y[n] << 8 | ob.yf[n]) - eye_y);
    turn = ((uint16_t)ob.yaw[n] << 8) - a;
    end = model[FIRST_CORNER + type + 1];
    for (c = model[FIRST_CORNER + type]; c != end; ++c) {
        turned(c, turn);
        p = arc_of(side, (int16_t)(away + ahead));
        *yaws++ = a + p;
        if (p & 0x8000)
            p = 0 - p;
        if (p > wide)
            wide = p;
        p = arc_up(up + height(c), arc_length());
        *pitches++ = p;
        p ^= 0x8000;
        if (p > high)
            high = p;
        if (p < low)
            low = p;
    }
    m = model[ORDER + type];
    second[n] = m & 1 ? up > 0 : m && (uint8_t)((uint8_t)(turn >> 8) + 0xC0) & 0x80;
    middles[n] = a;
    highest[n] = high;
    lowest[n] = low;
    reach[n] = wide;
    known[n] = 1;
}

void model_draw(uint8_t n)
{
    uint8_t type = ob.type[n], f, end, passes, pass, kind;
    uint16_t *seen = (uint16_t *)(SHAPES_AT + ((uint16_t)n << 7)), a;

    if (!known[n])
        look_at(n, seen, seen + 32);
    a = slice_pitch + 0x8000;
    if (lowest[n] > a || highest[n] < a - ((uint16_t)slice_h << 4))
        return;
    /* from the left edge of the slice, less than its width and twice the reach */
    a = middles[n] - slice_yaw + reach[n];
    if (a > ((uint16_t)slice_w << 4) + (reach[n] << 1))
        return;
    take_from = seen;
    passes = second[n] ? 2 : 1;
    end = model[FIRST_FACE + type + 1];
    for (pass = 0; pass != passes; ++pass)
        for (f = model[FIRST_FACE + type]; f != end; ++f) {
            kind = model[FACE_KIND + f];
            if (passes == 2 && (kind & 0x80 ? !pass : pass))
                continue;
            take_list = face_corners(f);
            poly_n = (kind & 1) + 3;
            take_face();
            poly_colour = COLOUR_THINGS + (face_material[f] << 3)
                + face_light[((uint8_t)(face_yaw[f] + ob.yaw[n]) >> 1 & 0x78) | ((uint8_t)(face_tilt[f] + 0x40) >> 4 & 7)];
            polygon();
        }
}
