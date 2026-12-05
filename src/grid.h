#ifndef GRID_H_
#define GRID_H_

#include <tamtypes.h>

#define GRID_W      16
#define GRID_H      11
#define CELL_SIZE   40
#define GRID_OFF_X  0
#define GRID_OFF_Y  4

typedef enum {
    CELL_EMPTY = 0,
    CELL_WALL,
    CELL_PLAYER,
} CellType;

void grid_init(void);
void grid_reset(void);
void grid_draw(void);
void grid_move_player(int dx, int dy);

CellType grid_get(int x, int y);
int grid_player_x(void);
int grid_player_y(void);

#endif