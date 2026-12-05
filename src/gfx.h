#ifndef GFX_H
#define GFX_H

#include <tamtypes.h>
#include <gsKit.h>

#define RGB(r, g, b)    (0xFF000000u | ((u32)(b) << 16) | ((u32)(g) << 8) | (u32)(r))
#define RGBA(r, g, b, a) (((u32)(a) << 24) | ((u32)(b) << 16) | ((u32)(g) << 8) | (u32)(r))

#define COL_BG      RGB(30, 40, 55)
#define COL_CELL_A  RGB(70, 85, 105)
#define COL_CELL_B  RGB(55, 70, 90)
#define COL_WALL    RGB(180, 200, 230)
#define COL_PLAYER  RGB(100, 255, 180)
#define COL_GRID_LN RGB(120, 140, 170)

int gfx_init(void);
void gfx_shutdown(void);

void gfx_clear(u32 color);
void gfx_rect(float x, float y, float w, float h, u32 color);
void gfx_frame_end(void);

#endif