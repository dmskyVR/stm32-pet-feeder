#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "bsp.h"
#include <stdbool.h>

void Scheduler_init(void);
void Scheduler_update(u32 now);
bool Scheduler_setFeedTime(u8 hours, u8 minutes);
bool Scheduler_getFeedTime(u8 *hour, u8 *minute);

#endif