#ifndef FEEDER_H
#define FEEDER_H

#include "bsp.h"
#include <stdbool.h>

void Feeder_init(void);
void Feeder_update(u32 now);
bool Feeder_requestFeed(void);
const char *Feeder_getStateString(void);
bool Feeder_setTargetWeight(u16 grams);
u16 Feeder_getTargetWeight(void);

#endif