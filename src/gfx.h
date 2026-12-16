#ifndef GFX_H_
#define GFX_H_

#include <stdint.h>

#define RGB(r, g, b)    (((uint32_t)(r) << 24) | ((uint32_t)(g) << 16) | ((uint32_t)(b) << 8) | 0xFF)

#define COL_BG      RGB(24, 28, 38)
#define COL_CELL_A  RGB(40, 46, 60)
#define COL_CELL_B  RGB(34, 40, 52)
#define COL_WALL    RGB(90, 106, 133)
#define COL_PLAYER  RGB(50, 220, 140)
#define COL_OUTLINE RGB(15, 18, 24)
#define COL_WHITE   RGB(240, 240, 245)

int  gfx_init(void);
void gfx_shutdown(void);
void gfx_clear(uint32_t color);
void gfx_rect(float x, float y, float w, float h, uint32_t color);
void gfx_frame_end(void);
void gfx_query_viewport(void);

#endif