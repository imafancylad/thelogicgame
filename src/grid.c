#include <string.h>
#include "grid.h"
#include "gfx.h"
#include "font.h"
#include "rules.h"

#define MAX_UNDO 50

/* Structure for saving a snapshot of the level */
typedef struct {
    Entity cells[GRID_H][GRID_W];
    int player_x;
    int player_y;
} GameState;

static Entity    cells[GRID_H][GRID_W];
static int       player_x, player_y;

static GameState history[MAX_UNDO];
static int       hist_top = 0;
static int       hist_count = 0;

/* --- Helpers --- */
static Entity make(EntityType type, int is_text)
{
    Entity e;
    e.type    = type;
    e.flags   = 0;
    e.is_text = (u8)is_text;
    return e;
}

static void put(int x, int y, EntityType type, int is_text)
{
    if (x < 0 || x >= GRID_W || y < 0 || y >= GRID_H) return;
    cells[y][x] = make(type, is_text);
}

static void put_rule_h(int x, int y, EntityType subj, EntityType prop)
{
    put(x,     y, subj, 1);
    put(x + 1, y, ENT_IS, 1);
    put(x + 2, y, prop, 1);
}

static void put_rule_v(int x, int y, EntityType subj, EntityType prop)
{
    put(x, y,     subj, 1);
    put(x, y + 1, ENT_IS, 1);
    put(x, y + 2, prop, 1);
}

/* --- Init / reset --- */
void grid_reset(void)
{
    for (int y = 0; y < GRID_H; y++)
    {
        for (int x = 0; x < GRID_W; x++)
        {
            cells[y][x] = make(ENT_EMPTY, 0);
        }
    }

    for (int x = 0; x < GRID_W; x++)
    {
        cells[0][x]          = make(ENT_WALL, 0);
        cells[GRID_H - 1][x] = make(ENT_WALL, 0);
    }

    for (int y = 0; y < GRID_H; y++)
    {
        cells[y][0]          = make(ENT_WALL, 0);
        cells[y][GRID_W - 1] = make(ENT_WALL, 0);
    }

    put_rule_h(2,  1, ENT_BABA, ENT_PROP_YOU);
    put_rule_h(2,  9, ENT_WALL, ENT_PROP_STOP);
    put_rule_v(13, 2, ENT_ROCK, ENT_PROP_PUSH);
    put_rule_h(9,  8, ENT_FLAG, ENT_PROP_WIN);

    put(10, 5, ENT_ROCK, 0);
    put(11, 5, ENT_ROCK, 0);
    put(7,  8, ENT_FLAG, 0);
    put(12, 7, ENT_LAVA, 0);

    player_x = 8;
    player_y = 5;
    cells[player_y][player_x] = make(ENT_BABA, 0);

    /* Clear history on reset */
    hist_top = 0;
    hist_count = 0;
}

void grid_init(void) { grid_reset(); }

/* --- Access --- */
Entity grid_get(int x, int y)
{
    Entity empty = { ENT_EMPTY, 0, 0 };
    if (x < 0 || x >= GRID_W || y < 0 || y >= GRID_H) return empty;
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

/* --- Undo --- */
int grid_can_undo(void) { return hist_count > 0; }

int grid_undo_count(void) { return hist_count; }

void grid_undo(void)
{
    if (hist_count == 0) return;

    hist_top = (hist_top == 0) ? MAX_UNDO - 1 : hist_top - 1;
    hist_count--;

    memcpy(cells, history[hist_top].cells, sizeof(cells));
    player_x = history[hist_top].player_x;
    player_y = history[hist_top].player_y;
}

/* --- Movement engine --- */

static int is_pushable(Entity e)
{
    if (e.type == ENT_EMPTY) return 0;
    if (e.is_text) return 1; 
    return (rules_flags_for(e.type) & PROP_PUSH) != 0;
}

static int is_stop(Entity e)
{
    if (e.type == ENT_EMPTY) return 0;
    return (rules_flags_for(e.type) & PROP_STOP) != 0;
}

static int try_push(int x, int y, int dx, int dy)
{
    int nx = x + dx;
    int ny = y + dy;
    Entity target = grid_get(nx, ny);

    if (target.type == ENT_EMPTY)
    {
        cells[ny][nx] = cells[y][x];
        cells[y][x] = make(ENT_EMPTY, 0);
        return 1;
    }

    if (is_stop(target)) return 0;

    if (is_pushable(target))
    {
        if (try_push(nx, ny, dx, dy))
        {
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

    int nx = player_x + dx;
    int ny = player_y + dy;
    Entity target = grid_get(nx, ny);

    /* Save the CURRENT state in a temporary variable before moving */
    GameState temp;
    memcpy(temp.cells, cells, sizeof(cells));
    temp.player_x = player_x;
    temp.player_y = player_y;

    MoveResult result = MOVE_NONE;

    if (target.type == ENT_EMPTY)
    {
        cells[ny][nx] = player;
        cells[player_y][player_x] = make(ENT_EMPTY, 0);
        player_x = nx; player_y = ny;
        result = MOVE_OK;
    } 

    else if (is_stop(target))
    {
        return MOVE_NONE; /* Blocked, do not save history */
    }

    else if (rules_flags_for(target.type) & PROP_WIN)
    {
        cells[ny][nx] = player;
        cells[player_y][player_x] = make(ENT_EMPTY, 0);
        player_x = nx; player_y = ny;
        result = MOVE_WIN;
    }

    else if (rules_flags_for(target.type) & PROP_KILL)
    {
        cells[ny][nx] = player;
        cells[player_y][player_x] = make(ENT_EMPTY, 0);
        player_x = nx; player_y = ny;
        result = MOVE_KILL;
    }

    else if (is_pushable(target))
    {
        if (try_push(nx, ny, dx, dy))
        {
            cells[ny][nx] = player;
            cells[player_y][player_x] = make(ENT_EMPTY, 0);
            player_x = nx; player_y = ny;
            result = MOVE_OK;
        }
    }

    /* If the move succeeds, save the temporary state to history */
    if (result != MOVE_NONE)
    {
        memcpy(history[hist_top].cells, temp.cells, sizeof(cells));
        history[hist_top].player_x = temp.player_x;
        history[hist_top].player_y = temp.player_y;
        
        hist_top = (hist_top + 1) % MAX_UNDO;
        if (hist_count < MAX_UNDO) hist_count++;
    }

    return result;
}

/* --- Render --- */
static u32 color_for(EntityType t)
{
    switch (t)
    {
        case ENT_BABA: return COL_PLAYER;
        case ENT_WALL: return COL_WALL;
        case ENT_ROCK: return RGB(180, 180, 190);
        case ENT_FLAG: return RGB(255, 220, 100);
        case ENT_LAVA: return RGB(255, 100, 50);
        default:       return 0;
    }
}

static u32 text_color_for(EntityType t)
{
    switch (t)
    {
        case ENT_BABA:      return RGB(80, 230, 150);
        case ENT_WALL:      return RGB(180, 190, 210);
        case ENT_ROCK:      return RGB(200, 200, 210);
        case ENT_FLAG:      return RGB(250, 220, 110);
        case ENT_LAVA:      return RGB(255, 120, 80);
        case ENT_IS:        return RGB(240, 240, 240);
        case ENT_PROP_YOU:  return RGB(60, 240, 160);
        case ENT_PROP_STOP: return RGB(240, 90, 90);
        case ENT_PROP_PUSH: return RGB(240, 170, 70);
        case ENT_PROP_WIN:  return RGB(250, 230, 110);
        case ENT_PROP_KILL: return RGB(220, 80, 120);
        default:            return RGB(200, 200, 200);
    }
}

void grid_draw(void)
{
    for (int y = 0; y < GRID_H; y++)
    {
        for (int x = 0; x < GRID_W; x++)
        {
            float px = GRID_OFF_X + x * CELL_SIZE;
            float py = GRID_OFF_Y + y * CELL_SIZE;

            /* Checkerboard background */
            u32 bg = ((x + y) & 1) ? COL_CELL_A : COL_CELL_B;
            gfx_rect(px, py, CELL_SIZE - 1, CELL_SIZE - 1, bg);

            Entity e = cells[y][x];
            if (e.type == ENT_EMPTY) continue;

            if (e.is_text)
            {
                /* --- TEXT TILE --- */
                u32 c = text_color_for(e.type);
                
                /* Outer border (rule color) */
                gfx_rect(px + 2, py + 2, CELL_SIZE - 5, CELL_SIZE - 5, c);
                /* Dark inner background */
                gfx_rect(px + 4, py + 4, CELL_SIZE - 9, CELL_SIZE - 9, RGB(20, 24, 32));

                /* Centered text in white */
                const char *word = entity_label(e.type);
                int scale = 2;
                int tw = gfx_text_width(word, scale);
                int th = 5 * scale;
                float tx = px + (CELL_SIZE - tw) * 0.5f;
                float ty = py + (CELL_SIZE - th) * 0.5f;
                gfx_text(tx, ty, word, COL_WHITE, scale);

            }
            
            else
            {
                /* --- WORLD OBJECTS --- */
                u32 c = color_for(e.type);
                
                if (e.type == ENT_WALL)
                {
                    /* Wall with brick effect */
                    gfx_rect(px, py, CELL_SIZE - 1, CELL_SIZE - 1, COL_OUTLINE);
                    gfx_rect(px + 1, py + 1, CELL_SIZE - 3, CELL_SIZE - 3, c);
                    /* Intersecting horizontal and vertical lines */
                    gfx_rect(px + 1, py + CELL_SIZE/2 - 1, CELL_SIZE - 3, 2, COL_OUTLINE);
                    gfx_rect(px + CELL_SIZE/2 - 1, py + 1, 2, CELL_SIZE/2 - 1, COL_OUTLINE);
                    gfx_rect(px + CELL_SIZE/4 - 1, py + CELL_SIZE/2, 2, CELL_SIZE/2 - 1, COL_OUTLINE);
                    gfx_rect(px + 3*CELL_SIZE/4 - 1, py + CELL_SIZE/2, 2, CELL_SIZE/2 - 1, COL_OUTLINE);
                }
                
                else if (e.type == ENT_BABA)
                {
                    /* Baba: body + eyes */
                    gfx_rect(px + 4, py + 6, CELL_SIZE - 9, CELL_SIZE - 11, COL_OUTLINE);
                    gfx_rect(px + 5, py + 7, CELL_SIZE - 11, CELL_SIZE - 13, c);
                    /* Eyes (white with a black pupil) */
                    gfx_rect(px + 10, py + 12, 6, 8, COL_WHITE);
                    gfx_rect(px + 24, py + 12, 6, 8, COL_WHITE);
                    gfx_rect(px + 12, py + 14, 3, 4, COL_OUTLINE);
                    gfx_rect(px + 25, py + 14, 3, 4, COL_OUTLINE);
                }
                
                else if (e.type == ENT_ROCK)
                {
                    /* Rock: dark base and highlight */
                    gfx_rect(px + 6, py + 6, CELL_SIZE - 13, CELL_SIZE - 13, COL_OUTLINE);
                    gfx_rect(px + 7, py + 7, CELL_SIZE - 15, CELL_SIZE - 15, c);
                    gfx_rect(px + 9, py + 9, CELL_SIZE - 19, CELL_SIZE - 19, RGB(200, 200, 210)); /* Highlight */
                    /* Shadow at the bottom right */
                    gfx_rect(px + 7, py + CELL_SIZE - 12, CELL_SIZE - 15, 4, RGB(120, 120, 130));
                }
                
                else if (e.type == ENT_FLAG)
                {
                    /* Flag: pole and triangle */
                    gfx_rect(px + 8, py + 6, 3, CELL_SIZE - 12, COL_OUTLINE); /* Pole */
                    /* Triangle simulated with rectangles */
                    gfx_rect(px + 11, py + 8, 16, 16, c);
                    gfx_rect(px + 11, py + 10, 13, 12, c);
                    gfx_rect(px + 11, py + 13, 10, 6, c);
                    gfx_rect(px + 11, py + 15, 7, 2, c);
                }
                
                else if (e.type == ENT_LAVA)
                {
                    /* Lava with bubbles */
                    gfx_rect(px + 2, py + 2, CELL_SIZE - 5, CELL_SIZE - 5, c);
                    gfx_rect(px + 8, py + 8, 8, 8, RGB(255, 200, 50));
                    gfx_rect(px + 20, py + 20, 10, 10, RGB(255, 200, 50));
                }
            }
        }
    }
}