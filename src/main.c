#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <ppu-types.h>
#include <sysutil/sysutil.h>

#include "gfx.h"
#include "input.h"
#include "grid.h"
#include "rules.h"
#include "circuits.h"
#include "font.h"
#include "audio.h"
#include "levels.h"
#include "save.h"

/* Game states */
#define STATE_MENU    0
#define STATE_PLAY    1
#define STATE_WIN     2
#define STATE_DEAD    3
#define STATE_VICTORY 4

int main(int argc, char **argv)
{
    (void)argc; (void)argv;

    printf("=== The Logic Game (PS3) ===\n");

    if (gfx_init() != 0)       { printf("FATAL: gfx_init\n");   return 1; }
    gfx_query_viewport();
    if (input_init() != 0)     { printf("FATAL: input_init\n"); gfx_shutdown(); return 1; }
    if (audio_init() != 0)     { printf("[AUDIO] fallo - sin sonido\n"); }

    /* ===== MENU PRINCIPAL ===== */
    int menu_sel = 0;              /* 0 = nuevo juego, 1 = continuar */
    int has_save = save_exists();
    int save_level = has_save ? save_load() : 0;

    int menu_opt_count = has_save ? 2 : 1;
    int state = STATE_MENU;

    /* Nivel de partida por defecto (siempre cargado en background para el HUD) */
    levels_set_current(save_level);
    grid_init();
    circuits_update_power();
    rules_scan();
    audio_set_music(MUSIC_NORMAL);

    int running = 1;

    while (running) {
        sysUtilCheckCallback();
        input_update();

        /* ==================================================
         * MENU PRINCIPAL
         * ================================================== */
        if (state == STATE_MENU) {
            /* Navegacion */
            if (has_save && input_pressed(BTN_UP)) {
                menu_sel = (menu_sel + menu_opt_count - 1) % menu_opt_count;
                audio_play_sfx(SFX_MOVE);
            }
            if (has_save && input_pressed(BTN_DOWN)) {
                menu_sel = (menu_sel + 1) % menu_opt_count;
                audio_play_sfx(SFX_MOVE);
            }

            /* Seleccion */
            if (input_pressed(BTN_CROSS)) {
                audio_play_sfx(SFX_WIN);
                if (has_save && menu_sel == 1) {
                    /* Continuar */
                    levels_load(save_level);
                } else {
                    /* Nuevo juego */
                    save_save(0);
                    levels_load(0);
                }
                circuits_update_power();
                rules_scan();
                state = STATE_PLAY;
            }
            if (input_pressed(BTN_START)) running = 0;

            /* === RENDER MENU === */
            gfx_clear(RGB(16, 22, 34));

            /* Titulo */
            gfx_text(140,  90, "THE LOGIC GAME", RGB(80, 230, 150), 5);

            /* Subtitulo */
            gfx_text(220, 170, "PUZZLE GAME FOR PLAYSTATION 3", RGB(200, 200, 210), 2);

            /* Linea decorativa */
            gfx_rect(100, 220, 440, 3, RGB(80, 230, 150));

            /* Opciones */
            if (has_save) {
                /* Opcion 0: Nuevo juego */
                u32 col0 = (menu_sel == 0) ? COL_WHITE : RGB(120, 120, 130);
                gfx_text(240, 280, "NUEVO JUEGO", col0, 3);
                if (menu_sel == 0) gfx_rect(220, 290, 200, 3, col0);

                /* Opcion 1: Continuar */
                u32 col1 = (menu_sel == 1) ? COL_WHITE : RGB(120, 120, 130);
                char lv_str[8];
                lv_str[0] = '0' + save_level + 1;
                lv_str[1] = 0;
                gfx_text(190, 330, "CONTINUAR LV", col1, 3);
                gfx_text(340, 330, lv_str, RGB(80, 230, 150), 3);
                if (menu_sel == 1) gfx_rect(170, 340, 280, 3, col1);
            } else {
                /* Solo nuevo juego */
                gfx_text(240, 300, "PULSA CROSS", COL_WHITE, 3);
            }

            /* Pie */
            gfx_text(200, 410, "D-PAD MOVER / CROSS OK", RGB(150, 150, 160), 1);

            audio_update();
            gfx_frame_end();
            continue;
        }

        /* ==================================================
         * PANTALLA FINAL (todos los niveles completados)
         * ================================================== */
        if (state == STATE_VICTORY) {
            gfx_clear(RGB(24, 40, 70));
            gfx_text(190, 140, "ELISABET TE AMO", COL_WHITE, 3);
            gfx_text(220, 200, "THE LOGIC GAME",   RGB(80, 230, 150), 3);
            gfx_text(230, 280, "PULSA START",      COL_WHITE, 2);

            if (input_pressed(BTN_START)) running = 0;

            audio_update();
            gfx_frame_end();
            continue;
        }

        /* ==================================================
         * JUEGO
         * ================================================== */

        if (input_pressed(BTN_START)) running = 0;

        /* Reset nivel (Select) */
        if (input_pressed(BTN_SELECT)) {
            grid_reset();
            circuits_update_power();
            rules_scan();
            state = STATE_PLAY;
            audio_play_sfx(SFX_RESET);
        }

        /* Undo (Circle) */
        if (input_pressed(BTN_CIRCLE)) {
            if (grid_can_undo()) {
                grid_undo();
                circuits_update_power();
                rules_scan();
                state = STATE_PLAY;
                audio_play_sfx(SFX_UNDO);
            }
        }

        /* Movimiento */
        if (state == STATE_PLAY) {
            MoveResult res = MOVE_NONE;
            if (input_pressed(BTN_LEFT))  res = grid_move_player(-1,  0);
            if (input_pressed(BTN_RIGHT)) res = grid_move_player( 1,  0);
            if (input_pressed(BTN_UP))    res = grid_move_player( 0, -1);
            if (input_pressed(BTN_DOWN))  res = grid_move_player( 0,  1);

            if (res == MOVE_WIN)  { state = STATE_WIN;  audio_play_sfx(SFX_WIN);  }
            if (res == MOVE_KILL) { state = STATE_DEAD; audio_play_sfx(SFX_KILL); }

            if (res != MOVE_NONE) {
                if (grid_last_move_pushed()) audio_play_sfx(SFX_PUSH);
                else if (res == MOVE_OK)     audio_play_sfx(SFX_MOVE);
                circuits_tick_turn();
                circuits_update_power();
                rules_scan();
            }
        }

        /* Nivel completado -> Cross avanza */
        if (state == STATE_WIN) {
            if (input_pressed(BTN_CROSS)) {
                int cur = levels_current();
                /* Guardar progreso: siguiente nivel desbloqueado */
                save_save(cur + 1);

                if (levels_next()) {
                    circuits_update_power();
                    rules_scan();
                    state = STATE_PLAY;
                    audio_play_sfx(SFX_MOVE);
                } else {
                    /* Ultimo nivel completado */
                    save_save(0);   /* reset save */
                    state = STATE_VICTORY;
                    audio_play_sfx(SFX_WIN);
                }
            }
        }

        /* ==================================================
         * RENDERIZADO
         * ================================================== */
        gfx_clear(COL_BG);
        grid_draw();

        /* HUD: reglas activas */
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

        /* HUD: nivel */
        {
            int lc = levels_current() + 1;
            int lt = levels_count();
            char lv_str[8];
            lv_str[0] = '0' + lc;
            lv_str[1] = '/';
            lv_str[2] = '0' + lt;
            lv_str[3] = 0;
            gfx_text(540, 9, "LV", COL_WHITE, 2);
            gfx_text(575, 9, lv_str, COL_WHITE, 2);
        }

        /* HUD: Undo */
        {
            int ux = 10, uy = 420;
            int uc = grid_undo_count();
            gfx_text(ux, uy, "UNDO", RGB(220, 220, 220), 2);

            char num_str[4];
            int  u = 0;
            if (uc >= 10) num_str[u++] = '0' + (uc / 10);
            num_str[u++] = '0' + (uc % 10);
            num_str[u]   = 0;
            gfx_text(ux + 55, uy, num_str,
                     (uc > 0) ? RGB(60, 230, 150) : RGB(150, 150, 150), 2);
        }

        /* Feedback victoria / muerte */
        if (state == STATE_WIN) {
            gfx_rect(0, 0, 640, 4, RGB(60, 230, 150));
            gfx_rect(0, 444, 640, 4, RGB(60, 230, 150));
            gfx_rect(0, 0, 4, 448, RGB(60, 230, 150));
            gfx_rect(636, 0, 4, 448, RGB(60, 230, 150));
            gfx_text(240, 200, "PULSA CROSS", COL_WHITE, 2);
        } else if (state == STATE_DEAD) {
            gfx_rect(0, 0, 640, 4, RGB(230, 80, 80));
            gfx_rect(0, 444, 640, 4, RGB(230, 80, 80));
            gfx_rect(0, 0, 4, 448, RGB(230, 80, 80));
            gfx_rect(636, 0, 4, 448, RGB(230, 80, 80));
            gfx_text(240, 200, "PULSA SELECT", COL_WHITE, 2);
        }

        audio_update();
        gfx_frame_end();
    }

    audio_shutdown();
    input_shutdown();
    gfx_shutdown();
    return 0;
}