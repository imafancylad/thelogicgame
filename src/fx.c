#include <stdlib.h>
#include <math.h>
#include "fx.h"
#include "gfx.h"

#define MAX_PARTICLES 160

typedef struct {
    int      active;
    float    x, y;
    float    vx, vy;
    float    gravity;
    float    size;
    int      life, max_life;
    uint32_t color;
} Particle;

static Particle parts[MAX_PARTICLES];
static float    shake_mag = 0.0f;
static int      shake_timer = 0;
static float    cur_ox = 0.0f, cur_oy = 0.0f;

static uint32_t flash_color = 0;
static int      flash_timer = 0;
static int      flash_max = 1;
static uint32_t rng = 0x12345678u;

static float randf(void)
{
    rng = rng * 1664525u + 1013904223u;
    return (float)((rng >> 8) & 0xFFFF) / 65535.0f;
}

static float rand_range(float a, float b)
{
    return a + (b - a) * randf();
}

static void add_particle(float x, float y, float vx, float vy, float grav, float size, int life, uint32_t col)
{
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (parts[i].active) continue;
        parts[i].active   = 1;
        parts[i].x        = x;
        parts[i].y        = y;
        parts[i].vx       = vx;
        parts[i].vy       = vy;
        parts[i].gravity  = grav;
        parts[i].size     = size;
        parts[i].life     = life;
        parts[i].max_life = life;
        parts[i].color    = col;
        return;
    }
}

void fx_init(void)
{
    for (int i = 0; i < MAX_PARTICLES; i++) parts[i].active = 0;
    shake_timer = 0;
    flash_timer = 0;
    cur_ox = cur_oy = 0.0f;
}

void fx_shake(float intensity, int frames)
{
    shake_mag = intensity;
    shake_timer = frames;
}

void fx_flash(uint32_t color, int frames)
{
    flash_color = color;
    flash_timer = frames;
    flash_max   = (frames > 0) ? frames : 1;
}

float fx_offset_x(void) { return cur_ox; }
float fx_offset_y(void) { return cur_oy; }

void fx_spawn_dust(float x, float y)
{
    for (int i = 0; i < 6; i++) {
        add_particle(
            x + rand_range(-4.0f, 4.0f),
            y + rand_range(-4.0f, 4.0f),
            rand_range(-1.2f, 1.2f),
            rand_range(-1.5f, -0.2f),
            0.03f,
            rand_range(2.0f, 4.0f),
            14 + (int)(randf() * 8.0f),
            0xD8D8E8FF
        );
    }
}

void fx_spawn_sink(float x, float y)
{
    fx_shake(4.5f, 12);
    fx_flash(0xFF552255, 10);
    for (int i = 0; i < 24; i++) {
        uint32_t col = (i % 3 == 0) ? 0xFFCC33FF : ((i % 2 == 0) ? 0xFF5511FF : 0x5599FFFF);
        add_particle(
            x + rand_range(-8.0f, 8.0f),
            y + rand_range(-8.0f, 8.0f),
            rand_range(-3.0f, 3.0f),
            rand_range(-4.2f, -0.8f),
            0.16f,
            rand_range(3.0f, 6.0f),
            24 + (int)(randf() * 14.0f),
            col
        );
    }
}

void fx_spawn_spark(float x, float y)
{
    for (int i = 0; i < 14; i++) {
        uint32_t col = (i % 2 == 0) ? 0xFFEE44FF : 0x44FFFFFF;
        add_particle(
            x, y,
            rand_range(-2.8f, 2.8f),
            rand_range(-2.8f, 2.8f),
            0.04f,
            rand_range(2.0f, 4.0f),
            16 + (int)(randf() * 10.0f),
            col
        );
    }
}

void fx_spawn_win(float x, float y)
{
    fx_shake(3.0f, 10);
    fx_flash(0xFFEE6666, 16);
    static const uint32_t PAL[] = {
        0xFFEA38FF, 0x38FF88FF, 0x38D4FFFF, 0xFF55AAFF, 0xFFFFFFFF
    };
    for (int i = 0; i < 45; i++) {
        add_particle(
            x + rand_range(-10.0f, 10.0f),
            y + rand_range(-10.0f, 10.0f),
            rand_range(-4.0f, 4.0f),
            rand_range(-5.5f, -1.2f),
            0.12f,
            rand_range(3.0f, 6.0f),
            35 + (int)(randf() * 25.0f),
            PAL[i % 5]
        );
    }
}

void fx_spawn_kill(float x, float y)
{
    fx_shake(6.0f, 16);
    fx_flash(0xFF112277, 14);
    for (int i = 0; i < 28; i++) {
        add_particle(
            x, y,
            rand_range(-3.6f, 3.6f),
            rand_range(-3.6f, 3.6f),
            0.08f,
            rand_range(3.0f, 5.5f),
            22 + (int)(randf() * 15.0f),
            (i % 2 == 0) ? 0xFF2233FF : 0xFF8822FF
        );
    }
}

void fx_update(void)
{
    if (shake_timer > 0) {
        shake_timer--;
        float decay = (float)shake_timer / 16.0f;
        if (decay > 1.0f) decay = 1.0f;
        cur_ox = rand_range(-shake_mag, shake_mag) * decay;
        cur_oy = rand_range(-shake_mag, shake_mag) * decay;
    } else {
        cur_ox = 0.0f;
        cur_oy = 0.0f;
    }

    if (flash_timer > 0) flash_timer--;

    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!parts[i].active) continue;
        parts[i].x  += parts[i].vx;
        parts[i].y  += parts[i].vy;
        parts[i].vy += parts[i].gravity;
        parts[i].life--;
        if (parts[i].life <= 0) parts[i].active = 0;
    }
}

void fx_draw(void)
{
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!parts[i].active) continue;
        float t = (float)parts[i].life / (float)parts[i].max_life;
        uint32_t base_rgb = parts[i].color & 0xFFFFFF00u;
        uint32_t base_a   = parts[i].color & 0xFFu;
        uint32_t a        = (uint32_t)(base_a * t);
        float sz          = parts[i].size * (0.4f + 0.6f * t);
        gfx_rect(parts[i].x - sz * 0.5f + cur_ox,
                 parts[i].y - sz * 0.5f + cur_oy,
                 sz, sz, base_rgb | a);
    }

    if (flash_timer > 0) {
        float t = (float)flash_timer / (float)flash_max;
        uint32_t rgb = flash_color & 0xFFFFFF00u;
        uint32_t a   = (uint32_t)((flash_color & 0xFFu) * t);
        gfx_rect(0.0f, 0.0f, 640.0f, 448.0f, rgb | a);
    }
}
