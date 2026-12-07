#include "stm32c0xx.h"
#include <stdbool.h>
#include <stddef.h>
#include "bsp.h"

void HX711_init(void)
{
    // Enable GPIOB peripheral clock
    RCC->IOPENR |= RCC_IOPENR_GPIOBEN_Msk;
    // Configure PB0 as input (HX711 DOUT)
    GPIOB->MODER &= ~GPIO_MODER_MODE0_Msk;
    // Set PB1 LOW before enabling output mode
    GPIOB->BSRR = GPIO_BSRR_BR1_Msk;
    // Configure PB1 as output (HX711 PD_SCK)
    GPIOB->MODER &= ~GPIO_MODER_MODE1_Msk;
    GPIOB->MODER |= GPIO_MODER_MODE1_0;
}

bool HX711_isReady(void)
{
    // Return true if PB0 is LOW
    // Return false if PB0 is HIGH
    return (GPIOB->IDR & GPIO_IDR_ID0) == 0;
}

static void HX711_delay(void)
{
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
    __NOP();
}

bool HX711_readRaw(int32_t *result)
{
    if (result == NULL || !HX711_isReady())
    {
        return false; // Not ready
    }

    u32 data = 0;

    u32 primask = __get_PRIMASK();
    __disable_irq(); // Disable interrupts
    for (int i = 0; i < 24; i++)
    {
        // Pulse PD_SCK HIGH
        GPIOB->BSRR = GPIO_BSRR_BS1_Msk;
        HX711_delay();
        // Read DOUT
        data <<= 1;
        if (GPIOB->IDR & GPIO_IDR_ID0)
        {
            data |= 1;
        }
        // Pulse PD_SCK LOW
        GPIOB->BSRR = GPIO_BSRR_BR1_Msk;
        HX711_delay();
    }

    // Set the gain to 128 by pulsing PD_SCK one more time
    GPIOB->BSRR = GPIO_BSRR_BS1_Msk;
    HX711_delay();
    GPIOB->BSRR = GPIO_BSRR_BR1_Msk;

    __set_PRIMASK(primask); // Restore interrupts

    if (data & (1U << 23))
    {
        *result = (int32_t)((int64_t)data - (1LL << 24));
    }
    else
    {
        *result = (int32_t)data;
    }
    return true; // Read successful
}


