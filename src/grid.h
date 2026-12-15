#ifndef GRID_H_
#define GRID_H_

#include "entity.h"

#define GRID_W      16
#define GRID_H      11
#define CELL_SIZE   40
#define GRID_OFF_X  0
#define GRID_OFF_Y  4

/* Result of a movement attempt */
typedef enum {
    MOVE_NONE = 0,  /* Did not move (blocked) */
    MOVE_OK,        /* Normal movement */
    MOVE_WIN,       /* Stepped on an entity with PROP_WIN */
    MOVE_KILL       /* Stepped on an entity with PROP_KILL */
} MoveResult;

void       grid_init(void);
void       grid_reset(void);
void       grid_draw(void);

MoveResult grid_move_player(int dx, int dy);

Entity     grid_get(int x, int y);
EntityType grid_get_type(int x, int y);
EntityType grid_get_type_if_text(int x, int y);
void       grid_set(int x, int y, EntityType type, int is_text);

int        grid_player_x(void);
int        grid_player_y(void);

void       grid_undo(void);
int        grid_can_undo(void);
int        grid_undo_count(void);

void grid_swap_types(EntityType a, EntityType b);
int grid_last_move_pushed(void);

#endif