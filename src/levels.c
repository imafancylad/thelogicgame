#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "levels.h"
#include "grid.h"
#include "circuits.h"
#include "entity.h"

typedef struct {
    const char *name;
    const char *entities;
    const char *floor;
} Level;

/* ===== NIVEL 1: Reglas basicas ===== */
#define L1_ENT \
    "WWWWWWWWWWWWWWWW\n" \
    "W.biy..........W\n" \
    "W..............W\n" \
    "W..............W\n" \
    "W..............W\n" \
    "W.....B....F...W\n" \
    "W..............W\n" \
    "W..............W\n" \
    "W.fin..........W\n" \
    "W..............W\n" \
    "WWWWWWWWWWWWWWWW\n"

#define L1_FLR \
    "................\n" \
    ".G--............\n" \
    ".-..............\n" \
    ".-..............\n" \
    ".-..............\n" \
    ".-..............\n" \
    ".-..............\n" \
    ".-..............\n" \
    ".---............\n" \
    "................\n" \
    "................\n"

/* ===== NIVEL 2: Empuja el IS de WALL IS STOP ===== */
#define L2_ENT \
    "WWWWWWWWWWWWWWWW\n" \
    "W.biy..........W\n" \
    "W..............W\n" \
    "W..B...........W\n" \
    "W..............W\n" \
    "W..............W\n" \
    "W..wit.........W\n" \
    "W..............W\n" \
    "W.fin..WWWWW...W\n" \
    "W......W.F.W...W\n" \
    "WWWWWWWWWWWWWWWW\n"

#define L2_FLR \
    "................\n" \
    ".G--............\n" \
    "................\n" \
    "................\n" \
    "................\n" \
    "................\n" \
    ".G---...........\n" \
    "................\n" \
    ".G--............\n" \
    "................\n" \
    "................\n"

/* ===== NIVEL 3: Empuja NOT al cable ===== */
#define L3_ENT \
    "WWWWWWWWWWWWWWWW\n" \
    "W.biy..........W\n" \
    "W..............W\n" \
    "W..B...........W\n" \
    "W..............W\n" \
    "W.!............W\n" \
    "W..wit.........W\n" \
    "W..............W\n" \
    "W.fin..WWWWW...W\n" \
    "W......W.F.W...W\n" \
    "WWWWWWWWWWWWWWWW\n"

#define L3_FLR \
    "................\n" \
    ".G--............\n" \
    "................\n" \
    "................\n" \
    "................\n" \
    "................\n" \
    ".G---...........\n" \
    "................\n" \
    ".G--............\n" \
    "................\n" \
    "................\n"

static const Level LEVELS[] = {
    { "Reglas basicas",  L1_ENT, L1_FLR },
    { "Empuja el texto", L2_ENT, L2_FLR },
    { "El inversor NOT", L3_ENT, L3_FLR },
};

#define NUM_LEVELS ((int)(sizeof(LEVELS)/sizeof(LEVELS[0])))

static int current_level = 0;

int levels_count(void) { return NUM_LEVELS; }

const char *levels_name(int idx)
{
    if (idx < 0 || idx >= NUM_LEVELS) return "";
    return LEVELS[idx].name;
}

int levels_current(void) { return current_level; }

static void parse_floor(const char *map)
{
    int x = 0, y = 0;
    while (*map && y < GRID_H) {
        if (*map == '\n') { y++; x = 0; map++; continue; }
        if (x < GRID_W) {
            switch (*map) {
                case '-': circuits_set_tile(x, y, TILE_WIRE); break;
                case 'G': circuits_set_tile(x, y, TILE_GENERATOR); break;
                case 'C': circuits_set_tile(x, y, TILE_CLK); break;
                case 'P': circuits_set_tile(x, y, TILE_PTR); break;
                default: break;
            }
        }
        x++; map++;
    }
}

static void parse_entities(const char *map)
{
    int x = 0, y = 0;
    while (*map && y < GRID_H) {
        if (*map == '\n') { y++; x = 0; map++; continue; }
        if (x < GRID_W) {
            EntityType t = ENT_EMPTY;
            int is_text = 0, is_player = 0;
            switch (*map) {
                case 'B': t = ENT_BABA;      is_text = 0; is_player = 1; break;
                case 'b': t = ENT_BABA;      is_text = 1; break;
                case 'W': t = ENT_WALL;      is_text = 0; break;
                case 'w': t = ENT_WALL;      is_text = 1; break;
                case 'R': t = ENT_ROCK;      is_text = 0; break;
                case 'r': t = ENT_ROCK;      is_text = 1; break;
                case 'F': t = ENT_FLAG;      is_text = 0; break;
                case 'f': t = ENT_FLAG;      is_text = 1; break;
                case 'L': t = ENT_LAVA;      is_text = 0; break;
                case 'l': t = ENT_LAVA;      is_text = 1; break;
                case 'I': t = ENT_INSULATOR; is_text = 0; break;
                case 'i': t = ENT_IS;        is_text = 1; break;
                case 's': t = ENT_SWAP;      is_text = 1; break;
                case 'x': t = ENT_VAR_X;     is_text = 1; break;
                case 'y': t = ENT_PROP_YOU;  is_text = 1; break;
                case 't': t = ENT_PROP_STOP; is_text = 1; break;
                case 'p': t = ENT_PROP_PUSH; is_text = 1; break;
                case 'n': t = ENT_PROP_WIN;  is_text = 1; break;
                case 'k': t = ENT_PROP_KILL; is_text = 1; break;
                case 'o': t = ENT_PROP_SINK; is_text = 1; break;
                case '!': t = ENT_NOT;       is_text = 1; break;
                case 'h': t = ENT_HAS;       is_text = 1; break;
                default: break;
            }
            if (t != ENT_EMPTY) {
                grid_set(x, y, t, is_text);
                if (is_player) grid_set_player(x, y);
            }
        }
        x++; map++;
    }
}

int levels_load(int idx)
{
    if (idx < 0 || idx >= NUM_LEVELS) return 0;
    current_level = idx;

    grid_clear();
    circuits_reset();
    parse_floor(LEVELS[idx].floor);
    parse_entities(LEVELS[idx].entities);

    printf("levels: cargado %d '%s'\n", idx, LEVELS[idx].name);
    return 1;
}

int levels_load_current(void) { return levels_load(current_level); }

int levels_next(void)
{
    if (current_level + 1 >= NUM_LEVELS) return 0;
    return levels_load(current_level + 1);
}

void levels_set_current(int idx)
{
    if (idx < 0 || idx >= NUM_LEVELS) return;
    current_level = idx;
}