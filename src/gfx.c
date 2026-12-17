#include <tiny3d.h>
#include <matrix.h>
#include <sysutil/video.h>
#include <sysutil/sysutil.h>
#include <stdio.h>
#include "gfx.h"

/* Resolucion logica en la que estan escritas tus coordenadas */
#define LOGICAL_W 640.0f
#define LOGICAL_H 448.0f

/* Espacio virtual 2D interno de Tiny3D (siempre 848x512) */
#define VIRTUAL_W 848.0f
#define VIRTUAL_H 512.0f

static MATRIX g_proj_mat;

void gfx_query_viewport(void)
{
    videoState st;
    if (videoGetState(0, 0, &st) < 0) return;
    videoResolution res;
    if (videoGetResolution(st.displayMode.resolution, &res) < 0) return;
    printf("gfx: display %dx%d -> escalando %.0fx%.0f a pantalla completa\n",
           (int)res.width, (int)res.height, LOGICAL_W, LOGICAL_H);
}

int gfx_init(void)
{
    if (tiny3d_Init(1024 * 1024) < 0) return -1;

    /* Escala de 640x448 al lienzo completo 848x512 de Tiny3D */
    float sx = VIRTUAL_W / LOGICAL_W;
    float sy = VIRTUAL_H / LOGICAL_H;
    g_proj_mat = MatrixScale(sx, sy, 1.0f);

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

    /* Activa modo 2D y aplica la matriz de escalado para todo el frame */
    tiny3d_Project2D();
    tiny3d_SetMatrixModelView(&g_proj_mat);
}

void gfx_rect(float x, float y, float w, float h, uint32_t color)
{
    tiny3d_SetPolygon(TINY3D_QUADS);
    tiny3d_VertexPos(x,     y,     0.0f); tiny3d_VertexColor(color);
    tiny3d_VertexPos(x + w, y,     0.0f); tiny3d_VertexColor(color);
    tiny3d_VertexPos(x + w, y + h, 0.0f); tiny3d_VertexColor(color);
    tiny3d_VertexPos(x,     y + h, 0.0f); tiny3d_VertexColor(color);
    tiny3d_End();
}

void gfx_frame_end(void)
{
    tiny3d_Flip();
}
