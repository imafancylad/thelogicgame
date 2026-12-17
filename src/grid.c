#include <string.h>
#include <stdint.h>
#include "grid.h"
#include "gfx.h"
#include "font.h"
#include "rules.h"
#include "levels.h"
#include "circuits.h"

#define MAX_UNDO 50

typedef struct {
    Entity cells[GRID_H][GRID_W];
    int    player_x;
    int    player_y;
    int    clk_state;
} GameState;

static Entity    cells[GRID_H][GRID_W];
static int       player_x, player_y;
static GameState history[MAX_UNDO];
static int       hist_top = 0;
static int       hist_count = 0;
static int       last_move_pushed = 0;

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
    levels_load_current();
}

void grid_init(void)
{
    levels_load_current();
}

void grid_clear(void)
{
    for (int y = 0; y < GRID_H; y++)
        for (int x = 0; x < GRID_W; x++)
            cells[y][x] = make(ENT_EMPTY, 0);
    hist_top = 0;
    hist_count = 0;
    player_x = 1;
    player_y = 1;
}

void grid_set_player(int x, int y)
{
    if (x < 0 || x >= GRID_W || y < 0 || y >= GRID_H) return;
    player_x = x;
    player_y = y;
}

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
    circuits_set_clk_state(history[hist_top].clk_state);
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

void grid_transform_type(EntityType from, EntityType to)
{
    if (from == to || from == ENT_EMPTY || to == ENT_EMPTY) return;
    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            if (cells[y][x].is_text) continue;
            if (cells[y][x].type == from) {
                cells[y][x].type = to;
            }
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
    if (e.is_text) return 0;
    return (rules_flags_for(e.type) & PROP_STOP) != 0;
}

static int is_sink(Entity e)
{
    if (e.type == ENT_EMPTY) return 0;
    if (e.is_text) return 0;
    return (rules_flags_for(e.type) & PROP_SINK) != 0;
}

static int try_push(int x, int y, int dx, int dy)
{
    int nx = x + dx, ny = y + dy;
    if (nx < 0 || nx >= GRID_W || ny < 0 || ny >= GRID_H) return 0;

    Entity mover  = grid_get(x, y);
    Entity target = grid_get(nx, ny);

    if (target.type == ENT_EMPTY) {
        cells[ny][nx] = mover;
        cells[y][x] = make(ENT_EMPTY, 0);
        return 1;
    }

    /* Hundimiento: si la casilla destino es SINK o el objeto empujado es SINK (y no es texto) */
    if (!target.is_text && !mover.is_text && (is_sink(target) || is_sink(mover))) {
        cells[ny][nx] = make(ENT_EMPTY, 0);
        cells[y][x]   = make(ENT_EMPTY, 0);
        return 1;
    }

    if (is_stop(target)) return 0;
    if (is_pushable(target)) {
        if (try_push(nx, ny, dx, dy)) {
            cells[ny][nx] = mover;
            cells[y][x] = make(ENT_EMPTY, 0);
            return 1;
        }
    }
    return 0;
}

int grid_last_move_pushed(void) { return last_move_pushed; }

/* Si el jugador cambio de cuerpo (ej. ROCK IS YOU), sincroniza player_x/player_y */
static void sync_player_pos(void)
{
    Entity cur = grid_get(player_x, player_y);
    if (!cur.is_text && cur.type != ENT_EMPTY && (rules_flags_for(cur.type) & PROP_YOU))
        return;

    for (int y = 0; y < GRID_H; y++) {
        for (int x = 0; x < GRID_W; x++) {
            Entity e = cells[y][x];
            if (!e.is_text && e.type != ENT_EMPTY && (rules_flags_for(e.type) & PROP_YOU)) {
                player_x = x;
                player_y = y;
                return;
            }
        }
    }
}

MoveResult grid_move_player(int dx, int dy)
{
    sync_player_pos();
    Entity player = grid_get(player_x, player_y);
    if (player.is_text || !(rules_flags_for(player.type) & PROP_YOU)) return MOVE_NONE;

    int nx = player_x + dx, ny = player_y + dy;
    if (nx < 0 || nx >= GRID_W || ny < 0 || ny >= GRID_H) return MOVE_NONE;

    Entity target = grid_get(nx, ny);

    last_move_pushed = 0;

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
    else if (!target.is_text && (rules_flags_for(target.type) & PROP_WIN)) {
        cells[ny][nx] = player;
        cells[player_y][player_x] = make(ENT_EMPTY, 0);
        player_x = nx; player_y = ny;
        result = MOVE_WIN;
    }
    else if (!target.is_text && (rules_flags_for(target.type) & PROP_KILL)) {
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
            last_move_pushed = 1;
        }
    }
    else if (is_sink(target)) {
        /* Si el jugador pisa un objeto SINK sin haberlo empujado antes, se hunde */
        cells[ny][nx] = make(ENT_EMPTY, 0);
        cells[player_y][player_x] = make(ENT_EMPTY, 0);
        player_x = nx; player_y = ny;
        result = MOVE_KILL;
    }
    else {
        /* Objeto sin STOP ni PUSH ni WIN/KILL/SINK: Baba pasa a través de él */
        cells[ny][nx] = player;
        cells[player_y][player_x] = make(ENT_EMPTY, 0);
        player_x = nx; player_y = ny;
        result = MOVE_OK;
    }

    if (result != MOVE_NONE) {
        temp.clk_state = circuits_clk_state();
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
        case ENT_PROP_SINK: return RGB(70, 170, 240);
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