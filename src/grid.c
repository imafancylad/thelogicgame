#include <string.h>
#include <stdint.h>
#include "grid.h"
#include "gfx.h"
#include "font.h"
#include "rules.h"
#include "circuits.h"

#define MAX_UNDO 50

typedef struct {
    Entity cells[GRID_H][GRID_W];
    int    player_x;
    int    player_y;
} GameState;

static Entity    cells[GRID_H][GRID_W];
static int       player_x, player_y;
static GameState history[MAX_UNDO];
static int       hist_top = 0;
static int       hist_count = 0;

static Entity make(EntityType type, int is_text)
{
    Entity e; e.type = type; e.flags = 0; e.is_text = (uint8_t)is_text; return e;
}

static void put(int x, int y, EntityType type, int is_text)
{
    if (x < 0 || x >= GRID_W || y < 0 || y >= GRID_H) return;
    cells[y][x] = make(type, is_text);
}

static void put_rule_h(int x, int y, EntityType subj, EntityType prop)
{
    put(x, y, subj, 1); put(x+1, y, ENT_IS, 1); put(x+2, y, prop, 1);
}

void grid_reset(void)
{
    circuits_reset();

    for (int y = 0; y < GRID_H; y++)
        for (int x = 0; x < GRID_W; x++)
            cells[y][x] = make(ENT_EMPTY, 0);

    /* Muros perimetrales */
    for (int x = 0; x < GRID_W; x++) {
        cells[0][x] = make(ENT_WALL, 0);
        cells[GRID_H - 1][x] = make(ENT_WALL, 0);
    }
    for (int y = 0; y < GRID_H; y++) {
        cells[y][0] = make(ENT_WALL, 0);
        cells[y][GRID_W - 1] = make(ENT_WALL, 0);
    }

    /* ===== GENERADOR A: BABA IS YOU + WALL IS STOP ===== */
    circuits_set_tile(1, 1, TILE_GENERATOR);
    circuits_set_tile(2, 1, TILE_WIRE);
    circuits_set_tile(3, 1, TILE_WIRE);
    for (int y = 2; y <= 8; y++) circuits_set_tile(1, y, TILE_WIRE);
    circuits_set_tile(2, 8, TILE_WIRE);
    circuits_set_tile(3, 8, TILE_WIRE);

    put_rule_h(2, 1, ENT_BABA, ENT_PROP_YOU);
    put_rule_h(2, 8, ENT_WALL, ENT_PROP_STOP);

    /* ===== GENERADOR B: FLAG IS WIN ===== */
    circuits_set_tile(14, 1, TILE_GENERATOR);
    for (int y = 2; y <= 9; y++) circuits_set_tile(14, y, TILE_WIRE);
    circuits_set_tile(13, 9, TILE_WIRE);
    circuits_set_tile(12, 9, TILE_WIRE);
    circuits_set_tile(11, 9, TILE_WIRE);
    circuits_set_tile(10, 9, TILE_WIRE);
    circuits_set_tile(9,  9, TILE_WIRE);

    put_rule_h(8, 9, ENT_FLAG, ENT_PROP_WIN);

    /* ===== PTR + X IS PUSH (fila 5) ===== */
    circuits_set_tile(5, 5, TILE_GENERATOR);
    circuits_set_tile(6, 5, TILE_WIRE);
    circuits_set_tile(7, 5, TILE_WIRE);

    put_rule_h(6, 5, ENT_VAR_X, ENT_PROP_PUSH);  /* X IS PUSH */

    /* Pedestal PTR con una roca encima: X = ROCK */
    circuits_set_tile(9, 5, TILE_PTR);
    put(9, 5, ENT_ROCK, 0);

    /* ===== CLK 2 + ROCK SWAP LAVA (fila 2) ===== */
    circuits_set_tile(7, 2, TILE_CLK);
    circuits_set_tile(8, 2, TILE_WIRE);
    circuits_set_tile(9, 2, TILE_WIRE);
    circuits_set_tile(10, 2, TILE_WIRE);

    put(8, 2, ENT_ROCK, 1);
    put(9, 2, ENT_SWAP, 1);
    put(10, 2, ENT_LAVA, 1);

    /* ===== FICHA NOT: empújala a la columna 1 para apagar WALL IS STOP ===== */
    put(2, 4, ENT_NOT, 1);

    /* ===== Objetos del mundo ===== */
    put(10, 5, ENT_ROCK, 0);
    put(11, 5, ENT_ROCK, 0);
    put(12, 4, ENT_LAVA, 0);

    /* Bandera encerrada por muros */
    put(11, 6, ENT_WALL, 0); put(12, 6, ENT_WALL, 0); put(13, 6, ENT_WALL, 0);
    put(11, 7, ENT_WALL, 0);                          put(13, 7, ENT_WALL, 0);
    put(11, 8, ENT_WALL, 0); put(12, 8, ENT_WALL, 0); put(13, 8, ENT_WALL, 0);

    put(12, 7, ENT_FLAG, 0);

    /* Jugador */
    player_x = 3;
    player_y = 4;
    cells[player_y][player_x] = make(ENT_BABA, 0);

    hist_top = 0;
    hist_count = 0;
}

void grid_init(void) { grid_reset(); }

Entity grid_get(int x, int y)
{
    Entity e = { ENT_EMPTY, 0, 0 };
    if (x < 0 || x >= GRID_W || y < 0 || y >= GRID_H) return e;
    return cells[y][x];
}
EntityType grid_get_type(int x, int y) { return grid_get(x, y).type; }
EntityType grid_get_type_if_text(int x, int y)
{
    Entity e = grid_get(x, y);
    if (!e.is_text) return ENT_EMPTY;
    return e.type;
}
void grid_set(int x, int y, EntityType type, int is_text) { put(x, y, type, is_text); }
int  grid_player_x(void) { return player_x; }
int  grid_player_y(void) { return player_y; }
int  grid_can_undo(void)  { return hist_count > 0; }
int  grid_undo_count(void){ return hist_count; }

void grid_undo(void)
{
    if (hist_count == 0) return;
    hist_top = (hist_top == 0) ? MAX_UNDO - 1 : hist_top - 1;
    hist_count--;
    memcpy(cells, history[hist_top].cells, sizeof(cells));
    player_x = history[hist_top].player_x;
    player_y = history[hist_top].player_y;
}

void grid_swap_types(EntityType a, EntityType b)
{
    if (a == b || a == ENT_EMPTY || b == ENT_EMPTY) return;
    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            if (cells[y][x].is_text) continue; /* solo objetos del mundo */
            EntityType old = cells[y][x].type;
            if (old == a)      cells[y][x].type = b;
            else if (old == b) cells[y][x].type = a;
        }
    }
}

static int is_pushable(Entity e)
{
    if (e.type == ENT_EMPTY) return 0;
    if (e.is_text) return 1;
    if (e.type == ENT_INSULATOR) return 1;
    return (rules_flags_for(e.type) & PROP_PUSH) != 0;
}
static int is_stop(Entity e)
{
    if (e.type == ENT_EMPTY) return 0;
    return (rules_flags_for(e.type) & PROP_STOP) != 0;
}

static int try_push(int x, int y, int dx, int dy)
{
    int nx = x + dx, ny = y + dy;
    Entity target = grid_get(nx, ny);

    if (target.type == ENT_EMPTY) {
        cells[ny][nx] = cells[y][x];
        cells[y][x] = make(ENT_EMPTY, 0);
        return 1;
    }
    if (is_stop(target)) return 0;
    if (is_pushable(target)) {
        if (try_push(nx, ny, dx, dy)) {
            cells[ny][nx] = cells[y][x];
            cells[y][x] = make(ENT_EMPTY, 0);
            return 1;
        }
    }
    return 0;
}

MoveResult grid_move_player(int dx, int dy)
{
    Entity player = grid_get(player_x, player_y);
    if (!(rules_flags_for(player.type) & PROP_YOU)) return MOVE_NONE;

    int nx = player_x + dx, ny = player_y + dy;
    if (nx < 0 || nx >= GRID_W || ny < 0 || ny >= GRID_H) return MOVE_NONE;

    Entity target = grid_get(nx, ny);

    GameState temp;
    memcpy(temp.cells, cells, sizeof(cells));
    temp.player_x = player_x; temp.player_y = player_y;

    MoveResult result = MOVE_NONE;

    if (target.type == ENT_EMPTY) {
        cells[ny][nx] = player;
        cells[player_y][player_x] = make(ENT_EMPTY, 0);
        player_x = nx; player_y = ny;
        result = MOVE_OK;
    }
    else if (is_stop(target)) return MOVE_NONE;
    else if (rules_flags_for(target.type) & PROP_WIN) {
        cells[ny][nx] = player;
        cells[player_y][player_x] = make(ENT_EMPTY, 0);
        player_x = nx; player_y = ny;
        result = MOVE_WIN;
    }
    else if (rules_flags_for(target.type) & PROP_KILL) {
        cells[ny][nx] = player;
        cells[player_y][player_x] = make(ENT_EMPTY, 0);
        player_x = nx; player_y = ny;
        result = MOVE_KILL;
    }
    else if (is_pushable(target)) {
        if (try_push(nx, ny, dx, dy)) {
            cells[ny][nx] = player;
            cells[player_y][player_x] = make(ENT_EMPTY, 0);
            player_x = nx; player_y = ny;
            result = MOVE_OK;
        }
    }
    else {
        /* Objeto sin STOP ni PUSH ni WIN/KILL: Baba pasa a través de él */
        cells[ny][nx] = player;
        cells[player_y][player_x] = make(ENT_EMPTY, 0);
        player_x = nx; player_y = ny;
        result = MOVE_OK;
    }

    if (result != MOVE_NONE) {
        memcpy(history[hist_top].cells, temp.cells, sizeof(cells));
        history[hist_top].player_x = temp.player_x;
        history[hist_top].player_y = temp.player_y;
        hist_top = (hist_top + 1) % MAX_UNDO;
        if (hist_count < MAX_UNDO) hist_count++;
    }
    return result;
}

static uint32_t color_for(EntityType t)
{
    switch (t) {
        case ENT_BABA: return COL_PLAYER;
        case ENT_WALL: return COL_WALL;
        case ENT_ROCK: return RGB(180, 180, 190);
        case ENT_FLAG: return RGB(255, 220, 100);
        case ENT_LAVA: return RGB(255, 100, 50);
        case ENT_INSULATOR: return RGB(200, 200, 210);
        default:       return 0;
    }
}

static uint32_t text_color_for(EntityType t)
{
    switch (t) {
        case ENT_BABA:      return RGB(80, 230, 150);
        case ENT_WALL:      return RGB(180, 190, 210);
        case ENT_ROCK:      return RGB(200, 200, 210);
        case ENT_FLAG:      return RGB(250, 220, 110);
        case ENT_LAVA:      return RGB(255, 120, 80);
        case ENT_IS:        return RGB(240, 240, 240);
        case ENT_SWAP:      return RGB(180, 120, 240);
        case ENT_PROP_YOU:  return RGB(60, 240, 160);
        case ENT_PROP_STOP: return RGB(240, 90, 90);
        case ENT_PROP_PUSH: return RGB(240, 170, 70);
        case ENT_PROP_WIN:  return RGB(250, 230, 110);
        case ENT_PROP_KILL: return RGB(220, 80, 120);
        case ENT_NOT:       return RGB(240, 100, 100);
        case ENT_VAR_X:     return RGB(255, 180, 60);
        default:            return RGB(200, 200, 200);
    }
}

void grid_draw(void)
{
    /* 1. Primero el fondo de todas las celdas */
    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            float px = GRID_OFF_X + x * CELL_SIZE;
            float py = GRID_OFF_Y + y * CELL_SIZE;
            uint32_t bg = ((x + y) & 1) ? COL_CELL_A : COL_CELL_B;
            gfx_rect(px, py, CELL_SIZE - 1, CELL_SIZE - 1, bg);
        }
    }

    /* 2. Ahora los cables y generadores encima del fondo */
    circuits_draw();

    /* 3. Finalmente las entidades (Baba, muros, texto, etc.) */
    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            float px = GRID_OFF_X + x * CELL_SIZE;
            float py = GRID_OFF_Y + y * CELL_SIZE;

            Entity e = cells[y][x];
            if (e.type == ENT_EMPTY) continue;

            if (e.is_text) {
                uint32_t c = text_color_for(e.type);
                gfx_rect(px + 2, py + 2, CELL_SIZE - 5, CELL_SIZE - 5, c);
                gfx_rect(px + 4, py + 4, CELL_SIZE - 9, CELL_SIZE - 9, RGB(20, 24, 32));

                const char *word = entity_label(e.type);
                int scale = 2;
                int tw = gfx_text_width(word, scale);
                int th = 5 * scale;
                float tx = px + (CELL_SIZE - tw) * 0.5f;
                float ty = py + (CELL_SIZE - th) * 0.5f;
                gfx_text(tx, ty, word, COL_WHITE, scale);
            } else {
                uint32_t c = color_for(e.type);

                if (e.type == ENT_WALL) {
                    gfx_rect(px, py, CELL_SIZE - 1, CELL_SIZE - 1, COL_OUTLINE);
                    gfx_rect(px + 1, py + 1, CELL_SIZE - 3, CELL_SIZE - 3, c);
                    gfx_rect(px + 1, py + CELL_SIZE/2 - 1, CELL_SIZE - 3, 2, COL_OUTLINE);
                    gfx_rect(px + CELL_SIZE/2 - 1, py + 1, 2, CELL_SIZE/2 - 1, COL_OUTLINE);
                    gfx_rect(px + CELL_SIZE/4 - 1, py + CELL_SIZE/2, 2, CELL_SIZE/2 - 1, COL_OUTLINE);
                    gfx_rect(px + 3*CELL_SIZE/4 - 1, py + CELL_SIZE/2, 2, CELL_SIZE/2 - 1, COL_OUTLINE);
                }
                else if (e.type == ENT_BABA) {
                    gfx_rect(px + 4, py + 6, CELL_SIZE - 9, CELL_SIZE - 11, COL_OUTLINE);
                    gfx_rect(px + 5, py + 7, CELL_SIZE - 11, CELL_SIZE - 13, c);
                    gfx_rect(px + 10, py + 12, 6, 8, COL_WHITE);
                    gfx_rect(px + 24, py + 12, 6, 8, COL_WHITE);
                    gfx_rect(px + 12, py + 14, 3, 4, COL_OUTLINE);
                    gfx_rect(px + 25, py + 14, 3, 4, COL_OUTLINE);
                }
                else if (e.type == ENT_ROCK) {
                    gfx_rect(px + 6, py + 6, CELL_SIZE - 13, CELL_SIZE - 13, COL_OUTLINE);
                    gfx_rect(px + 7, py + 7, CELL_SIZE - 15, CELL_SIZE - 15, c);
                    gfx_rect(px + 9, py + 9, CELL_SIZE - 19, CELL_SIZE - 19, RGB(200, 200, 210));
                    gfx_rect(px + 7, py + CELL_SIZE - 12, CELL_SIZE - 15, 4, RGB(120, 120, 130));
                }
                else if (e.type == ENT_FLAG) {
                    gfx_rect(px + 8, py + 6, 3, CELL_SIZE - 12, COL_OUTLINE);
                    gfx_rect(px + 11, py + 8, 16, 16, c);
                    gfx_rect(px + 11, py + 10, 13, 12, c);
                    gfx_rect(px + 11, py + 13, 10, 6, c);
                    gfx_rect(px + 11, py + 15, 7, 2, c);
                }
                else if (e.type == ENT_LAVA) {
                    gfx_rect(px + 2, py + 2, CELL_SIZE - 5, CELL_SIZE - 5, c);
                    gfx_rect(px + 8, py + 8, 8, 8, RGB(255, 200, 50));
                    gfx_rect(px + 20, py + 20, 10, 10, RGB(255, 200, 50));
                }
                else if (e.type == ENT_INSULATOR) {
                    gfx_rect(px + 4, py + 4, CELL_SIZE - 9, CELL_SIZE - 9, COL_OUTLINE);
                    gfx_rect(px + 5, py + 5, CELL_SIZE - 11, CELL_SIZE - 11, c);
                    gfx_rect(px + 8, py + 8, CELL_SIZE - 17, 3, RGB(120, 120, 130));
                    gfx_rect(px + 8, py + 14, CELL_SIZE - 17, 3, RGB(120, 120, 130));
                    gfx_rect(px + 8, py + 20, CELL_SIZE - 17, 3, RGB(120, 120, 130));
                }
            }
        }
    }
}