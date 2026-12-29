/* The view. It is a panorama: a screen column is an angle, 16 to 1/256 of a turn,
 * and so is a row. So the picture of a turned eye is the same picture, moved. */
#ifndef VIEW_H
#define VIEW_H

#include <stdint.h>

#define VIEW_W      320
#define VIEW_H_     240
#define SLICE_W     32
#define LOW_SLICE   16                  /* rows: most shapes near such a slice are not in it */

/* Slot 3, page PAGE_EYE: the corners of the squares as the eye sees them, and the
 * squares that are in sight now. */
#ifdef HOST
extern uint8_t eye_mem[0x2000], cells_mem[0x2000], slice_mem[0x2000], shapes_mem[0x2000];
#define EYE_AT eye_mem
#define CELLS_AT cells_mem
#define SLICE_AT slice_mem
#define SHAPES_AT shapes_mem
#else
#define EYE_AT   ((uint8_t *)0x6000)
#define CELLS_AT ((uint8_t *)0x2000)    /* slot 1, page PAGE_CELLS */
#define SHAPES_AT ((uint8_t *)0x2000)   /* slot 1 while a slice is drawn, page PAGE_SHAPES */
#define SLICE_AT ((uint8_t *)0x0000)    /* slot 0: column * 256 + row */
#endif
#define corner_yaw   ((uint16_t *)EYE_AT)               /* [1024] */
#define corner_pitch ((uint16_t *)(EYE_AT + 0x0800))    /* [1024] */

/* A square, from the farthest to the nearest. */
typedef struct {
    uint16_t at;                        /* the number of its first corner, and CELL_* */
    uint8_t yaw, wide;                  /* in 1/256 of a turn, on the safe side */
    uint8_t top, bottom;                /* pitch, + 0x80 */
    uint8_t colour, colour_2;           /* 0: out of sight. The second: of the other half */
} cell_t;
#define CELL_CUT_02  0x4000             /* two triangles, along corners 0 and 2 */
#define CELL_CUT_13  0x8000
#define CELL_OBJECT  0x2000
#define CELL_NUMBER  0x03FF

#define all_cells   ((cell_t *)CELLS_AT)                /* [961 + 1] */
#define cells       ((cell_t *)(EYE_AT + 0x1000))       /* [512], in sight */

/* The eye. */
extern uint16_t eye_x, eye_y, eye_z;    /* in 1/256 of a square */
extern uint8_t eye_of;                  /* the object that looks, or NOBODY */

/* What to draw: a part of the panorama. */
extern uint16_t slice_yaw, slice_pitch; /* its left and its top edge */
extern uint8_t slice_w, slice_h;        /* columns, 32 at most, and rows */

void *view_eye(void);                   /* after the eye moved */
void *view_changed(void);               /* after something changed on square view_square */
extern uint16_t view_square;
/* The squares in sight for `part` columns from slice_yaw and slice_h rows. */
extern uint16_t part;
void *view_find(void);
void *view_slice(void);                 /* draws one slice, from the squares found */

/* --- fast.c ---------------------------------------------------------------*/

/* Corners of a polygon in 1/16 of a pixel from the top left of the slice, clockwise. */
extern int16_t corner_xy[18];
#define vx corner_xy
#define vy (corner_xy + 9)
extern uint8_t poly_n, poly_colour;
void polygon(void);                     /* one that is anticlockwise is not drawn */
extern uint16_t take_at;                /* a square, */
extern const uint8_t *take_list;        /* and which of its corners, to 0xFF */
void take_corners(void);                /* puts them in vx, vy and poly_n */
extern const uint16_t *take_from;       /* 32 yaws, then 32 pitches */
void take_face(void);                   /* poly_n corners of those, by take_list */
void sky(void);
extern uint8_t sky_column[256];         /* the rows of the sky in this slice */
void find_cells(void);

/* colours.c */
extern const uint8_t light[49];         /* of a slope: rise along x and z, -3 to 3 */
extern const uint8_t face_material[148];
extern const uint8_t face_light[128];

#endif
