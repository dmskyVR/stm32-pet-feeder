#include "uart.h"
#include "bsp.h"
#include "stm32c0xx.h"
#include <stddef.h>

void UART_sendChar(char c)
{
    while(!(USART2->ISR & USART_ISR_TXE_TXFNF_Msk)) //wait until USART is ready to accept char
    {
    }
    USART2->TDR = c; //send char
}

void UART_sendStr(const char *str)
{
    //loop iterating over elements to send one char at a time
    int i = 0;
    while(str[i] != '\0')
    {
        UART_sendChar(str[i]);
        ++i;
    }
}

void UART_sendTwoDigits(u8 value)
{
    UART_sendChar('0' + (value / 10U));
    UART_sendChar('0' + (value % 10U));
}

UART_RxStatus UART_readChar(char *c)
{
    if (c == NULL)
    {
        return UART_RX_ERROR;
    }
    u32 status = USART2->ISR;
    if (status & (USART_ISR_ORE_Msk |
                  USART_ISR_FE_Msk  |
                  USART_ISR_NE_Msk  |
                  USART_ISR_PE_Msk))
    {
        if (status & USART_ISR_RXNE_RXFNE_Msk)
        {
            (void)USART2->RDR;
        }
        USART2->ICR = USART_ICR_ORECF_Msk |
                      USART_ICR_FECF_Msk  |
                      USART_ICR_NECF_Msk  |
                      USART_ICR_PECF_Msk;
        return UART_RX_ERROR;
    }
    if (!(status & USART_ISR_RXNE_RXFNE_Msk))
    {
        return UART_RX_NO_DATA;
    }
    *c = (char)USART2->RDR;
    return UART_RX_OK;
}

void UART_init(void)
{
    RCC->IOPENR |= RCC_IOPENR_GPIOAEN; //enable gpioa
    RCC->APBENR1 |= RCC_APBENR1_USART2EN; //enable usart2 
    GPIOA->MODER &= ~(GPIO_MODER_MODE2_Msk | GPIO_MODER_MODE3_Msk); //clear for pa2 pa3
    GPIOA->MODER |= (GPIO_MODER_MODE2_1| GPIO_MODER_MODE3_1); //set for pa2 pa3
    GPIOA->AFR[0] &= ~(GPIO_AFRL_AFSEL2_Msk | GPIO_AFRL_AFSEL3_Msk); //set the alternate function as uart
    GPIOA->AFR[0] |= (GPIO_AFRL_AFSEL2_0 | GPIO_AFRL_AFSEL3_0); //set the alternate function as uart
    USART2->BRR = 104; // baud rate
    USART2->CR1 |= USART_CR1_TE_Msk | USART_CR1_RE_Msk | USART_CR1_UE_Msk; //enable TE RE UE
}

void UART_sendi32(i32 value)
{
    if(value == 0)
    {
        UART_sendChar('0');
        return;
    }
    u32 magnitude;
    if(value < 0)
    {
        UART_sendChar('-');
        magnitude = -(u32)value;
    }
    else
    {
        magnitude = (u32)value;
    }
    char buf[10];
    u32 i = 0;
    char digit;
    while(magnitude != 0)
    {
        digit = (magnitude % 10) + '0';
        magnitude /= 10;
        buf[i] = digit;
        ++i;
    }
    while(i != 0)
    {
        --i;
        UART_sendChar(buf[i]);
    }
}