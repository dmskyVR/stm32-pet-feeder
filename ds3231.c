#include "ds3231.h"
#include "i2c.h"
#include <stddef.h>

bool DS3231_readTime(DS3231_Time *time)
{
    if (time == NULL)
    {
        return false;
    }
    u8 rawTime[3] = {0};
    if (!I2C_readRegisters(DS3231_ADDRESS,
                           DS3231_SECONDS_REGISTER,
                           rawTime,
                           3U))
    {
        return false;
    }
    u8 secondsBCD = rawTime[0] & 0x7FU;
    u8 minutesBCD = rawTime[1] & 0x7FU;
    u8 seconds = ((secondsBCD >> 4) * 10U) + (secondsBCD & 0x0FU);
    u8 minutes = ((minutesBCD >> 4) * 10U) + (minutesBCD & 0x0FU);
    if ((secondsBCD & 0x0FU) > 9U ||
        (minutesBCD & 0x0FU) > 9U ||
        seconds > 59U ||
        minutes > 59U)
    {
        return false;
    }
    u8 rawHours = rawTime[2];
    u8 hours = 0;
    if (rawHours & (1U << 6))
    {
        bool isPM = (rawHours & (1U << 5)) != 0U;
        u8 hourBCD = rawHours & 0x1FU;
        hours = ((hourBCD >> 4) * 10U) + (hourBCD & 0x0FU);
        if ((hourBCD & 0x0FU) > 9U ||
            hours < 1U ||
            hours > 12U)
        {
            return false;
        }
        hours %= 12U;
        if (isPM)
        {
            hours += 12U;
        }
    }
    else
    {
        u8 hourBCD = rawHours & 0x3FU;
        hours = ((hourBCD >> 4) * 10U) + (hourBCD & 0x0FU);
        if ((hourBCD & 0x0FU) > 9U ||
            hours > 23U)
        {
            return false;
        }
    }
    time->hours = hours;
    time->minutes = minutes;
    time->seconds = seconds;
    return true;
}

bool DS3231_setTime(const DS3231_Time *time)
{
    if (time == NULL)
    {
        return false;
    }
    if (time->hours > 23U ||
        time->minutes > 59U ||
        time->seconds > 59U)
    {
        return false;
    }
    u8 rawTime[3];
    rawTime[0] = ((time->seconds / 10U) << 4) | (time->seconds % 10U);
    rawTime[1] = ((time->minutes / 10U) << 4) | (time->minutes % 10U);
    rawTime[2] = ((time->hours / 10U) << 4)   | (time->hours % 10U);
    return I2C_writeRegisters(DS3231_ADDRESS,
                          DS3231_SECONDS_REGISTER,
                          rawTime,
                          3U);
}