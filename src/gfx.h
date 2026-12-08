#ifndef GFX_H
#define GFX_H

#include <tamtypes.h>
#include <gsKit.h>

#define RGB(r, g, b)    (0xFF000000u | ((u32)(b) << 16) | ((u32)(g) << 8) | (u32)(r))
#define RGBA(r, g, b, a) (((u32)(a) << 24) | ((u32)(b) << 16) | ((u32)(g) << 8) | (u32)(r))

/* base game colors */
#define COL_BG      RGB(24, 28, 38)
#define COL_CELL_A  RGB(40, 46, 60)
#define COL_CELL_B  RGB(34, 40, 52)
#define COL_WALL    RGB(90, 106, 133)
#define COL_PLAYER  RGB(50, 220, 140)

/* new colors for details */
#define COL_OUTLINE RGB(15, 18, 24)
#define COL_WHITE   RGB(240, 240, 245)

int gfx_init(void);
void gfx_shutdown(void);

void gfx_clear(u32 color);
void gfx_rect(float x, float y, float w, float h, u32 color);
void gfx_frame_end(void);

#endif