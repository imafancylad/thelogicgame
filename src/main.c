#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <ppu-types.h>
#include <sysutil/sysutil.h>

#include "gfx.h"
#include "font.h"
#include "grid.h"
#include "rules.h"
#include "audio.h"
#include "input.h"
#include "circuits.h"

/* Game states */
#define STATE_PLAY  0
#define STATE_WIN   1
#define STATE_DEAD  2

int main(int argc, char **argv)
{
    (void)argc; (void)argv;

    printf("=== The Logic Game (PS3) ===\n");

    /* 1. Initialize graphics (RSX) */
    if (gfx_init() != 0) {
        printf("FATAL: gfx_init fail\n");
        return 1;
    }
    printf("[GS] OK\n");

    /* 2. Initialize input (Pad) */
    if (input_init() != 0) {
        printf("FATAL: input_init fail\n");
        gfx_shutdown();
        return 1;
    }
    printf("[PAD] OK\n");

    if (audio_init() != 0) {
        printf("FATAL: audio_init FAIL (game without audio)\n");
    }

    /* 3. Initialize game logic */
    grid_init();
    circuits_update_power(); /* Calculate initial power */
    rules_scan();            /* Scan initial rules */
    printf("[GRID] OK\n");

    int running = 1;
    int game_state = STATE_PLAY;

    /* 4. Main loop */
    while (running) {
        /* Process system events (required to close in RPCS3) */
        sysUtilCheckCallback();

        /* Update input */
        input_update();

        /* Exit the game */
        if (input_pressed(BTN_START)) {
            running = 0;
        }

        /* Reset level */
        if (input_pressed(BTN_SELECT)) {
            grid_reset();
            circuits_update_power();
            rules_scan();
            game_state = STATE_PLAY;
            audio_play_sfx(SFX_RESET);
        }

        /* Undo */
        if (input_pressed(BTN_CIRCLE)) {
            if (grid_can_undo()) {
                grid_undo();
                circuits_update_power();
                rules_scan();
                game_state = STATE_PLAY;
                audio_play_sfx(SFX_UNDO);
            }
        }

        /* Movement (only while playing) */
        if (game_state == STATE_PLAY) {
            MoveResult res = MOVE_NONE;

            if (input_pressed(BTN_LEFT))  res = grid_move_player(-1,  0);
            if (input_pressed(BTN_RIGHT)) res = grid_move_player( 1,  0);
            if (input_pressed(BTN_UP))    res = grid_move_player( 0, -1);
            if (input_pressed(BTN_DOWN))  res = grid_move_player( 0,  1);

            if (res == MOVE_WIN)  { game_state = STATE_WIN;  audio_play_sfx(SFX_WIN);  }
            if (res == MOVE_KILL) { game_state = STATE_DEAD; audio_play_sfx(SFX_KILL); }

            /* If movement occurred, update power and rules */
            if (res != MOVE_NONE) {
                if (grid_last_move_pushed()) audio_play_sfx(SFX_PUSH);
                else if (res == MOVE_OK)     audio_play_sfx(SFX_MOVE);
                circuits_tick_turn();
                circuits_update_power();
                rules_scan();
            }
        }

        /* --- RENDERING --- */
        gfx_clear(COL_BG);
        
        /* Draw the floor (wires), entities (Baba, walls), and text */
        grid_draw();

        /* --- HUD: Active rule indicators --- */
        uint16_t baba_flags = rules_flags_for(ENT_BABA);
        gfx_rect(4, 4, 16, 16, (baba_flags & PROP_YOU) ? RGB(60, 230, 150) : RGB(70, 70, 70));
        gfx_text(22, 9, "BABA", (baba_flags & PROP_YOU) ? COL_WHITE : RGB(100,100,100), 1);

        uint16_t wall_flags = rules_flags_for(ENT_WALL);
        gfx_rect(64, 4, 16, 16, (wall_flags & PROP_STOP) ? RGB(230, 80, 80) : RGB(70, 70, 70));
        gfx_text(82, 9, "WALL", (wall_flags & PROP_STOP) ? COL_WHITE : RGB(100,100,100), 1);

        uint16_t rock_flags = rules_flags_for(ENT_ROCK);
        gfx_rect(124, 4, 16, 16, (rock_flags & PROP_PUSH) ? RGB(230, 160, 60) : RGB(70, 70, 70));
        gfx_text(142, 9, "ROCK", (rock_flags & PROP_PUSH) ? COL_WHITE : RGB(100,100,100), 1);

        uint16_t flag_flags = rules_flags_for(ENT_FLAG);
        gfx_rect(184, 4, 16, 16, (flag_flags & PROP_WIN) ? RGB(250, 220, 100) : RGB(70, 70, 70));
        gfx_text(202, 9, "FLAG", (flag_flags & PROP_WIN) ? COL_WHITE : RGB(100,100,100), 1);

        /* --- HUD: Undo counter (bottom left) --- */
        int ux = 10;
        int uy = 420;

        int uc = grid_undo_count();
        
        gfx_text(ux, uy, "UNDO", RGB(220, 220, 220), 2);

        char num_str[4];
        int  u = 0;
        if (uc >= 10) num_str[u++] = '0' + (uc / 10);
        num_str[u++] = '0' + (uc % 10);
        num_str[u]   = 0;

        gfx_text(ux + 55, uy, num_str, (uc > 0) ? RGB(60, 230, 150) : RGB(150, 150, 150), 2);

        /* --- Win or death visual feedback --- */
        if (game_state == STATE_WIN) {
            /* Green border */
            gfx_rect(0, 0, 640, 4, RGB(60, 230, 150));
            gfx_rect(0, 444, 640, 4, RGB(60, 230, 150));
            gfx_rect(0, 0, 4, 448, RGB(60, 230, 150));
            gfx_rect(636, 0, 4, 448, RGB(60, 230, 150));
        } else if (game_state == STATE_DEAD) {
            /* Red border */
            gfx_rect(0, 0, 640, 4, RGB(230, 80, 80));
            gfx_rect(0, 444, 640, 4, RGB(230, 80, 80));
            gfx_rect(0, 0, 4, 448, RGB(230, 80, 80));
            gfx_rect(636, 0, 4, 448, RGB(230, 80, 80));
        }

        /* Present the frame */
        gfx_frame_end();
        audio_update();
    }

    /* Cleanup */
    input_shutdown();
    gfx_shutdown();
    audio_shutdown();
    return 0;
}