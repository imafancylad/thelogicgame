#ifndef ENTITY_H_
#define ENTITY_H_

#include <stdint.h>

typedef enum {
    ENT_EMPTY = 0,
    ENT_BABA, ENT_WALL, ENT_ROCK, ENT_FLAG, ENT_LAVA,
    ENT_IS, ENT_HAS,
    ENT_PROP_YOU, ENT_PROP_STOP, ENT_PROP_PUSH, ENT_PROP_WIN,
    ENT_PROP_KILL, ENT_PROP_SINK,
    ENT_INSULATOR,  /* NEW: bloque que corta cables */
    ENT_NOT,        /* NEW: ficha que invierte la corriente */
    ENT_TYPE_COUNT
} EntityType;

#define PROP_YOU   (1u << 0)
#define PROP_STOP  (1u << 1)
#define PROP_PUSH  (1u << 2)
#define PROP_WIN   (1u << 3)
#define PROP_KILL  (1u << 4)
#define PROP_SINK  (1u << 5)

typedef struct {
    EntityType type;
    uint16_t   flags;
    uint8_t    is_text;
} Entity;

int entity_is_subject(EntityType t);
int entity_is_property(EntityType t);
int entity_is_text_tile(EntityType t);
const char *entity_label(EntityType t);

#endif