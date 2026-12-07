#ifndef FEEDER_H
#define FEEDER_H

#include "bsp.h"
#include <stdbool.h>

void Feeder_init(void);
void Feeder_update(u32 now);
bool Feeder_requestFeed(void);

#endif