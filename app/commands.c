#include "commands.h"
#include "bsp.h"
#include "ds3231.h"
#include "uart.h"
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

static char rxBuffer[16] = {0};
static u8 rxIndex = 0;
static bool rxDiscarding = false;

static bool parseTimeCommand(const char *command, DS3231_Time *time)
{
    if (command == NULL || time == NULL)
    {
        return false;
    }
    if(strlen(command) != 13U)
    {
        return false;
    }
    if (command[0] != 'T' ||
        command[1] != 'I' ||
        command[2] != 'M' ||
        command[3] != 'E' ||
        command[4] != ':' ||
        command[7] != ':' ||
        command[10] != ':')
    {
        return false;
    }
    const u8 digitPositions[] = {5U, 6U, 8U, 9U, 11U, 12U};

    for (u8 i = 0; i < 6U; i++)
    {
        char c = command[digitPositions[i]];

        if (c < '0' || c > '9')
        {
            return false;
        }
    }
    u8 hours = ((command[5] - '0') * 10U) + (command[6] - '0');
    u8 minutes = ((command[8] - '0') * 10U) + (command[9] - '0');
    u8 seconds = ((command[11] - '0') * 10U) + (command[12] - '0');
    if (hours > 23U || minutes > 59U || seconds > 59U)
    {
        return false;
    }
    time->hours = hours;
    time->minutes = minutes;
    time->seconds = seconds;

    return true;
}   

void Commands_update(void)
{
    char received;
    UART_RxStatus rxStatus = UART_readChar(&received);
    if (rxStatus == UART_RX_ERROR)
    {
        rxDiscarding = true;
        rxIndex = 0;
        UART_sendStr("UART: Receive error\r\n");
    }
    else if (rxStatus == UART_RX_OK)
    {
        if (received == '\n')
        {
            if (!rxDiscarding && rxIndex > 0U)
            {
                rxBuffer[rxIndex] = '\0';

                DS3231_Time newTime;

                if (parseTimeCommand(rxBuffer, &newTime))
                {
                    if (DS3231_setTime(&newTime))
                    {
                        UART_sendStr("RTC: Time synchronized\r\n");
                    }
                    else
                    {
                        UART_sendStr("RTC: I2C write failed\r\n");
                    }
                }
                else
                {
                    UART_sendStr("UART: Invalid time command\r\n");
                }
            }
            rxIndex = 0;
            rxDiscarding = false;
        }
        else if (received == '\r')
        {
            //ignore
        }
        else if (!rxDiscarding)
        {
            if (rxIndex < sizeof(rxBuffer) - 1U)
            {
                rxBuffer[rxIndex++] = received;
            }
            else
            {
                rxDiscarding = true;
                UART_sendStr("UART: Command too long\r\n");
            }
        }
    }
}