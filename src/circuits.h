#ifndef CIRCUITS_H_
#define CIRCUITS_H_

#include <stdint.h>
#include "entity.h"

typedef enum {
    TILE_EMPTY = 0,
    TILE_WIRE,
    TILE_GENERATOR,
    TILE_CLK          /* Generador que alterna 1/0 cada turno */
} TileType;

void circuits_init(void);
void circuits_reset(void);
void circuits_set_tile(int x, int y, TileType t);
TileType circuits_get_tile(int x, int y);
int  circuits_has_power(int x, int y);
void circuits_update_power(void);
void circuits_tick_turn(void);   /* Alterna el estado del CLK */
int  circuits_clk_state(void);   /* 1 o 0 */
void circuits_draw(void);

#endif