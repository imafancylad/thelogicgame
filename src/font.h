#ifndef FONT_H
#define FONT_H

#include <stdint.h>

void gfx_text(float x, float y, const char *s, uint32_t color, int scale);
int  gfx_text_width(const char *s, int scale);

#endif