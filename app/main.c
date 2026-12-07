#include "bsp.h"
#include "hx711.h"
#include "uart.h"
#include "ds3231.h"
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#define SERVO_HOLDING_PERIOD 5000U
#define SERVO_CLOSING_PERIOD 1000U
#define SERVO_CLOSED_PULSE 1000U
#define SERVO_OPEN_PULSE   2000U

typedef enum {
    SERVO_OPEN,
    SERVO_IDLE,
    SERVO_HOLD,
    SERVO_CLOSE,
} ServoState;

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

int main(void)
{
    BSP_init();
    char rxBuffer[16] = {0};
    u8 rxIndex = 0;
    bool rxDiscarding = false;
    BSP_servoSetPulse(SERVO_CLOSED_PULSE);
    u32 lastServoChange = BSP_getTicks();
    ServoState servoState = SERVO_IDLE;
    DS3231_Time currentTime;
    u32 lastRTCRead = BSP_getTicks();
    i32 rawWeight = 0;
    u32 lastWeightRead = BSP_getTicks();
    UART_sendStr("Pet Feeder: Initialized\r\n");
    UART_sendStr("State: IDLE\r\n");
    while(1)
    {
        u32 now = BSP_getTicks();
        bool pressed = BSP_buttonPressed();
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
        if((u32)now - lastWeightRead >= 500U)
        {
            lastWeightRead = now;
            if(HX711_readRaw(&rawWeight))
            {
                UART_sendStr("HX711 Raw: ");
                UART_sendi32(rawWeight);
                UART_sendStr("\r\n");
            }
            else
            {
                UART_sendStr("HX711: Not ready\r\n");
            }
        }
        switch(servoState)
        {
            case SERVO_IDLE:
            {
                if(pressed)
                {
                    servoState = SERVO_OPEN;
                }
                break;
            }
            case SERVO_OPEN:
            {
                UART_sendStr("State: OPENING\r\n");
                BSP_servoSetPulse(SERVO_OPEN_PULSE);
                lastServoChange = now;
                servoState = SERVO_HOLD;
                UART_sendStr("State: HOLDING\r\n");
                break;
            }
            case SERVO_HOLD:
            {
                if(now - lastServoChange >= SERVO_HOLDING_PERIOD)
                {
                    UART_sendStr("State: CLOSING\r\n");
                    BSP_servoSetPulse(SERVO_CLOSED_PULSE);

                    lastServoChange = now;
                    servoState = SERVO_CLOSE;
                }
                break;
            }
            case SERVO_CLOSE:
            {
                if(now - lastServoChange >= SERVO_CLOSING_PERIOD)
                {
                    servoState = SERVO_IDLE;
                    UART_sendStr("State: IDLE\r\n");
                }
                break;
            }
        }
    }
    return 0;
}
