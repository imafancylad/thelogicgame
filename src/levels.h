#ifndef LEVELS_H_
#define LEVELS_H_

#include <stdint.h>

int          levels_count(void);
const char  *levels_name(int idx);
int          levels_current(void);

int          levels_load(int idx);
int          levels_load_current(void);
int          levels_next(void);
void         levels_set_current(int idx);

#endif