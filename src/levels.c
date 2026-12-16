#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "levels.h"
#include "grid.h"
#include "circuits.h"
#include "entity.h"
#include "audio.h"

typedef struct {
    const char *name;
    const char *entities;
    const char *floor;
} Level;

/* ===== L1 ===== */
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

/* ===== L2 ===== */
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

/* ===== L3 ===== */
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

/* ===== L4: SWAP =====
   No hay ninguna bandera en la sala, solo una roca 'R'.
   'fin' (FLAG IS WIN) y 'rip' (ROCK IS PUSH) estan activos,
   pero 'rsf' (ROCK SWAP FLAG) esta desconectado (el bloque 'f' en (5,8) esta separado).
   Empuja 'f' hacia la izquierda hasta (4,8) para formar 'rsf' conectado al cable:
   la roca 'R' se transforma en bandera 'F' -> tocala para ganar.
*/
#define L4_ENT \
    "WWWWWWWWWWWWWWWW\n" \
    "W.biy..........W\n" \
    "W..............W\n" \
    "W..............W\n" \
    "W..............W\n" \
    "W..B.....R.....W\n" \
    "W..............W\n" \
    "W.rip..........W\n" \
    "W.rs.f.........W\n" \
    "W.fin..........W\n" \
    "WWWWWWWWWWWWWWWW\n"

#define L4_FLR \
    "................\n" \
    ".G--............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "................\n"

/* ===== L5: INSULATOR =====
   El cable pasa por x=3 alimentando WALL IS STOP.
   Un muro vertical completo divide la sala en x=8.
   Rodea el aislante 'I' en (3,5) o empujalo desde (2,5) a (3,5) sobre el cable
   para cortar la corriente de WALL IS STOP y cruzar el muro hacia la bandera.
*/
#define L5_ENT \
    "WWWWWWWWWWWWWWWW\n" \
    "W.biy...W......W\n" \
    "W.......W......W\n" \
    "W.......W......W\n" \
    "W.......W......W\n" \
    "W..I..B.W...F..W\n" \
    "W.......W......W\n" \
    "W.......W......W\n" \
    "W.fin...W......W\n" \
    "W.wit...W......W\n" \
    "WWWWWWWWWWWWWWWW\n"

#define L5_FLR \
    "................\n" \
    ".G--............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "................\n"

/* ===== L6: PTR =====
   La bandera 'F' esta encerrada tras un muro solido (WALL IS STOP).
   La regla 'xin' (X IS WIN) esta encendida, pero el pedestal 'P' en (10,5) esta vacio.
   Empuja la roca 'R' hasta colocarla encima del pedestal 'P':
   al hacerlo, X pasa a ser ROCK -> ROCK IS WIN se activa -> tocas la roca y ganas.
*/
#define L6_ENT \
    "WWWWWWWWWWWWWWWW\n" \
    "W.biy....W.....W\n" \
    "W........W.....W\n" \
    "W........W.....W\n" \
    "W........W.....W\n" \
    "W..B..R..W..F..W\n" \
    "W........W.....W\n" \
    "W........W.....W\n" \
    "W.xin....W.....W\n" \
    "W.rip.witW.....W\n" \
    "WWWWWWWWWWWWWWWW\n"

#define L6_FLR \
    "................\n" \
    ".G--............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-......P.....\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...---G--.......\n" \
    "................\n"

/* ===== L7: PUENTE Y CIRCUITO =====
   Un rio de lava (L) divide la sala en x=7. LAVA IS KILL y ROCK IS SINK.
   Usa una roca (R) para hundirla en la lava y abrir puente.
   Al otro lado, empuja 'n' (WIN) hacia la izquierda para completar 'fin'
   conectado al cable de (9,8) y activar FLAG IS WIN.
*/
#define L7_ENT \
    "WWWWWWWWWWWWWWWW\n" \
    "W.biy..L.......W\n" \
    "W......L.......W\n" \
    "W..R...L....F..W\n" \
    "W......L.......W\n" \
    "W..B...L.......W\n" \
    "W......L.......W\n" \
    "W.rip..L.......W\n" \
    "W.lik..L.fi..n.W\n" \
    "W.rio..L.......W\n" \
    "WWWWWWWWWWWWWWWW\n"

#define L7_FLR \
    "................\n" \
    ".G--............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-----G--.....\n" \
    "...-............\n" \
    "................\n"

/* ===== L8: RELOJ INTERMITENTE (CLK) =====
   El reloj 'C' alterna la energia cada paso.
   La regla 'f!n' (FLAG NOT WIN) esta conectada al reloj 'C', mientras que
   'fin' (FLAG IS WIN) tiene energia fija.
   Tienes que pisar la bandera 'F' exactamente en el turno en que el reloj
   apaga 'FLAG NOT WIN'.
*/
#define L8_ENT \
    "WWWWWWWWWWWWWWWW\n" \
    "W.biy..........W\n" \
    "W..............W\n" \
    "W..............W\n" \
    "W..............W\n" \
    "W..B........F..W\n" \
    "W..............W\n" \
    "W..............W\n" \
    "W.fin..........W\n" \
    "W.f!n..........W\n" \
    "WWWWWWWWWWWWWWWW\n"

#define L8_FLR \
    "................\n" \
    ".G--............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    ".C--............\n" \
    "................\n"

/* ===== L9: TRANSMUTACION =====
   Un rio de lava 'L' separa las dos salas (LAVA IS KILL, ROCK IS SINK).
   La bandera 'F' esta encerrada en una jaula de rocas al fondo, y no hay salida.
   1. Empuja una roca 'R' dentro de la lava 'L' para hacer puente.
   2. Cruza y empuja el bloque 's' (SWAP) entre 'r' y 'f' en (10,8) para formar 'rsf'
      conectado al cable: la otra roca 'R' se transforma en bandera 'F' y ganas.
*/
#define L9_ENT \
    "WWWWWWWWWWWWWWWW\n" \
    "W.biy..L.......W\n" \
    "W......L.......W\n" \
    "W..R...L....R..W\n" \
    "W......L.......W\n" \
    "W.BR...L.......W\n" \
    "W......L.......W\n" \
    "W.rip..L.......W\n" \
    "W.lik..L.r.sf..W\n" \
    "W.rio..L.fin...W\n" \
    "WWWWWWWWWWWWWWWW\n"

#define L9_FLR \
    "................\n" \
    ".G--............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-----G--.....\n" \
    "...-.....-......\n" \
    "................\n"

/* ===== L10: DOBLE PUNTERO =====
   La bandera esta rodeada de lava mortal (LAVA IS KILL).
   El pedestal 'P' en (5,3) tiene encima una roca 'R', haciendo que X = ROCK.
   La regla 'xok' (X IS KILL? No: 'xio' = X IS SINK) esta activa.
   Empuja el aislante 'I' en (10,5) o mete una roca en el pedestal 'P' para
   cambiar el valor de X, y luego empuja 'L' o 'R' para abrirte paso.
   (Variante limpia: BABA en P hace X=BABA; si X IS WIN, BABA IS WIN -> ganas al instante!)
   Empuja 'B' (tu mismo) hasta el pedestal 'P' en (11,3) mientras 'xiw' ('xin') esta activo.
*/
#define L10_ENT \
    "WWWWWWWWWWWWWWWW\n" \
    "W.biy..........W\n" \
    "W..............W\n" \
    "W.....I........W\n" \
    "W.....I........W\n" \
    "W..B..I........W\n" \
    "W.....I........W\n" \
    "W.....I........W\n" \
    "W.xin..........W\n" \
    "W..............W\n" \
    "WWWWWWWWWWWWWWWW\n"

#define L10_FLR \
    "................\n" \
    ".G--............\n" \
    "...-............\n" \
    "...-........P...\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "................\n"

/* ===== L11: EL GRAN CORTOCIRCUITO =====
   Desafío final:
   1. Usa el aislante 'I' en (3,4) para cortar el cable superior de WALL IS STOP
      y entrar en la camara central.
   2. Empuja la roca 'R' dentro de la lava 'L' (ROCK IS SINK) para llegar al texto 'n'.
   3. Saca el bloque 'n' y conectalo a 'fi_' en la linea de abajo para ganar.
*/
#define L11_ENT \
    "WWWWWWWWWWWWWWWW\n" \
    "W.biy...W......W\n" \
    "W.......W..L...W\n" \
    "W..I....W..L.n.W\n" \
    "W.......W..L...W\n" \
    "W.B..R..W..L...W\n" \
    "W.......W......W\n" \
    "W.rip...W....F.W\n" \
    "W.rio...W.fi...W\n" \
    "W.wit...W......W\n" \
    "WWWWWWWWWWWWWWWW\n"

#define L11_FLR \
    "................\n" \
    ".G--............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-............\n" \
    "...-------G--...\n" \
    "...-............\n" \
    "................\n"

static const Level LEVELS[] = {
    { "Reglas basicas",       L1_ENT,  L1_FLR  },
    { "Empuja el texto",      L2_ENT,  L2_FLR  },
    { "El inversor NOT",      L3_ENT,  L3_FLR  },
    { "Intercambio SWAP",     L4_ENT,  L4_FLR  },
    { "Bloque aislante",      L5_ENT,  L5_FLR  },
    { "Puntero PTR",          L6_ENT,  L6_FLR  },
    { "Puente y circuito",    L7_ENT,  L7_FLR  },
    { "Pulso de reloj",       L8_ENT,  L8_FLR  },
    { "Caja sorpresa",        L9_ENT,  L9_FLR  },
    { "Identidad propia",     L10_ENT, L10_FLR },
    { "El gran cortocircuito",L11_ENT, L11_FLR },
};

#define NUM_LEVELS ((int)(sizeof(LEVELS)/sizeof(LEVELS[0])))

static int current_level = 0;

int levels_count(void) { return NUM_LEVELS; }
const char *levels_name(int idx) {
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

    /* Selección de música según el nivel (idx empieza en 0) */
    if (idx >= 7) {
        audio_set_music(MUSIC_FINAL);    /* Niveles 8 al 11 */
    } else if (idx >= 3) {
        audio_set_music(MUSIC_MYSTERY);  /* Niveles 4 al 7 */
    } else {
        audio_set_music(MUSIC_NORMAL);   /* Niveles 1 al 3 */
    }

    printf("levels: cargado %d '%s'\n", idx, LEVELS[idx].name);
    return 1;
}

int levels_load_current(void) { return levels_load(current_level); }
int levels_next(void) {
    if (current_level + 1 >= NUM_LEVELS) return 0;
    return levels_load(current_level + 1);
}
void levels_set_current(int idx) {
    if (idx < 0 || idx >= NUM_LEVELS) return;
    current_level = idx;
}