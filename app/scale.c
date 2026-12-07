#include "scale.h"
#include "bsp.h"
#include "hx711.h"
#include "uart.h"

static i32 rawWeight;
static u32 lastWeightRead;

void Scale_init(void)
{
    rawWeight = 0;
    lastWeightRead = BSP_getTicks();
}

void Scale_update(u32 now)
{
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
}