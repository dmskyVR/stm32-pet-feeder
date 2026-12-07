#ifndef DS3231_H
#define DS3231_H

#include "bsp.h"
#include <stdbool.h>

#define DS3231_ADDRESS 0x68U
#define DS3231_SECONDS_REGISTER 0x00U
#define DS3231_MINUTES_REGISTER 0x01U
#define DS3231_HOURS_REGISTER   0x02U

typedef struct
{
    u8 hours;
    u8 minutes;
    u8 seconds;
} DS3231_Time;

bool DS3231_setTime(const DS3231_Time *time);
bool DS3231_readTime(DS3231_Time *time);

#endif