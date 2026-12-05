#ifndef INPUT_H
#define INPUT_H

#include <tamtypes.h>
#include <libpad.h>

int  input_init(void);
void input_shutdown(void);
void input_update(void);

int  input_pressed(u32 btn);
int  input_held(u32 btn);
int  input_released(u32 btn);

#endif