#include "circuits.h"
#include "gfx.h"
#include "grid.h"

static TileType  tiles[GRID_H][GRID_W];
static uint8_t   powered[GRID_H][GRID_W];
static int       clk_state = 1;

void circuits_reset(void)
{
    clk_state = 1;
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

void circuits_tick_turn(void) { clk_state = !clk_state; }
int  circuits_clk_state(void) { return clk_state; }
void circuits_set_clk_state(int state) { clk_state = state ? 1 : 0; }

/* NEW: localizar el pedestal PTR */
int circuits_find_ptr(int *px, int *py)
{
    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            if (tiles[y][x] == TILE_PTR) {
                *px = x;
                *py = y;
                return 1;
            }
        }
    }
    return 0;
}

static int is_not_at(int x, int y)
{
    return grid_get_type(x, y) == ENT_NOT;
}

static int is_insulator_at(int x, int y)
{
    return grid_get_type(x, y) == ENT_INSULATOR;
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

static void bfs_propagate(void)
{
    int dx[] = { 1, -1, 0, 0 };
    int dy[] = { 0, 0, 1, -1 };

    while (queue_head < queue_tail) {
        int cx = queue_x[queue_head];
        int cy = queue_y[queue_head];
        queue_head++;

        for (int i = 0; i < 4; i++) {
            int nx = cx + dx[i], ny = cy + dy[i];
            if (nx < 0 || nx >= GRID_W || ny < 0 || ny >= GRID_H) continue;
            if (tiles[ny][nx] != TILE_WIRE) continue;
            if (powered[ny][nx]) continue;
            if (is_insulator_at(nx, ny)) continue;
            if (is_not_at(nx, ny)) continue;
            powered[ny][nx] = 1;
            push_queue(nx, ny);
        }
    }
}

void circuits_update_power(void)
{
    int dx[] = { 1, -1, 0, 0 };
    int dy[] = { 0, 0, 1, -1 };

    for (int y = 0; y < GRID_H; y++)
        for (int x = 0; x < GRID_W; x++)
            powered[y][x] = 0;

    queue_head = 0;
    queue_tail = 0;
    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            if (tiles[y][x] == TILE_GENERATOR) {
                powered[y][x] = 1;
                push_queue(x, y);
            } else if (tiles[y][x] == TILE_CLK && clk_state) {
                powered[y][x] = 1;
                push_queue(x, y);
            }
        }
    }
    bfs_propagate();

    queue_head = 0;
    queue_tail = 0;
    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            if (!is_not_at(x, y)) continue;
            if (tiles[y][x] != TILE_WIRE) continue;

            int input = 0;
            for (int i = 0; i < 4; i++) {
                int nx = x + dx[i], ny = y + dy[i];
                if (nx < 0 || nx >= GRID_W || ny < 0 || ny >= GRID_H) continue;
                if (powered[ny][nx]) input = 1;
            }

            if (!input) {
                powered[y][x] = 1;
                push_queue(x, y);
            }
        }
    }
    bfs_propagate();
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
            else if (t == TILE_CLK) {
                uint32_t on  = clk_state ? RGB(80, 220, 255) : RGB(40, 80, 110);
                uint32_t off = clk_state ? RGB(200, 250, 255) : RGB(80, 120, 150);
                gfx_rect(px + 4, py + 4, CELL_SIZE - 9, CELL_SIZE - 9, RGB(30, 30, 40));
                gfx_rect(px + 8, py + 8, CELL_SIZE - 17, CELL_SIZE - 17, on);
                gfx_rect(px + 14, py + 14, CELL_SIZE - 29, CELL_SIZE - 29, off);
            }
            else if (t == TILE_PTR) {
                /* Pedestal PTR: base oscura + anillo cian */
                gfx_rect(px + 2, py + 2, CELL_SIZE - 5, CELL_SIZE - 5, RGB(20, 26, 34));
                gfx_rect(px + 4, py + 4, CELL_SIZE - 9, CELL_SIZE - 9, RGB(60, 190, 230));
                gfx_rect(px + 8, py + 8, CELL_SIZE - 17, CELL_SIZE - 17, RGB(16, 22, 30));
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