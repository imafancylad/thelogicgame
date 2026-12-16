#ifndef RULES_H_
#define RULES_H_

#include <stdint.h>
#include "entity.h"

void       rules_scan(void);
uint16_t   rules_flags_for(EntityType type);
EntityType rules_has_for(EntityType type);
void       rules_debug_print(void);

#endif