#include "grid.h"
#include "gfx.h"
#include "font.h"
#include "rules.h"

static Entity cells[GRID_H][GRID_W];
static int player_x, player_y;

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

/* --- Movement engine --- */

/* Can the entity be pushed? */
static int is_pushable(Entity e)
{
    if (e.type == ENT_EMPTY) return 0;
    /* Text tiles are always pushable unless a rule says otherwise */
    if (e.is_text) return 1;
    return (rules_flags_for(e.type) & PROP_PUSH) != 0;
}

/* Does the entity block movement? */
static int is_stop(Entity e)
{
    if (e.type == ENT_EMPTY) return 0;
    return (rules_flags_for(e.type) & PROP_STOP) != 0;
}

/* Tries to push an entity at (x,y) toward (dx,dy) */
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

    /* If the current player does not have PROP_YOU, it cannot move */
    if (!(rules_flags_for(player.type) & PROP_YOU))
    {
        return MOVE_NONE;
    }

    int nx = player_x + dx;
    int ny = player_y + dy;
    Entity target = grid_get(nx, ny);

    /* Empty cell: move directly */
    if (target.type == ENT_EMPTY)
    {
        cells[ny][nx] = player;
        cells[player_y][player_x] = make(ENT_EMPTY, 0);
        player_x = nx; player_y = ny;
        return MOVE_OK;
    }

    /* Blocked */
    if (is_stop(target)) return MOVE_NONE;

    /* Victory / Death (stepping onto it) */
    if (rules_flags_for(target.type) & PROP_WIN)
    {
        cells[ny][nx] = player;
        cells[player_y][player_x] = make(ENT_EMPTY, 0);
        player_x = nx; player_y = ny;
        return MOVE_WIN;
    }

    if (rules_flags_for(target.type) & PROP_KILL)
    {
        cells[ny][nx] = player;
        cells[player_y][player_x] = make(ENT_EMPTY, 0);
        player_x = nx; player_y = ny;
        return MOVE_KILL;
    }

    /* Push */
    if (is_pushable(target))
    {
        if (try_push(nx, ny, dx, dy))
        {
            cells[ny][nx] = player;
            cells[player_y][player_x] = make(ENT_EMPTY, 0);
            player_x = nx; player_y = ny;
            return MOVE_OK;
        }
    }

    return MOVE_NONE;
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
        case ENT_HAS:       return RGB(240, 240, 240);
        case ENT_PROP_YOU:  return RGB(60, 240, 160);
        case ENT_PROP_STOP: return RGB(240, 90, 90);
        case ENT_PROP_PUSH: return RGB(240, 170, 70);
        case ENT_PROP_WIN:  return RGB(250, 230, 110);
        case ENT_PROP_KILL: return RGB(220, 80, 120);
        case ENT_PROP_SINK: return RGB(100, 160, 230);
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

            u32 bg = ((x + y) & 1) ? COL_CELL_A : COL_CELL_B;
            gfx_rect(px, py, CELL_SIZE - 1, CELL_SIZE - 1, bg);

            Entity e = cells[y][x];
            if (e.type == ENT_EMPTY) continue;

            if (e.is_text)
            {
                u32 c = text_color_for(e.type);
                gfx_rect(px + 1, py + 1, CELL_SIZE - 3, CELL_SIZE - 3, RGB(40, 46, 58));
                gfx_rect(px + 2, py + 2, CELL_SIZE - 5, CELL_SIZE - 5, c);

                const char *word = entity_label(e.type);
                int scale = 2;
                int tw = gfx_text_width(word, scale);
                int th = 5 * scale;
                float tx = px + (CELL_SIZE - tw) * 0.5f;
                float ty = py + (CELL_SIZE - th) * 0.5f;
                gfx_text(tx, ty, word, RGB(20, 24, 32), scale);
            }
            else
            {
                u32 c = color_for(e.type);
                if (e.type == ENT_WALL)
                {
                    gfx_rect(px + 2, py + 2, CELL_SIZE - 5, CELL_SIZE - 5, c);
                }
                
                else if (e.type == ENT_BABA)
                {
                    gfx_rect(px + 6, py + 6, CELL_SIZE - 13, CELL_SIZE - 13, c);
                }
                
                else if (c != 0)
                {
                    gfx_rect(px + 4, py + 4, CELL_SIZE - 9, CELL_SIZE - 9, c);
                }
            }
        }
    }
}