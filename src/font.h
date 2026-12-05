#ifndef FONT_H
#define FONT_H

#include <tamtypes.h>

/* writes text with 3x5 font scale */
void gfx_text(float x, float y, const char *s, u32 color, int scale);

int gfx_text_width(const char *s, int scale);

#endif