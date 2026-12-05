#ifndef RULES_H_
#define RULES_H_

#include "entity.h"

void rules_scan(void);
u16  rules_flags_for(EntityType type);
void rules_debug_print(void);

#endif