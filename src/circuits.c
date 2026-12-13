#include "circuits.h"
#include "gfx.h"
#include "grid.h"

static TileType  tiles[GRID_H][GRID_W];
static uint8_t   powered[GRID_H][GRID_W];

void circuits_reset(void)
{
    for (int y = 0; y < GRID_H; y++)
        for (int x = 0; x < GRID_W; x++) {
            tiles[y][x] = TILE_EMPTY;
            powered[y][x] = 0;
        }
}

void circuits_init(void) { circuits_reset(); }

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

int circuits_has_power(int x, int y)
{
    if (x < 0 || x >= GRID_W || y < 0 || y >= GRID_H) return 0;
    return powered[y][x];
}

static int queue_x[GRID_W * GRID_H];
static int queue_y[GRID_W * GRID_H];
static int queue_head, queue_tail;

static void push_queue(int x, int y)
{
    queue_x[queue_tail] = x;
    queue_y[queue_tail] = y;
    queue_tail++;
}

void circuits_update_power(void)
{
    for (int y = 0; y < GRID_H; y++)
        for (int x = 0; x < GRID_W; x++)
            powered[y][x] = 0;

    queue_head = 0;
    queue_tail = 0;

    for (int y = 0; y < GRID_H; y++)
        for (int x = 0; x < GRID_W; x++)
            if (tiles[y][x] == TILE_GENERATOR) {
                powered[y][x] = 1;
                push_queue(x, y);
            }

    int dx[] = { 1, -1, 0, 0 };
    int dy[] = { 0, 0, 1, -1 };

    while (queue_head < queue_tail) {
        int cx = queue_x[queue_head];
        int cy = queue_y[queue_head];
        queue_head++;

        for (int i = 0; i < 4; i++) {
            int nx = cx + dx[i];
            int ny = cy + dy[i];
            if (nx < 0 || nx >= GRID_W || ny < 0 || ny >= GRID_H) continue;
            if (tiles[ny][nx] == TILE_WIRE && !powered[ny][nx]) {
                powered[ny][nx] = 1;
                push_queue(nx, ny);
            }
        }
    }
}

void circuits_draw(void)
{
    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            float px = GRID_OFF_X + x * CELL_SIZE;
            float py = GRID_OFF_Y + y * CELL_SIZE;

            TileType t = tiles[y][x];
            if (t == TILE_EMPTY) continue;

            uint32_t c_wire = powered[y][x] ? RGB(255, 220, 50) : RGB(80, 80, 90);
            uint32_t c_core = powered[y][x] ? RGB(255, 255, 200) : RGB(120, 120, 130);

            if (t == TILE_GENERATOR) {
                gfx_rect(px + 4, py + 4, CELL_SIZE - 9, CELL_SIZE - 9, RGB(40, 40, 45));
                gfx_rect(px + 8, py + 8, CELL_SIZE - 17, CELL_SIZE - 17, RGB(200, 50, 50));
                gfx_rect(px + 12, py + 12, CELL_SIZE - 25, CELL_SIZE - 25, RGB(255, 200, 50));
            }
            else if (t == TILE_WIRE) {
                gfx_rect(px + CELL_SIZE/2 - 4, py + CELL_SIZE/2 - 4, 8, 8, c_core);

                if (circuits_get_tile(x+1, y) != TILE_EMPTY)
                    gfx_rect(px + CELL_SIZE/2, py + CELL_SIZE/2 - 3, CELL_SIZE/2, 6, c_wire);
                if (circuits_get_tile(x-1, y) != TILE_EMPTY)
                    gfx_rect(px, py + CELL_SIZE/2 - 3, CELL_SIZE/2, 6, c_wire);
                if (circuits_get_tile(x, y+1) != TILE_EMPTY)
                    gfx_rect(px + CELL_SIZE/2 - 3, py + CELL_SIZE/2, 6, CELL_SIZE/2, c_wire);
                if (circuits_get_tile(x, y-1) != TILE_EMPTY)
                    gfx_rect(px + CELL_SIZE/2 - 3, py, 6, CELL_SIZE/2, c_wire);
            }
        }
    }
}