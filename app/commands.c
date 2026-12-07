#include "commands.h"
#include "bsp.h"
#include "ds3231.h"
#include "uart.h"
#include "scheduler.h"
#include "feeder.h"

#include <stdbool.h>
#include <stddef.h>
#include <string.h>

static char rxBuffer[16] = {0};
static u8 rxIndex = 0;
static bool rxDiscarding = false;

static void printHelp(void)
{
    UART_sendStr("=== Pet Feeder Commands ===\r\n");
    UART_sendStr("\r\n");
    UART_sendStr("TIME:HH:MM:SS  - Set RTC time\r\n");
    UART_sendStr("SCHEDULE:HH:MM - Set daily feeding time\r\n");
    UART_sendStr("FEED           - Request manual feeding\r\n");
    UART_sendStr("HELP           - Display available commands\r\n");
    UART_sendStr("STATUS         - Display current status\r\n");
    UART_sendStr("WEIGHT:<grams> - Set target weight (5-100 g)\r\n");
}

static void printStatus(void)
{
    u8 hour;
    u8 minute;
    u16 weight;

    UART_sendStr("=== Pet Feeder Status ===\r\n");
    UART_sendStr("\r\n");
    if(Scheduler_getFeedTime(&hour, &minute))
    {
        UART_sendStr("Feeding time: ");
        UART_sendTwoDigits(hour);
        UART_sendStr(":");
        UART_sendTwoDigits(minute);
        UART_sendStr("\r\n");
    }
    else
    {
        UART_sendStr("Feeding time unavailable\r\n");
    }
    UART_sendStr("Feeder state: ");
    UART_sendStr(Feeder_getStateString());
    UART_sendStr("\r\n");
    weight = Feeder_getTargetWeight();
    UART_sendStr("Target weight: ");
    UART_sendi32(weight);
    UART_sendStr(" g\r\n");
}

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

static bool parseScheduleCommand(const char *command, u8 *hour, u8 *minute)
{
    if (command == NULL || hour == NULL || minute == NULL)
    {
        return false;
    }
    if(strlen(command) != 14U)
    {
        return false;
    }
    if (command[0] != 'S' ||
        command[1] != 'C' ||
        command[2] != 'H' ||
        command[3] != 'E' ||
        command[4] != 'D' ||
        command[5] != 'U' ||
        command[6] != 'L' || 
        command[7] != 'E' ||
        command[8] != ':' || 
        command[11] != ':')
    {
        return false;
    }
    const u8 digitPositions[] = {9U, 10U, 12U, 13U};

    for (u8 i = 0; i < 4U; i++)
    {
        char c = command[digitPositions[i]];

        if (c < '0' || c > '9')
        {
            return false;
        }
    }
    u8 hours = ((command[9] - '0') * 10U) + (command[10] - '0');
    u8 minutes = ((command[12] - '0') * 10U) + (command[13] - '0');
    *hour = hours;
    *minute = minutes;
    return true;
}

static bool parseFeedCommand(const char *command)
{
    if(command == NULL)
    {
        return false;
    }
    if(strlen(command) != 4)
    {
        return false;
    }
    if (command[0] != 'F' ||
        command[1] != 'E' ||
        command[2] != 'E' ||
        command[3] != 'D')
    {
        return false;
    }
    return true;
}
static bool parseHelpCommand(const char *command)
{
    if(command == NULL)
    {
        return false;
    }
    if(strlen(command) != 4)
    {
        return false;
    }
    if (command[0] != 'H' ||
        command[1] != 'E' ||
        command[2] != 'L' ||
        command[3] != 'P')
    {
        return false;
    }
    return true;
}

static bool parseStatusCommand(const char *command)
{
    if(command == NULL)
    {
        return false;
    }
    if(strlen(command) != 6)
    {
        return false;
    }
    if (command[0] != 'S' ||
        command[1] != 'T' ||
        command[2] != 'A' ||
        command[3] != 'T' ||
        command[4] != 'U' ||
        command[5] != 'S')
    {
        return false;
    }
    return true;
}

static bool parseWeightCommand(const char *command, u16 *grams)
{
    if(command == NULL || grams == NULL)
    {
        return false;
    }
    size_t len = strlen(command);
    if(len < 8U || len > 10U)
    {
        return false;
    }
    if (command[0] != 'W' ||
        command[1] != 'E' ||
        command[2] != 'I' ||
        command[3] != 'G' || 
        command[4] != 'H' ||
        command[5] != 'T' ||
        command[6] != ':')
    {
        return false;
    }
    u16 parsedWeight = 0;
    u8 i = 7;
    while(command[i] != '\0')
    {
        if(command[i] < '0' || command[i] > '9')
        {
            return false;
        }
        parsedWeight = (parsedWeight * 10) + (command[i] - '0');
        ++i;
    }
    *grams = parsedWeight;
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
                u8 hour;
                u8 minute;
                u16 grams;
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
                else if(parseScheduleCommand(rxBuffer, &hour, &minute))
                {
                    if(Scheduler_setFeedTime(hour, minute))
                    {
                        UART_sendStr("SCHEDULER: Time updated\r\n");
                    }
                    else
                    {
                        UART_sendStr("SCHEDULER: Invalid feeding time\r\n");
                    }
                }
                else if(parseFeedCommand(rxBuffer))
                {
                    if(Feeder_requestFeed())
                    {
                        UART_sendStr("FEEDER: Feeding request accepted\r\n");
                    }
                    else
                    {
                        UART_sendStr("FEEDER: Busy\r\n");
                    }
                }
                else if(parseHelpCommand(rxBuffer))
                {
                    printHelp();
                }
                else if(parseStatusCommand(rxBuffer))
                {
                    printStatus();
                }
                else if(parseWeightCommand(rxBuffer, &grams))
                {
                    if(Feeder_setTargetWeight(grams))
                    {
                        UART_sendStr("Target weight updated\r\n");
                    }
                    else
                    {
                        UART_sendStr("Invalid target weight\r\n");
                    }
                }
                else
                {
                    UART_sendStr("UART: Invalid command\r\n");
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