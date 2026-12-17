#include <string.h>
#include <stdint.h>
#include "circuits.h"
#include "grid.h"
#include "gfx.h"
#include "fx.h"

static TileType tiles[GRID_H][GRID_W];
static uint8_t  powered[GRID_H][GRID_W];
static int      clk_state = 0;

static int is_button_pressed(int x, int y)
{
    Entity e = grid_get(x, y);
    return (e.type != ENT_EMPTY);
}

static int conducts_power(int x, int y)
{
    TileType t = tiles[y][x];
    if (t == TILE_EMPTY) return 0;

    Entity e = grid_get(x, y);
    if (!e.is_text && e.type == ENT_INSULATOR) return 0;

    if (t == TILE_BUTTON) {
        return is_button_pressed(x, y);
    }
    return 1;
}

void circuits_reset(void)
{
    memset(tiles, 0, sizeof(tiles));
    memset(powered, 0, sizeof(powered));
    clk_state = 0;
}

void circuits_set_tile(int x, int y, TileType t)
{
    if (x < 0 || x >= GRID_W || y < 0 || y >= GRID_H) return;
    tiles[y][x] = t;
}

TileType circuits_get_tile(int x, int y)
{
    if (x < 0 || x >= GRID_W || y < 0 || y >= GRID_H) return TILE_EMPTY;
    return tiles[y][x];
}

int  circuits_clk_state(void)        { return clk_state; }
void circuits_set_clk_state(int s)   { clk_state = s ? 1 : 0; }
void circuits_tick_turn(void)        { clk_state = !clk_state; }

void circuits_update_power(void)
{
    memset(powered, 0, sizeof(powered));

    int qx[GRID_W * GRID_H];
    int qy[GRID_W * GRID_H];
    int qhead = 0, qtail = 0;

    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            TileType t = tiles[y][x];
            int is_source = 0;
            if (t == TILE_GENERATOR) is_source = 1;
            else if (t == TILE_CLK && clk_state) is_source = 1;

            if (is_source && conducts_power(x, y)) {
                powered[y][x] = 1;
                qx[qtail] = x;
                qy[qtail] = y;
                qtail++;
            }
        }
    }

    static const int dx[4] = { 1, -1, 0, 0 };
    static const int dy[4] = { 0, 0, 1, -1 };

    while (qhead < qtail) {
        int x = qx[qhead];
        int y = qy[qhead];
        qhead++;

        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d];
            int ny = y + dy[d];
            if (nx < 0 || nx >= GRID_W || ny < 0 || ny >= GRID_H) continue;
            if (powered[ny][nx]) continue;
            if (!conducts_power(nx, ny)) continue;

            powered[ny][nx] = 1;
            qx[qtail] = nx;
            qy[qtail] = ny;
            qtail++;
        }
    }
}

int circuits_has_power(int x, int y)
{
    if (x < 0 || x >= GRID_W || y < 0 || y >= GRID_H) return 0;
    return powered[y][x] != 0;
}

int circuits_find_ptr(int *out_x, int *out_y)
{
    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            if (tiles[y][x] == TILE_PTR) {
                if (out_x) *out_x = x;
                if (out_y) *out_y = y;
                return 1;
            }
        }
    }
    return 0;
}

void circuits_draw(void)
{
    float sx = fx_offset_x();
    float sy = fx_offset_y();

    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            TileType t = tiles[y][x];
            if (t == TILE_EMPTY) continue;

            float px = GRID_OFF_X + x * CELL_SIZE + sx;
            float py = GRID_OFF_Y + y * CELL_SIZE + sy;
            int p = powered[y][x];

            uint32_t col_wire = p ? RGB(255, 220, 70) : RGB(80, 80, 90);
            int half = CELL_SIZE / 2;

            int has_l = (x > 0        && tiles[y][x-1] != TILE_EMPTY);
            int has_r = (x < GRID_W-1 && tiles[y][x+1] != TILE_EMPTY);
            int has_u = (y > 0        && tiles[y-1][x] != TILE_EMPTY);
            int has_d = (y < GRID_H-1 && tiles[y+1][x] != TILE_EMPTY);

            if (has_l) gfx_rect(px,        py + half - 2, half, 4, col_wire);
            if (has_r) gfx_rect(px + half, py + half - 2, half, 4, col_wire);
            if (has_u) gfx_rect(px + half - 2, py,        4, half, col_wire);
            if (has_d) gfx_rect(px + half - 2, py + half, 4, half, col_wire);
            gfx_rect(px + half - 3, py + half - 3, 6, 6, col_wire);

            if (t == TILE_GENERATOR) {
                gfx_rect(px + 6, py + 6, CELL_SIZE - 12, CELL_SIZE - 12, COL_OUTLINE);
                gfx_rect(px + 8, py + 8, CELL_SIZE - 16, CELL_SIZE - 16, RGB(255, 160, 40));
                gfx_rect(px + 12, py + 12, CELL_SIZE - 24, CELL_SIZE - 24, RGB(255, 240, 140));
            }
            else if (t == TILE_CLK) {
                uint32_t cc = p ? RGB(100, 220, 255) : RGB(70, 90, 110);
                gfx_rect(px + 6, py + 6, CELL_SIZE - 12, CELL_SIZE - 12, COL_OUTLINE);
                gfx_rect(px + 8, py + 8, CELL_SIZE - 16, CELL_SIZE - 16, cc);
                gfx_rect(px + half - 1, py + 10, 2, half - 8, COL_OUTLINE);
                gfx_rect(px + half - 1, py + half - 1, 8, 2, COL_OUTLINE);
            }
            else if (t == TILE_PTR) {
                uint32_t cp = p ? RGB(200, 120, 255) : RGB(100, 70, 120);
                gfx_rect(px + 4, py + 4, CELL_SIZE - 8, CELL_SIZE - 8, COL_OUTLINE);
                gfx_rect(px + 6, py + 6, CELL_SIZE - 12, CELL_SIZE - 12, cp);
                gfx_rect(px + 10, py + 10, CELL_SIZE - 20, CELL_SIZE - 20, RGB(30, 20, 40));
            }
            else if (t == TILE_BUTTON) {
                int pressed = is_button_pressed(x, y);
                uint32_t cb = pressed
                    ? (p ? RGB(80, 240, 160) : RGB(150, 210, 180))
                    : RGB(130, 135, 150);

                /* Base de la placa */
                gfx_rect(px + 5, py + 5, CELL_SIZE - 10, CELL_SIZE - 10, COL_OUTLINE);
                if (!pressed) {
                    /* Sombra inferior cuando esta sin pulsar */
                    gfx_rect(px + 7, py + CELL_SIZE - 10, CELL_SIZE - 14, 3, RGB(60, 65, 75));
                    gfx_rect(px + 7, py + 7, CELL_SIZE - 14, CELL_SIZE - 17, cb);
                } else {
                    /* Placa hundida al pisarla */
                    gfx_rect(px + 7, py + 9, CELL_SIZE - 14, CELL_SIZE - 16, cb);
                }
            }
        }
    }
}
