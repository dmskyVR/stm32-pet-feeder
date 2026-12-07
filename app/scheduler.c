#include "scheduler.h"
#include "ds3231.h"
#include "uart.h"

static DS3231_Time currentTime;
static u32 lastRTCRead;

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
        }
        else
        {
            UART_sendStr("RTC: Read failed\r\n");
        }
    }
}