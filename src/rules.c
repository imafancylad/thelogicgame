#include <debug.h>
#include "rules.h"
#include "grid.h"

static u16 type_flags[ENT_TYPE_COUNT];

/* Which property flag corresponds to each text tile */
static u16 prop_flag_for(EntityType t)
{
    switch (t)
    {
        case ENT_PROP_YOU:  return PROP_YOU;
        case ENT_PROP_STOP: return PROP_STOP;
        case ENT_PROP_PUSH: return PROP_PUSH;
        case ENT_PROP_WIN:  return PROP_WIN;
        case ENT_PROP_KILL: return PROP_KILL;
        case ENT_PROP_SINK: return PROP_SINK;
        default:            return 0;
    }
}

/* Which world entity corresponds to each subject text tile */
static EntityType subject_type_for(EntityType t)
{
    switch (t)
    {
        case ENT_BABA: return ENT_BABA;
        case ENT_WALL: return ENT_WALL;
        case ENT_ROCK: return ENT_ROCK;
        case ENT_FLAG: return ENT_FLAG;
        case ENT_LAVA: return ENT_LAVA;
        default:       return ENT_EMPTY;
    }
}

/* Scans a line (horizontal or vertical) from (x0,y0) in direction (dx,dy).
   Only considers cells that are text tiles (is_text=1). */
static void scan_line(int x0, int y0, int dx, int dy)
{
    int len = (dx != 0) ? GRID_W : GRID_H;

    for (int i = 0; i + 2 < len; i++)
    {
        int x1 = x0 + i * dx,       y1 = y0 + i * dy;
        int x2 = x0 + (i+1) * dx,   y2 = y0 + (i+1) * dy;
        int x3 = x0 + (i+2) * dx,   y3 = y0 + (i+2) * dy;

        if (x1 < 0 || x1 >= GRID_W || y1 < 0 || y1 >= GRID_H) continue;
        if (x3 < 0 || x3 >= GRID_W || y3 < 0 || y3 >= GRID_H) continue;

        EntityType a = grid_get_type_if_text(x1, y1);
        EntityType b = grid_get_type_if_text(x2, y2);
        EntityType c = grid_get_type_if_text(x3, y3);

        if (b == ENT_IS)
        {
            EntityType subj = subject_type_for(a);
            u16        prop = prop_flag_for(c);

            if (subj != ENT_EMPTY && prop != 0)
            {
                type_flags[subj] |= prop;
                /* TODO Phase 3: add current-state check here */
            }
        }
    }
}

void rules_scan(void)
{
    for (int i = 0; i < ENT_TYPE_COUNT; i++) type_flags[i] = 0;

    for (int y = 0; y < GRID_H; y++)  scan_line(0, y, 1, 0);
    for (int x = 0; x < GRID_W; x++)  scan_line(x, 0, 0, 1);
}

u16 rules_flags_for(EntityType type)
{
    if (type < 0 || type >= ENT_TYPE_COUNT) return 0;
    return type_flags[type];
}

void rules_debug_print(void)
{
    for (int i = 1; i < ENT_TYPE_COUNT; i++) {
        if (type_flags[i])
            scr_printf("rule: type=%d flags=0x%x\n", i, type_flags[i]);
    }
}