#include "i2c.h"
#include "bsp.h"
#include "stm32c031xx.h"
#include "stm32c0xx.h"
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

//volatile u32 i2cDebugStage = 0;
//volatile u32 i2cDebugISR = 0;
//volatile u32 i2cBeforeStart = 0;

void I2C_init(void)
{
    // 1. Enable GPIOB clock
    RCC->IOPENR |= RCC_IOPENR_GPIOBEN_Msk;
    // 2. Configure PB6 and PB7 as alternate function (AF6) for I2C1
    GPIOB->MODER &= ~GPIO_MODER_MODE6_Msk;
    GPIOB->MODER |= GPIO_MODER_MODE6_1;
    GPIOB->MODER &= ~GPIO_MODER_MODE7_Msk;
    GPIOB->MODER |= GPIO_MODER_MODE7_1;
    // 3. Set PB6 and PB7 to open-drain
    GPIOB->OTYPER |= GPIO_OTYPER_OT6_Msk | GPIO_OTYPER_OT7_Msk;
    // 4. Select AF6 for I2C1_SCL (PB6)    
    GPIOB->AFR[0] &= ~GPIO_AFRL_AFSEL6_Msk;
    GPIOB->AFR[0] |= (6U << GPIO_AFRL_AFSEL6_Pos);
    // 5. Select AF6 for I2C1_SDA (PB7)
    GPIOB->AFR[0] &= ~GPIO_AFRL_AFSEL7_Msk;
    GPIOB->AFR[0] |= (6U << GPIO_AFRL_AFSEL7_Pos);

    // 6. Enable I2C1 peripheral clock
    RCC->APBENR1 |= RCC_APBENR1_I2C1EN_Msk;

    // 7. Configure I2C1 timing for standard mode I2C (<100 kHz)
    I2C1->CR1 &= ~I2C_CR1_PE_Msk;
    I2C1->TIMINGR = (2U << I2C_TIMINGR_PRESC_Pos) |
                (25U << I2C_TIMINGR_SCLL_Pos) |
                (19U << I2C_TIMINGR_SCLH_Pos) |
                (5U << I2C_TIMINGR_SCLDEL_Pos) |
                (2U << I2C_TIMINGR_SDADEL_Pos);

    // 8. Enable I2C1 peripheral
    I2C1->CR1 |= I2C_CR1_PE_Msk;
}

static void I2C_abortTransaction(void)
{
    // Request STOP if the transaction is still active
    // and STOP has not already occurred.
    if ((I2C1->ISR & I2C_ISR_BUSY) &&
        !(I2C1->ISR & I2C_ISR_STOPF) &&
        !(I2C1->ISR & I2C_ISR_ARLO))
    {
        I2C1->CR2 |= I2C_CR2_STOP_Msk;
    }

    // Allow time for the transaction to terminate.
    u32 attempts = 100000U;

    while ((I2C1->ISR & I2C_ISR_BUSY) && --attempts)
    {
    }

    // Clear recorded STOP, NACK, and bus-error flags.
    I2C1->ICR = I2C_ICR_STOPCF_Msk |
                I2C_ICR_NACKCF_Msk |
                I2C_ICR_BERRCF_Msk |
                I2C_ICR_ARLOCF_Msk;

    // If the controller is still busy, reset its internal state.
    if (I2C1->ISR & I2C_ISR_BUSY)
    {
        I2C1->CR1 &= ~I2C_CR1_PE_Msk;
        I2C1->CR1 |= I2C_CR1_PE_Msk;
    }
}

bool I2C_readRegisters(u8 deviceAddress, u8 startRegister, u8 *buffer, u8 length)
{
    if(buffer == NULL || length == 0U)
    {
        return false;
    }
    if (I2C1->ISR & I2C_ISR_BUSY)
    {
        //i2cDebugStage = 6;
        //i2cDebugISR = I2C1->ISR;
        return false;
    }
    // Clear a stale STOP flag before starting a new transaction.
    if (I2C1->ISR & I2C_ISR_STOPF)
    {
        I2C1->ICR = I2C_ICR_STOPCF_Msk;
    }
    //i2cBeforeStart = I2C1->ISR;
    I2C1->CR2 = ((u32)deviceAddress << 1);
    I2C1->CR2 |= (1U << I2C_CR2_NBYTES_Pos);
    I2C1->CR2 |= (1U << I2C_CR2_START_Pos);
    u32 attempts = 100000U;
    while(!(I2C1->ISR & I2C_ISR_TXIS))
    {
        if(--attempts == 0U)
        {
            //i2cDebugStage = 1;
            //i2cDebugISR = I2C1->ISR;
            I2C_abortTransaction();
            return false;
        }
        if (I2C1->ISR & I2C_ISR_NACKF)
        {
            //i2cDebugStage = 1;
            //i2cDebugISR = I2C1->ISR;
            I2C_abortTransaction();
            return false;
        }
        if(I2C1->ISR & I2C_ISR_STOPF)
        {
            //i2cDebugStage = 1;
            //i2cDebugISR = I2C1->ISR;
            I2C_abortTransaction();
            return false;
        }
        if (I2C1->ISR & (I2C_ISR_BERR | I2C_ISR_ARLO))
        {
            //i2cDebugStage = 1;
            //i2cDebugISR = I2C1->ISR;
            I2C_abortTransaction();
            return false;
        }
    }
    I2C1->TXDR = startRegister;
    attempts = 100000U;
    while(!(I2C1->ISR & I2C_ISR_TC))
    {
        if(--attempts == 0U)
        {
            //i2cDebugStage = 2;
            //i2cDebugISR = I2C1->ISR;
            I2C_abortTransaction();
            return false;
        }
        if(I2C1->ISR & I2C_ISR_NACKF)
        {
            //i2cDebugStage = 2;
            //i2cDebugISR = I2C1->ISR;
            I2C_abortTransaction();
            return false;
        }
        if (I2C1->ISR & (I2C_ISR_BERR | I2C_ISR_ARLO))
        {
            //i2cDebugStage = 2;
            //i2cDebugISR = I2C1->ISR;
            I2C_abortTransaction();
            return false;
        }
    }
    I2C1->CR2 = ((u32)deviceAddress << 1);
    I2C1->CR2 |= (1U << I2C_CR2_RD_WRN_Pos);
    I2C1->CR2 |= ((u32)length << I2C_CR2_NBYTES_Pos);
    I2C1->CR2 |= (1U << I2C_CR2_AUTOEND_Pos);
    I2C1->CR2 |= (1U << I2C_CR2_START_Pos);
    for (u8 i = 0; i < length; i++)
    {
        u32 attempts = 100000U;
        while (!(I2C1->ISR & I2C_ISR_RXNE))
        {
            if (--attempts == 0U)
            {
                //i2cDebugStage = 3;
                //i2cDebugISR = I2C1->ISR;
                I2C_abortTransaction();
                return false;
            }
            if (I2C1->ISR & (I2C_ISR_NACKF | I2C_ISR_BERR | I2C_ISR_ARLO))
            {
                //i2cDebugStage = 3;
                //i2cDebugISR = I2C1->ISR;
                I2C_abortTransaction();
                return false;
            }
        }
        buffer[i] = (u8)I2C1->RXDR;
    }
    attempts = 100000U;
    while(!(I2C1->ISR & I2C_ISR_STOPF))
    {
        if(--attempts == 0U)
        {
            //i2cDebugStage = 4;
            //i2cDebugISR = I2C1->ISR;
            I2C_abortTransaction();
            return false;
        }
        if (I2C1->ISR & (I2C_ISR_BERR | I2C_ISR_ARLO))
        {
            //i2cDebugStage = 4;
            //i2cDebugISR = I2C1->ISR;
            I2C_abortTransaction();
            return false;
        }
    }
    u32 status = I2C1->ISR;
    if (status & (I2C_ISR_NACKF | I2C_ISR_BERR | I2C_ISR_ARLO))
    {
        //i2cDebugStage = 5;
        //i2cDebugISR = I2C1->ISR;
        I2C_abortTransaction();
        return false;
    }
    I2C1->ICR = I2C_ICR_STOPCF_Msk;
    return true;
}

bool I2C_readRegister(u8 deviceAddress, u8 registerAddress, u8 *value)
{
    return I2C_readRegisters(deviceAddress, registerAddress, value, 1U);
}

bool I2C_writeRegisters(u8 deviceAddress, u8 startRegister, const u8 *buffer, u8 length)
{
    if (buffer == NULL || length == 0U || length > 254U)
    {
        return false;
    }
    if (deviceAddress > 0x7FU)
    {
        return false;
    }
    if (I2C1->ISR & I2C_ISR_BUSY)
    {
        return false;
    }
    if (I2C1->ISR & I2C_ISR_STOPF)
    {
        I2C1->ICR = I2C_ICR_STOPCF_Msk;
    }
    I2C1->CR2 = ((u32)deviceAddress << 1) |
            ((u32)(length + 1U) << I2C_CR2_NBYTES_Pos) |
            I2C_CR2_AUTOEND_Msk |
            I2C_CR2_START_Msk;

    u32 attempts = 100000U;
    while (!(I2C1->ISR & I2C_ISR_TXIS))
    {
        if (I2C1->ISR & (I2C_ISR_NACKF |
                        I2C_ISR_BERR |
                        I2C_ISR_ARLO))
        {
            I2C_abortTransaction();
            return false;
        }
        if (--attempts == 0U)
        {
            I2C_abortTransaction();
            return false;
        }
    }
    I2C1->TXDR = startRegister;
    for (u8 i = 0; i < length; i++)
    {
        u32 attempts = 100000U;
        while (!(I2C1->ISR & I2C_ISR_TXIS))
        {
            if (I2C1->ISR & (I2C_ISR_NACKF |
                            I2C_ISR_BERR |
                            I2C_ISR_ARLO))
            {
                I2C_abortTransaction();
                return false;
            }

            if (--attempts == 0U)
            {
                I2C_abortTransaction();
                return false;
            }
        }
        I2C1->TXDR = buffer[i];
    }
    attempts = 100000U;
    while (!(I2C1->ISR & I2C_ISR_STOPF))
    {
        if (I2C1->ISR & (I2C_ISR_NACKF |
                        I2C_ISR_BERR |
                        I2C_ISR_ARLO))
        {
            I2C_abortTransaction();
            return false;
        }
        if (--attempts == 0U)
        {
            I2C_abortTransaction();
            return false;
        }
    }
    u32 status = I2C1->ISR;
    if (status & (I2C_ISR_NACKF |
                I2C_ISR_BERR |
                I2C_ISR_ARLO))
    {
        I2C_abortTransaction();
        return false;
    }
    I2C1->ICR = I2C_ICR_STOPCF_Msk;
    return true;
}
