#include "feeder.h"
#include "bsp.h"
#include "uart.h"

#define SERVO_HOLDING_PERIOD 5000U
#define SERVO_CLOSING_PERIOD 1000U
#define SERVO_CLOSED_PULSE   1000U
#define SERVO_OPEN_PULSE     2000U
#define FEEDER_MIN_WEIGHT    5U
#define FEEDER_MAX_WEIGHT    100U

typedef enum {
    SERVO_OPEN,
    SERVO_IDLE,
    SERVO_HOLD,
    SERVO_CLOSE,
} ServoState;

static u32 lastServoChange;
static ServoState servoState;
static u16 targetWeightGrams = 30U;

void Feeder_init(void)
{
    BSP_servoSetPulse(SERVO_CLOSED_PULSE);
    lastServoChange = BSP_getTicks();
    servoState = SERVO_IDLE;
    UART_sendStr("State: IDLE\r\n");
}

bool Feeder_requestFeed(void)
{
    if(servoState != SERVO_IDLE)
    {
        return false;
    }

    servoState = SERVO_OPEN;
    return true;
}

void Feeder_update(u32 now)
{
    switch(servoState)
    {
        case SERVO_IDLE:
        {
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

const char *Feeder_getStateString(void)
{
    switch(servoState)
    {
        case(SERVO_IDLE):
        {
            return "IDLE";
        }
        case(SERVO_OPEN):
        {
            return "OPENING";
        }
        case(SERVO_HOLD):
        {
            return "HOLDING";
        }
        case(SERVO_CLOSE):
        {
            return "CLOSING";
        }
        default:
        {
            return "UNKNOWN";
        }
    }
}

bool Feeder_setTargetWeight(u16 grams)
{
    if(grams < FEEDER_MIN_WEIGHT || grams > FEEDER_MAX_WEIGHT)
    {
        return false;
    }
    targetWeightGrams = grams;
    return true;
}

u16 Feeder_getTargetWeight(void)
{
    return targetWeightGrams;
}
