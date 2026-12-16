#include <io/pad.h>
#include <string.h>
#include "input.h"

static padData   pad_data;
static uint32_t  pad_curr = 0;
static uint32_t  pad_prev = 0;

int input_init(void)
{
    ioPadInit(1);
    return 0;
}

void input_shutdown(void)
{
    ioPadEnd();
}

void input_update(void)
{
    pad_prev = pad_curr;
    pad_curr = 0;

    if (ioPadGetData(0, &pad_data) == 0 && pad_data.len > 0) {
        /* button[2] contiene LEFT, RIGHT, UP, DOWN, START, SELECT */
        if (pad_data.button[2] & PAD_CTRL_LEFT)   pad_curr |= BTN_LEFT;
        if (pad_data.button[2] & PAD_CTRL_RIGHT)  pad_curr |= BTN_RIGHT;
        if (pad_data.button[2] & PAD_CTRL_UP)     pad_curr |= BTN_UP;
        if (pad_data.button[2] & PAD_CTRL_DOWN)   pad_curr |= BTN_DOWN;
        if (pad_data.button[2] & PAD_CTRL_START)  pad_curr |= BTN_START;
        if (pad_data.button[2] & PAD_CTRL_SELECT) pad_curr |= BTN_SELECT;

        /* button[3] contiene CIRCLE (y otros botones de acción) */
        if (pad_data.button[3] & PAD_CTRL_CIRCLE) pad_curr |= BTN_CIRCLE;
        if (pad_data.button[3] & PAD_CTRL_CROSS)  pad_curr |= BTN_CROSS;
    }
}

int input_pressed(uint32_t btn) { return (pad_curr & ~pad_prev) & btn; }
int input_held(uint32_t btn)    { return pad_curr & btn; }