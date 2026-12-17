#ifndef FX_H_
#define FX_H_

#include <stdint.h>

void fx_init(void);
void fx_update(void);
void fx_draw(void);

/* Efectos predefinidos en coordenadas de pantalla (640x448) */
void fx_spawn_dust(float x, float y);
void fx_spawn_sink(float x, float y);
void fx_spawn_spark(float x, float y);
void fx_spawn_win(float x, float y);
void fx_spawn_kill(float x, float y);

/* Sacudida de cámara y flash */
void  fx_shake(float intensity, int frames);
void  fx_flash(uint32_t color, int frames);
float fx_offset_x(void);
float fx_offset_y(void);

#endif
