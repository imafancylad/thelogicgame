#include <tiny3d.h>
#include <sysutil/video.h>
#include <sysutil/sysutil.h>
#include <string.h>
#include "gfx.h"

int gfx_init(void)
{
    if (tiny3d_Init(1024 * 1024) < 0) return -1;
    return 0;
}

void gfx_shutdown(void) { }

void gfx_clear(uint32_t color)
{
    uint32_t r = (color >> 24) & 0xFF;
    uint32_t g = (color >> 16) & 0xFF;
    uint32_t b = (color >>  8) & 0xFF;
    uint32_t a =  color        & 0xFF;
    uint32_t argb = (a << 24) | (r << 16) | (g << 8) | b;
    tiny3d_Clear(argb, TINY3D_CLEAR_ALL);
}

void gfx_rect(float x, float y, float w, float h, uint32_t color)
{
    /* color viene en RGBA y tiny3d_VertexColor espera RGBA. Sin conversión. */
    tiny3d_SetPolygon(TINY3D_QUADS);
    tiny3d_VertexPos(x,     y,     0.0f); tiny3d_VertexColor(color);
    tiny3d_VertexPos(x + w, y,     0.0f); tiny3d_VertexColor(color);
    tiny3d_VertexPos(x + w, y + h, 0.0f); tiny3d_VertexColor(color);
    tiny3d_VertexPos(x,     y + h, 0.0f); tiny3d_VertexColor(color);
    tiny3d_End();
}

void gfx_frame_end(void)
{
    tiny3d_Project2D();
    tiny3d_Flip();
}