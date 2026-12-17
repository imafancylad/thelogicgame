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
#include "tutorial.h"
#include "save.h"
#include "fx.h"

/* Game states */
#define STATE_MENU    0
#define STATE_PLAY    1
#define STATE_WIN     2
#define STATE_DEAD    3
#define STATE_VICTORY 4
#define STATE_PAUSE   5

int main(int argc, char **argv)
{
    (void)argc; (void)argv;

    printf("=== The Logic Game (PS3) ===\n");

    if (gfx_init() != 0)   { printf("FATAL: gfx_init\n");   return 1; }
    gfx_query_viewport();
    if (input_init() != 0) { printf("FATAL: input_init\n"); gfx_shutdown(); return 1; }
    if (audio_init() != 0) { printf("[AUDIO] fallo - sin sonido\n"); }
    fx_init();

        int menu_sel     = 0;
    int pause_sel    = 0;
    int has_save     = save_exists();
    int max_unlocked = has_save ? save_load() : 0;
    if (max_unlocked >= levels_count()) max_unlocked = levels_count() - 1;
    int selected_level = max_unlocked;

    int state   = STATE_MENU;
    int running = 1;

    levels_set_current(selected_level);
    grid_init();
    circuits_update_power();
    rules_scan();
    audio_set_music(MUSIC_NORMAL);

    while (running) {
        sysUtilCheckCallback();
        input_update();
        fx_update();
        tutorial_update();

        /* ==================================================
         * MENU PRINCIPAL
         * ================================================== */
        if (state == STATE_MENU) {
            has_save     = save_exists();
            max_unlocked = has_save ? save_load() : 0;
            if (max_unlocked >= levels_count()) max_unlocked = levels_count() - 1;
            if (selected_level > max_unlocked) selected_level = max_unlocked;

            int menu_opt_count = has_save ? 2 : 1;
            if (menu_sel >= menu_opt_count) menu_sel = 0;

            if (has_save && input_pressed(BTN_UP)) {
                menu_sel = (menu_sel + menu_opt_count - 1) % menu_opt_count;
                audio_play_sfx(SFX_MOVE);
            }
            if (has_save && input_pressed(BTN_DOWN)) {
                menu_sel = (menu_sel + 1) % menu_opt_count;
                audio_play_sfx(SFX_MOVE);
            }

            /* Elegir nivel desbloqueado con Izquierda / Derecha */
            if (has_save && menu_sel == 1 && max_unlocked > 0) {
                if (input_pressed(BTN_LEFT)) {
                    selected_level = (selected_level == 0) ? max_unlocked : selected_level - 1;
                    audio_play_sfx(SFX_MOVE);
                }
                if (input_pressed(BTN_RIGHT)) {
                    selected_level = (selected_level >= max_unlocked) ? 0 : selected_level + 1;
                    audio_play_sfx(SFX_MOVE);
                }
            }

            if (input_pressed(BTN_CROSS)) {
                audio_play_sfx(SFX_WIN);
                fx_init();
                if (has_save && menu_sel == 1) {
                    levels_load(selected_level);
                } else {
                    save_save(0);
                    max_unlocked   = 0;
                    selected_level = 0;
                    levels_load(0);
                }
                circuits_update_power();
                rules_scan();
                state = STATE_PLAY;
            }
            if (input_pressed(BTN_START)) running = 0;

            gfx_clear(RGB(16, 22, 34));
            gfx_text(140,  90, "THE LOGIC GAME", RGB(80, 230, 150), 5);
            gfx_text(170, 170, "PUZZLE GAME FOR PLAYSTATION 3", RGB(200, 200, 210), 2);
            gfx_rect(100, 220, 440, 3, RGB(80, 230, 150));

            if (has_save) {
                u32 col0 = (menu_sel == 0) ? COL_WHITE : RGB(120, 120, 130);
                gfx_text(240, 275, "NUEVO JUEGO", col0, 3);
                if (menu_sel == 0) gfx_rect(220, 303, 200, 3, col0);

                u32 col1 = (menu_sel == 1) ? COL_WHITE : RGB(120, 120, 130);
                char lv_str[16];
                if (max_unlocked > 0) {
                    snprintf(lv_str, sizeof(lv_str), "< %d/%d >", selected_level + 1, max_unlocked + 1);
                } else {
                    snprintf(lv_str, sizeof(lv_str), "%d", selected_level + 1);
                }

                gfx_text(165, 325, "JUGAR LV", col1, 3);
                gfx_text(320, 325, lv_str, RGB(80, 230, 150), 3);

                /* Muestra el nombre del nivel seleccionado debajo */
                const char *lname = levels_name(selected_level);
                int nw = gfx_text_width(lname, 2);
                gfx_text((640 - nw) * 0.5f, 360, lname,
                         (menu_sel == 1) ? RGB(200, 220, 240) : RGB(100, 105, 120), 2);
            } else {
                gfx_text(225, 300, "PULSA CROSS", COL_WHITE, 3);
            }

            gfx_text(155, 410, "D-PAD MOVER / IZQ-DER NIVEL / CROSS OK", RGB(150, 150, 160), 1);

            audio_update();
            gfx_frame_end();
            continue;
        }


        /* ==================================================
         * PANTALLA FINAL
         * ================================================== */
        if (state == STATE_VICTORY) {
            gfx_clear(RGB(24, 40, 70));
            fx_draw();
            gfx_text(190, 140, "ELISABET TE AMO", COL_WHITE, 3);
            gfx_text(220, 200, "THE LOGIC GAME",   RGB(80, 230, 150), 3);
            gfx_text(210, 280, "PULSA CROSS",      COL_WHITE, 2);

            if (input_pressed(BTN_CROSS) || input_pressed(BTN_START)) {
                audio_set_music(MUSIC_NORMAL);
                state = STATE_MENU;
            }

            audio_update();
            gfx_frame_end();
            continue;
        }

        /* ==================================================
         * LOGICA DE JUEGO Y PAUSA
         * ================================================== */
        if (state == STATE_PAUSE) {
            const int PAUSE_OPTS = 5;
            if (input_pressed(BTN_UP)) {
                pause_sel = (pause_sel + PAUSE_OPTS - 1) % PAUSE_OPTS;
                audio_play_sfx(SFX_MOVE);
            }
            if (input_pressed(BTN_DOWN)) {
                pause_sel = (pause_sel + 1) % PAUSE_OPTS;
                audio_play_sfx(SFX_MOVE);
            }
            if (input_pressed(BTN_CIRCLE) || input_pressed(BTN_START)) {
                state = STATE_PLAY;
                audio_play_sfx(SFX_MOVE);
            }
            if (input_pressed(BTN_CROSS)) {
                if (pause_sel == 0) {
                    /* Continuar */
                    state = STATE_PLAY;
                    audio_play_sfx(SFX_MOVE);
                } else if (pause_sel == 1) {
                    /* Reiniciar nivel */
                    fx_init();
                    grid_reset();
                    circuits_update_power();
                    rules_scan();
                    state = STATE_PLAY;
                    audio_play_sfx(SFX_RESET);
                } else if (pause_sel == 2) {
                    /* Mute Musica */
                    audio_toggle_mute_music();
                    audio_play_sfx(SFX_MOVE);
                } else if (pause_sel == 3) {
                    /* Mute SFX */
                    audio_toggle_mute_sfx();
                    audio_play_sfx(SFX_MOVE);
                } else if (pause_sel == 4) {
                    /* Volver al menu principal */
                    fx_init();
                    audio_set_music(MUSIC_NORMAL);
                    state = STATE_MENU;
                }
            }
        } else {
            /* Abrir pausa con Start */
            if (input_pressed(BTN_START)) {
                pause_sel = 0;
                state = STATE_PAUSE;
                audio_play_sfx(SFX_MOVE);
            }

            /* Reset nivel (Select) */
            if (input_pressed(BTN_SELECT)) {
                fx_init();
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
                if (state == STATE_PLAY) {
                    if (tutorial_is_active()) {
                        if (input_pressed(BTN_CROSS)) {
                            tutorial_dismiss();
                            audio_play_sfx(SFX_MOVE);
                        } else if (input_pressed(BTN_LEFT) || input_pressed(BTN_RIGHT) ||
                            input_pressed(BTN_UP)   || input_pressed(BTN_DOWN)) {
                            tutorial_dismiss();
                        }
                    }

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
            }

            /* Nivel completado -> Cross avanza */
            if (state == STATE_WIN) {
                if (input_pressed(BTN_CROSS)) {
                    int next_lv = levels_current() + 1;
                    if (next_lv > max_unlocked && next_lv < levels_count()) {
                        max_unlocked = next_lv;
                        save_save(max_unlocked);
                    }
                    selected_level = (next_lv < levels_count()) ? next_lv : max_unlocked;
                    fx_init();

                    if (levels_next()) {
                        circuits_update_power();
                        rules_scan();
                        state = STATE_PLAY;
                        audio_play_sfx(SFX_MOVE);
                    } else {
                        fx_spawn_win(320.0f, 224.0f);
                        state = STATE_VICTORY;
                        audio_play_sfx(SFX_WIN);
                    }
                }
            }
        }

        /* ==================================================
         * RENDERIZADO
         * ================================================== */
        gfx_clear(COL_BG);
        grid_draw();
        fx_draw();
        tutorial_draw();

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

        /* HUD: nivel (soporta 2 digitos) */
        {
            int lc = levels_current() + 1;
            int lt = levels_count();
            char lv_str[16];
            snprintf(lv_str, sizeof(lv_str), "%d/%d", lc, lt);
            gfx_text(500, 9, "LV", COL_WHITE, 2);
            gfx_text(535, 9, lv_str, COL_WHITE, 2);
        }

        /* HUD: Undo y boton Start */
        {
            int ux = 10, uy = 420;
            int uc = grid_undo_count();
            gfx_text(ux, uy, "UNDO", RGB(220, 220, 220), 2);

            char num_str[8];
            snprintf(num_str, sizeof(num_str), "%d", uc);
            gfx_text(ux + 55, uy, num_str,
                     (uc > 0) ? RGB(60, 230, 150) : RGB(150, 150, 150), 2);

            gfx_text(470, 424, "START: PAUSA", RGB(150, 155, 170), 1);
        }

        /* Feedback victoria / muerte */
        if (state == STATE_WIN) {
            gfx_rect(0, 0, 640, 4, RGB(60, 230, 150));
            gfx_rect(0, 444, 640, 4, RGB(60, 230, 150));
            gfx_rect(0, 0, 4, 448, RGB(60, 230, 150));
            gfx_rect(636, 0, 4, 448, RGB(60, 230, 150));
            gfx_rect(190, 185, 260, 45, 0x101622DD);
            gfx_text(230, 200, "PULSA CROSS", COL_WHITE, 2);
        } else if (state == STATE_DEAD) {
            gfx_rect(0, 0, 640, 4, RGB(230, 80, 80));
            gfx_rect(0, 444, 640, 4, RGB(230, 80, 80));
            gfx_rect(0, 0, 4, 448, RGB(230, 80, 80));
            gfx_rect(636, 0, 4, 448, RGB(230, 80, 80));
            gfx_rect(185, 185, 270, 45, 0x101622DD);
            gfx_text(220, 200, "PULSA SELECT", COL_WHITE, 2);
        }

        /* Overlay Menu de Pausa */
        if (state == STATE_PAUSE) {
            gfx_rect(0, 0, 640, 448, 0x0A0E18CC);
            gfx_rect(170, 90, 300, 270, RGB(22, 30, 46));
            gfx_rect(170, 90, 300, 3, RGB(80, 230, 150));
            gfx_rect(170, 357, 300, 3, RGB(80, 230, 150));

            gfx_text(260, 110, "PAUSA", RGB(80, 230, 150), 3);

            const char *opts[5] = {
                "CONTINUAR",
                "REINICIAR NIVEL",
                audio_is_music_muted() ? "MUSICA: OFF" : "MUSICA: ON",
                audio_is_sfx_muted()   ? "EFECTOS: OFF" : "EFECTOS: ON",
                "SALIR AL MENU"
            };

            for (int i = 0; i < 5; i++) {
                float oy = 165.0f + i * 36.0f;
                u32 col = (pause_sel == i) ? COL_WHITE : RGB(130, 135, 150);
                if (pause_sel == i) {
                    gfx_text(195, oy, ">", RGB(80, 230, 150), 2);
                }
                gfx_text(215, oy, opts[i], col, 2);
            }
        }

        audio_update();
        gfx_frame_end();
    }

    audio_shutdown();
    input_shutdown();
    gfx_shutdown();
    return 0;
}
