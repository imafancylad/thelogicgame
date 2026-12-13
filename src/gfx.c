#include <tiny3d.h>
#include <sysutil/video.h>
#include <sysutil/sysutil.h>
#include <string.h>
#include "gfx.h"

int gfx_init(void)
{
    /* Inicializar Tiny3D con 4MB de buffer de vértices (suficiente para 2D) */
    if (tiny3d_Init(4 * 1024 * 1024) < 0) {
        return -1;
    }
    return 0;
}

void gfx_shutdown(void)
{
    /* En esta versión de Tiny3D no hay una función de shutdown explícita.
       Se puede dejar vacío o llamar a tiny3d_End() si existe. */
}

void gfx_clear(uint32_t color)
{
    /* tiny3d_Clear requiere la bandera TINY3D_CLEAR_ALL para limpiar color y Z */
    tiny3d_Clear(color, TINY3D_CLEAR_ALL);
}

void gfx_rect(float x, float y, float w, float h, uint32_t color)
{
    /* Dibujo inmediato de un quad con color sólido */
    tiny3d_SetPolygon(TINY3D_QUADS);
    tiny3d_VertexPos(x,     y,     0.0f); tiny3d_VertexColor(color);
    tiny3d_VertexPos(x + w, y,     0.0f); tiny3d_VertexColor(color);
    tiny3d_VertexPos(x + w, y + h, 0.0f); tiny3d_VertexColor(color);
    tiny3d_VertexPos(x,     y + h, 0.0f); tiny3d_VertexColor(color);
    tiny3d_End();
}

void gfx_frame_end(void)
{
    /* Proyectar la escena 2D y hacer el flip */
    tiny3d_Project2D();
    tiny3d_Flip();
}