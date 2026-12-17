#ifndef CIRCUITS_H_
#define CIRCUITS_H_

#include <stdint.h>
#include "entity.h"

typedef enum {
    TILE_EMPTY = 0,
    TILE_WIRE,
    TILE_GENERATOR,
    TILE_CLK,
    TILE_PTR,
    TILE_BUTTON
} TileType;

void circuits_init(void);
void circuits_reset(void);
void circuits_set_tile(int x, int y, TileType t);
TileType circuits_get_tile(int x, int y);
int  circuits_has_power(int x, int y);
void circuits_update_power(void);
void circuits_tick_turn(void);
int  circuits_clk_state(void);

int  circuits_find_ptr(int *px, int *py);

void circuits_draw(void);
void circuits_set_clk_state(int state);

#endif