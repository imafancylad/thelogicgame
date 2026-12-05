#include "grid.h"
#include "gfx.h"

static CellType cells[GRID_H][GRID_W];
static int player_x, player_y;

void grid_reset(void)
{
    for (int y = 0; y < GRID_H; y++)
    {
        for (int x = 0; x < GRID_W; x++)
        {
            cells[y][x] = CELL_EMPTY;
        }
    }
    
    for (int x = 0; x < GRID_W; x++)
    {
        cells[0][x]        = CELL_WALL;
        cells[GRID_H - 1][x] = CELL_WALL;
    }

    for (int y = 0; y < GRID_H; y++)
    {
        cells[y][0]        = CELL_WALL;
        cells[y][GRID_W - 1] = CELL_WALL;
    }

    cells[3][4]  = CELL_WALL;
    cells[3][5]  = CELL_WALL;
    cells[3][6]  = CELL_WALL;
    cells[5][11] = CELL_WALL;
    cells[7][7]  = CELL_WALL;
    cells[8][10] = CELL_WALL;

    player_x = 8;
    player_y = 5;
    cells[player_y][player_x] = CELL_PLAYER;
}

void grid_init(void)
{
    grid_reset();
}

CellType grid_get(int x, int y)
{
    if (x < 0 || x >= GRID_W || y < 0 || y >= GRID_H) return CELL_WALL;
    return cells[y][x];
}

int grid_player_x(void) { return player_x; }
int grid_player_y(void) { return player_y; }

void grid_move_player(int dx, int dy)
{
    int nx = player_x + dx;
    int ny = player_y + dy;

    if (nx < 0 || nx >= GRID_W || ny < 0 || ny >= GRID_H) return;
    if (cells[ny][nx] == CELL_WALL) return;

    cells[player_y][player_x] = CELL_EMPTY;
    cells[ny][nx] = CELL_PLAYER;
    player_x = nx;
    player_y = ny;
}

void grid_draw(void)
{
    for (int y = 0; y < GRID_H; y++)
    {
        for (int x = 0; x < GRID_W; x++)
        {
            float px = GRID_OFF_X + x * CELL_SIZE;
            float py = GRID_OFF_Y + y * CELL_SIZE;

            u32 bg = ((x + y) & 1) ? COL_CELL_A : COL_CELL_B;
            gfx_rect(px, py, CELL_SIZE - 1, CELL_SIZE - 1, bg);

            CellType t = cells[y][x];

            if (t == CELL_WALL)
            {
                gfx_rect(px + 2, py + 2, CELL_SIZE - 5, CELL_SIZE - 5, COL_WALL);
            }
            
            else if (t == CELL_PLAYER)
            {
                gfx_rect(px + 6, py + 6, CELL_SIZE - 13, CELL_SIZE - 13, COL_PLAYER);
            }
        }
    }
}