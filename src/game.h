/* What the parts of the program share: the pages, the frame clock, the keys, and the
 * functions of each bank. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <arch/zxn.h>
#include "mem/mem.h"
#include "spooge.h"
#include "rules/rules.h"
#include "view/view.h"

/* --- pages -----------------------------------------------------------------
 *
 *  18 to 27   Layer 2, buffer 0
 *  28 to 29   where the files are on the card (SPO/OGE)
 *  30         tables: src/view/arc.h
 *  31         what the eye sees: src/view/view.h
 *  32 to 37   code banks 16 rules, 17 view, 18 panel
 *  43         all squares, from the farthest
 *  44, 45     strips of the view, drawn before they are needed
 *  46         what the eye sees of the objects
 *  48 to 52   the original's program and data, from 0x6600
 *  54 to 63   Layer 2, buffer 1
 */
#define PAGE_BUF_0   18
#define PAGE_BUF_1   54
#define PAGE_TABLES  30
#define PAGE_EYE     31
#define PAGE_CELLS   43
#define PAGE_STRIPS  44
#define PAGE_SHAPES  46
#define PAGE_ORIG    48
#define PAGE_TILES   11                 /* the tilemap and its tiles */
#define BANK_RULES   16
#define BANK_VIEW    17
#define BANK_PANEL   18

#define RULES(f)     sp_far16(f, SP_BANK16(BANK_RULES))
#define VIEW(f)      sp_far16(f, SP_BANK16(BANK_VIEW))
#define PANEL(f)     sp_far16(f, SP_BANK16(BANK_PANEL))

#define MAP_0(page)  ZXN_NEXTREGA(REG_MMU0, (page))
#define MAP_1(page)  ZXN_NEXTREGA(REG_MMU1, (page))

/* --- system.c, main memory -------------------------------------------------*/

extern volatile uint8_t frames;         /* counts every frame */
extern volatile uint8_t steps;          /* counts 1/50 s, at 50 and 60 Hz */
extern uint8_t clocks_run;              /* the enemies' clocks go on */

void system_start(void);
void map_files(void);                   /* before any call that reads the card */
void map_game(void);                    /* and after it */
void wait_frame(void);
void orig_copy(void *to, uint16_t a, uint16_t n);       /* from an address of the original */

/* The rows of keys as they are now: a set bit is a key that is down. */
extern uint8_t rows[8];
void keys_read(void);
uint8_t key_char(void);                 /* the key that is down now, or 0. DELETE is 8 */
uint8_t key_wait(void);                 /* a new key */
extern uint8_t controls;                /* 1 keys, 2 Sinclair, 3 cursor, 4 Kempston */
uint8_t stick_read(void);               /* STICK_* */
#define STICK_RIGHT 1
#define STICK_LEFT  2
#define STICK_DOWN  4
#define STICK_UP    8
#define STICK_FIRE  16

/* --- the picture on the screen ---------------------------------------------
 *
 * Layer 2 is a window on the panorama that wraps round at its edges. The frame
 * interrupt moves it, and brings in strips that pan.c has drawn. */
extern uint8_t shown;                   /* the first page of the buffer on the screen */
extern uint16_t shown_x;                /* its column at the left edge of the screen */
extern uint8_t shown_y;                 /* its row at the top edge, 16 above the view */
extern uint16_t view_yaw, view_pitch;   /* the top left corner of the view */

#define PAN_RIGHT 0
#define PAN_LEFT  1
#define PAN_UP    2
#define PAN_DOWN  3
#define PAN_SPEED 4                     /* pixels in a frame */
#define STRIP     8                     /* pixels in a strip */
extern volatile uint8_t pans;           /* strips that wait or move */
extern uint8_t pan_kind, pan_kinds[2]; /* the next one, and those in the queue */
extern uint8_t pan_first;               /* the one that moves */
extern uint8_t pan_part;                /* the pixels of it that have moved */
void pan_step(void);                    /* the interrupt's */
void pan_end(void);                     /* waits until nothing moves */

/* pan.c, bank view */
void *view_start(void);                 /* once: the tables and the models */
void *pan_ahead(void);                  /* draws the strip for pan_kind, and queues it */
void *view_all(void);                   /* the whole view in the hidden buffer */
void *view_square_again(void);          /* the part of it with view_square */
void *view_show(void);                  /* the hidden buffer is the picture now */
void *view_dissolve(void);              /* it comes through, pixel by pixel */
void *view_copy(void);                  /* what view_square_again drew, at once */
void *view_place(void);                 /* from ob.yaw and ob.pitch of the player */
extern uint16_t part_x, part_w;         /* columns that changed. part_w = 0: none in sight */
extern uint8_t dissolve_time;           /* frames for each sixteenth of it */

/* title.c, bank view: pictures that are not of a landscape, in the hidden buffer. */
void *title_all(void);
void *sky_night(void);                  /* stars in the sky of the hidden buffer */
extern uint8_t title_what;              /* TITLE_* */
#define TITLE_NAME   0                  /* the name of the game */
#define TITLE_CODE   1                  /* the secret code */
#define TITLE_KILLER 2                  /* who ended the game */

/* --- panel, bank panel -----------------------------------------------------*/

void *panel_start(void);                /* once: tiles, sprites */
void *panel_energy(void);
void *panel_watch(void);
void *panel_off(void);
void *theme_set(void);
extern uint8_t theme;                   /* 0 to 7 */
void *sights_put(void);
extern uint8_t sights;                  /* 1: they are on */
extern uint16_t sights_x;               /* in the view */
extern uint8_t sights_y;

/* The screens before and after a game. */
void *screen_menu(void);                /* chooses the controls */
void *screen_title(void);
void *screen_number(void);              /* sets land_lo, land_hi */
void *screen_preview(void);
void *screen_won(void);
void *screen_dead(void);
void *text_clear(void);

/* --- play.c ---------------------------------------------------------------*/

void play(void);

/* --- sound.c, main memory --------------------------------------------------*/

void sound_start(void);
void sound_tick(void);                  /* 50 times a second */
void sound_play(uint8_t n);             /* SND_* */
void tune_play(uint8_t n);
void sound_stop(void);
extern uint8_t tunes_on;
#define TUNE_DEAD     0
#define TUNE_TRANSFER 1
#define TUNE_HYPER    2
#define TUNE_WON      3
#define TUNE_UTURN    4

#endif
