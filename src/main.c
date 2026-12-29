/* Start-up, then the game, for ever. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "game.h"
#include "view/tables.h"

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load_group(GROUP_PROGRAM);
    system_start();
    VIEW(view_start);
    PANEL(panel_start);
    sound_start();
    PANEL(screen_menu);
    for (;;) {
        PANEL(screen_title);
        PANEL(screen_number);
        for (;;) {
            PANEL(screen_preview);
            play();
            if (ended == END_DEAD) {
                tune_play(TUNE_DEAD);
                PANEL(screen_dead);
            } else
                break;
        }
        if (ended == END_WON) {
            tune_play(TUNE_WON);
            PANEL(screen_won);
        }
        sound_stop();
    }
}
