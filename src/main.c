#include <tamtypes.h>
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <debug.h>
#include <libpad.h>

#include "gfx.h"
#include "input.h"
#include "grid.h"
#include "rules.h"

/* Game states */
#define STATE_PLAY  0
#define STATE_WIN   1
#define STATE_DEAD  2

int main(int argc, char **argv)
{
    (void)argc; (void)argv;

    SifInitRpc(0);
    init_scr();
    scr_printf("=== The Logic Game (Paso 4) ===\n");

    int r = SifLoadModule("rom0:SIO2MAN", 0, NULL);
    if (r < 0) r = SifLoadModule("rom0:XSIO2MAN", 0, NULL);
    if (r < 0) { scr_printf("FATAL: SIO2MAN %d\n", r); SleepThread(); }

    r = SifLoadModule("rom0:PADMAN", 0, NULL);
    if (r < 0) r = SifLoadModule("rom0:XPADMAN", 0, NULL);
    if (r < 0) { scr_printf("FATAL: PADMAN %d\n", r); SleepThread(); }

    grid_init();
    rules_scan();

    if (gfx_init() != 0) { scr_printf("FATAL: gfx_init\n"); SleepThread(); }
    input_init();

    int running = 1;
    int game_state = STATE_PLAY;

    while (running)
    {
        input_update();

        if (input_pressed(PAD_START)) running = 0;

        /* Reset level */
        if (input_pressed(PAD_SELECT))
        {
            grid_reset();
            rules_scan();
            game_state = STATE_PLAY;
        }

        /* Movement only while playing */
        if (game_state == STATE_PLAY)
        {
            MoveResult res = MOVE_NONE;

            if (input_pressed(PAD_LEFT))  res = grid_move_player(-1,  0);
            if (input_pressed(PAD_RIGHT)) res = grid_move_player( 1,  0);
            if (input_pressed(PAD_UP))    res = grid_move_player( 0, -1);
            if (input_pressed(PAD_DOWN))  res = grid_move_player( 0,  1);

            if (res == MOVE_WIN)  game_state = STATE_WIN;
            if (res == MOVE_KILL) game_state = STATE_DEAD;
        }

        /* Rescan rules every turn (in case text was moved) */
        rules_scan();

        gfx_clear(COL_BG);
        grid_draw();

        /* Rules HUD (same as before) */
        u16 baba_flags = rules_flags_for(ENT_BABA);
        gfx_rect(2, 2, 22, 22, (baba_flags & PROP_YOU) ? RGB(60, 230, 150) : RGB(70, 70, 70));

        u16 wall_flags = rules_flags_for(ENT_WALL);
        gfx_rect(26, 2, 22, 22, (wall_flags & PROP_STOP) ? RGB(230, 80, 80) : RGB(70, 70, 70));

        u16 rock_flags = rules_flags_for(ENT_ROCK);
        gfx_rect(50, 2, 22, 22, (rock_flags & PROP_PUSH) ? RGB(230, 160, 60) : RGB(70, 70, 70));

        u16 flag_flags = rules_flags_for(ENT_FLAG);
        gfx_rect(74, 2, 22, 22, (flag_flags & PROP_WIN) ? RGB(250, 220, 100) : RGB(70, 70, 70));

        /* Visual feedback for Victory or Death */
        if (game_state == STATE_WIN)
        {
            /* Transparent green tint on the borders */
            gfx_rect(0, 0, 640, 4, RGB(60, 230, 150));
            gfx_rect(0, 444, 640, 4, RGB(60, 230, 150));
            gfx_rect(0, 0, 4, 448, RGB(60, 230, 150));
            gfx_rect(636, 0, 4, 448, RGB(60, 230, 150));
        }
        
        else if (game_state == STATE_DEAD)
        {
            /* Red tint */
            gfx_rect(0, 0, 640, 4, RGB(230, 80, 80));
            gfx_rect(0, 444, 640, 4, RGB(230, 80, 80));
            gfx_rect(0, 0, 4, 448, RGB(230, 80, 80));
            gfx_rect(636, 0, 4, 448, RGB(230, 80, 80));
        }

        gfx_frame_end();
    }

    input_shutdown();
    gfx_shutdown();
    return 0;
}