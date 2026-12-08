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
#include "font.h"

#define STATE_PLAY  0
#define STATE_WIN   1
#define STATE_DEAD  2

int main(int argc, char **argv)
{
    (void)argc; (void)argv;

    SifInitRpc(0);
    init_scr();
    scr_printf("=== The Logic Game alpha-5 ===\n");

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

        /* Undo */
        if (input_pressed(PAD_CIRCLE))
        {
            if (grid_can_undo())
            {
                grid_undo();
                rules_scan(); /* Rescan because text was moved */
                game_state = STATE_PLAY; /* Recover from victory/death */
            }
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

            /* Scan rules after each successful move */
            if (res != MOVE_NONE)
            {
                rules_scan();
            }
        }

        gfx_clear(COL_BG);
        grid_draw();

        /* --- Rules HUD --- */
        u16 baba_flags = rules_flags_for(ENT_BABA);
        gfx_rect(4, 4, 16, 16, (baba_flags & PROP_YOU) ? RGB(60, 230, 150) : RGB(70, 70, 70));
        gfx_text(22, 9, "BABA", (baba_flags & PROP_YOU) ? COL_WHITE : RGB(100,100,100), 1);

        u16 wall_flags = rules_flags_for(ENT_WALL);
        gfx_rect(64, 4, 16, 16, (wall_flags & PROP_STOP) ? RGB(230, 80, 80) : RGB(70, 70, 70));
        gfx_text(82, 9, "WALL", (wall_flags & PROP_STOP) ? COL_WHITE : RGB(100,100,100), 1);

        u16 rock_flags = rules_flags_for(ENT_ROCK);
        gfx_rect(124, 4, 16, 16, (rock_flags & PROP_PUSH) ? RGB(230, 160, 60) : RGB(70, 70, 70));
        gfx_text(142, 9, "ROCK", (rock_flags & PROP_PUSH) ? COL_WHITE : RGB(100,100,100), 1);

        u16 flag_flags = rules_flags_for(ENT_FLAG);
        gfx_rect(184, 4, 16, 16, (flag_flags & PROP_WIN) ? RGB(250, 220, 100) : RGB(70, 70, 70));
        gfx_text(202, 9, "FLAG", (flag_flags & PROP_WIN) ? COL_WHITE : RGB(100,100,100), 1);

        /* --- Undo indicator (bottom left) --- */
        /* Draw text that reads "UNDO: X" using our font */
        int ux = 10;
        int uy = 430;
        
        int uc = grid_undo_count();

        gfx_text(ux, uy, "UNDO", RGB(150, 150, 160), 2);

        char num_str[4];
        int  u = 0;
        if (uc >= 10) num_str[u++] = '0' + (uc / 10);
        num_str[u++] = '0' + (uc % 10);
        num_str[u]   = 0;

        gfx_text(ux + 60, uy, num_str, (uc > 0) ? RGB(60, 230, 150) : RGB(100, 100, 100), 2);

        /* --- Visual feedback for Victory or Death --- */
        if (game_state == STATE_WIN)
        {
            gfx_rect(0, 0, 640, 4, RGB(60, 230, 150));
            gfx_rect(0, 444, 640, 4, RGB(60, 230, 150));
            gfx_rect(0, 0, 4, 448, RGB(60, 230, 150));
            gfx_rect(636, 0, 4, 448, RGB(60, 230, 150));
        }
        
        else if (game_state == STATE_DEAD)
        {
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