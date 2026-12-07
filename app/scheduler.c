#include "scheduler.h"
#include "ds3231.h"
#include "uart.h"
#include "feeder.h"

#include <stddef.h>

static u8 feedHour = 9U;
static u8 feedMinute = 33U;
static DS3231_Time currentTime;
static u32 lastRTCRead;
static bool scheduledFeedDone = false;
static u8 lastFeedHour;
static u8 lastFeedMinute;

void Scheduler_init(void)
{
    lastRTCRead = BSP_getTicks();
}

void Scheduler_update(u32 now)
{
    if ((u32)(now - lastRTCRead) >= 1000U)
    {
        lastRTCRead = now;
        if (DS3231_readTime(&currentTime))
        {
            UART_sendStr("RTC: ");
            UART_sendTwoDigits(currentTime.hours);
            UART_sendChar(':');
            UART_sendTwoDigits(currentTime.minutes);
            UART_sendChar(':');
            UART_sendTwoDigits(currentTime.seconds);
            UART_sendStr("\r\n");
            if(scheduledFeedDone && (currentTime.hours != lastFeedHour || currentTime.minutes != lastFeedMinute))
            {
                scheduledFeedDone = false;
            }
            if(currentTime.hours == feedHour && currentTime.minutes == feedMinute)
            {
                if(!scheduledFeedDone)
                {
                    if(Feeder_requestFeed())
                    {
                        scheduledFeedDone = true;
                        lastFeedHour = currentTime.hours;
                        lastFeedMinute = currentTime.minutes;
                        UART_sendStr("Scheduler: Scheduled feeding triggered\r\n");
                    }
                }
            }
        }
        else
        {
            UART_sendStr("RTC: Read failed\r\n");
        }
    }
}
bool Scheduler_setFeedTime(u8 hour, u8 minute)
{
    if(hour > 23U || minute > 59U)
    {
        return false;
    }

    feedHour = hour;
    feedMinute = minute;
    return true;
}

bool Scheduler_getFeedTime(u8 *hour, u8 *minute)
{
    if(hour == NULL || minute == NULL)
    {
        return false;
    }
    *hour = feedHour;
    *minute = feedMinute;
    return true;
}