#include <tamtypes.h>
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <debug.h>
#include <libpad.h>

#include "gfx.h"
#include "input.h"
#include "grid.h"

int main(int argc, char **argv)
{
    (void)argc; (void)argv;

    SifInitRpc(0);
    init_scr();
    scr_printf("=== The Logic Game ===\n");

    /* --- Load IOP modules for pad --- */
    scr_printf("[IOP] SIO2MAN...\n");
    int r = SifLoadModule("rom0:SIO2MAN", 0, NULL);
    if (r < 0) r = SifLoadModule("rom0:XSIO2MAN", 0, NULL);

    if (r < 0)
    {
        scr_printf("FATAL: SIO2MAN (%d)\n", r);
        SleepThread();
    }

    scr_printf("[IOP] SIO2MAN OK\n");

    scr_printf("[IOP] PADMAN...\n");
    r = SifLoadModule("rom0:PADMAN", 0, NULL);
    if (r < 0) r = SifLoadModule("rom0:XPADMAN", 0, NULL);
    
    if (r < 0)
    {
        scr_printf("FATAL: PADMAN (%d)\n", r);
        SleepThread();
    }

    scr_printf("[IOP] PADMAN OK\n");

    /* --- GS --- */
    if (gfx_init() != 0)
    {
        scr_printf("FATAL: gfx_init\n");
        SleepThread();
    }

    /* --- Pad --- */
    if (input_init() == 0)
    {
        /* OK */
    }

    /* --- Nivel --- */
    grid_init();

    /* --- init loop --- */
    int running = 1;

    while (running)
    {
        input_update();

        if (input_pressed(PAD_START))  running = 0;
        if (input_pressed(PAD_LEFT))   grid_move_player(-1,  0);
        if (input_pressed(PAD_RIGHT))  grid_move_player( 1,  0);
        if (input_pressed(PAD_UP))     grid_move_player( 0, -1);
        if (input_pressed(PAD_DOWN))   grid_move_player( 0,  1);
        if (input_pressed(PAD_SELECT)) grid_reset();

        gfx_clear(COL_BG);
        grid_draw();
        gfx_frame_end();
    }

    input_shutdown();
    gfx_shutdown();
    return 0;
}