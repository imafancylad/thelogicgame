#ifndef ENTITY_H_
#define ENTITY_H_

#include <tamtypes.h>

/* --- Entity types --- */
typedef enum {
    ENT_EMPTY = 0,

    /* Subjects (world objects) */
    ENT_BABA,
    ENT_WALL,
    ENT_ROCK,
    ENT_FLAG,
    ENT_LAVA,

    /* Verbs */
    ENT_IS,
    ENT_HAS,

    /* Properties (text tiles) */
    ENT_PROP_YOU,
    ENT_PROP_STOP,
    ENT_PROP_PUSH,
    ENT_PROP_WIN,
    ENT_PROP_KILL,
    ENT_PROP_SINK,

    ENT_TYPE_COUNT
} EntityType;

/* --- Active property bitflags for a turn --- */
#define PROP_YOU   (1u << 0)
#define PROP_STOP  (1u << 1)
#define PROP_PUSH  (1u << 2)
#define PROP_WIN   (1u << 3)
#define PROP_KILL  (1u << 4)
#define PROP_SINK  (1u << 5)

/* --- A grid cell --- */
typedef struct {
    EntityType type;      /* ENT_EMPTY if empty */
    u16        flags;     /* Runtime bitflags (YOU, STOP...) - Phase 2.5 */
    u8         is_text;   /* 1 = movable text tile, 0 = world object */
} Entity;

/* Helpers */
int entity_is_subject(EntityType t);
int entity_is_property(EntityType t);
int entity_is_text_tile(EntityType t);

const char *entity_label(EntityType t);

#endif