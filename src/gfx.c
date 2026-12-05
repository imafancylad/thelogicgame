#include <gsKit.h>
#include <dmaKit.h>
#include "gfx.h"

static GSGLOBAL *gsGlobal = NULL;

int gfx_init(void)
{
    gsGlobal = gsKit_init_global();
    if (!gsGlobal) return -1;

    gsGlobal->Mode       = GS_MODE_NTSC;
    gsGlobal->Interlace  = GS_INTERLACED;
    gsGlobal->Field      = GS_FIELD;
    gsGlobal->Width      = 640;
    gsGlobal->Height     = 448;
    gsGlobal->PSM        = GS_PSM_CT24;
    gsGlobal->PSMZ       = GS_PSMZ_16S;
    gsGlobal->ZBuffering = GS_SETTING_OFF;

    dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF, D_CTRL_STS_UNSPEC, D_CTRL_STD_OFF, D_CTRL_RCYC_8, 1 << DMA_CHANNEL_GIF);
    dmaKit_chan_init(DMA_CHANNEL_GIF);

    gsKit_init_screen(gsGlobal);
    gsKit_mode_switch(gsGlobal, GS_ONESHOT);
    gsKit_clear(gsGlobal, COL_BG);

    return 0;
}

void gfx_shutdown(void)
{
    if (gsGlobal)
    {
        gsKit_deinit_global(gsGlobal);
        gsGlobal = NULL;
    }
}

void gfx_clear(u32 color)
{
    gsKit_clear(gsGlobal, color);
}

void gfx_rect(float x, float y, float w, float h, u32 color)
{
    gsKit_prim_sprite(gsGlobal, x, y, x + w, y + h, 0, (u64)color);
}

void gfx_frame_end(void)
{
    gsKit_queue_exec(gsGlobal);
    gsKit_sync_flip(gsGlobal);
}