#include <stdint.h>
#include "tutorial.h"
#include "gfx.h"
#include "font.h"

static int      active = 0;
static int      cur_level = -1;
static uint32_t tick = 0;

typedef struct {
    int         level_idx;
    const char *line1;
    const char *line2;
} TutorialEntry;

/* Textos cortos en mayusculas compatibles con tu fuente bitmap (5x5) */
static const TutorialEntry TUTORIALS[] = {
    { 0, "LOS CABLES DAN ENERGIA A LAS REGLAS.",
         "TU OBJETIVO ES TOCAR LA BANDERA." },
    { 1, "PUEDES EMPUJAR LOS BLOQUES DE TEXTO.",
         "SEPARA WALL IS STOP PARA ROMPER LA REGLA." },
    { 2, "EL BLOQUE NOT (!) NIEGA UNA REGLA.",
         "DESCONECTA WALL IS STOP." },
    { 3, "SWAP TRANSFORMA UN OBJETO EN OTRO.",
         "FORMA ROCK SWAP FLAG SOBRE EL CABLE." },
    { 4, "EL AISLANTE CORTA LA CORRIENTE.",
         "EMPUJALO SOBRE EL CABLE DE WALL IS STOP." },
    { 5, "EL PEDESTAL (P) DEFINE EL VALOR DE X.",
         "PON ALGUN OBJETO ENCIMA PARA ACTIVAR X WIN." },
    { 6, "ROCK IS SINK ROMPE LOS OBJETOS QUE TOCAN.",
         "BUSCA LA MANERA PARA ABRIR UN PUENTE." },
    { 7, "EL RELOJ (C) ALTERNA LA ENERGIA.",
         "MIDE TUS PASOS SEGUN EL PULSO." },
    { 8, "A PARTIR DE AQUI LOS NIVELES SON MAS DIFICILES.",
         "QUEDAS A TU SUERTE PARA RESOLVERLOS." },
    { 9, "AH, UNA ULTIMA COSITA.",
         "IRE METIENDO NUEVOS NIVELES PROGRESIVAMENTE." },
    { 10, "ESTA YA ES LA ULTIMA, LO JURO.",
         "ELISABET CASATE CONMIGO PORFAVOR." },
    { 21, "LAS PLACAS DE PRESION CIERRAN EL CABLE.",
         "DEJA UN OBJETO ENCIMA PARA DAR ENERGIA." },
};

#define NUM_TUTORIALS ((int)(sizeof(TUTORIALS)/sizeof(TUTORIALS[0])))

static const TutorialEntry *find_tutorial(int idx)
{
    for (int i = 0; i < NUM_TUTORIALS; i++) {
        if (TUTORIALS[i].level_idx == idx) return &TUTORIALS[i];
    }
    return 0;
}

void tutorial_on_level_load(int level_idx)
{
    cur_level = level_idx;
    tick = 0;
    active = (find_tutorial(level_idx) != 0) ? 1 : 0;
}

int tutorial_is_active(void)
{
    return active;
}

void tutorial_dismiss(void)
{
    active = 0;
}

void tutorial_update(void)
{
    if (active) tick++;
}

void tutorial_draw(void)
{
    if (!active) return;
    const TutorialEntry *t = find_tutorial(cur_level);
    if (!t) return;

    /* Caja de dialogo inferior (encima del HUD de Undo) */
    float bx = 36.0f, by = 324.0f, bw = 568.0f, bh = 86.0f;

    /* Sombra y fondo */
    gfx_rect(bx + 4, by + 4, bw, bh, 0x06080ECC);
    gfx_rect(bx, by, bw, bh, 0x121A2BEE);

    /* Borde verde brillante */
    uint32_t border = RGB(80, 230, 150);
    gfx_rect(bx, by, bw, 3, border);
    gfx_rect(bx, by + bh - 3, bw, 3, border);
    gfx_rect(bx, by, 3, bh, border);
    gfx_rect(bx + bw - 3, by, 3, bh, border);

    /* Retrato del cuadrado verde con ojos (con rebote y parpadeo) */
    float bob = ((tick / 18) & 1) ? -2.0f : 0.0f;
    float px = bx + 16.0f;
    float py = by + 16.0f + bob;
    float ps = 54.0f;

    gfx_rect(px - 2, py - 2, ps + 4, ps + 4, RGB(10, 14, 22));
    gfx_rect(px, py, ps, ps, RGB(60, 230, 150));

    /* Parpadeo cada ~120 frames */
    int blink = ((tick % 120) > 112);
    if (blink) {
        gfx_rect(px + 11, py + 22, 10, 3, RGB(10, 14, 22));
        gfx_rect(px + 33, py + 22, 10, 3, RGB(10, 14, 22));
    } else {
        gfx_rect(px + 11, py + 15, 10, 14, COL_WHITE);
        gfx_rect(px + 33, py + 15, 10, 14, COL_WHITE);
        /* Pupilas mirando hacia el texto */
        gfx_rect(px + 16, py + 19, 4, 6, RGB(10, 14, 22));
        gfx_rect(px + 38, py + 19, 4, 6, RGB(10, 14, 22));
    }

    /* Texto de explicacion */
    float tx = bx + 86.0f;
    gfx_text(tx, by + 14.0f, "GUIA LOGICA", RGB(80, 230, 150), 2);
    gfx_text(tx, by + 38.0f, t->line1, COL_WHITE, 1);
    gfx_text(tx, by + 54.0f, t->line2, RGB(210, 220, 235), 1);

    /* Indicador parpadeante para cerrar */
    if ((tick / 20) & 1) {
        gfx_text(bx + bw - 115.0f, by + bh - 16.0f, "CROSS: OK", RGB(80, 230, 150), 1);
    }
}