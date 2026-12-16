#ifndef INPUT_H_
#define INPUT_H_

#include <stdint.h>

#define BTN_START   0x0008
#define BTN_SELECT  0x0001
#define BTN_CIRCLE  0x2000
#define BTN_LEFT    0x0080
#define BTN_RIGHT   0x0020
#define BTN_UP      0x0010
#define BTN_DOWN    0x0040
#define BTN_CROSS   0x4000

int  input_init(void);
void input_shutdown(void);
void input_update(void);
int  input_pressed(uint32_t btn);
int  input_held(uint32_t btn);

#endif