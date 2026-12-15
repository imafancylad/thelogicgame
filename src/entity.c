#include "entity.h"

int entity_is_subject(EntityType t)
{
    switch (t) {
        case ENT_BABA:
        case ENT_WALL:
        case ENT_ROCK:
        case ENT_FLAG:
        case ENT_LAVA:
            return 1;
        default:
            return 0;
    }
}

int entity_is_property(EntityType t)
{
    switch (t) {
        case ENT_PROP_YOU:
        case ENT_PROP_STOP:
        case ENT_PROP_PUSH:
        case ENT_PROP_WIN:
        case ENT_PROP_KILL:
        case ENT_PROP_SINK:
            return 1;
        default:
            return 0;
    }
}

int entity_is_text_tile(EntityType t)
{
    if (t == ENT_IS || t == ENT_HAS || t == ENT_SWAP || t == ENT_VAR_X) return 1;
    if (entity_is_subject(t))  return 1;
    if (entity_is_property(t)) return 1;
    return 0;
}

const char *entity_label(EntityType t)
{
    switch (t)
    {
        case ENT_BABA:      return "BABA";
        case ENT_WALL:      return "WALL";
        case ENT_ROCK:      return "ROCK";
        case ENT_FLAG:      return "FLAG";
        case ENT_LAVA:      return "LAVA";
        case ENT_IS:        return "IS";
        case ENT_HAS:       return "HAS";
        case ENT_PROP_YOU:  return "YOU";
        case ENT_PROP_STOP: return "STOP";
        case ENT_PROP_PUSH: return "PUSH";
        case ENT_PROP_WIN:  return "WIN";
        case ENT_PROP_KILL: return "KILL";
        case ENT_PROP_SINK: return "SINK";
        case ENT_SWAP:      return "SWAP";
        case ENT_INSULATOR: return "INSUL";
        case ENT_NOT:       return "NOT";
        case ENT_VAR_X:     return "X";
        default:            return "";
    }
}