#include <kernel.h>
#include <debug.h>
#include <libpad.h>
#include "input.h"

static char                    pad_buf[256] __attribute__((aligned(64)));
static struct padButtonStatus  pad_buttons;
static u32                     pad_curr = 0;
static u32                     pad_prev = 0;

int input_init(void)
{
    padInit(0);

    if (padPortOpen(0, 0, pad_buf) == 0)
    {
        return -1;
    }

    return 0;
}

void input_shutdown(void)
{
    padPortClose(0, 0);
    padEnd();
}

void input_update(void)
{
    pad_prev = pad_curr;

    int state = padGetState(0, 0);

    if (state == PAD_STATE_STABLE || state == PAD_STATE_EXECCMD)
    {
        if (padRead(0, 0, &pad_buttons) != 0)
        {
            pad_curr = 0xFFFFu ^ pad_buttons.btns;
        }
    }
}

int input_pressed(u32 btn)  { return (pad_curr & ~pad_prev) & btn; }
int input_held(u32 btn)     { return pad_curr & btn; }
int input_released(u32 btn) { return (~pad_curr & pad_prev) & btn; }