#include <stdio.h>
#include <stdint.h>
#include "rules.h"
#include "grid.h"
#include "circuits.h"

static uint16_t   type_flags[ENT_TYPE_COUNT];
static uint16_t   not_flags[ENT_TYPE_COUNT];
static EntityType has_type[ENT_TYPE_COUNT];

static uint16_t prop_flag_for(EntityType t)
{
    switch (t) {
        case ENT_PROP_YOU:  return PROP_YOU;
        case ENT_PROP_STOP: return PROP_STOP;
        case ENT_PROP_PUSH: return PROP_PUSH;
        case ENT_PROP_WIN:  return PROP_WIN;
        case ENT_PROP_KILL: return PROP_KILL;
        case ENT_PROP_SINK: return PROP_SINK;
        default:            return 0;
    }
}

static EntityType subject_type_for(EntityType t)
{
    switch (t) {
        case ENT_BABA: return ENT_BABA;
        case ENT_WALL: return ENT_WALL;
        case ENT_ROCK: return ENT_ROCK;
        case ENT_FLAG: return ENT_FLAG;
        case ENT_LAVA: return ENT_LAVA;
        default:       return ENT_EMPTY;
    }
}

/* Resolver la variable X mirando el pedestal PTR */
static EntityType resolve_var_x(void)
{
    int px, py;
    if (!circuits_find_ptr(&px, &py)) return ENT_EMPTY;
    Entity e = grid_get(px, py);
    if (e.type == ENT_EMPTY || e.is_text) return ENT_EMPTY;
    return e.type;
}

/* Resuelve un sujeto de texto, contemplando X */
static EntityType resolve_subject(EntityType t)
{
    if (t == ENT_VAR_X) return resolve_var_x();
    return subject_type_for(t);
}

#define MAX_SWAPS 8
static EntityType swap_a[MAX_SWAPS];
static EntityType swap_b[MAX_SWAPS];
static int        swap_count = 0;

static void record_swap(EntityType a, EntityType b)
{
    if (a == b || a == ENT_EMPTY || b == ENT_EMPTY) return;
    if (swap_count >= MAX_SWAPS) return;
    swap_a[swap_count] = a;
    swap_b[swap_count] = b;
    swap_count++;
}

static void scan_line(int x0, int y0, int dx, int dy)
{
    int len = (dx != 0) ? GRID_W : GRID_H;

    for (int i = 0; i + 2 < len; i++) {
        int x1 = x0 + i * dx,       y1 = y0 + i * dy;
        int x2 = x0 + (i+1) * dx,   y2 = y0 + (i+1) * dy;
        int x3 = x0 + (i+2) * dx,   y3 = y0 + (i+2) * dy;

        if (x1 < 0 || x1 >= GRID_W || y1 < 0 || y1 >= GRID_H) continue;
        if (x3 < 0 || x3 >= GRID_W || y3 < 0 || y3 >= GRID_H) continue;

        EntityType a = grid_get_type_if_text(x1, y1);
        EntityType b = grid_get_type_if_text(x2, y2);
        EntityType c = grid_get_type_if_text(x3, y3);

        if (b == ENT_IS) {
            if (!circuits_has_power(x2, y2)) continue;

            EntityType subj = resolve_subject(a);
            uint16_t   prop = prop_flag_for(c);

            if (subj != ENT_EMPTY && prop != 0) {
                type_flags[subj] |= prop;
            } else {
                EntityType target_type = resolve_subject(c);
                if (subj != ENT_EMPTY && target_type != ENT_EMPTY && subj != target_type) {
                    grid_transform_type(subj, target_type);
                }
            }
        }

        else if (b == ENT_NOT) {
            if (!circuits_has_power(x2, y2)) continue;

            EntityType subj = resolve_subject(a);
            uint16_t   prop = prop_flag_for(c);

            if (subj != ENT_EMPTY && prop != 0)
                not_flags[subj] |= prop;
        }
        else if (b == ENT_SWAP) {
            if (!circuits_has_power(x2, y2)) continue;

            EntityType sa = resolve_subject(a);
            EntityType sb = resolve_subject(c);

            if (sa != ENT_EMPTY && sb != ENT_EMPTY)
                record_swap(sa, sb);
        }
        else if (b == ENT_HAS) {
            if (!circuits_has_power(x2, y2)) continue;

            EntityType sa = resolve_subject(a);
            EntityType sb = resolve_subject(c);

            if (sa != ENT_EMPTY && sb != ENT_EMPTY)
                has_type[sa] = sb;
        }
    }
}

void rules_scan(void)
{
    for (int i = 0; i < ENT_TYPE_COUNT; i++) {
        type_flags[i] = 0;
        not_flags[i]  = 0;
        has_type[i]   = ENT_EMPTY;
    }
    swap_count = 0;

    for (int y = 0; y < GRID_H; y++) scan_line(0, y, 1, 0);
    for (int x = 0; x < GRID_W; x++) scan_line(x, 0, 0, 1);

    /* Aplicar negaciones NOT por encima de las reglas positivas */
    for (int i = 0; i < ENT_TYPE_COUNT; i++)
        type_flags[i] &= ~not_flags[i];

    for (int i = 0; i < swap_count; i++)
        grid_swap_types(swap_a[i], swap_b[i]);
}

uint16_t rules_flags_for(EntityType type)
{
    if (type < 0 || type >= ENT_TYPE_COUNT) return 0;
    return type_flags[type];
}

EntityType rules_has_for(EntityType type)
{
    if (type < 0 || type >= ENT_TYPE_COUNT) return ENT_EMPTY;
    return has_type[type];
}

void rules_debug_print(void)
{
    for (int i = 1; i < ENT_TYPE_COUNT; i++)
        if (type_flags[i] || has_type[i] != ENT_EMPTY)
            printf("rule: type=%d flags=0x%x has=%d\n", i, type_flags[i], has_type[i]);
}
